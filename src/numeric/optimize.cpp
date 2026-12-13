// Otimização numérica — FASE 5b. Ver include/symmath/numeric/optimize.hpp.
//
// Método: busca por padrão (compass search) determinística — varredura coordenada com aceitação
// gulosa de melhoras e semi-passos até resolução minima. Encontra mínimos LOCAIS; o escopo vem no
// resultado (OptimizationScope::Local). NUNCA há BoundKind::Rigorous aqui: otimalidade não se prova
// por amostragem, logo o valor sai com cota Unknown (o número é conhecido, o erro não) e a
// completude global jamais é alegada (GlobalAttempt fica reservado a quem tiver estratégia real).
// GAP declarado: restrições (constraints) não consumidas — enviá-las devolve ausência estruturada,
// pois ignorá-las em silêncio produziria um "mínimo" fora do domínio viável.
#include "symmath/numeric/optimize.hpp"

#include <cmath>
#include <utility>
#include <vector>

#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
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

Rational decimal_unit(long long digits) {
  const Integer scale = Integer(10).pow(static_cast<unsigned>(digits));
  return Rational(Integer(1), scale);
}

long long value_digits(const NumericOptions& options) {
  long long digits = options.working_digits;
  if (digits < 1) digits = 1;
  if (digits > 15) digits = 15;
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
  for (const Expression& argument : expression.args()) {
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

Rational halved(const Rational& value) { return canon_rat_div(value, Rational(2)).value_or(value); }

Rational resolution_floor() { return decimal_unit(7); }   // resolução mínima da busca por padrão

// Um varredura coordenada completa: tenta ±passo em cada coordenada, aceita melhora estrita.
bool sweep(SearchState& state) {
  bool improved = false;
  for (std::size_t i = 0; i < state.vars.size(); ++i) {
    for (const Rational& delta : {state.step[i], canon_rat_neg(state.step[i])}) {
      std::vector<Rational> candidate = state.point;
      candidate[i] = canon_rat_add(candidate[i], delta);
      const auto value = objective_at(*state.objective, state.vars, candidate);
      state.evaluations++;
      if (value && *value < state.best - 1e-15) {
        state.point[i] = candidate[i];
        state.best = *value;
        improved = true;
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
      for (Rational& step : state.step) step = halved(step);
  return state;
}

ComplexApproximation coordinate_witness(const Rational& value, long long digits) {
  const Approximation re{value, decimal_unit(digits), BoundKind::Unknown};
  const Approximation im{Rational(0), Rational(0), BoundKind::Rigorous};
  return ComplexApproximation{re, im};
}

OptimizationResult assemble_result(const SearchState& state, bool converged) {
  OptimizationResult result;
  const long long digits = value_digits(state.options);
  const auto value = rational_of_double(state.best, digits);
  result.value = value ? Approximation{*value, decimal_unit(digits), BoundKind::Unknown}
                       : Approximation{};
  for (std::size_t i = 0; i < state.point.size(); ++i)
    result.point.push_back(coordinate_witness(state.point[i], digits));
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
  if (result.status == NumericStatus::Converged && !result.point.empty())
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