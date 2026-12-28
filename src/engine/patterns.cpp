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
// (L-FLAT: em cada nó, `match_flat` só é tentado após falha do casamento estrutural — ver first_rewrite)
// ResourceLimits::default_limits() (iterações e nós) — laços infinitos ficam acotados; cada nó
// recebe no máximo UMA reescrita por passada (o walker não desce na substituição). apply_at_levels
// troca o CABEÇALHO de cada nó qualifying preservando operandos: termo simbólico/indefinido vira
// custom_function(nome, args); demais termos (lambda, termo qualquer) caem em apply_function.
// replace_part exige índice linear pré-order VÁLIDO e substituto não-nulo: fora disso é entrada
// inválida → reject(). Nada lança exceção próprio: toda falta vira reject()/ausência (C1/D8/D17).
#include "internal/iterate.hpp"   // núcleo de ponto fixo compartilhado com composition
#include "internal/walk.hpp"

#include "symmath/core/complexity.hpp"  // [MEM-BUDGET] estimate_footprint da cobrança pré-alocação
#include "symmath/core/node/node_identity.hpp"  // node_subtype_name (cabeças estruturais)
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
    case PatternKind::Headed: return "headed";
    case PatternKind::Literal: return "literal";
    case PatternKind::Named: return "named";
    case PatternKind::Except: return "except";
    case PatternKind::Sequence: return "sequence";
  }
  return "?";
}

Pattern any() {
  Pattern pattern;
  pattern.kind = PatternKind::Any;
  return pattern;
}

Pattern of_type(NodeIdentity target) {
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

Pattern headed(Identifier head, std::initializer_list<Pattern> args) {
  Pattern pattern;
  pattern.kind = PatternKind::Headed;
  pattern.name = std::move(head);
  pattern.parts.assign(args.begin(), args.end());
  return pattern;
}

Pattern literal(Expression value) {
  Pattern pattern;
  pattern.kind = PatternKind::Literal;
  pattern.fallback = std::move(value);
  return pattern;
}

Pattern named(Identifier name, Pattern inner) {
  Pattern pattern;
  pattern.kind = PatternKind::Named;
  pattern.name = std::move(name);
  pattern.parts.push_back(std::move(inner));
  return pattern;
}

Pattern except(Pattern exception) {
  Pattern pattern;
  pattern.kind = PatternKind::Except;
  pattern.parts.push_back(std::move(exception));
  return pattern;
}

Pattern except(Pattern exception, Pattern inner) {
  Pattern pattern;
  pattern.kind = PatternKind::Except;
  pattern.parts.push_back(std::move(exception));
  pattern.parts.push_back(std::move(inner));
  return pattern;
}

Pattern sequence(Pattern element, long long min_count, long long max_count, Identifier name,
                 bool longest) {
  Pattern pattern;
  pattern.kind = PatternKind::Sequence;
  pattern.parts.push_back(std::move(element));
  pattern.min_count = min_count;
  pattern.max_count = max_count;
  pattern.name = std::move(name);
  pattern.longest = longest;
  return pattern;
}

Pattern sequence_one_or_more(Pattern element, Identifier name, bool longest) {
  return sequence(std::move(element), 1, -1, std::move(name), longest);
}

Pattern sequence_zero_or_more(Pattern element, Identifier name, bool longest) {
  return sequence(std::move(element), 0, -1, std::move(name), longest);
}

Pattern repeated(Pattern element, long long min_count, long long max_count, Identifier name,
                 bool longest) {
  return sequence(std::move(element), min_count, max_count, std::move(name), longest);
}

// Comparação estrutural: ignora totalmente os predicados (closures nao sao
// comparaveis). Para decidir se dois padroes podem servir como chave, use
// pattern_equality(), que devolve Indeterminate quando falta identidade de predicado.
bool pattern_equal(const Pattern& left, const Pattern& right) {
  if (left.kind != right.kind || left.target != right.target) return false;
  if (!(left.name == right.name)) return false;
  if (left.min_count != right.min_count || left.max_count != right.max_count ||
      left.longest != right.longest)
    return false;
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

/**
 * @details Obtém a identidade da cabeça de um termo, quando ele carrega uma.
 * @param term Termo cuja cabeça é consultada.
 * @return Identifier de Symbol, Constant, função customizada ou função do catálogo; vazio quando o termo não tem cabeça identificável.
 */
Identifier head_identifier(const Expression& term) {
  if (term.type() == identity_of(AtomicNodeType::Symbol) || term.type() == identity_of(AtomicNodeType::Constant))
    return term.symbol_identity();
  if (is_custom_function(term)) return custom_function_name(term);
  if (term.type() == identity_of(FunctionalNodeType::Fn)) {
    /* identity só existe p/ funções do usuário; catálogo (FnKind) usa o nome
     * canônico — senão `headed(sin, ...)` nunca casaria sin(x) (medido). */
    if (!term.node()->fn_payload_ref().identity.empty()) return term.node()->fn_payload_ref().identity;
    return Identifier{std::string(fn_kind_name(term.node()->fn_payload_ref().kind))};
  }
  return Identifier();
}

/**
 * @details Registra uma ligação somente se for consistente com as já coletadas.
 * @param bindings Ligações acumuladas, atualizadas.
 * @param name Nome da ligação.
 * @param value Expressão a ligar.
 * @return true quando o nome está vazio ou a nova ligação é consistente; repetição do mesmo nome exige igualdade estrutural.
 */
bool bind_consistent(Bindings& bindings, const Identifier& name, const Expression& value) {
  if (name.empty()) return true;
  for (const auto& entry : bindings)
    if (entry.first == name) return expr_equal(entry.second, value);
  bindings.emplace_back(name, value);
  return true;
}

/**
 * @details Testa se um predicado de padrão está presente e é verdadeiro para um candidato.
 * @param pattern Padrão cujo predicado é testado.
 * @param candidate Candidato avaliado pelo predicado.
 * @return true somente quando o predicado existe e retorna verdadeiro.
 */
bool predicate_holds(const Pattern& pattern, const Expression& candidate) {
  return static_cast<bool>(pattern.test) && pattern.test(candidate);
}

bool match_node(const Expression& expression, const Pattern& pattern, Bindings& bindings);

/**
 * @details Testa um padrão alternativo tentado ramificação a ramificação.
 * @param expression Expressão candidata.
 * @param pattern Padrão alternativo cujas ramificações são tentadas.
 * @param bindings Ligações acumuladas, atualizadas somente em sucesso.
 * @return true quando alguma ramificação casa; a primeira ramificação que casa vence.
 */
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

/**
 * @details Obtém o nome capturável efetivo de um padrão, encaminhando padrões compostos.
 * @param pattern Padrão consultado.
 * @return Nome de Variable ou Named, ou nome do padrão interno de Conditional, OptionalPart ou Except.
 */
Identifier effective_name(const Pattern& pattern) {
  switch (pattern.kind) {
    case PatternKind::Variable:
    case PatternKind::Named:
      return pattern.name;
    case PatternKind::Conditional:
    case PatternKind::OptionalPart:
      return pattern.parts.empty() ? Identifier() : effective_name(pattern.parts[0]);
    case PatternKind::Except:
      return pattern.parts.size() >= 2 ? effective_name(pattern.parts[1]) : Identifier();

    case PatternKind::Any:

    case PatternKind::OfType:

    case PatternKind::Alternative:

    case PatternKind::SequenceAny:

    case PatternKind::Satisfying:

    case PatternKind::Headed:

    case PatternKind::Literal:

    case PatternKind::Sequence:
    
    default:
      return Identifier();
  
  }
}

/**
 * @details Testa um padrão de parte opcional, usando o fallback quando o interno não casa.
 * @param expression Expressão candidata.
 * @param pattern Padrão OptionalPart.
 * @param bindings Ligações acumuladas, atualizadas em casamento.
 * @return true quando o interno casa ou o fallback vincula o nome efetivo; sem fallback, sem vínculo.
 */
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

/**
 * @details Testa se um padrão é uma parte de sequência dentro de uma lista de padrões.
 * @param pattern Padrão consultado.
 * @return true para Sequence ou SequenceAny.
 */
bool is_sequence_part(const Pattern& pattern) {
  return pattern.kind == PatternKind::Sequence || pattern.kind == PatternKind::SequenceAny;
}

/**
 * @details Conta quantos padrões posicionais, não-sequência, vêm a partir de uma posição.
 * @param parts Lista de padrões.
 * @param from Índice inicial da contagem.
 * @return Número de padrões não-sequência em parts[from..].
 */
std::size_t count_fixed(const std::vector<Pattern>& parts, std::size_t from) {
  std::size_t fixed = 0;
  for (std::size_t i = from; i < parts.size(); ++i)
    if (!is_sequence_part(parts[i])) ++fixed;
  return fixed;
}

bool match_parts(const std::vector<Expression>& args, std::size_t ai,
                 const std::vector<Pattern>& parts, std::size_t pi, Bindings& bindings);

/**
 * @details Casa uma parte de sequência com backtracking sobre contagens, respeitando limites.
 * @param args Argumentos a consumir.
 * @param ai Índice atual em args.
 * @param parts Lista de padrões.
 * @param pi Índice atual em parts.
 * @param bindings Ligações acumuladas, atualizadas em casamento.
 * @return true quando alguma contagem permite casar o elemento e o restante; a ordem segue longest.
 * @note O nome da sequência, quando presente, liga um List dos elementos consumidos.
 */
bool match_sequence_part(const std::vector<Expression>& args, std::size_t ai,
                         const std::vector<Pattern>& parts, std::size_t pi, Bindings& bindings) {
  const Pattern& pattern = parts[pi];
  const Pattern element =
      (pattern.kind == PatternKind::Sequence && !pattern.parts.empty()) ? pattern.parts[0]
                                                                          : any();
  const long long lo = pattern.kind == PatternKind::Sequence ? pattern.min_count : 0;
  const long long hi_unbounded =
      static_cast<long long>(args.size() - ai) - static_cast<long long>(count_fixed(parts, pi + 1));
  long long hi = pattern.kind == PatternKind::Sequence ? pattern.max_count : -1;
  hi = hi < 0 ? hi_unbounded : std::min(hi, hi_unbounded);
  if (lo > hi) return false;
  for (long long step = 0; step <= hi - lo; ++step) {
    const long long count = pattern.longest ? hi - step : lo + step;
    Bindings trial = bindings;
    bool ok = true;
    for (long long k = 0; k < count; ++k) {
      if (!match_node(args[ai + static_cast<std::size_t>(k)], element, trial)) {
        ok = false;
        break;
      }
    }
    if (ok && !pattern.name.empty()) {
      std::vector<Expression> consumed(args.begin() + static_cast<std::ptrdiff_t>(ai),
                                       args.begin() + static_cast<std::ptrdiff_t>(ai + count));
      ok = bind_consistent(trial, pattern.name, list(consumed));
    }
    if (ok && match_parts(args, ai + static_cast<std::size_t>(count), parts, pi + 1, trial)) {
      bindings = std::move(trial);
      return true;
    }
  }
  return false;
}

/**
 * @details Casa padrões posicionais contra argumentos, com backtracking nas partes de sequência.
 * @param args Argumentos a casar.
 * @param ai Índice atual em args.
 * @param parts Lista de padrões.
 * @param pi Índice atual em parts.
 * @param bindings Ligações acumuladas, atualizadas em casamento.
 * @return true somente quando todos os padrões casam e todos os argumentos são consumidos.
 */
bool match_parts(const std::vector<Expression>& args, std::size_t ai,
                 const std::vector<Pattern>& parts, std::size_t pi, Bindings& bindings) {
  if (pi == parts.size()) return ai == args.size();
  if (is_sequence_part(parts[pi]))
    return match_sequence_part(args, ai, parts, pi, bindings);
  if (ai >= args.size()) return false;
  Bindings trial = bindings;
  if (!match_node(args[ai], parts[pi], trial)) return false;
  if (!match_parts(args, ai + 1, parts, pi + 1, trial)) return false;
  bindings = std::move(trial);
  return true;
}

/**
 * @details Casa uma lista de padrões contra uma lista de argumentos, em ordem.
 * @param args Argumentos a casar.
 * @param parts Padrões posicionais.
 * @param bindings Ligações acumuladas, atualizadas em casamento.
 * @return true somente quando todos os padrões casam e todos os argumentos são consumidos.
 */
bool match_arguments(const std::vector<Expression>& args, const std::vector<Pattern>& parts,
                     Bindings& bindings) {
  return match_parts(args, 0, parts, 0, bindings);
}

/**
 * @details Casa um padrão contra um nó, coletando ligações consistentes.
 * @param expression Expressão candidata.
 * @param pattern Padrão a casar.
 * @param bindings Ligações acumuladas, atualizadas em casamento.
 * @return true somente quando o padrão casa na raiz; expressão nula nunca casa.
 */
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
    case PatternKind::Sequence:
      // Sozinho (fora de lista de argumentos) casa qualquer expressão —
      // mesmo contrato do SequenceAny (oráculo: MatchQ[5, __] True).
      return true;
    case PatternKind::Headed:
      // Cabeças estruturais casam pelo nome canônico de subtipo (Add→"add"),
      // sem tocar head_identifier (que head_swap usa para decidir custom_function)
      // (NI-21).
      return !pattern.name.empty() &&
             (head_identifier(expression) == pattern.name ||
              node_subtype_name(expression.type()) == std::string_view(pattern.name.text())) &&
             match_arguments(expression.args(), pattern.parts, bindings);
    case PatternKind::Literal:
      return !pattern.fallback.is_null() && expr_equal(expression, pattern.fallback);
    case PatternKind::Named:
      return !pattern.parts.empty() && match_node(expression, pattern.parts[0], bindings) &&
             bind_consistent(bindings, pattern.name, expression);
    case PatternKind::Except: {
      if (pattern.parts.empty()) return false;
      Bindings trial = bindings;
      if (pattern.parts.size() >= 2 && !match_node(expression, pattern.parts[1], trial))
        return false;
      Bindings exception_trial;
      if (match_node(expression, pattern.parts[0], exception_trial)) return false;
      bindings = std::move(trial);
      return true;
    }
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

std::optional<Expression> MatchResult::bound(const Identifier& name) const {
  for (const auto& entry : bindings_)
    if (entry.first == name) return entry.second;
  return std::nullopt;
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

// [L-FLAT] Casamento AC: backtracking de multiconjunto. Cada parte do padrão
// consome um argumento distinto; bindings via trial (consistência preservada).
namespace {
bool match_flat_parts(const std::vector<Expression>& args, const std::vector<bool>& used,
                      const std::vector<Pattern>& parts, std::size_t part_idx,
                      Bindings& bindings) {
  if (part_idx == parts.size())
    return std::all_of(used.begin(), used.end(), [](bool u) { return u; });
  for (std::size_t i = 0; i < args.size(); ++i) {
    if (used[i]) continue;
    Bindings trial = bindings;
    std::vector<bool> next_used = used;
    next_used[i] = true;
    if (match_node(args[i], parts[part_idx], trial) &&
        match_flat_parts(args, next_used, parts, part_idx + 1, trial)) {
      bindings = std::move(trial);
      return true;
    }
  }
  return false;
}
}  // namespace

// [L-MATCHER] Achatamento AC-atom: `make_add`/`make_mul` nao achatam nem
// ordenam, logo Add/Mul aninhados sao representaveis. O casamento AC e sobre
// o multiconjunto de operandos ACHATADOS (docs/EXPRESSION_MATCHER_TEST_SUITE.md
// §3.3: o oraculo `norm` achata os DOIS lados; §2.2 AC-atom: cada parte do
// padrao consome exatamente um operando achatado). So se funde o mesmo
// operador (Add em Add, Mul em Mul); operadores distintos nunca sao splicados.
// A aridade e comparada DEPOIS do achatamento (fail-closed): qualquer excesso
// em qualquer lado e nullopt, nunca casamento parcial.
namespace {
void flatten_subject_args(const Expression& expr, NodeIdentity op_type,
                          std::vector<Expression>& out) {
  for (const Expression& arg : expr.args()) {
    if (!arg.is_null() && arg.type() == op_type)
      flatten_subject_args(arg, op_type, out);
    else
      out.push_back(arg);
  }
}
void flatten_pattern_parts(const Pattern& part, std::string_view head,
                           std::vector<Pattern>& out) {
  if (part.kind == PatternKind::Headed && !part.name.empty() && part.name.text() == head) {
    for (const Pattern& sub : part.parts) flatten_pattern_parts(sub, head, out);
    return;
  }
  out.push_back(part);
}
}  // namespace

std::optional<MatchResult> match_flat(const Expression& expression, const Pattern& pattern) {
  if (expression.is_null() || pattern.kind != PatternKind::Headed) return std::nullopt;
  const bool is_add = expression.type() == identity_of(AlgebraicNodeType::Add);
  const bool is_mul = expression.type() == identity_of(AlgebraicNodeType::Mul);
  const std::string_view head = pattern.name.text();
  if (!((is_add && head == "add") || (is_mul && head == "mul"))) return std::nullopt;
  const NodeIdentity op_type = is_add ? identity_of(AlgebraicNodeType::Add)
                                      : identity_of(AlgebraicNodeType::Mul);
  std::vector<Expression> flat_args;
  flatten_subject_args(expression, op_type, flat_args);
  std::vector<Pattern> flat_parts;
  for (const Pattern& part : pattern.parts) flatten_pattern_parts(part, head, flat_parts);
  if (flat_args.size() != flat_parts.size()) return std::nullopt;
  Bindings bindings;
  if (!match_flat_parts(flat_args, std::vector<bool>(flat_args.size(), false), flat_parts, 0,
                        bindings))
    return std::nullopt;
  return MatchResult::made_from(std::move(bindings));
}

namespace {
void replace_list_walk(const Expression& expression, const Pattern& pattern,
                       std::vector<MatchResult>& out) {
  if (expression.is_null()) return;
  if (const MatchResult found = match_with_bindings(expression, pattern); found.matched())
    out.push_back(found);
  for (const Expression& child : expression.args()) replace_list_walk(child, pattern, out);
}
}  // namespace

std::vector<MatchResult> replace_list(const Expression& expression, const Pattern& pattern) {
  std::vector<MatchResult> out;
  replace_list_walk(expression, pattern, out);
  return out;
}

// Variante consultiva: mesma semântica de match, com os predicados do padrão avaliados.
bool match_q(const Expression& expression, const Pattern& pattern) {
  return match_with_bindings(expression, pattern).matched();
}

// --- Reescrita --------------------------------------------------------------

namespace {

/**
 * @details Aplica a primeira regra que casa em um nó, avaliando o lado direito somente em casamento.
 * @param node Nó candidato.
 * @param rules Regras tentadas em ordem.
 * @return Forma produzida pela primeira regra que casa, ou nullopt quando nenhuma regra produz forma não nula.
 * @note [L-FLAT] Fallback achatado: `match_flat` só é tentado quando o casamento estrutural
 * falhou neste nó e a regra tem lado direito. `match_flat` restringe-se a padrões
 * `headed(add|mul)` de aridade exata sobre nós Add/Mul, logo toda outra forma segue o
 * caminho estrutural intacto. Sem teto novo: a estabilidade/ciclo continua decidida
 * por `rewrite_to_stable` (forma idêntica estabiliza; ciclo genuíno esgota o teto de
 * iterações, como já fazia na rota estrutural).
 */
std::optional<Expression> first_rewrite(const Expression& node,
                                        const std::vector<RewriteRule>& rules) {
  for (const RewriteRule& rule : rules) {
    MatchResult found = match_with_bindings(node, rule.left);
    if (!found.matched() && rule.right) {
      // Structural miss: try the AC (flat) reading of the same pattern. A nullopt
      // from match_flat (non-add/mul head, arity mismatch, no multiset match)
      // leaves the node to the next rule exactly as before.
      if (const std::optional<MatchResult> flat = match_flat(node, rule.left))
        found = *flat;
    }
    if (!found.matched() || !rule.right) continue;
    const Expression produced = rule.right(found);
    if (!produced.is_null()) return produced;
  }
  return std::nullopt;
}

/**
 * @details Executa uma passada de reescrita nos níveis dados, uma reescrita por nó.
 * @param root Raiz percorrida.
 * @param rules Regras tentadas em ordem.
 * @param levels Níveis onde aplicar.
 * @return Árvore após uma passada.
 */
Expression rewrite_pass(const Expression& root, const std::vector<RewriteRule>& rules,
                        const LevelSpec& levels) {
  return rewrite_levels(root, levels, [&](const Expression& node, long long) {
    return first_rewrite(node, rules);
  });
}

/**
 * @details Reescreve iteradamente até estabilizar, acotada por tetos de iteração e nós.
 * @param root Raiz reescrita.
 * @param rules Regras tentadas em ordem.
 * @param levels Níveis onde aplicar.
 * @return Forma estabilizada.
 * @note Estouro de teto de iteração, nós ou memória é rejeição de overflow, pois a entrada é válida e o orçamento é o que estoura.
 */
Expression rewrite_to_stable(const Expression& root, const std::vector<RewriteRule>& rules,
                             const LevelSpec& levels) {
  const ResourceLimits limits = default_limits();
  // Núcleo de ponto fixo compartilhado com composition::fixed_point_core (internal/iterate.hpp).
  // Ordem preservada: orçamento pré-passo (footprint × fator de segurança), ponto fixo, teto
  // ABSOLUTO de nós ANTES de adotar (F2/qa-s152: qualquer forma intermediária que difira e
  // exceda max_nodes dispara, mesmo nunca-crescente). Sem detecção de ciclo nem cobrança de
  // memória na adoção — esta rota nunca teve os dois (política da face, não do núcleo).
  const auto result = internal::iterate_until_stable(
      root, limits.iterations,
      [&](const Expression& current) { return rewrite_pass(current, rules, levels); },
      [&](const Expression& current) { return limits.exceeds_memory_estimate(estimate_footprint(current)); },
      [&](const Expression& next) { return limits.exceeds(count_nodes(next)); },
      [](const Expression&) { return false; },
      /*detect_cycles=*/false, /*null_is_failure=*/false);
  switch (result.status) {
    case internal::IterateStatus::FixedPoint:
      return result.value;
    case internal::IterateStatus::PreStepBudget:
      reject_overflow("replace_all/replace_at_levels: memory_budget_exceeded — estimativa de"
                      " footprint x fator de seguranca excedeu o orcamento de memoria de"
                      " ResourceLimits antes da alocacao da pasada");
      break;
    case internal::IterateStatus::NodeCeiling:
      reject_overflow("replace_all/replace_at_levels: node_ceiling_exceeded — teto de nos de"
                      " ResourceLimits excedido por forma intermediaria (o canal-geral rewrite()"
                      " reporta o mesmo limite como ResourceLimit)");
      break;

    case internal::IterateStatus::Cycle:

    case internal::IterateStatus::AdoptionMemory:

    case internal::IterateStatus::NullStep:

    case internal::IterateStatus::IterationCeiling:
    
    default:  // IterationCeiling (Cycle/AdoptionMemory/NullStep inatingíveis: flags acima)
      reject_overflow("replace_all/replace_at_levels: iteration_ceiling_exceeded — iteracoes de"
                      " ResourceLimits esgotadas sem convergencia");
      break;
  }
  return result.value;  // inatingível: reject_overflow não retorna
}

/**
 * @details Troca a cabeça de um nó pelo termo dado, preservando os operandos.
 * @param term Termo usado como nova cabeça.
 * @param node Nó cujos operandos são preservados.
 * @return Função customizada com a identidade do termo, ou aplicação do termo quando ele não tem identidade.
 * @note Termo simbólico ou indefinido vira custom_function; demais termos caem em apply_function.
 */
Expression head_swap(const Expression& term, const Expression& node) {
  const Identifier head = head_identifier(term);
  if (!head.empty()) return custom_function(head, node.args());
  return apply_function(term, node.args());
}

/**
 * @details Converte uma lista inicial de regras em vetor.
 * @param rules Regras a coletar.
 * @return Vetor com as regras na ordem dada.
 */
std::vector<RewriteRule> collect(const std::initializer_list<RewriteRule>& rules) {
  return std::vector<RewriteRule>(rules);
}

}  // namespace

Expression replace_all(const Expression& expression, const std::initializer_list<RewriteRule>& rules) {
  return rewrite_to_stable(expression, collect(rules), LevelSpec{-1, true});
}

namespace {

/**
 * @details Substitui somente a posição pré-ordem indicada de uma expressão.
 * @param expression Expressão com a posição substituída.
 * @param ord Ordinal pré-ordem, base 0, da posição a substituir.
 * @param replacement Substituto.
 * @return Expressão com apenas a posição indicada substituída.
 * @note Posições que alcançam o mesmo ponteiro compartilhado permanecem intactas.
 */
Expression replace_at_position(const Expression& expression, long long ord,
                               const Expression& replacement) {
  long long seen = -1;
  return rewrite_levels(expression, LevelSpec{-1, true},
                        [&](const Expression&, long long) -> std::optional<Expression> {
                          if (++seen == ord) return replacement;
                          return std::nullopt;
                        });
}

/**
 * @details Resolve um índice tipado para o ordinal pré-ordem da parte selecionada.
 * @param order Ordem pré-ordem dos nós.
 * @param index Índice Position ou FromEnd.
 * @return Ordinal base 0 da parte selecionada, ou erro nomeado para posição fora de alcance, All, Span ou espécie desconhecida.
 */
Result<long long> indexed_ord(const std::vector<const Node*>& order, const Index& index) {
  const auto size = static_cast<long long>(order.size());
  switch (index.kind) {
    case IndexKind::Position:
      if (index.start < 1 || index.start > size)
        return Error{FailureKind::InvalidArgument,
                     "replace_part[Index]: posicao fora do alcance da arvore"};
      return index.start - 1;
    case IndexKind::FromEnd:
      if (index.start < 1 || index.start > size)
        return Error{FailureKind::InvalidArgument,
                     "replace_part[Index]: posicao a partir do fim fora do alcance"};
      return size - index.start;
    case IndexKind::All:
      return Error{FailureKind::InvalidArgument,
                   "replace_part[Index]: All seleciona multiplas partes — use Position/FromEnd"};
    case IndexKind::Span:
      return Error{FailureKind::InvalidArgument,
                   "replace_part[Index]: Span seleciona multiplas partes — use Position/FromEnd"};
  }
  return Error{FailureKind::NotSupported, "replace_part[Index]: especie de indice desconhecida"};
}

}  // namespace

Result<Expression> replace_part(const Expression& expression, const Index& index,
                        const Expression& replacement) {
  const auto ord = indexed_ord(linear_index(expression), index);   // coordenada primeiro
  if (!ok(ord)) return error_of(ord);
  if (replacement.is_null())
    return Error{FailureKind::InvalidArgument, "replace_part: substituto nulo"};
  return replace_at_position(expression, value_of(ord), replacement);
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
