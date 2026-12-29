// Constantes matematicas — ESQUELETO. Identidade tipada, sem valor numerico:
// pi/e/I sao simbolos constantes cuja avaliacao pertence ao Numeric module.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Retorna o nó Constant "pi".
 * @note Identidade tipada: o valor numérico pertence ao caminho numérico, não ao núcleo exato.
 */
SYMMATH_API inline Expression pi() { return constant("pi"); }
/**
 * @details Retorna o nó Constant "e", base do logaritmo natural.
 * @note Mesma disciplina de identidade tipada de pi().
 */
SYMMATH_API inline Expression euler() { return constant("e"); }
/**
 * @details Retorna o nó Constant "I", a unidade imaginária.
 * @note A aritmética fechada em Q(i) vive em algebra/complex.hpp.
 */
SYMMATH_API inline Expression imaginary_unit() { return constant("I"); }

/**
 * @details Testa se o nó é Constant com exatamente o nome textual informado.
 * @param expression Expressão examinada.
 * @param name Nome textual esperado.
 * @return true quando o nó é Constant com esse nome; false caso contrário.
 */
SYMMATH_API bool is_constant_named(const Expression& expression, std::string_view name);

}  // namespace symmath
