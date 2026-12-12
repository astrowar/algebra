// ESQUELETO: sem aritmetica aproximada neste projeto.
#include "symmath/solver/numeric.hpp"

namespace symmath {

std::vector<Expression> nroots(const std::vector<Expression>&, const std::vector<Expression>&) {
  return {};
}

Expression nroot_near(const Expression&, const Expression&, const Expression&) {
  return Expression();
}

// TODO(Numeric): exige representacao de aproximacao com precision controlada; separado do
// solver exato para nao misturar dominios de validade.

}  // namespace symmath
