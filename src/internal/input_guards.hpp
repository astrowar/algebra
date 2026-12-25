// input_guards.hpp — ponto único de leitura/validação de entradas da lib.
//
// Antes, o idiom `try_rational() → is_integer() → fits_long_long() → to_long_long()`
// estava copiado em 20+ sítios (calculus, solver, numeric, linalg), cada um com sua
// variante de guarda — a mesma classe de divergência que a UI tinha com strtol/try_rational.
// Estes helpers são a ÚNICA fonte da leitura: chamadores que precisam de inteiro-literal
// usam int_literal; quem precisa de Rational qualquer usa try_rational() direto.
//
// Contratos:
//   * int_literal devolve nullopt (nunca trunca nem lança) quando a expressão não é um
//     Rational inteiro que caiba em long long;
//   * int_literal_in_range devolve nullopt fora de [lo, hi] (hi < lo = sem teto);
//   * require_* rejeitam via trap com a mensagem do chamador (primeiro erro vence).
#pragma once

#include <optional>

#include "symmath/core/expression.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

/**
 * @details Lê um literal racional inteiro que caiba em long long.
 * @return Valor inteiro, ou std::nullopt quando a expressão não é um inteiro cabível em long long.
 */
std::optional<long long> int_literal(const Expression& expression);

/**
 * @details Lê um literal inteiro dentro de um intervalo.
 * @param lo Limite inferior.
 * @param hi Limite superior; quando hi < lo, não há teto.
 * @return Valor inteiro dentro de [lo, hi], ou std::nullopt fora dele ou sem literal inteiro.
 */
std::optional<long long> int_literal_in_range(const Expression& expression,
                                                     long long lo, long long hi);

/**
 * @details Rejeita uma expressão nula pela mensagem do chamador.
 * @param what Mensagem de recusa.
 */
void require_non_null(const Expression& expression, const char* what);

/**
 * @details Rejeita uma expressão que não seja um símbolo pela mensagem do chamador.
 * @param what Mensagem de recusa.
 */
void require_symbol(const Expression& expression, const char* what);

}  // namespace symmath
