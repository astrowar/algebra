// ESQUELETO: complex_expand.
#include "symmath/algebra/complex.hpp"

namespace symmath {

Expression complex_expand(const Expression& expression) { return expression; }

Expression complex_expand(const Expression& expression, const Assumptions&) {
  return expression;
}

// TODO(Algebra Engine): assumir variaveis reais quando as hipoteses o indicarem e
// aplicar ciclo de potencias de i (i^2 = -1, i^3 = -i, ...).

}  // namespace symmath
