// Simplificacao guiada por ComplexityFunction (valor injetavel, sem regra escondida):
// candidate_forms gera variantes REAIS (canonica coletada, expandida, fatorada, juntas
// racionais) sobre a camada canonica unica; best_candidate escolhe o menor custo com
// structural_order como desempate deterministico. HONESTIDADE DE DOMINIO: uma cancelamento
// so entra como candidata quando as hipoteses cobrem todos os denominadores — caso
// contrario a forma permanece como esta (S05/D01). refine aplica regras sob hipoteses
// (abs/sqrt/cancelamento segurado). Tudo puro e deterministico (C1).
#include "symmath/algebra/simplify.hpp"

#include <algorithm>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/rational.hpp"
#include "symmath/core/equivalence.hpp"
#include "algebra/simplify_detail.hpp"
#include "internal/trig_identities.hpp"
#include "internal/trace.hpp"

namespace symmath {

namespace {

using algebra_detail::collect_atoms;
using algebra_detail::collect_denominators;
using algebra_detail::render_poly;

constexpr std::size_t kWorkBudget = 4096;

// --- Transformacoes predefinidas (cada uma uma funcao pura) ------------------------

ExprFunction collect_canonical_transformation() {
  return [](const Expression& expression) -> Expression {
    CanonBudget canon_budget{kWorkBudget};
    const auto poly = canon_polynomial(expression, Assumptions(), canon_budget);
    if (!poly) return expression;                  // fora do dominio polinomial: identidade
    CanonBudget atom_budget{kWorkBudget};
    const auto atoms = collect_atoms(expression, atom_budget);
    if (!atoms) return expression;
    const auto rendered = render_poly(*poly, *atoms);
    return rendered ? *rendered : expression;
  };
}

ExprFunction expand_transformation() {
  return [](const Expression& expression) { return expand(expression); };
}

ExprFunction factor_transformation() {
  return [](const Expression& expression) { return factor(expression); };
}

ExprFunction together_transformation() {
  return [](const Expression& expression) { return together(expression); };
}

// Pacote de identidades transcendentes (motor interno único): colapso piragráfico,
// valores especiais e regras incondicionais seguras. O custo de nós decide se vence.
ExprFunction identity_transformation() {
  return [](const Expression& expression) -> Expression {
    CanonBudget budget{kWorkBudget};
    const auto candidate = trig_id_candidate(expression, budget);
    return candidate ? *candidate : expression;
  };
}

// --- Honestidade de dominio ---------------------------------------------------------

bool guards_covered(const Expression& expression, const Assumptions& assumptions) {
  std::vector<Expression> denominators;
  collect_denominators(expression, denominators);
  for (const Expression& denominator : denominators)
    if (!assumptions.has_nonzero(denominator) && !assumptions.has_positive(denominator))
      return false;
  return true;
}

// --- Regras de refine sob hipoteses ---------------------------------------------------

bool unit_product(const Rational& left, const Rational& right) {
  return canon_rat_mul(left, right) == Rational(1);
}

// sqrt(x^2) -> x somente com positive(x): sem ela o resultado correto seria |x|.
std::optional<Expression> radical_rule(const Expression& expr, const Assumptions& assumptions) {
  const auto args = expr.args();
  if (args.size() != 2 || args[0].type() != NodeType::Pow) return std::nullopt;
  const auto inner = args[0].args();
  if (inner.size() != 2 || args[1].type() != NodeType::Rational ||
      inner[1].type() != NodeType::Rational)
    return std::nullopt;
  if (!unit_product(inner[1].rational_value(), args[1].rational_value())) return std::nullopt;
  if (!assumptions.has_positive(inner[0])) return std::nullopt;
  return inner[0];
}

std::optional<Expression> absolute_rule(const Expression& expr, const Assumptions& assumptions) {
  if (expr.type() != NodeType::Fn || expr.fn_kind() != FnKind::Abs) return std::nullopt;
  const auto args = expr.args();
  if (args.size() != 1 || !assumptions.has_positive(args[0])) return std::nullopt;
  return args[0];
}

// [ABSTRACT] Fatia QV2-8: paridade sob hypothesis declarada. Convenção medida do dump:
// f(-x) chega como Fn custom com argumento mul(-1,x) — o núcleo v é extraído dessa forma.
// Sem hypothesis nada acontece (D-honesto: nenhuma propriedade é presumida).
std::optional<Expression> negated_core(const Expression& u) {
  const auto factors = u.args();
  if (u.type() != NodeType::Mul || factors.size() != 2) return std::nullopt;
  const Rational minus_one(-1);
  for (int slot = 0; slot < 2; ++slot)
    if (factors[slot].type() == NodeType::Rational &&
        factors[slot].rational_value() == minus_one)
      return factors[1 - slot];
  return std::nullopt;
}

std::optional<Expression> parity_rule(const Expression& expr, const Assumptions& assumptions) {
  if (!is_custom_function(expr)) return std::nullopt;
  const auto args = expr.args();
  if (args.size() != 1) return std::nullopt;
  const auto core = negated_core(args[0]);
  if (!core) return std::nullopt;
  const Expression folded = custom_function(custom_function_name(expr), {*core});
  if (assumptions.has_even(expr)) return folded;                 // f(-v) = f(v)
  if (assumptions.has_odd(expr)) return mul({number(-1), folded});  // f(-v) = -f(v)
  return std::nullopt;
}

std::optional<Expression> hypothesis_rule(const Expression& expr, const Assumptions& assumptions) {
  if (auto hit = radical_rule(expr, assumptions)) return hit;
  if (auto hit = absolute_rule(expr, assumptions)) return hit;
  if (auto hit = parity_rule(expr, assumptions)) return hit;   // [ABSTRACT] QV2-8
  // Regras condicionais do motor de identidades (log sob positive, inversas acotadas...).
  CanonBudget budget{kWorkBudget};
  return trig_id_node_rule(expr, assumptions, budget);
}

Expression rewrite_with_hypotheses(const Expression& expr, const Assumptions& assumptions) {
  if (expr.is_null()) return expr;
  const auto rule = hypothesis_rule(expr, assumptions);
  if (rule) return rewrite_with_hypotheses(*rule, assumptions);   // reprocessa o resultado
  const auto args = expr.args();
  if (args.empty()) return expr;
  std::vector<Expression> rewritten;
  bool changed = false;
  for (const Expression& arg : args) {
    const auto next = rewrite_with_hypotheses(arg, assumptions);
    changed = changed || next != arg;
    rewritten.push_back(next);
  }
  return changed ? rebuild(expr.type(), rewritten) : expr;
}

// --- Geracao e ordenacao de candidatas ---------------------------------------------------

long long safe_cost(const ComplexityFunction& cost, const Expression& expr) {
  const long long value = evaluate_cost(cost, expr);
  return value < 0 ? -1 : value;
}

// --- Canal de tracing (toggle de build; custo zero fora dele — ver docs/trace_design.md).
// Os helpers calculam custos INTERNAMENTE para que os argumentos do call site não custem
// nada no caminho shipped (avaliar safe_cost em args seria O(n) por chamada).
#if defined(SYMMATH_TRACE) && SYMMATH_TRACE
void trace_candidate(const ComplexityFunction& cost, long long index,
                     const Expression& base, const Expression& candidate) {
  TRACE_STEP("simplify/candidate", base, candidate,
             "transformacao#" + std::to_string(index) + ": custo " +
                 std::to_string(evaluate_cost(cost, base)) + " -> " +
                 std::to_string(evaluate_cost(cost, candidate)));
}

void trace_cancel_candidate(const Expression& base, const Expression& cancelled) {
  TRACE_STEP("simplify/cancel", base, cancelled, "candidata de cancelamento gerada");
}

void trace_skipped_cancel(const Expression& expr) {
  TRACE_STEP("simplify/cancel_skipped", expr, Expression(),
             "dominio nao coberto por hypothesis: cancelamento proibido (S05/D01)");
}

void trace_decision(const ComplexityFunction& cost, const Expression& input_form,
                    const Expression& result, bool kept_input) {
  TRACE_STEP("simplify/decision", input_form, result,
             std::string(kept_input ? "entrada mantida (menor custo): " : "candidata vence: ") +
                 std::to_string(safe_cost(cost, input_form)) + " -> " +
                 std::to_string(safe_cost(cost, result)));
}
#else
inline void trace_candidate(const ComplexityFunction&, long long, const Expression&,
                            const Expression&) {}
inline void trace_cancel_candidate(const Expression&, const Expression&) {}
inline void trace_skipped_cancel(const Expression&) {}
inline void trace_decision(const ComplexityFunction&, const Expression&, const Expression&,
                           bool) {}
#endif

bool already_listed(const std::vector<Expression>& forms, const Expression& candidate) {
  for (const Expression& existing : forms)
    if (existing == candidate) return true;
  return false;
}

// [COR-02] A busca de candidatas carrega seu próprio histórico: `truncated` fica true quando o
// ResourceLimits CORTOU uma candidata gerada. Sem esse sinal, a entrada volta como resposta
// final mesmo com a busca interrompida (trabalho cortado mascarado de sucesso).
struct CandidateSearch {
  Expression origin;        // referência do critério: a entrada RECEBIDA (não a mais barata)
  std::vector<Expression> forms;
  bool truncated = false;
};

void add_candidate(CandidateSearch& search, const Expression& candidate,
                   const SimplifyOptions& options) {
  if (candidate.is_null()) return;
  if (options.limits.exceeds(count_nodes(candidate))) {
    search.truncated = true;   // corte por orçamento NÃO é "nada melhor encontrado"
    return;
  }
  if (!already_listed(search.forms, candidate)) search.forms.push_back(candidate);
}

bool cost_sortable(const ComplexityFunction& cost, const Expression& form) {
  return evaluate_cost(cost, form) >= 0;
}

std::vector<Expression> ordered_candidates(const SimplifyOptions& options,
                                           std::vector<Expression> forms) {
  std::vector<Expression> filtered;
  for (const Expression& form : forms)
    if (cost_sortable(options.cost, form)) filtered.push_back(form);
  std::stable_sort(filtered.begin(), filtered.end(), [&](const Expression& left,
                                                         const Expression& right) {
    const long long cl = evaluate_cost(options.cost, left);
    const long long cr = evaluate_cost(options.cost, right);
    return cl != cr ? cl < cr : structural_less(left, right);
  });
  return filtered;
}

CandidateSearch build_candidates(const Expression& expr, const Assumptions& assumptions,
                                 const SimplifyOptions& options) {
  CandidateSearch search;
  search.origin = expr;
  if (expr.is_null()) return search;
  const std::vector<ExprFunction>& transformations =
      options.transformations.empty() ? default_transformations(options.scope)
                                      : options.transformations;
  search.forms.emplace_back(expr);
  for (std::size_t i = 0; i < transformations.size(); ++i) {
    const auto produced = transformations[i](expr);
    if (produced != expr) {
      trace_candidate(options.cost, static_cast<long long>(i), expr, produced);
      add_candidate(search, produced, options);
    }
  }
  // Cancelamento SEM hipoteses de dominio ampliaria o validity set: proibido aqui (S05).
  if (guards_covered(expr, assumptions)) {
    const auto cancelled = cancel(expr);
    if (cancelled != expr) {
      trace_cancel_candidate(expr, cancelled);
      add_candidate(search, cancelled, options);
    }
  } else {
    trace_skipped_cancel(expr);
  }
  search.forms = ordered_candidates(options, std::move(search.forms));
  return search;
}

// Menor custo vence; empate já resolvido pela ordenação; nada melhor => entrada.
Expression apply_choice(const Expression& expr, const ComplexityFunction& cost,
                        const std::vector<Expression>& sorted) {
  if (sorted.empty() || sorted.front() == expr) return expr;
  if (safe_cost(cost, expr) < 0) return sorted.front();   // entrada rejeitada: trocar
  if (safe_cost(cost, sorted.front()) >= safe_cost(cost, expr)) return expr;
  return sorted.front();
}

Expression choose_best(const Expression& expr, const ComplexityFunction& cost,
                       const std::vector<Expression>& sorted) {
  const Expression chosen = apply_choice(expr, cost, sorted);
  trace_decision(cost, expr, chosen, chosen == expr);
  return chosen;
}

// Mesma escolha, mas com honestidade sobre a busca: se o orçamento CORTOU candidatas, o resultado
// não convergiu — devolve ausência em vez da entrada disfarçada de resposta.
Expression choose_searched(const CandidateSearch& search, const ComplexityFunction& cost) {
  if (search.truncated || search.forms.empty()) return Expression();
  return choose_best(search.origin, cost, search.forms);
}

}  // namespace

const char* transformation_scope_name(TransformationScope scope) {
  switch (scope) {
    case TransformationScope::Automatic: return "automatic";
    case TransformationScope::Extended: return "extended";
  }
  return "?";
}

std::vector<ExprFunction> default_transformations(TransformationScope scope) {
  std::vector<ExprFunction> preset{collect_canonical_transformation(), expand_transformation(),
                                   factor_transformation(), identity_transformation()};
  if (scope == TransformationScope::Extended) preset.push_back(together_transformation());
  return preset;
}

std::vector<Expression> candidate_forms(const Expression& expression,
                                        const Assumptions& assumptions,
                                        const SimplifyOptions& options) {
  // API de LISTA: o corte por orçamento já é observável pelo TAMANHO (pin existente), logo a
  // lista continua devolvendo o que coube; o sinal de truncamento vale para as formas únicas.
  return build_candidates(expression, assumptions, options).forms;
}

Expression best_candidate(const Expression& expression, const Assumptions& assumptions,
                          const SimplifyOptions& options) {
  return choose_searched(build_candidates(expression, assumptions, options), options.cost);
}

Expression simplify(const Expression& expression, const Assumptions& assumptions,
                    const SimplifyOptions& options) {
  return best_candidate(expression, assumptions, options);
}

Expression simplify(const Expression& expression, const Assumptions& assumptions) {
  return simplify(expression, assumptions, SimplifyOptions{});
}

Expression simplify(const Expression& expression) {
  return simplify(expression, Assumptions{}, SimplifyOptions{});
}

namespace {

Assumption nonzero_item(const Expression& subject) {
  Assumption item;
  item.kind = PredicateKind::Nonzero;
  item.subject = subject;
  return item;
}

}  // namespace

// [DEC-05 fase 1 / COR-05] Consumidor receptivo: as condicoes do Guarded entram como
// PREMISSAS (cobrindo os denominadores => cancelamento guardado permitido, S05) e saem
// repropagadas na saida, acrescidas dos denominadores que sobreviverem na forma nova.
GuardedExpression simplify(const GuardedExpression& guarded, const Assumptions& premises) {
  if (guarded.expression.is_null()) return GuardedExpression{};   // malformado: ausencia
  const Assumptions combined = conjunction(premises, guarded.conditions);
  const Expression result = best_candidate(guarded.expression, combined, SimplifyOptions{});
  std::vector<Expression> denominators;
  collect_denominators(result, denominators);
  Assumptions conditions = combined;
  for (const Expression& denominator : denominators)
    if (!conditions.has_nonzero(denominator) && !conditions.has_positive(denominator))
      conditions = conditions.with(nonzero_item(denominator));
  return GuardedExpression{result, conditions};
}

Expression full_simplify(const Expression& expression, const Assumptions& assumptions,
                         const SimplifyOptions& options) {
  SimplifyOptions extended = options;
  // Escopo Extended só se o usuario nao trouxe lista propria (mesma criterio, mais buscas).
  if (extended.transformations.empty()) extended.scope = TransformationScope::Extended;
  return best_candidate(expression, assumptions, extended);
}

Expression full_simplify(const Expression& expression, const Assumptions& assumptions) {
  return full_simplify(expression, assumptions, SimplifyOptions{});
}

Expression full_simplify(const Expression& expression) {
  return full_simplify(expression, Assumptions{}, SimplifyOptions{});
}

Expression refine(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null()) return expression;
  const Expression rewritten = rewrite_with_hypotheses(expression, assumptions);
  std::vector<Expression> forms{expression, rewritten};
  // Sob hipoteses que cobrem os denominadores, o cancelamento tambem e permitido aqui.
  if (guards_covered(expression, assumptions)) {
    const auto cancelled = cancel(expression);
    if (cancelled != expression) forms.push_back(cancelled);
  }
  const SimplifyOptions options;
  return choose_best(expression, options.cost, ordered_candidates(options, std::move(forms)));
}

// [DES12-F] Canal adjunto de recusa ESTRUTURADA (contrato DES-12 §5). Em sucesso, a forma é
// IDÊNTICA à da API pura (mesmo build_candidates/choose_best — delegacao por construcao); o que
// muda é o sinal: corte por ResourceLimits (hoje ausência mudo via COR-02 choose_searched) sai
// NAMED como ResourceLimit e a entrada nula como InvalidArgument. A identidade legítima classe-L
// permanece None: "procurei e nada mudou" não é erro.
FrontierReport simplify_report(const Expression& expression, const Assumptions& assumptions,
                               const SimplifyOptions& options) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  const CandidateSearch search = build_candidates(expression, assumptions, options);
  if (search.truncated)
    return FrontierReport{expression, FailureKind::ResourceLimit, "candidate_search_truncated"};
  return FrontierReport{choose_best(search.origin, options.cost, search.forms),
                        FailureKind::None, nullptr};
}

FrontierReport full_simplify_report(const Expression& expression,
                                    const Assumptions& assumptions) {
  SimplifyOptions extended;
  // Mesmo criterio do par antigo: escopo Extended só sem lista propria de transformações.
  extended.scope = TransformationScope::Extended;
  return simplify_report(expression, assumptions, extended);
}

}  // namespace symmath