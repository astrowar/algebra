// Simbolos e sua identidade — ESQUELETO (API puramente funcional, sem strings na
// semantica). Um simbolo e um Identifier atomico: "xy" e x*y sao valores distintos.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"

namespace symmath {

SYMMATH_API bool is_symbol(const Expression& expression);
SYMMATH_API bool is_constant(const Expression& expression);
SYMMATH_API bool is_rational(const Expression& expression);
SYMMATH_API bool is_operator(const Expression& expression);  // Add / Mul / Pow

SYMMATH_API Identifier symbol_of(const Expression& expression);  // Identifier vazio se nao for simbolo

}  // namespace symmath
