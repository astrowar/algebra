// Simbolos e sua identidade — ESQUELETO (API puramente funcional, sem strings na
// semantica). Um simbolo e um Identifier atomico: "xy" e x*y sao valores distintos.
#pragma once

#include <string_view>

#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"

namespace symmath {

bool is_symbol(const Expression& expression);
bool is_constant(const Expression& expression);
bool is_rational(const Expression& expression);
bool is_operator(const Expression& expression);  // Add / Mul / Pow

Identifier symbol_of(const Expression& expression);  // Identifier vazio se nao for simbolo

}  // namespace symmath
