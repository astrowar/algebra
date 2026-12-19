// Motor de padrões REAL: casamento estrutural nó-a-nó com ligações consistentes e
// reescrita por níveis via o walker compartilhado (internal/walk.hpp).
//
// CONTRATO DO CASAMENTO (documentado e testado em tests/engine_rewriting_test.cpp):
//   * expressão nula nunca casa (ausência honesta, jamais um palpite);
//   * Any(_) / OfType(t): qualquer subárvore / nó do tipo t; quando `parts` está preenchido
//     (construção direta do struct Pattern) descrevem os ARGUMENTOS posicionais do nó —
//     aridade estrita, salvo um SpaceAny guloso no meio (absorve o que sobra menos o fixo depois);
//   * Variable(x_): casa qualquer subárvore NÃO-NULA — incluindo Constant (pi/e/i), números e
//     valores estendidos; para restringir use OfType/Satisfying. Ocorrências repetidas do mesmo
//     nome exigem igualdade estrutural (expr_equal), senão a correspondência falha;
//   * Conditional(x_/; pred): casa o inner E invoca o predicado sobre o candidato completo;
//     predicado ausente => nunca casa (guarda honesta);
//   * Satisfying(?P): só o predicado, invocado sobre o candidato;
//   * Alternative(p1|p2): primeira_branch que casa vence (commit imediato, sem backtrack global);
//   * OptionalPart(p__:fb): sempre casa; se o inner falhar e tiver nome, o nome vincula ao
//     fallback (consistência vale também aqui); fallback nulo => sem vínculo;
//   * SequenceAny(___) sozinho casa qualquer expressão (resto-vacuosamente-zero); dentro de
//     `parts` é o curinga guloso de sequência (contrato acima).
//
// REESCRITA: replace_all/replace_at_levels iteram passadas pre-order até ponto fixo ou tetos de
// ResourceLimits::default_limits() (iterações e nós) — laços infinitos ficam acotados; cada nó
// recebe no máximo UMA reescrita por passada (o walker não desce na substituição). apply_at_levels
// troca o CABEÇALHO de cada nó qualifying preservando operandos: termo simbólico/indefinido vira
// custom_function(nome, args); demais termos (lambda, termo qualquer) caem em apply_function.
// replace_part exige índice linear pré-order VÁLIDO e substituto não-nulo: fora disso é entrada
// inválida → reject(). Nada lança exceção próprio: toda falta vira reject()/ausência (C1/D8/D17).
#include "internal/walk.hpp"

#include "symmath/core/complexity.hpp"  // [MEM-BUDGET] estimate_footprint da cobrança pré-alocação
#include "symmath/core/format.hpp"
#include "symmath/core/trap.hpp"
#include "symmath/engine/limits.hpp"
#include "symmath/engine/patterns.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace symmath {

const char* pattern_kind_name(PatternKind kind) {
  switch (kind) {
    case PatternKind::Any: return "any";
    case PatternKind::OfType: return "of-type";
    case PatternKind::Variable: return "variable";
    case PatternKind::Conditional: return "conditional";
    case PatternKind::Alternative: return "alternative";
    case PatternKind::OptionalPart: return "optional-part";
    case PatternKind::SequenceAny: return "sequence-any";
    case PatternKind::Satisfying: return "satisfying";
  }
  return "?";
}

Pattern any() {
  Pattern pattern;
  pattern.kind = PatternKind::Any;
  return pattern;
}

Pattern of_type(NodeType target) {
  Pattern pattern;
  pattern.kind = PatternKind::OfType;
  pattern.target = target;
  return pattern;
}

Pattern variable(Identifier name) {
  Pattern pattern;
  pattern.kind = PatternKind::Variable;
  pattern.name = std::move(name);
  return pattern;
}

Pattern conditional(Pattern inner, const NamedPredicate& predicate) {
  Pattern pattern;
  pattern.kind = PatternKind::Conditional;
  pattern.parts.push_back(std::move(inner));
  pattern.test = predicate.test;
  pattern.predicate_id = predicate.id;
  return pattern;
}

Pattern alternative(std::initializer_list<Pattern> branches) {
  Pattern pattern;
  pattern.kind = PatternKind::Alternative;
  pattern.parts.assign(branches.begin(), branches.end());
  return pattern;
}

Pattern optional(Pattern inner, Expression fallback) {
  Pattern pattern;
  pattern.kind = PatternKind::OptionalPart;
  pattern.parts.push_back(std::move(inner));
  pattern.fallback = std::move(fallback);
  return pattern;
}

Pattern sequence_any() {
  Pattern pattern;
  pattern.kind = PatternKind::SequenceAny;
  return pattern;
}

Pattern satisfying(const NamedPredicate& predicate) {
  Pattern pattern;
  pattern.kind = PatternKind::Satisfying;
  pattern.test = predicate.test;
  pattern.predicate_id = predicate.id;
  return pattern;
}

// Comparação estrutural: ignora totalmente os predicados (closures nao sao
// comparaveis). Para decidir se dois padroes podem servir como chave, use
// pattern_equality(), que devolve Indeterminate quando falta identidade de predicado.
bool pattern_equal(const Pattern& left, const Pattern& right) {
  if (left.kind != right.kind || left.target != right.target) return false;
  if (!(left.name == right.name)) return false;
  if (left.parts.size() != right.parts.size()) return false;
  for (std::size_t i = 0; i < left.parts.size(); ++i)
    if (!pattern_equal(left.parts[i], right.parts[i])) return false;
  if (!left.fallback.is_null() || !right.fallback.is_null())
    return expr_equal(left.fallback, right.fallback);
  return true;
}

PatternEquality pattern_equality(const Pattern& left, const Pattern& right) {
  const bool anonymous_left = static_cast<bool>(left.test) && left.predicate_id.empty();
  const bool anonymous_right = static_cast<bool>(right.test) && right.predicate_id.empty();
  if (anonymous_left || anonymous_right) return PatternEquality::Indeterminate;
  if (!pattern_equal(left, right)) return PatternEquality::Different;
  // Estruturas iguais e identidades de predicado ausentes/iguais => mesmo padrao.
  if (left.predicate_id.empty() || right.predicate_id.empty())
    return PatternEquality::Equal;
  return left.predicate_id == right.predicate_id ? PatternEquality::Equal
                                                 : PatternEquality::Different;
}

const char* pattern_equality_name(PatternEquality equality) {
  switch (equality) {
    case PatternEquality::Equal: return "equal";
    case PatternEquality::Different: return "different";
    case PatternEquality::Indeterminate: return "indeterminate";
  }
  return "?";
}

// --- Núcleo do casamento -----------------------------------------------------

namespace {

using Bindings = std::vector<std::pair<Identifier, Expression>>;

// Variável sem nome age como curinga sem vínculo; repetição exige expr_equal.
bool bind_consistent(Bindings& bindings, const Identifier& name, const Expression& value) {
  if (name.empty()) return true;
  for (const auto& entry : bindings)
    if (entry.first == name) return expr_equal(entry.second, value);
  bindings.emplace_back(name, value);
  return true;
}

bool predicate_holds(const Pattern& pattern, const Expression& candidate) {
  return static_cast<bool>(pattern.test) && pattern.test(candidate);
}

bool match_node(const Expression& expression, const Pattern& pattern, Bindings& bindings);

bool match_alternative(const Expression& expression, const Pattern& pattern, Bindings& bindings) {
  for (const Pattern& branch : pattern.parts) {
    Bindings trial = bindings;
    if (match_node(expression, branch, trial)) {
      bindings = std::move(trial);
      return true;
    }
  }
  return false;
}

// Nome capturável efetivo de um padrão: Variable usa o próprio; Conditional/OptionalPart
// encaminham para o inner (x_/;pred$:fb ainda sabe QUE nome recebe o fallback).
Identifier effective_name(const Pattern& pattern) {
  switch (pattern.kind) {
    case PatternKind::Variable:
      return pattern.name;
    case PatternKind::Conditional:
    case PatternKind::OptionalPart:
      return pattern.parts.empty() ? Identifier() : effective_name(pattern.parts[0]);
    default:
      return Identifier();
  }
}

bool match_optional(const Expression& expression, const Pattern& pattern, Bindings& bindings) {
  if (pattern.parts.empty()) return true;
  const Pattern& inner = pattern.parts[0];
  Bindings trial = bindings;
  if (match_node(expression, inner, trial)) {
    bindings = std::move(trial);
    return true;
  }
  if (pattern.fallback.is_null()) return true;
  const Identifier target = effective_name(inner);
  if (target.empty()) return true;
  return bind_consistent(bindings, target, pattern.fallback);
}

// Quantos padrões posicionais (não-curinga) ainda vêm a partir de `from`.
std::size_t count_fixed(const std::vector<Pattern>& parts, std::size_t from) {
  std::size_t fixed = 0;
  for (std::size_t i = from; i < parts.size(); ++i)
    if (parts[i].kind != PatternKind::SequenceAny) ++fixed;
  return fixed;
}

// Partições posicionais de args contra parts: curinga guloso absorve o máximo possível
// mantendo o fixo reservado depois dele; sem curinga a aridade é estrita.
bool match_arguments(const std::vector<Expression>& args, const std::vector<Pattern>& parts,
                     Bindings& bindings) {
  std::size_t cursor = 0;
  for (std::size_t i = 0; i < parts.size(); ++i) {
    if (parts[i].kind == PatternKind::SequenceAny) {
      const std::size_t reserved = count_fixed(parts, i + 1);
      if (reserved > args.size() - cursor) return false;
      cursor += args.size() - cursor - reserved;
      continue;
    }
    if (cursor >= args.size()) return false;
    if (!match_node(args[cursor], parts[i], bindings)) return false;
    ++cursor;
  }
  return cursor == args.size();
}

bool match_node(const Expression& expression, const Pattern& pattern, Bindings& bindings) {
  if (expression.is_null()) return false;
  switch (pattern.kind) {
    case PatternKind::Any:
      return pattern.parts.empty() || match_arguments(expression.args(), pattern.parts, bindings);
    case PatternKind::OfType:
      return expression.type() == pattern.target &&
             (pattern.parts.empty() || match_arguments(expression.args(), pattern.parts, bindings));
    case PatternKind::Variable:
      return bind_consistent(bindings, pattern.name, expression);
    case PatternKind::Conditional:
      return !pattern.parts.empty() && match_node(expression, pattern.parts[0], bindings) &&
             predicate_holds(pattern, expression);
    case PatternKind::Satisfying:
      return predicate_holds(pattern, expression);
    case PatternKind::Alternative:
      return match_alternative(expression, pattern, bindings);
    case PatternKind::OptionalPart:
      return match_optional(expression, pattern, bindings);
    case PatternKind::SequenceAny:
      return pattern.parts.empty() || match_arguments(expression.args(), pattern.parts, bindings);
  }
  return false;
}

}  // namespace

// --- Correspondência --------------------------------------------------------

void MatchResult::bind(Identifier name, Expression value) {
  bindings_.emplace_back(std::move(name), std::move(value));
  matched_ = true;
}

bool MatchResult::has(const Identifier& name) const {
  return std::any_of(bindings_.begin(), bindings_.end(),
                     [&](const std::pair<Identifier, Expression>& entry) {
                       return entry.first == name;
                     });
}

Expression MatchResult::bound(const Identifier& name) const {
  for (const auto& entry : bindings_)
    if (entry.first == name) return entry.second;
  return Expression();
}

// Construção do MatchResult casado: fábrica pública feita sob medida para o motor de
// casamento (ver include/symmath/engine/patterns.hpp). Casou => matched mesmo sem ligações
// (Any/OfType/Satisfying não capturam nada); quem chama só usa em caminho de sucesso.
MatchResult MatchResult::made_from(std::vector<std::pair<Identifier, Expression>> bindings) {
  MatchResult result;
  result.matched_ = true;
  for (auto& entry : bindings) result.bind(std::move(entry.first), std::move(entry.second));
  return result;
}

MatchResult match_with_bindings(const Expression& expression, const Pattern& pattern) {
  Bindings bindings;
  if (!match_node(expression, pattern, bindings)) return MatchResult::unmatched();
  return MatchResult::made_from(std::move(bindings));
}

bool match(const Expression& expression, const Pattern& pattern) {
  return match_with_bindings(expression, pattern).matched();
}

// Variante consultiva: mesma semântica de match, com os predicados do padrão avaliados.
bool match_q(const Expression& expression, const Pattern& pattern) {
  return match_with_bindings(expression, pattern).matched();
}

// --- Reescrita --------------------------------------------------------------

namespace {

// Lado direito avaliado APENAS quando o padrão casa (:> tardia é natural aqui: a construção
// é uma closure invocada no momento da aplicação). Resultado nulo conta como não-aplicada.
std::optional<Expression> first_rewrite(const Expression& node,
                                        const std::vector<RewriteRule>& rules) {
  for (const RewriteRule& rule : rules) {
    const MatchResult found = match_with_bindings(node, rule.left);
    if (!found.matched() || !rule.right) continue;
    const Expression produced = rule.right(found);
    if (!produced.is_null()) return produced;
  }
  return std::nullopt;
}

Expression rewrite_pass(const Expression& root, const std::vector<RewriteRule>& rules,
                        const LevelSpec& levels) {
  return rewrite_levels(root, levels, [&](const Expression& node, long long) {
    return first_rewrite(node, rules);
  });
}

// Ponto fixo acotado: para quando duas passadas coincidem. Os DOIS tetos de ResourceLimits
// (nós/iterações) são hoje CANAL-HONESTO (SHC-152, auditoria c26): antes devolviam a última forma
// SILENCIOSAMENTE — ausência-disfarçada-de-conclusão medida (regra doubling: 1023 nós sem sinal)
// enquanto o canal-geral rewrite() reporta o MESMO limite como FailureKind::ResourceLimit.
// Classe-canônica-do-teto-em-face-pura (fix-forward SHC-152 F1, qa-s152): reject_OVERFLOW —
// "magnitude fora do intervalo, tipo distinto porque o chamador pode tratar à parte" (trap.hpp),
// precedentemente usado no teto-de-ordem-de-series (src/calculus/series.cpp); reject() simples
// documenta "entrada inválida", e aqui a entrada é VÁLIDA — o que estoura é o ORÇAMENTO.
// SOMENTE o ponto-de-parada muda: mecânica-de-reescrita e semântica-das-ocorrências intactas.
Expression rewrite_to_stable(const Expression& root, const std::vector<RewriteRule>& rules,
                             const LevelSpec& levels) {
  const ResourceLimits limits = default_limits();
  Expression current = root;
  for (long long pass = 0; pass < limits.iterations; ++pass) {
    // [MEM-BUDGET/R4(1)] Cobranca PREFEITURA da passada (footprint × fator de seguranca): o mesmo
    // vocabulário dos tetos de nos/iteracoes desta rota — recusa nomeada, nunca forma parcial.
    if (limits.exceeds_memory_estimate(estimate_footprint(current)))
      reject_overflow("replace_all/replace_at_levels: memory_budget_exceeded — estimativa de"
                      " footprint x fator de seguranca excedeu o orcamento de memoria de"
                      " ResourceLimits antes da alocacao da pasada");
    Expression next = rewrite_pass(current, rules, levels);
    if (next == current) return next;
    // Teto ABSOLUTO verificado ANTES de adotar (correção-documental do fix-forward F2, medido pelo
    // qa-s152): dispara-se QUALQUER forma-intermediária que difira da atual E exceda max_nodes —
    // não apenas formas CRESCENTES. Regra modificadora convergente sobre entrada-grande (>teto)
    // DISPARA node_ceiling_exceeded mesmo nunca-crescendo (pré-fix devolvia a ENTRADA intacta sem
    // sinal). Refinar para exigir crescimento seria mudança-de-policy-semântica = decisão-do-dono,
    // deliberadamente NÃO tomada aqui (registrado em evidence/orch-integration/frag-s152ff.md).
    if (limits.exceeds(count_nodes(next)))
      reject_overflow("replace_all/replace_at_levels: node_ceiling_exceeded — teto de nos de"
                      " ResourceLimits excedido por forma intermediaria (o canal-geral rewrite()"
                      " reporta o mesmo limite como ResourceLimit)");
    current = std::move(next);
  }
  reject_overflow("replace_all/replace_at_levels: iteration_ceiling_exceeded — iteracoes de"
                  " ResourceLimits esgotadas sem convergencia");
}

Identifier head_identifier(const Expression& term) {
  if (term.type() == NodeType::Symbol || term.type() == NodeType::Constant)
    return term.symbol_identity();
  if (is_custom_function(term)) return custom_function_name(term);
  if (term.type() == NodeType::Fn) return term.node()->fn_payload.identity;
  return Identifier();
}

// Troca de cabeçalho: operandos preservados; identidade extraída do termo quando existir.
Expression head_swap(const Expression& term, const Expression& node) {
  const Identifier head = head_identifier(term);
  if (!head.empty()) return custom_function(head, node.args());
  return apply_function(term, node.args());
}

std::vector<RewriteRule> collect(const std::initializer_list<RewriteRule>& rules) {
  return std::vector<RewriteRule>(rules);
}

}  // namespace

Expression replace_all(const Expression& expression, const std::initializer_list<RewriteRule>& rules) {
  return rewrite_to_stable(expression, collect(rules), LevelSpec{-1, true});
}

namespace {

// Núcleo da face única de replace_part (Index tipado — a face crua legada foi removida na
// unificação A6): troca SOMENTE a posição endereçada — substituição ÚNICA do contrato (patterns.hpp), MESMO quando o
// nó-objeto é compartilhado entre ramos (SHC-150). Endereçamento-por-posição-no-percorrido: o
// contador de visitas pré-order casa termo-a-termo com linear_index (mesma ordem; cada posição
// alcançante de um NodePtr compartilhado é uma entrada própria), então as demais posições que
// alcancem o mesmo ponteiro permanecem intactas.
Expression replace_at_position(const Expression& expression, long long ord,
                               const Expression& replacement) {
  long long seen = -1;
  return rewrite_levels(expression, LevelSpec{-1, true},
                        [&](const Expression&, long long) -> std::optional<Expression> {
                          if (++seen == ord) return replacement;
                          return std::nullopt;
                        });
}

// Resolução D-index sobre a ordem pré-order (endereçamento base 1 canônico da casa):
// Position n → enésima parte; FromEnd n → contada do fim; devolve a ORDINAL da parte selecionada.
// All/Span são seleção múltipla e replace_part é substituição única: recusa nomeada em vez de
// interpretação calada. Guarda local <1||>size cobre também o POD direto fora-da-faixa (recusa
// nomeada; nunca leitura-fora-de-faixa nem no-op silencioso).
long long indexed_ord(const std::vector<const Node*>& order, const Index& index) {
  const auto size = static_cast<long long>(order.size());
  switch (index.kind) {
    case IndexKind::Position:
      if (index.start < 1 || index.start > size)
        reject("replace_part[Index]: posicao fora do alcance da arvore");
      return index.start - 1;
    case IndexKind::FromEnd:
      if (index.start < 1 || index.start > size)
        reject("replace_part[Index]: posicao a partir do fim fora do alcance");
      return size - index.start;
    case IndexKind::All:
      reject("replace_part[Index]: All seleciona multiplas partes — use Position/FromEnd");
    case IndexKind::Span:
      reject("replace_part[Index]: Span seleciona multiplas partes — use Position/FromEnd");
  }
  return -1;   // inalcançável: reject é [[noreturn]] nos dois perfis contratuais
}

}  // namespace

Expression replace_part(const Expression& expression, const Index& index,
                        const Expression& replacement) {
  const long long ord = indexed_ord(linear_index(expression), index);   // coordenada primeiro
  if (replacement.is_null()) reject("replace_part: substituto nulo");
  return replace_at_position(expression, ord, replacement);
}

Expression replace_at_levels(const Expression& expression,
                             const std::initializer_list<RewriteRule>& rules, LevelSpec levels) {
  return rewrite_to_stable(expression, collect(rules), levels);
}

Expression apply_at_levels(const Expression& function_term, const Expression& expression,
                           LevelSpec levels) {
  return rewrite_levels(expression, levels, [&](const Expression& node, long long) {
    return head_swap(function_term, node);
  });
}

std::string format(const MatchResult& result) {
  // Concatenação direta: nada de ostringstream, para não arrastar iostream ao firmware (ver format.cpp).
  if (!result.matched()) return "<no-match>";
  std::string out = "{";
  const auto bindings = result.bindings();
  for (std::size_t index = 0; index < bindings.size(); ++index) {
    if (index) out += ",";
    out += std::string_view(bindings[index].first.text());
    out += "->";
    out += format(bindings[index].second);
  }
  out += "}";
  return out;
}

}  // namespace symmath