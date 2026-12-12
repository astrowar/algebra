// ESQUELETO: Expand / ExpandAll ainda nao executam expansao algébrica.
#include "symmath/algebra/expand.hpp"

namespace symmath {

Expression expand(const Expression& expression) { return expression; }

Expression expand(const Expression& expression, const Assumptions&) {
  return expression;
}

Expression expand_all(const Expression& expression) { return expression; }

Expression expand_all(const Expression& expression, const Assumptions&) {
  return expression;
}

// TODO(Algebra Engine): distribuir produtos sobre somas e elevar potencias de
// expoente inteiro positivo a produto de fatores (Implementar em forma canonica
// expandida, reaproveitando a camada de polinomios).

}  // namespace symmath
