// Constantes matematicas — ESQUELETO. Identidade tipada, sem valor numerico:
// pi/e/i sao simbolos constantes cuja avaliacao pertence ao Numeric module.
#pragma once

#include <string_view>

#include "symmath/core/expression.hpp"

namespace symmath {

inline Expression pi() { return constant("pi"); }
inline Expression euler() { return constant("e"); }
inline Expression imaginary_unit() { return constant("i"); }

bool is_constant_named(const Expression& expression, std::string_view name);

}  // namespace symmath
