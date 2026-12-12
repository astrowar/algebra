// Stubs do eixo de integração numérica. Ver include/symmath/numeric/integrate.hpp.
#include "symmath/numeric/integrate.hpp"

namespace symmath {

NIntegrationResult nintegrate(const Expression&, const std::vector<IteratedRange>&,
                              const NIntegrateOptions&) {
  return NIntegrationResult{};
}

NIntegrationResult nintegrate_black_box(
    const std::function<Numeric(const std::vector<Numeric>&)>&,
    const std::vector<IteratedRange>&, const NIntegrateOptions&) {
  return NIntegrationResult{};
}

ComplexApproximation nintegrate_contour(const Expression&, const Expression&,
                                        const std::vector<Expression>&, const NIntegrateOptions&) {
  return ComplexApproximation{};
}

}  // namespace symmath
