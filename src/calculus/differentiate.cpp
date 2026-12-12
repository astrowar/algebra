// ESQUELETO: derivacao ainda nao existe.
#include "symmath/calculus/differentiate.hpp"

namespace symmath {

Expression differentiate(const Expression& expression, const Expression&) { return expression; }

Expression differentiate(const Expression& expression, const Expression&, const Assumptions&) {
  return expression;
}

Expression differentiate(const Expression& expression, const Expression&, long long order) {
  return order <= 0 ? expression : Expression();
}

// TODO(Algebra Engine): regras de derivacao formal sobre a AST (soma, produto, cadeia,
// potencias de expoente racional) usando a forma canonica de polinomio como base.

}  // namespace symmath
