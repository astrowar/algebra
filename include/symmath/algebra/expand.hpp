// Expansao algebrica — ESQUELETO (Expand / ExpandAll).
#pragma once

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

// Expansao algébrica controlada (nivel superior apenas).
Expression expand(const Expression& expression);
Expression expand(const Expression& expression, const Assumptions& assumptions);

// Expande tambem as subexpressoes internas.
Expression expand_all(const Expression& expression);
Expression expand_all(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
