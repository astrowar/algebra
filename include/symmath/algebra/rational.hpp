// Expressoes racionais — ESQUELETO (Together, Cancel, Apart).
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

SYMMATH_API Expression together(const Expression& expression);

SYMMATH_API Expression apart(const Expression& expression);
SYMMATH_API Expression apart(const Expression& expression, const Expression& variable);

// Cancela fatores comuns; a restricao de dominio original deve ser preservada.
SYMMATH_API Expression cancel(const Expression& expression);

// Restricoes de dominio registradas durante a manipulacao racional (ex.: x != 1).
struct DomainRestriction {
  Expression condition;
};

// Expressao junto das condicoes sob as quais ela vale. Existe porque uma forma
// simplificada pode ser definida em mais pontos que a original:
//   cancel((x^2-1)/(x-1)) == x + 1, sob a condicao x != 1.
// Mantem dominio e valor juntos, para que o consumidor nao possa descartar um sem o outro.
struct GuardedExpression {
  Expression expression;
  Assumptions conditions;
};

// Variante de cancel que devolve a forma e suas restricoes de dominio.
SYMMATH_API GuardedExpression cancel_with_domain(const Expression& expression);

SYMMATH_API std::vector<DomainRestriction> domain_restrictions(const Expression& original);

}  // namespace symmath
