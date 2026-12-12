// Constantes matematicas — ESQUELETO. Identidade tipada, sem valor numerico:
// pi/e/i sao simbolos constantes cuja avaliacao pertence ao Numeric module.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/expression.hpp"

namespace symmath {

SYMMATH_API inline Expression pi() { return constant("pi"); }
SYMMATH_API inline Expression euler() { return constant("e"); }
SYMMATH_API inline Expression imaginary_unit() { return constant("i"); }

SYMMATH_API bool is_constant_named(const Expression& expression, std::string_view name);

}  // namespace symmath
