// ESQUELETO: sem aritmética aproximada neste projeto. O contrato já exige cota de erro.
#include "symmath/solver/numeric.hpp"

namespace symmath {

namespace numeric {

std::vector<BoundedValue> bounded_roots(const std::vector<Expression>&,
                                        const std::vector<Expression>&) {
  return {};
}

BoundedValue bracketed_root(const Expression&, const Expression&, const Expression&) {
  return BoundedValue{};   // converged == false por padrão: nada foi provado
}

BoundedValue definite_integral(const Expression&, const Expression&, const Expression&,
                               const Expression&) {
  return BoundedValue{};
}

// TODO(Numeric): exige representação de aproximação com precisão controlada e critério de
// parada documentado; deliberadamente separado do solver exato para não misturar dominios de
// validade. Sem tipo de ponto flutuante no núcleo, a incerteza viaja em [lower, upper].

}  // namespace numeric

}  // namespace symmath
