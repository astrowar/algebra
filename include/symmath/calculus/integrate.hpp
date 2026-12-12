// Integracao — ESQUELETO (superficie de Integrate do tutorial Calculus).
//
// Duas diferencas semanticas relevantes para o Algebra Engine:
//   * a integral indeterminada carrega uma constante livre (+C), que nao eh um Numero;
//   * a integral definida depende de dominio e de continuidade — as condicoes viajam
//     no resultado, no espirito de GuardedExpression.
#pragma once

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

struct IntegralResult {
  Expression expression;               // forma encontrada (vazia se nao resolvida)
  bool has_free_constant = false;      // true na integral indeterminada
  Assumptions conditions;              // dominios/continuidade exigidos
  bool resolved = false;               // false enquanto for stub
};

// Integral indeterminada: Integrate[f, x].
IntegralResult integrate(const Expression& expression, const Expression& variable);

// Integral definida: Integrate[f, {x, a, b}].
IntegralResult integrate_definite(const Expression& expression, const Expression& variable,
                                  const Expression& from, const Expression& to);

}  // namespace symmath
