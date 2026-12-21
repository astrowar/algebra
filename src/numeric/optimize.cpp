// Otimização numérica — FASE 5b. Ver include/symmath/numeric/optimize.hpp.
//
// Método: busca por padrão (compass search) determinística — varredura coordenada com aceitação
// gulosa de melhoras e semi-passos até resolução minima. Encontra mínimos LOCAIS; o escopo vem no
// resultado (OptimizationScope::Local). ROTULAÇÃO [follow-up medido]: o valor sai com
// BoundKind::ESTIMATED — a semântica de Approximation.error é RAIO EM TORNO DO VALOR
// (|verdadeiro−value|≤error) e decimal_unit(digits) É esse raio de resolução, igual aos witness de
// roots.cpp; junto viaja o aviso ConvergenceNotVerified como DADO. NUNCA há BoundKind::Rigorous
// aqui (otimalidade/global não se provam por amostragem — mantém-se vetado); o rotulamento anterior
// Unknown era excessivo e deixava o contrato NumericalResult tratar tout como ausência.
// GAP declarado: restrições (constraints) não consumidas — enviá-las devolve ausência estruturada,
// pois ignorá-las em silêncio produziria um "mínimo" fora do domínio viável.
#include "symmath/numeric/optimize.hpp"
#include "symmath/core/machine_precision.hpp"   // tetos/resolução derivam da config única

#include <cmath>
#include <utility>
#include <vector>

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"
#include "num_detail.hpp"

namespace symmath {

const char* optimization_scope_name(OptimizationScope scope) {
  switch (scope) {
    case OptimizationScope::Local: return "local";
    case OptimizationScope::GlobalAttempt: return "global-attempt";
  }
  return "?";
}

namespace {

using num_detail::rational_of_double;
using num_detail::sample_double;
using num_detail::rational_to_double;

Rational decimal_unit(long long digits) {
  const Integer scale = Integer(10).pow(static_cast<unsigned>(digits));
  return Rational(Integer(1), scale);
}

long long value_digits(const NumericOptions& options) {
  long long digits = options.working_digits;
  if (digits < 1) digits = 1;
  const long long working_cap = machine_working_digits();   // binary64 → 15 histórico
  if (digits > working_cap) digits = working_cap;
  return digits;
}

// Substituição estrutural multi-variável: cada símbolo de partida vira literal racional exato.
Expression subst_points(const Expression& expression, const std::vector<Expression>& vars,
                        const std::vector<Rational>& point) {
  if (expression.is_null()) return expression;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].type() == NodeType::Symbol && expression.type() == NodeType::Symbol &&
        expression.symbol_identity() == vars[i].symbol_identity())
      return canon_rat_expr(point[i]);
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression argument = ast_arg_at(expression, i);
    const Expression folded = subst_points(argument, vars, point);
    changed = changed || folded != argument;
    children.push_back(folded);
  }
  return changed ? Expression(rebuild_node(expression, children, "opt_subst")) : expression;
}

// Amostra da função objetivo no ponto dado (trajetória de amostragem compartilhada; sem símbolo
// livre sobra após substituição). Não-finito/amostrável => nullopt: ausência, nunca palpite.
std::optional<double> objective_at(const Expression& objective, const std::vector<Expression>& vars,
                                   const std::vector<Rational>& point) {
  const Expression substituted = subst_points(objective, vars, point);
  const auto sampled = sample_double(substituted, Expression(), Rational(0));
  if (!sampled || !std::isfinite(*sampled)) return std::nullopt;
  return sampled;
}

struct SearchState {
  std::vector<Expression> vars;
  std::vector<Rational> point;
  std::vector<Rational> step;
  double best = 0.0;          // melhor valor visto at� aqui (amostra double)
  const Expression* objective;
  NumericOptions options;
  long long evaluations = 0;
  long long budget = 100000;
};


// Resolução mínima da busca: METADE dos dígitos de trabalho da config (binary64 → decimal_unit(7),
// idêntico ao literal histórico). A busca navega mais grosso que o dígito publicado.
Rational resolution_floor() { return decimal_unit(machine_working_digits() / 2); }

// Um varredura coordenada completa: tenta ±passo em cada coordenada, aceita melhora estrita.
bool sweep(SearchState& state) {
  bool improved = false;
  for (std::size_t i = 0; i < state.vars.size(); ++i) {
    for (const Rational& delta : {state.step[i], canon_rat_neg(state.step[i])}) {
      std::vector<Rational> candidate = state.point;
      candidate[i] = canon_rat_add(candidate[i], delta);
      const auto value = objective_at(*state.objective, state.vars, candidate);
      state.evaluations++;
      // [SHC-213] SCALE-AWARE acceptance (card SHC-213, cycle-43 map §SHC-213): the former ABSOLUTE
      // threshold (best - 1e-15) froze descent for objectives whose whole landscape lives below the
      // constant (measured OP2: min x^2*10^-16 from start 1 converged at the START point although a
      // strictly descending direction existed everywhere within budget; control at 10^-10 descended).
      // The floor is now RELATIVE to the magnitude currently involved and derived from the SAME
      // working-precision machinery that governs every other number in this module (value_digits ->
      // decimal_unit -> rational_to_double): one unit of the last published place AT THAT MAGNITUDE.
      // No new constant is invented; exact ties and sub-unit wiggles remain rejected, so the
      // strict-improvement discipline is preserved. Severity classification stays reserved to owner.
      if (value) {
        const double magnitude = std::max(std::fabs(state.best), std::fabs(*value));
        const std::optional<double> unit =
            rational_to_double(decimal_unit(value_digits(state.options)));
        const double acceptance_floor = unit ? *unit * magnitude : 0.0;
        if (*value < state.best - acceptance_floor) {
          state.point[i] = candidate[i];
          state.best = *value;
          improved = true;
        }
      }
    }
  }
  return improved;
}

bool below_resolution(const SearchState& state) {
  for (const Rational& step : state.step)
    if (step >= resolution_floor()) return false;
  return true;
}

std::optional<SearchState> run_pattern_search(const Expression& objective,
                                              const std::vector<StartPoint>& starts,
                                              const NumericOptions& options) {
  SearchState state;
  state.objective = &objective;
  state.options = options;
  state.budget = options.limits.max_evaluations;
  for (const StartPoint& start : starts) {
    const auto value = start.start.try_rational();
    if (!value) return std::nullopt;             // partida não racional: ausência declarada
    state.vars.push_back(start.variable);
    state.point.push_back(*value);
    state.step.push_back(Rational(1));
  }
  if (state.vars.empty()) return std::nullopt;
  const auto root_value = objective_at(objective, state.vars, state.point);
  if (!root_value) return std::nullopt;          // objetivo não amostrável: ausência honesta
  state.evaluations++;
  state.best = *root_value;
  while (!below_resolution(state) && state.evaluations < state.budget)
    if (!sweep(state))
      for (Rational& step : state.step) step = detail::rat_half(step);
  return state;
}

ComplexApproximation coordinate_witness(const Rational& value, long long digits) {
  const Approximation re{value, decimal_unit(digits), BoundKind::Estimated};   // raio de resolução, dado declarado
  const Approximation im{Rational(0), Rational(0), BoundKind::Rigorous};
  return ComplexApproximation{re, im};
}

OptimizationResult assemble_result(const SearchState& state, bool converged) {
  OptimizationResult result;
  const long long digits = value_digits(state.options);
  const auto value = rational_of_double(state.best, digits);
  result.value = value ? Approximation{*value, decimal_unit(digits), BoundKind::Estimated}
                       : Approximation{};
  // Estimativa SEM prova: o aviso viaja como DADO (§princípio 4), nunca silêncio nem impressão.
  for (std::size_t i = 0; i < state.point.size(); ++i)
    result.point.push_back(coordinate_witness(state.point[i], digits));
  if (converged) result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  result.scope = OptimizationScope::Local;
  result.status = converged ? NumericStatus::Converged : NumericStatus::EvaluationLimit;
  result.failure = converged ? FailureKind::None : FailureKind::ResourceLimit;
  return result;
}

}  // namespace

OptimizationResult find_minimum(const Expression& objective, const std::vector<StartPoint>& starts,
                                const std::vector<Expression>& constraints,
                                const NumericOptions& options) {
  // GAP: restrições não implementadas — ignorá-las produziria ótimo inviável; ausência declarada.
  if (!constraints.empty()) return OptimizationResult{};
  const auto state = run_pattern_search(objective, starts, options);
  if (!state) return OptimizationResult{};        // ausência: partida/objetivo fora do amostrável
  return assemble_result(*state, below_resolution(*state));
}

OptimizationResult n_minimize(const Expression& objective, const std::vector<Expression>& variables,
                              const std::vector<Expression>& constraints,
                              const NumericOptions& options) {
  std::vector<StartPoint> starts;
  for (const Expression& variable : variables) starts.push_back(StartPoint{variable, number(0)});
  return find_minimum(objective, starts, constraints, options);   // partidas default: 0 em cada eixo
}

namespace {

// Maximizar f é minimizar -f; o valor found volta ao sinal original, escopo permanece Local.
OptimizationResult extremum_via_negation(const Expression& objective,
                                         const std::vector<StartPoint>& starts,
                                         const std::vector<Expression>& constraints,
                                         const NumericOptions& options) {
  OptimizationResult result =
      find_minimum(make_mul({number(-1), objective}), starts, constraints, options);
  // [SHC-214] Sign alignment on EVERY path that carries a negation-derived value (card SHC-214,
  // cycle-43 map §SHC-214): the former Converged-only flip left the EvaluationLimit face publishing
  // the NEGATED-problem value (measured OP4: max 3-x^2 from 1 with max_evaluations=18 stopped at
  // EvaluationLimit and published -3 while the objective at that very point equals +3). The sign is
  // a property of the route (this function minimizes -f), not of the status, so it is restored
  // whenever a point/value was produced at all; absence results (empty points) stay untouched.
  // Status/failure channels keep telling the consumer the budget truth. Severity stays owner-reserved;
  // this is the card's minimal honesty fix, not a policy decision.
  if (!result.point.empty())
    result.value.value = canon_rat_neg(result.value.value);   // volta ao sinal do problema original
  return result;
}

}  // namespace

OptimizationResult find_maximum(const Expression& objective, const std::vector<StartPoint>& starts,
                                const std::vector<Expression>& constraints,
                                const NumericOptions& options) {
  return extremum_via_negation(objective, starts, constraints, options);
}

OptimizationResult n_maximize(const Expression& objective, const std::vector<Expression>& variables,
                              const std::vector<Expression>& constraints,
                              const NumericOptions& options) {
  std::vector<StartPoint> starts;
  for (const Expression& variable : variables) starts.push_back(StartPoint{variable, number(0)});
  return extremum_via_negation(objective, starts, constraints, options);
}

}  // namespace symmath