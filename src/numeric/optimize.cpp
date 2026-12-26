// Otimização numérica — FASE 5b. Ver include/symmath/numeric/optimize.hpp.
//
// Método: busca por padrão (compass search) determinística — varredura coordenada com aceitação
// gulosa de melhoras e semi-passos até resolução minima. Encontra mínimos LOCAIS; o escopo vem no
// resultado (OptimizationScope::Local). ROTULAÇÃO [follow-up medido]: o valor sai com
// BoundKind::ESTIMATED — a semântica de Approximation.error é RAIO EM TORNO DO VALOR
// (|verdadeiro−value|≤error) e num_detail::decimal_unit(digits) É esse raio de resolução, igual aos witness de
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
#include "symmath/algebra/structural.hpp"   // substitute (versão única de substituição profunda)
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


/**
 * @details Substitui as variáveis pelo ponto racional dado na expressão.
 * @param vars variáveis a substituir.
 * @param point coordenadas racionais correspondentes.
 * @return Expressão com as variáveis substituídas por literais racionais.
 * @note Entradas vars que não são símbolos são ignoradas, nunca substituídas.
 */
Expression subst_points(const Expression& expression, const std::vector<Expression>& vars,
                        const std::vector<Rational>& point) {
  std::vector<Replacement> replacements;
  replacements.reserve(vars.size());
  for (std::size_t i = 0; i < vars.size(); ++i)
    if (vars[i].type() == identity_of(AtomicNodeType::Symbol))
      replacements.push_back(Replacement{vars[i], canon_rat_expr(point[i])});
  return substitute(expression, replacements);
}

/**
 * @details Amostra a função objetivo no ponto dado.
 * @return Valor amostrado em double quando finito, ou std::nullopt quando não amostrável ou não finito.
 */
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


/**
 * @details Calcula a resolução mínima da busca de padrão.
 * @return Metade dos dígitos de trabalho da configuração, como unidade decimal.
 */
Rational resolution_floor() { return num_detail::decimal_unit(machine_working_digits() / 2); }

/**
 * @details Executa uma varredura coordenada completa, tentando passos em cada coordenada.
 * @return true quando alguma melhora estrita foi aceita.
 */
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
            rational_to_double(num_detail::decimal_unit(num_detail::effective_digits(state.options)));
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

/**
 * @details Verifica se todos os passos da busca estão abaixo da resolução mínima.
 * @return true quando nenhum passo atinge a resolução mínima.
 */
bool below_resolution(const SearchState& state) {
  for (const Rational& step : state.step)
    if (step >= resolution_floor()) return false;
  return true;
}

/**
 * @details Executa a busca por padrão a partir dos pontos iniciais.
 * @return Estado da busca quando as partidas e o objetivo são amostráveis, ou std::nullopt em caso contrário.
 */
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

/**
 * @details Monta a testemunha complexa de uma coordenada racional.
 * @return ComplexApproximation com parte real Estimated e parte imaginária exata zero.
 */
ComplexApproximation coordinate_witness(const Rational& value, long long digits) {
  const Approximation re{value, num_detail::decimal_unit(digits), BoundKind::Estimated};   // raio de resolução, dado declarado
  const Approximation im{Rational(0), Rational(0), BoundKind::Rigorous};
  return ComplexApproximation{re, im};
}

/**
 * @details Monta o resultado de otimização a partir do estado da busca.
 * @param converged indica se a busca atingiu a resolução mínima.
 * @return OptimizationResult com valor Estimated, ponto e canais de status e falha.
 * @note Quando convergido, inclui o aviso ConvergenceNotVerified.
 */
OptimizationResult assemble_result(const SearchState& state, bool converged) {
  OptimizationResult result;
  const long long digits = num_detail::effective_digits(state.options);
  const auto value = rational_of_double(state.best, digits);
  result.value = value ? Approximation{*value, num_detail::decimal_unit(digits), BoundKind::Estimated}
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
  // [B1] Restrições não implementadas — ignorá-las produziria ótimo inviável. A ausência
  // agora carrega o motivo nomeado "unsupported_constraints", distinto de NotConverged
  // (a busca não rodou) e de outras ausências (partida/objetivo fora do amostrável).
  if (!constraints.empty()) {
    OptimizationResult refused;
    refused.reason = "unsupported_constraints";
    return refused;
  }
  const auto state = run_pattern_search(objective, starts, options);
  if (!state) return OptimizationResult{};        // ausência: partida/objetivo fora do amostrável
  return assemble_result(*state, below_resolution(*state));
}

/**
 * @details Cria os pontos iniciais padrão, com zero em cada variável.
 * @return Um StartPoint por variável, com partida zero.
 */
std::vector<StartPoint> default_starts(const std::vector<Expression>& variables) {
  std::vector<StartPoint> starts;
  for (const Expression& variable : variables) starts.push_back(StartPoint{variable, number(0)});
  return starts;
}

OptimizationResult n_minimize(const Expression& objective, const std::vector<Expression>& variables,
                              const std::vector<Expression>& constraints,
                              const NumericOptions& options) {
  return find_minimum(objective, default_starts(variables), constraints, options);
}

namespace {

/**
 * @details Encontra um máximo local minimizando o negativo da função objetivo.
 * @return Resultado da maximização com o sinal do valor restaurado.
 * @note O escopo permanece Local.
 */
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
  return extremum_via_negation(objective, default_starts(variables), constraints, options);
}

}  // namespace symmath