// Expandir expressoes complexas, assumindo variaveis reais quando solicitado.
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

SYMMATH_API Expression complex_expand(const Expression& expression);
SYMMATH_API Expression complex_expand(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
