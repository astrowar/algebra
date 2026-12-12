// Expandir expressoes complexas, assumindo variaveis reais quando solicitado.
#pragma once

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

Expression complex_expand(const Expression& expression);
Expression complex_expand(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
