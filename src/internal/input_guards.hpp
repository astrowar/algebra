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

inline std::optional<long long> int_literal(const Expression& expression) {
  const auto value = expression.try_rational();
  if (!value || !value->is_integer() || !value->numerator().fits_long_long()) {
    return std::nullopt;
  }
  return value->numerator().to_long_long();
}

inline std::optional<long long> int_literal_in_range(const Expression& expression,
                                                     long long lo, long long hi) {
  const auto value = int_literal(expression);
  if (!value || *value < lo || (hi >= lo && *value > hi)) {
    return std::nullopt;
  }
  return value;
}

inline void require_non_null(const Expression& expression, const char* what) {
  if (expression.is_null()) reject(what);
}

inline void require_symbol(const Expression& expression, const char* what) {
  if (expression.type() != NodeType::Symbol) reject(what);
}

}  // namespace symmath
