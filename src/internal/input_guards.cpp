// input_guards.cpp — definições extraídas do header correspondente
// (corpos inline movidos para .cpp; o header guarda só declarações).
#include "internal/input_guards.hpp"
#include <optional>
#include "symmath/core/expression.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

std::optional<long long> int_literal(const Expression& expression) {
  const auto value = expression.try_rational();
  if (!value || !value->is_integer() || !value->numerator().fits_long_long()) {
    return std::nullopt;
  }
  return value->numerator().to_long_long();
}

std::optional<long long> int_literal_in_range(const Expression& expression,
                                                     long long lo, long long hi) {
  const auto value = int_literal(expression);
  if (!value || *value < lo || (hi >= lo && *value > hi)) {
    return std::nullopt;
  }
  return value;
}

void require_non_null(const Expression& expression, const char* what) {
  if (expression.is_null()) reject(what);
}

void require_symbol(const Expression& expression, const char* what) {
  if (expression.type() != NodeType::Symbol) reject(what);
}

}  // namespace symmath
