// Transformacoes trigonometricas e de potencias — ESQUELETO.
#pragma once

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

Expression trig_expand(const Expression& expression);
Expression trig_factor(const Expression& expression);
Expression trig_reduce(const Expression& expression);

Expression trig_to_exp(const Expression& expression);
Expression exp_to_trig(const Expression& expression);

Expression function_expand(const Expression& expression);

// power_expand exige hipoteses adequadas ou allow_conditional explicito:
// (x*y)^p -> x^p * y^p nao vale em todo dominio.
Expression power_expand(const Expression& expression, const Assumptions& assumptions);
Expression power_expand(const Expression& expression, bool allow_conditional = false);

}  // namespace symmath
