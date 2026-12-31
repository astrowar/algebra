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
// [L-MATCHER Phase 1] Único núcleo interno `match_impl` (modo Structural
// p/ match/replace_list, ACAtom p/ match_flat no nó raiz), status interno
// Match/NoMatch/ResourceLimit e orçamento de visitas de nó por chamada.
//
// [L-FLAT] Fallback achatado: `match_with_bindings` (logo `match`/`match_q`)
// e `replace_list_walk` tentam o modo ACAtom só após falha do casamento
// estrutural (ver `match_with_flat_fallback`); um acerto estrutural devolve
// suas ligações posicionais sem consultar o modo achatado.
//
// REESCRITA: replace_all/replace_at_levels iteram passadas pre-order até ponto fixo ou tetos de
// ResourceLimits::default_limits() (iterações e nós) — laços infinitos ficam acotados; cada nó
// recebe no máximo UMA reescrita por passada (o walker não desce na substituição). apply_at_levels
// troca o CABEÇALHO de cada nó qualifying preservando operandos: termo simbólico/indefinido vira
// custom_function(nome, args); demais termos (lambda, termo qualquer) caem em apply_function.
// replace_part exige índice linear pré-order VÁLIDO e substituto não-nulo: fora disso é entrada
// inválida → reject(). Nada lança exceção próprio: toda falta vira reject()/ausência (C1/D8/D17).
#include "internal/ast_args.hpp"  // ast_arg_at/count: varredura pre-ordem completa de replace_at_position
#include "internal/iterate.hpp"   // núcleo de ponto fixo compartilhado com composition
#include "internal/node_build.hpp"  // rebuild_node: reconstrucao preservando payload de replace_at_position
#include "internal/text.hpp"      // [L-CORE-DEC] text::escape_name: esquema único de nomes
#include "internal/walk.hpp"

#include "symmath/core/complexity.hpp"  // [MEM-BUDGET] estimate_footprint da cobrança pré-alocação
#include "symmath/core/node/node_identity.hpp"  // node_subtype_name (cabeças estruturais)
#include "symmath/core/format.hpp"
#include "symmath/core/trap.hpp"
#include "internal/trap_detail.hpp"
#include "symmath/engine/limits.hpp"
#include "symmath/engine/patterns.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace symmath {
// Declaracoes locais (uso so neste TU; removidas do header publico).
Pattern sequence(Pattern element, long long min_count, long long max_count, Identifier name = {}, bool longest = true);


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
  // pattern_equal ignora predicados: a presenca/ausencia do teste faz parte da
  // identidade do padrao, mesmo com o mesmo id (um padrao com teste e um sem
  // teste nao sao o mesmo padrao).
  if (static_cast<bool>(left.test) != static_cast<bool>(right.test))
    return PatternEquality::Different;
  // Estruturas iguais, mesma presenca de teste e identidades de predicado
  // ausentes/iguais => mesmo padrao.
  if (left.predicate_id.empty() || right.predicate_id.empty())
    return PatternEquality::Equal;
  return left.predicate_id == right.predicate_id ? PatternEquality::Equal
                                                 : PatternEquality::Different;
}

// --- Núcleo do casamento -----------------------------------------------------

namespace {

using Bindings = std::vector<std::pair<Identifier, Expression>>;

// [L-MATCHER Phase 1] Unified matcher core. `match_impl` (below) is the
// single entry used by `match`/`match_with_bindings`/`match_q`/`replace_list`
// (Structural) and by `match_flat` (ACAtom); `match_with_flat_fallback`
// layers the ACAtom fallback on the Structural miss for the public match
// entry and for `replace_list_walk`. The mode is threaded through
// every recursive helper via MatchSearch, so repeated-binding equality and
// the search budget apply uniformly instead of in two separate loops.
// Status is internal only: public bool/optional adapters map NoMatch and
// ResourceLimit alike to false/nullopt/unmatched (byte-identical external
// behaviour), while internally ResourceLimit is distinct from NoMatch so
// budget exhaustion is never mistaken for a proved non-match and never
// loops. Unsupported/InvalidInput are not distinguished in this slice:
// a null expression is NoMatch and a non-add/mul root in ACAtom mode is
// NoMatch, as before.
enum class MatchMode { Structural, ACAtom };

enum class MatchStatus { Match, NoMatch, ResourceLimit };

// Node-visit budget for one match_impl invocation (not per traversal:
// replace_all/replace_list call match_impl afresh per node). 100k visits
// bounds the exponential AC-atom permutation search while leaving ample
// headroom for ordinary structural matches (a few hundred visits each).
inline constexpr std::size_t kDefaultMatchBudget = 100000;

struct MatchSearch {
  MatchMode mode = MatchMode::Structural;
  std::size_t budget = kDefaultMatchBudget;
  std::size_t visits = 0;

  bool exhausted() const { return visits >= budget; }
  // Consume one node visit; false once the budget is spent.
  bool consume() {
    if (exhausted()) return false;
    ++visits;
    return true;
  }
};

// Mode-aware repeated-binding equality. This slice deliberately keeps
// EXACT structural equality (expr_equal) in BOTH modes: a repeated
// pattern variable must bind to an equal expression, not just any value
// (f{x_,x_} rejects f{a,b} and f{Mul(a,b),Mul(b,a)}; accepts f{a,a} and
// f{Mul(a,b),Mul(a,b)}). AC-aware repeated equality (multiset equality
// over flattened Add/Mul operands, `ac_equal_flat` in the redesign) is
// residual: introducing it would change flat behaviour for repeated
// composite bindings, which this contained slice must not do. The mode
// switch is explicit so that change lands in exactly one place.
bool bindings_equal(MatchMode mode, const Expression& existing, const Expression& value) {
  switch (mode) {
    case MatchMode::Structural:
    case MatchMode::ACAtom:
      return expr_equal(existing, value);
  }
  return expr_equal(existing, value);
}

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
    return Identifier{fn_kind_name(term.node()->fn_payload_ref().kind)};
  }
  return Identifier();
}

/**
 * @details Devolve as ligações com uma nova ligação somente se for consistente com as já coletadas.
 * @param bindings Ligações acumuladas (não mutadas).
 * @param name Nome da ligação.
 * @param value Expressão a ligar.
 * @return Ligações acrescidas (ou inalteradas, para nome vazio ou repetição igual) quando a ligação é consistente; nullopt quando uma repetição do mesmo nome é estruturalmente desigual.
 */
std::optional<Bindings> bind_consistent(const Bindings& bindings, const Identifier& name,
                                        const Expression& value, MatchMode mode) {
  if (name.empty()) return bindings;
  for (const auto& entry : bindings)
    if (entry.first == name)
      return bindings_equal(mode, entry.second, value) ? std::optional<Bindings>(bindings)
                                                       : std::nullopt;
  Bindings next = bindings;
  next.emplace_back(name, value);
  return next;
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

MatchStatus match_node(const Expression& expression, const Pattern& pattern, Bindings& bindings,
                       MatchSearch& search);

/**
 * @details Testa um padrão alternativo tentado ramificação a ramificação.
 * @param expression Expressão candidata.
 * @param pattern Padrão alternativo cujas ramificações são tentadas.
 * @param bindings Ligações acumuladas, atualizadas somente em sucesso.
 * @return Match quando alguma ramificação casa (a primeira vence); NoMatch ou ResourceLimit propagado.
 */
MatchStatus match_alternative(const Expression& expression, const Pattern& pattern,
                              Bindings& bindings, MatchSearch& search) {
  for (const Pattern& branch : pattern.parts) {
    Bindings trial = bindings;
    const MatchStatus status = match_node(expression, branch, trial, search);
    if (status == MatchStatus::Match) {
      bindings = std::move(trial);
      return MatchStatus::Match;
    }
    if (status == MatchStatus::ResourceLimit) return MatchStatus::ResourceLimit;
  }
  return MatchStatus::NoMatch;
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
 * @return Match quando o interno casa ou o fallback vincula o nome efetivo; NoMatch/ResourceLimit propagado.
 */
MatchStatus match_optional(const Expression& expression, const Pattern& pattern, Bindings& bindings,
                           MatchSearch& search) {
  if (pattern.parts.empty()) return MatchStatus::Match;
  const Pattern& inner = pattern.parts[0];
  Bindings trial = bindings;
  const MatchStatus status = match_node(expression, inner, trial, search);
  if (status == MatchStatus::Match) {
    bindings = std::move(trial);
    return MatchStatus::Match;
  }
  if (status == MatchStatus::ResourceLimit) return MatchStatus::ResourceLimit;
  if (pattern.fallback.is_null()) return MatchStatus::Match;
  const Identifier target = effective_name(inner);
  if (target.empty()) return MatchStatus::Match;
  auto bound = bind_consistent(bindings, target, pattern.fallback, search.mode);
  if (!bound) return MatchStatus::NoMatch;
  bindings = std::move(*bound);
  return MatchStatus::Match;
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

MatchStatus match_parts(const std::vector<Expression>& args, std::size_t ai,
                        const std::vector<Pattern>& parts, std::size_t pi, Bindings& bindings,
                        MatchSearch& search);

/**
 * @details Casa uma parte de sequência com backtracking sobre contagens, respeitando limites.
 * @param args Argumentos a consumir.
 * @param ai Índice atual em args.
 * @param parts Lista de padrões.
 * @param pi Índice atual em parts.
 * @param bindings Ligações acumuladas, atualizadas em casamento.
 * @return Match quando alguma contagem permite casar o elemento e o restante; a ordem segue longest.
 * @note O nome da sequência, quando presente, liga um List dos elementos consumidos.
 */
MatchStatus match_sequence_part(const std::vector<Expression>& args, std::size_t ai,
                                const std::vector<Pattern>& parts, std::size_t pi,
                                Bindings& bindings, MatchSearch& search) {
  const Pattern& pattern = parts[pi];
  const Pattern element =
      (pattern.kind == PatternKind::Sequence && !pattern.parts.empty()) ? pattern.parts[0]
                                                                          : any();
  const long long lo = pattern.kind == PatternKind::Sequence ? pattern.min_count : 0;
  const long long hi_unbounded =
      static_cast<long long>(args.size() - ai) - static_cast<long long>(count_fixed(parts, pi + 1));
  // Validacao antes do laco: min_count negativo (ou max_count fora do
  // sentinela -1/ilimitado, ou abaixo do min) e entrada invalida --
  // ausencia honesta (NoMatch), nunca contagem negativa / construcao de
  // vetor a partir de ai+count.
  if (pattern.kind == PatternKind::Sequence &&
      (pattern.min_count < 0 || pattern.max_count < -1 ||
       (pattern.max_count >= 0 && pattern.max_count < pattern.min_count)))
    return MatchStatus::NoMatch;
  long long hi = pattern.kind == PatternKind::Sequence ? pattern.max_count : -1;
  hi = hi < 0 ? hi_unbounded : std::min(hi, hi_unbounded);
  if (lo > hi) return MatchStatus::NoMatch;
  for (long long step = 0; step <= hi - lo; ++step) {
    const long long count = pattern.longest ? hi - step : lo + step;
    Bindings trial = bindings;
    bool ok = true;
    for (long long k = 0; k < count; ++k) {
      const MatchStatus status =
          match_node(args[ai + static_cast<std::size_t>(k)], element, trial, search);
      if (status == MatchStatus::ResourceLimit) return MatchStatus::ResourceLimit;
      if (status != MatchStatus::Match) {
        ok = false;
        break;
      }
    }
    if (ok && !pattern.name.empty()) {
      std::vector<Expression> consumed(args.begin() + static_cast<std::ptrdiff_t>(ai),
                                       args.begin() + static_cast<std::ptrdiff_t>(ai + count));
      auto bound = bind_consistent(trial, pattern.name, list(consumed), search.mode);
      if (bound) {
        trial = std::move(*bound);
      } else {
        ok = false;
      }
    }
    if (ok) {
      const MatchStatus rest =
          match_parts(args, ai + static_cast<std::size_t>(count), parts, pi + 1, trial, search);
      if (rest == MatchStatus::Match) {
        bindings = std::move(trial);
        return MatchStatus::Match;
      }
      if (rest == MatchStatus::ResourceLimit) return MatchStatus::ResourceLimit;
    }
  }
  return MatchStatus::NoMatch;
}

/**
 * @details Casa padrões posicionais contra argumentos, com backtracking nas partes de sequência.
 * @param args Argumentos a casar.
 * @param ai Índice atual em args.
 * @param parts Lista de padrões.
 * @param pi Índice atual em parts.
 * @param bindings Ligações acumuladas, atualizadas em casamento.
 * @return Match somente quando todos os padrões casam e todos os argumentos são consumidos.
 */
MatchStatus match_parts(const std::vector<Expression>& args, std::size_t ai,
                        const std::vector<Pattern>& parts, std::size_t pi, Bindings& bindings,
                        MatchSearch& search) {
  if (pi == parts.size()) return ai == args.size() ? MatchStatus::Match : MatchStatus::NoMatch;
  if (is_sequence_part(parts[pi]))
    return match_sequence_part(args, ai, parts, pi, bindings, search);
  if (ai >= args.size()) return MatchStatus::NoMatch;
  if (search.exhausted()) return MatchStatus::ResourceLimit;
  Bindings trial = bindings;
  const MatchStatus first = match_node(args[ai], parts[pi], trial, search);
  if (first != MatchStatus::Match) return first;
  const MatchStatus rest = match_parts(args, ai + 1, parts, pi + 1, trial, search);
  if (rest != MatchStatus::Match) return rest;
  bindings = std::move(trial);
  return MatchStatus::Match;
}

/**
 * @details Casa uma lista de padrões contra uma lista de argumentos, em ordem.
 * @param args Argumentos a casar.
 * @param parts Padrões posicionais.
 * @param bindings Ligações acumuladas, atualizadas em casamento.
 * @return Match somente quando todos os padrões casam e todos os argumentos são consumidos.
 */
MatchStatus match_arguments(const std::vector<Expression>& args, const std::vector<Pattern>& parts,
                            Bindings& bindings, MatchSearch& search) {
  return match_parts(args, 0, parts, 0, bindings, search);
}

/**
 * @details Casa um padrão contra um nó, coletando ligações consistentes.
 * @param expression Expressão candidata.
 * @param pattern Padrão a casar.
 * @param bindings Ligações acumuladas, atualizadas em casamento.
 * @return Match somente quando o padrão casa na raiz; expressão nula nunca casa.
 */
MatchStatus match_node(const Expression& expression, const Pattern& pattern, Bindings& bindings,
                       MatchSearch& search) {
  if (expression.is_null()) return MatchStatus::NoMatch;
  if (!search.consume()) return MatchStatus::ResourceLimit;
  switch (pattern.kind) {
    case PatternKind::Any:
      return pattern.parts.empty() ? MatchStatus::Match
                                    : match_arguments(expression.args(), pattern.parts, bindings, search);
    case PatternKind::OfType:
      return expression.type() == pattern.target
                 ? (pattern.parts.empty()
                        ? MatchStatus::Match
                        : match_arguments(expression.args(), pattern.parts, bindings, search))
                 : MatchStatus::NoMatch;
    case PatternKind::Variable: {
      auto bound = bind_consistent(bindings, pattern.name, expression, search.mode);
      if (!bound) return MatchStatus::NoMatch;
      bindings = std::move(*bound);
      return MatchStatus::Match;
    }
    case PatternKind::Conditional: {
      if (pattern.parts.empty()) return MatchStatus::NoMatch;
      const MatchStatus inner = match_node(expression, pattern.parts[0], bindings, search);
      if (inner != MatchStatus::Match) return inner;
      return predicate_holds(pattern, expression) ? MatchStatus::Match : MatchStatus::NoMatch;
    }
    case PatternKind::Satisfying:
      return predicate_holds(pattern, expression) ? MatchStatus::Match : MatchStatus::NoMatch;
    case PatternKind::Alternative:
      return match_alternative(expression, pattern, bindings, search);
    case PatternKind::OptionalPart:
      return match_optional(expression, pattern, bindings, search);
    case PatternKind::SequenceAny:
      return pattern.parts.empty() ? MatchStatus::Match
                                    : match_arguments(expression.args(), pattern.parts, bindings, search);
    // REVIEW(unhandled)[LIKELY]: a standalone Sequence ignores its element pattern and min/max counts,
    // so sequence(x_,2,3) and sequence(x_,0,0) both match 5; expected min/max to apply outside parts too.
    case PatternKind::Sequence:
      // Sozinho (fora de lista de argumentos) casa qualquer expressão —
      // mesmo contrato do SequenceAny (oráculo: MatchQ[5, __] True).
      return MatchStatus::Match;
    case PatternKind::Headed: {
      // Cabeças estruturais casam pelo nome canônico de subtipo (Add→"add"),
      // sem tocar head_identifier (que head_swap usa para decidir custom_function)
      // (NI-21). ACAtom flattening/multiset applies only at the match_impl
      // root; nested Headed add/mul patterns stay positional here (pinned
      // boundary: a Mul inside an Add is not spliced/permuted).
      if (pattern.name.empty() ||
          !(head_identifier(expression) == pattern.name ||
            node_subtype_name(expression.type()) == std::string_view(pattern.name.text())))
        return MatchStatus::NoMatch;
      return match_arguments(expression.args(), pattern.parts, bindings, search);
    }
    case PatternKind::Literal:
      return !pattern.fallback.is_null() && expr_equal(expression, pattern.fallback)
                 ? MatchStatus::Match
                 : MatchStatus::NoMatch;
    case PatternKind::Named: {
      if (pattern.parts.empty()) return MatchStatus::NoMatch;
      const MatchStatus inner = match_node(expression, pattern.parts[0], bindings, search);
      if (inner != MatchStatus::Match) return inner;
      auto bound = bind_consistent(bindings, pattern.name, expression, search.mode);
      if (!bound) return MatchStatus::NoMatch;
      bindings = std::move(*bound);
      return MatchStatus::Match;
    }
    case PatternKind::Except: {
      if (pattern.parts.empty()) return MatchStatus::NoMatch;
      Bindings trial = bindings;
      if (pattern.parts.size() >= 2) {
        const MatchStatus inner = match_node(expression, pattern.parts[1], trial, search);
        if (inner != MatchStatus::Match) return inner;
      }
      // A excecao e testada com as ligacoes ja acumuladas (as do inner,
      // sobre as ligacoes de entrada): x_ deve respeitar x=a, logo
      // headed(f,{x_, except(x_,y_)}) casa f[a,b] com y=b. O resultado do
      // teste da excecao e descartado -- so a admissao importa.
      Bindings exception_trial = trial;
      const MatchStatus exception_status = match_node(expression, pattern.parts[0], exception_trial, search);
      if (exception_status == MatchStatus::ResourceLimit) return MatchStatus::ResourceLimit;
      if (exception_status == MatchStatus::Match) return MatchStatus::NoMatch;
      bindings = std::move(trial);
      return MatchStatus::Match;
    }
  }
  return MatchStatus::NoMatch;
}

// [L-MATCHER] Achatamento AC-atom: `make_add`/`make_mul` nao achatam nem
// ordenam, logo Add/Mul aninhados sao representaveis. O casamento AC e sobre
// o multiconjunto de operandos ACHATADOS (docs/EXPRESSION_MATCHER_TEST_SUITE.md
// §3.3: o oraculo `norm` achata os DOIS lados; §2.2 AC-atom: cada parte do
// padrao consome exatamente um operando achatado). So se funde o mesmo
// operador (Add em Add, Mul em Mul); operadores distintos nunca sao splicados.
// A aridade e comparada DEPOIS do achatamento (fail-closed): qualquer excesso
// em qualquer lado e NoMatch, nunca casamento parcial.
std::vector<Expression> flatten_subject_args(const Expression& expr, NodeIdentity op_type) {
  std::vector<Expression> out;
  for (const Expression& arg : expr.args()) {
    if (!arg.is_null() && arg.type() == op_type) {
      for (auto& nested : flatten_subject_args(arg, op_type)) out.push_back(std::move(nested));
    } else {
      out.push_back(arg);
    }
  }
  return out;
}
std::vector<Pattern> flatten_pattern_parts(const Pattern& part, std::string_view head) {
  if (part.kind == PatternKind::Headed && !part.name.empty() && part.name.text() == head) {
    std::vector<Pattern> out;
    for (const Pattern& sub : part.parts) {
      for (auto& nested : flatten_pattern_parts(sub, head)) out.push_back(std::move(nested));
    }
    return out;
  }
  return {part};
}

// [L-FLAT] Casamento AC: backtracking de multiconjunto. Cada parte do padrão
// consome um argumento distinto; bindings via trial (consistência preservada).
// ResourceLimit propagates immediately instead of trying further permutations.
MatchStatus match_flat_parts(const std::vector<Expression>& args, const std::vector<bool>& used,
                             const std::vector<Pattern>& parts, std::size_t part_idx,
                             Bindings& bindings, MatchSearch& search) {
  if (part_idx == parts.size())
    return std::all_of(used.begin(), used.end(), [](bool u) { return u; }) ? MatchStatus::Match
                                                                           : MatchStatus::NoMatch;
  if (search.exhausted()) return MatchStatus::ResourceLimit;
  for (std::size_t i = 0; i < args.size(); ++i) {
    if (used[i]) continue;
    Bindings trial = bindings;
    std::vector<bool> next_used = used;
    next_used[i] = true;
    const MatchStatus first = match_node(args[i], parts[part_idx], trial, search);
    if (first == MatchStatus::ResourceLimit) return MatchStatus::ResourceLimit;
    if (first != MatchStatus::Match) continue;
    const MatchStatus rest = match_flat_parts(args, next_used, parts, part_idx + 1, trial, search);
    if (rest == MatchStatus::Match) {
      bindings = std::move(trial);
      return MatchStatus::Match;
    }
    if (rest == MatchStatus::ResourceLimit) return MatchStatus::ResourceLimit;
  }
  return MatchStatus::NoMatch;
}

// Single internal entry point for all matching. Structural mode is the
// positional match_node walk (unchanged semantics). ACAtom mode handles
// only the root headed(add|mul) case: flatten both sides, check arity
// after flattening, then multiset backtracking. Any other ACAtom root
// (including a headed pattern of the wrong operator, a non-Headed pattern,
// or a null expression) is NoMatch, exactly as the previous match_flat
// gate. Subpatterns under the flat root are matched by match_node, so
// nested headed add/mul stays positional (pinned boundary) while
// repeated-binding equality (via MatchSearch::mode) and the node-visit
// budget apply uniformly. The bindings are returned by value only on a
// Match; callers treat NoMatch and ResourceLimit alike (nullopt), so the
// internal distinction is preserved inside this function only.
std::optional<Bindings> match_impl(const Expression& expression, const Pattern& pattern,
                                   MatchMode mode, std::size_t budget = kDefaultMatchBudget) {
  MatchSearch search{mode, budget, 0};
  if (mode == MatchMode::ACAtom) {
    if (expression.is_null() || pattern.kind != PatternKind::Headed) return std::nullopt;
    const bool is_add = expression.type() == identity_of(AlgebraicNodeType::Add);
    const bool is_mul = expression.type() == identity_of(AlgebraicNodeType::Mul);
    const std::string_view head = pattern.name.text();
    if (!((is_add && head == "add") || (is_mul && head == "mul"))) return std::nullopt;
    const NodeIdentity op_type = is_add ? identity_of(AlgebraicNodeType::Add)
                                        : identity_of(AlgebraicNodeType::Mul);
    const std::vector<Expression> flat_args = flatten_subject_args(expression, op_type);
    std::vector<Pattern> flat_parts;
    for (const Pattern& part : pattern.parts) {
      for (auto& nested : flatten_pattern_parts(part, head)) flat_parts.push_back(std::move(nested));
    }
    if (flat_args.size() != flat_parts.size()) return std::nullopt;
    Bindings flat_bindings;
    const MatchStatus status =
        match_flat_parts(flat_args, std::vector<bool>(flat_args.size(), false), flat_parts, 0,
                         flat_bindings, search);
    if (status != MatchStatus::Match) return std::nullopt;
    return flat_bindings;
  }
  Bindings bindings;
  return match_node(expression, pattern, bindings, search) == MatchStatus::Match
             ? std::optional<Bindings>(std::move(bindings))
             : std::nullopt;
}

// [L-FLAT] Fallback discipline shared by `match_with_bindings` (hence the
// public `match`/`match_q`) and `replace_list_walk`: structural first, and
// only on a structural miss the ACAtom (flat) reading of the same pattern.
// When the structural match succeeds its bindings are returned verbatim —
// the flat mode is never consulted. A miss here includes ResourceLimit,
// exactly as `first_rewrite` already treated a `match_with_bindings` miss
// (unmatched) before trying `match_flat`; the flat attempt gets its own
// fresh budget. The result is
// nullopt on any miss (including ResourceLimit); the flat attempt is a
// separate call, so a failed structural attempt cannot pollute its bindings.
std::optional<Bindings> match_with_flat_fallback(const Expression& expression,
                                                 const Pattern& pattern) {
  if (auto structural = match_impl(expression, pattern, MatchMode::Structural)) return structural;
  return match_impl(expression, pattern, MatchMode::ACAtom);
}

}  // namespace

// --- Correspondência --------------------------------------------------------

void MatchResult::bind(Identifier name, Expression value) {
  // E-03: apenas anexa a ligação. `matched_` é invariante de construção de
  // `made_from` (e do construtor padrão), nunca efeito colateral deste
  // método — um MatchResult recém-construído com ligações mas sem made_from
  // não pode passar a "casar" por ter recebido uma ligação.
  bindings_.emplace_back(std::move(name), std::move(value));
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
  // Structural first over the unified match_impl; ACAtom (match_flat mode)
  // only on a structural miss (see match_with_flat_fallback). NoMatch and
  // ResourceLimit both surface as unmatched() in this phase; internally
  // the recursive matchers distinguish them (budget exhaustion is not a
  // proved non-match), preserving the previous external behaviour.
  auto bindings = match_with_flat_fallback(expression, pattern);
  if (!bindings) return MatchResult::unmatched();
  return MatchResult::made_from(std::move(*bindings));
}

bool match(const Expression& expression, const Pattern& pattern) {
  return match_with_bindings(expression, pattern).matched();
}

std::optional<MatchResult> match_flat(const Expression& expression, const Pattern& pattern) {
  // ACAtom adapter over the unified match_impl. NoMatch and ResourceLimit
  // both surface as nullopt in this phase (previous external behaviour);
  // the recursive matchers return ResourceLimit internally when the
  // node-visit budget is exhausted instead of exhausting the permutation
  // search.
  auto bindings = match_impl(expression, pattern, MatchMode::ACAtom);
  if (!bindings) return std::nullopt;
  return MatchResult::made_from(std::move(*bindings));
}

namespace {
std::vector<MatchResult> replace_list_walk(const Expression& expression, const Pattern& pattern) {
  std::vector<MatchResult> out;
  if (expression.is_null()) return out;
  // Structural first, flat fallback only on a structural miss — the same
  // discipline as match_with_bindings (see match_with_flat_fallback), with
  // a fresh budget per node, so a ResourceLimit at one node does not
  // suppress matches at other nodes (and is surfaced as no match, as before).
  if (auto bindings = match_with_flat_fallback(expression, pattern))
    out.push_back(MatchResult::made_from(std::move(*bindings)));
  for (const Expression& child : expression.args()) {
    std::vector<MatchResult> child_results = replace_list_walk(child, pattern);
    for (auto& result : child_results) out.push_back(std::move(result));
  }
  return out;
}
}  // namespace

std::vector<MatchResult> replace_list(const Expression& expression, const Pattern& pattern) {
  return replace_list_walk(expression, pattern);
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
 * @note [L-FLAT] Fallback achatado: o fallback ACAtom já vive em
 * `match_with_bindings` (structural primeiro, `match_flat` só após falha
 * estrutural), logo esta face não repete a tentativa. `match_flat`
 * restringe-se a padrões `headed(add|mul)` de aridade exata sobre nós
 * Add/Mul, logo toda outra forma segue o caminho estrutural intacto. Sem
 * teto novo: a estabilidade/ciclo continua decidida por `rewrite_to_stable`
 * (forma idêntica estabiliza; ciclo genuíno esgota o teto de iterações,
 * como já fazia na rota estrutural).
 */
FirstRewriteAttempt first_rewrite_attempt_core(const Expression& node,
                                               const std::vector<RewriteRule>& rules) {
  FirstRewriteAttempt attempt;
  for (const RewriteRule& rule : rules) {
    MatchResult found = match_with_bindings(node, rule.left);
    if (!found.matched() || !rule.right) continue;
    const Expression produced = rule.right(found);
    if (!produced.is_null()) {
      attempt.value = produced;
      return attempt;
    }
    // E-03: RHS nulo é recusa NOMEADA, não salto silencioso — o id da regra
    // vai para `skipped_null_rhs` e a próxima regra é tentada, como antes.
    attempt.skipped_null_rhs.push_back(rule.id);
  }
  return attempt;
}

std::optional<Expression> first_rewrite(const Expression& node,
                                        const std::vector<RewriteRule>& rules) {
  return first_rewrite_attempt_core(node, rules).value;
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
// Altura da subárvore (folha = 1), da leitura O(1) mantida em Node::depth.
std::size_t expression_depth(const Expression& form) {
  return form.node() ? form.node()->depth : 0;
}

Expression rewrite_to_stable(const Expression& root, const std::vector<RewriteRule>& rules,
                             const LevelSpec& levels, const ResourceLimits& limits);

Expression rewrite_to_stable(const Expression& root, const std::vector<RewriteRule>& rules,
                             const LevelSpec& levels) {
  // Face legada: resolve o fallback global UMA vez, na entrada.
  return rewrite_to_stable(root, rules, levels, default_limits());
}

Expression rewrite_to_stable(const Expression& root, const std::vector<RewriteRule>& rules,
                             const LevelSpec& levels, const ResourceLimits& limits) {
  // Núcleo de ponto fixo compartilhado com composition::fixed_point_core (internal/iterate.hpp).
  // Ordem preservada: orçamento pré-passo (footprint × fator de segurança), ponto fixo, teto
  // ABSOLUTO de nós ANTES de adotar (F2/qa-s152: qualquer forma intermediária que difira e
  // exceda max_nodes dispara, mesmo nunca-crescente). Sem detecção de ciclo nem cobrança de
  // memória na adoção — esta rota nunca teve os dois (política da face, não do núcleo).
  // S-10: o orçamento pré-passo agora é `limits.check(...)` — `recursion_depth`
  // e `time_budget` passam a ser lidos (antes declarados e mortos), com o
  // primeiro teto violado nomeado na recusa.
  const auto started = std::chrono::steady_clock::now();
  LimitExceeded pre_step_exceeded = LimitExceeded::None;
  long long pre_step_calls = 0;
  const auto result = internal::iterate_until_stable(
      root, limits.iterations,
      [&](const Expression& current) { return rewrite_pass(current, rules, levels); },
      [&](const Expression& current) {
        ++pre_step_calls;
        const LimitExceeded exceeded = limits.check(
            expression_depth(current), pre_step_calls - 1, count_nodes(current),
            estimate_footprint(current), std::chrono::steady_clock::now() - started);
        if (exceeded != LimitExceeded::None) {
          pre_step_exceeded = exceeded;
          return true;
        }
        return false;
      },
      [&](const Expression& next) { return limits.exceeds(count_nodes(next)); },
      [](const Expression&) { return false; },
      /*detect_cycles=*/false, /*null_is_failure=*/false);
  switch (result.status) {
    case internal::IterateStatus::FixedPoint:
      return result.value;
    case internal::IterateStatus::PreStepBudget: {
      // `pre_step_exceeded` nomeia o teto (memória, profundidade, iterações ou
      // tempo); `c_str()` vive até a chamada — reject_overflow não retorna.
      const std::string context =
          std::string("replace_all/replace_at_levels: ") + limit_exceeded_name(pre_step_exceeded) +
          " — teto de ResourceLimits excedido antes da alocacao da pasada";
      reject_overflow(context.c_str());
      break;
    }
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

Expression replace_all(const Expression& expression,
                       const std::initializer_list<RewriteRule>& rules,
                       const ResourceLimits& limits) {
  return rewrite_to_stable(expression, collect(rules), LevelSpec{-1, true}, limits);
}

FirstRewriteAttempt first_rewrite_attempt(
    const Expression& expression, const std::initializer_list<RewriteRule>& rules) {
  return first_rewrite_attempt_core(expression, std::vector<RewriteRule>(rules));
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
// Varredura pre-ordem propria, contando TODOS os nos -- a mesma enumeracao
// de linear_index (indexed_ord), inclusive filhos de Hold (qualquer modo)
// e de Inactive, que rewrite_levels nao desce. Troca exatamente a ocorrencia
// indicada (reconstrui so os ancestrais do caminho); ocorrencias do mesmo
// ponteiro compartilhado fora do caminho permanecem intactas.
Expression replace_at_position_walk(const Expression& expression, long long ord,
                                    const Expression& replacement, long long& seen) {
  if (expression.is_null()) return expression;
  if (++seen == ord) return replacement;
  if (seen > ord) return expression;  // alem do alvo: subarvore intocada
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression child = ast_arg_at(expression, i);
    Expression next = replace_at_position_walk(child, ord, replacement, seen);
    changed = changed || !(next == child);
    children.push_back(std::move(next));
  }
  return changed ? Expression(rebuild_node(expression, children, "replace_at_position")) : expression;
}

Expression replace_at_position(const Expression& expression, long long ord,
                               const Expression& replacement) {
  long long seen = -1;
  return replace_at_position_walk(expression, ord, replacement, seen);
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
                     FailureDetail::ReplacePartIndexPosicaoForaDoAlcanceDaArvore};
      return index.start - 1;
    case IndexKind::FromEnd:
      if (index.start < 1 || index.start > size)
        return Error{FailureKind::InvalidArgument,
                     FailureDetail::ReplacePartIndexPosicaoAPartirDoFimForaDoAlcance};
      return size - index.start;
    case IndexKind::All:
      return Error{FailureKind::InvalidArgument,
                   FailureDetail::ReplacePartIndexAllSelecionaMultiplasPartesUsePositionFromEnd};
    case IndexKind::Span:
      return Error{FailureKind::InvalidArgument,
                   FailureDetail::ReplacePartIndexSpanSelecionaMultiplasPartesUsePositionFromEnd};
  }
  return Error{FailureKind::NotSupported, FailureDetail::ReplacePartIndexEspecieDeIndiceDesconhecida};
}

}  // namespace

Result<Expression> replace_part(const Expression& expression, const Index& index,
                        const Expression& replacement) {
  const auto ord = indexed_ord(linear_index(expression), index);   // coordenada primeiro
  if (!ok(ord)) return error_of(ord);
  if (replacement.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::ReplacePartSubstitutoNulo};
  return replace_at_position(expression, value_of(ord), replacement);
}

Expression replace_at_levels(const Expression& expression,
                             const std::initializer_list<RewriteRule>& rules, LevelSpec levels) {
  return rewrite_to_stable(expression, collect(rules), levels);
}

Expression replace_at_levels(const Expression& expression,
                             const std::initializer_list<RewriteRule>& rules, LevelSpec levels,
                             const ResourceLimits& limits) {
  return rewrite_to_stable(expression, collect(rules), levels, limits);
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
    // [L-CORE-DEC] Nome de ligação via text::escape_name (grammar-safe verbatim;
    // demais citado/escapado, nunca cru) — mesmo esquema de format(Expression).
    out += text::escape_name(bindings[index].first.text());
    out += "->";
    out += format(bindings[index].second);
  }
  out += "}";
  return out;
}

}  // namespace symmath
