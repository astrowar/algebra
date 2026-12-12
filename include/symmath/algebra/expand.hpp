// Expansao algebrica — ESQUELETO (Expand / ExpandAll).
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

// Expansao algébrica controlada (nivel superior apenas).
SYMMATH_API Expression expand(const Expression& expression);
SYMMATH_API Expression expand(const Expression& expression, const Assumptions& assumptions);

// Expande tambem as subexpressoes internas.
SYMMATH_API Expression expand_all(const Expression& expression);
SYMMATH_API Expression expand_all(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
