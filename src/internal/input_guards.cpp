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




}  // namespace symmath
