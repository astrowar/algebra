// ESQUELETO: transformacoes trigonometricas e de potencias.
#include "symmath/algebra/trigonometric.hpp"

namespace symmath {

Expression trig_expand(const Expression& expression) { return expression; }

Expression trig_factor(const Expression& expression) { return expression; }

Expression trig_reduce(const Expression& expression) { return expression; }

Expression trig_to_exp(const Expression& expression) { return expression; }

Expression exp_to_trig(const Expression& expression) { return expression; }

Expression function_expand(const Expression& expression) { return expression; }

// Sem hipoteses explicitas a transformacao de potencias permanece formal; sem
// allow_conditional ela e rejeitada (retorna a entrada) ate haver inferencia.
Expression power_expand(const Expression& expression, const Assumptions&) {
  return expression;
}

Expression power_expand(const Expression& expression, bool allow_conditional) {
  if (!allow_conditional) return expression;
  // TODO(Algebra Engine): exigir positive(x) && positive(y) ou expoente inteiro.
  return expression;
}

// TODO(Algebra Engine): sin(a+b), cos(a+b), tan(a+b); reducao de angulos
// multiplas via sen^2 + cos^2 = 1; conversoes de Euler nos dois sentidos.

}  // namespace symmath
