// ESQUELETO: Together / Apart / Cancel ainda nao manipulam expressoes racionais.
#include "symmath/algebra/rational.hpp"

namespace symmath {

Expression together(const Expression& expression) { return expression; }

Expression apart(const Expression& expression) { return expression; }

Expression apart(const Expression& expression, const Expression&) { return expression; }

Expression cancel(const Expression& expression) { return expression; }

GuardedExpression cancel_with_domain(const Expression& expression) {
  // TODO(Algebra Engine): registrar as restricoes reais do denominador original
  // (ex.: x != 1 em (x^2 - 1)/(x - 1)) e devolve-las junto da forma simplificada.
  GuardedExpression guarded{cancel(expression), Assumptions()};
  return guarded;
}

std::vector<DomainRestriction> domain_restrictions(const Expression&) { return {}; }

// TODO(Algebra Engine): denominador comum via mcm dos denominadores; fracoes
// parciais pela decomposicao dos fatores do denominador; cancelamento por mdc. O
// cancelamento deve registrar restricoes de dominio para que a forma simplificada
// nao ganhe validade nova.

}  // namespace symmath
