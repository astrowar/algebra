// input_guards.cpp — definições extraídas do header correspondente
// (corpos inline movidos para .cpp; o header guarda só declarações).
#include "internal/input_guards.hpp"
#include <optional>
#include "symmath/core/expression.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

/**
 * @details Lê um literal racional inteiro que caiba em long long.
 * @return Valor inteiro, ou std::nullopt quando a expressão não é um inteiro cabível em long long.
 */
std::optional<long long> int_literal(const Expression& expression) {
  const auto value = expression.try_rational();
  if (!value || !value->is_integer() || !value->numerator().fits_long_long()) {
    return std::nullopt;
  }
  return value->numerator().to_long_long();
}

/**
 * @details Lê um literal inteiro dentro de um intervalo.
 * @param lo Limite inferior.
 * @param hi Limite superior; quando hi < lo, não há teto.
 * @return Valor inteiro dentro de [lo, hi], ou std::nullopt fora dele ou sem literal inteiro.
 */
std::optional<long long> int_literal_in_range(const Expression& expression,
                                                     long long lo, long long hi) {
  const auto value = int_literal(expression);
  if (!value || *value < lo || (hi >= lo && *value > hi)) {
    return std::nullopt;
  }
  return value;
}

/**
 * @details Rejeita uma expressão nula pela mensagem do chamador.
 * @param what Mensagem de recusa.
 */
void require_non_null(const Expression& expression, const char* what) {
  if (expression.is_null()) reject(what);
}

/**
 * @details Rejeita uma expressão que não seja um símbolo pela mensagem do chamador.
 * @param what Mensagem de recusa.
 */
void require_symbol(const Expression& expression, const char* what) {
  if (expression.type() != identity_of(AtomicNodeType::Symbol)) reject(what);
}

}  // namespace symmath
