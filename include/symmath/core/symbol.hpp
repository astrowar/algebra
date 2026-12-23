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
// is_constant / is_rational / is_operator removidos: zero chamadores (código morto,
// audit de cobertura gcov — o tipo do nó é consultado direto via Expression::type()).

/// Identidade do símbolo; AUSÊNCIA tipada: qualquer outro tipo (inclusive Constant)
/// devolve `Identifier()` vazio — nunca um texto inventado.
/// Ex.: `symbol_of(symbol("x")).text() == "x"`; `symbol_of(rational(1,2)).empty()` é true.
SYMMATH_API Identifier symbol_of(const Expression& expression);  // Identifier vazio se nao for simbolo

}  // namespace symmath
