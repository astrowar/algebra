// Simbolos e sua identidade — ESQUELETO (API puramente funcional, sem strings na
// semantica). Um simbolo e um Identifier atomico: "xy" e x*y sao valores distintos.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"

namespace symmath {

/// True quando o nó é Symbol (identidade de usuário/gerador).
/// Predicado puro: expressão nula ou outra espécie => false.
SYMMATH_API bool is_symbol(const Expression& expression);
/// True para Constant (pi/e/i): identidade SEM valor numérico até o caminho numérico opt-in.
SYMMATH_API bool is_constant(const Expression& expression);
/// True para Rational (inclui Inteiros — denominator == 1).
SYMMATH_API bool is_rational(const Expression& expression);
/// True para os operadores estruturais binários/uniários Add / Mul / Pow.
SYMMATH_API bool is_operator(const Expression& expression);  // Add / Mul / Pow

/// Identidade do símbolo; AUSÊNCIA tipada: qualquer outro tipo (inclusive Constant)
/// devolve `Identifier()` vazio — nunca um texto inventado.
/// Ex.: `symbol_of(symbol("x")).text() == "x"`; `symbol_of(rational(1,2)).empty()` é true.
SYMMATH_API Identifier symbol_of(const Expression& expression);  // Identifier vazio se nao for simbolo

}  // namespace symmath
