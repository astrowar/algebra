// Simbolos e sua identidade — ESQUELETO (API puramente funcional, sem strings na
// semantica). Um simbolo e um Identifier atomico: "xy" e x*y sao valores distintos.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression&
#include "symmath/core/identifier.hpp"

namespace symmath {

/**
 * @details Testa se a expressão é um nó Symbol.
 * @param expression Expressão examinada.
 * @return true apenas para nós Symbol não nulos.
 */
SYMMATH_API bool is_symbol(const Expression& expression);
// is_constant / is_rational / is_operator removidos: zero chamadores (código morto,
// audit de cobertura gcov — o tipo do nó é consultado direto via Expression::type()).

/**
 * @details Retorna a identidade do símbolo.
 * @param expression Expressão examinada.
 * @return Identidade quando é Symbol; Identifier() vazio para qualquer outro tipo.
 */
SYMMATH_API Identifier symbol_of(const Expression& expression);

}  // namespace symmath
