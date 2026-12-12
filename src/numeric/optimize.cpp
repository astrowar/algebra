#include "symmath/numeric/optimize.hpp"

namespace symmath {

const char* optimization_scope_name(OptimizationScope scope) {
  switch (scope) {
    case OptimizationScope::Local: return "local";
    case OptimizationScope::GlobalAttempt: return "global-attempt";
  }
  return "?";
}

OptimizationResult find_minimum(const Expression&, const std::vector<StartPoint>&,
                                const std::vector<Expression>&, const NumericOptions&) {
  return OptimizationResult{};
}

OptimizationResult n_minimize(const Expression&, const std::vector<Expression>&,
                              const std::vector<Expression>&, const NumericOptions&) {
  return OptimizationResult{};
}

OptimizationResult find_maximum(const Expression&, const std::vector<StartPoint>&,
                                const std::vector<Expression>&, const NumericOptions&) {
  return OptimizationResult{};
}

OptimizationResult n_maximize(const Expression&, const std::vector<Expression>&,
                              const std::vector<Expression>&, const NumericOptions&) {
  return OptimizationResult{};
}

}  // namespace symmath
