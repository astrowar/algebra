/* slim_stubs.cpp - recusas nomeadas das faces REMOVIDAS do build ESP32-S3 slim.
 *
 * Decisao de tiering (dono): EDO simbolico, recorrencia e otimizacao numerica fora
 * deste binario. A disciplina da casa se mantem: chamadas a essas faces respondem com
 * ausencia/recusa NOMEADA (status+failure tipicos dos struct de resultado), nunca com
 * silencio ou palpite. Ver docs/size_ledger.md para o historico de tiering.
 */
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/ode_families.hpp"
#include "symmath/solver/recurrence.hpp"
#include "symmath/numeric/optimize.hpp"

namespace symmath {

SymbolicOdeResult ode_solve_exact(const OdeSpec&) {
  SymbolicOdeResult r;  /* defaults: status Unknown + failure NotSupported = recusa honesta */
  return r;
}
SymbolicOdeResult ode_solve_exact_differential(const OdeExactSpec&) {
  SymbolicOdeResult r;
  return r;
}
SymbolicOdeResult ode_solve_homogeneous(const OdeHomogeneousSpec&) {
  SymbolicOdeResult r;
  return r;
}
SymbolicOdeResult ode_solve_bernoulli(const OdeBernoulliSpec&) {
  SymbolicOdeResult r;
  return r;
}

RecurrenceSolutionResult solve_linear_recurrence(const RecurrenceSpec&) {
  RecurrenceSolutionResult r;  /* verdict default OrderUnsupported */
  return r;
}
const char* recurrence_verdict_name(RecurrenceVerdict) {
  return "recurrence-not-in-slim-build";
}

OptimizationResult n_minimize(const Expression&, const std::vector<Expression>&,
                              const std::vector<Expression>&, const NumericOptions&) {
  OptimizationResult r;  /* status NotConverged + failure NotSupported */
  return r;
}
const char* optimization_scope_name(OptimizationScope scope) {
  return scope == OptimizationScope::GlobalAttempt ? "global-attempt" : "local";
}

}  // namespace symmath