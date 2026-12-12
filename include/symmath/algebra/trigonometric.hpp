// Transformacoes trigonometricas e de potencias — ESQUELETO.
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

SYMMATH_API Expression trig_expand(const Expression& expression);
SYMMATH_API Expression trig_factor(const Expression& expression);
SYMMATH_API Expression trig_reduce(const Expression& expression);

SYMMATH_API Expression trig_to_exp(const Expression& expression);
SYMMATH_API Expression exp_to_trig(const Expression& expression);

SYMMATH_API Expression function_expand(const Expression& expression);

// power_expand exige hipoteses adequadas ou allow_conditional explicito:
// (x*y)^p -> x^p * y^p nao vale em todo dominio.
SYMMATH_API Expression power_expand(const Expression& expression, const Assumptions& assumptions);
SYMMATH_API Expression power_expand(const Expression& expression, bool allow_conditional = false);

}  // namespace symmath
