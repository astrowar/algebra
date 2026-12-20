// internal/literal.cpp — implementação de internal/literal.hpp (predicados estruturais).
#include "internal/literal.hpp"

namespace symmath::internal {

std::optional<long long> integer_value(const Expression& expr) {
  const auto rational = expr.try_rational();
  if (!rational || !rational->is_integer()) return std::nullopt;
  if (!rational->numerator().fits_long_long()) return std::nullopt;
  return rational->numerator().to_long_long();
}

bool is_integer_exponent(const Expression& expr) {
  const auto rational = expr.try_rational();
  return rational && rational->is_integer();
}

bool is_literal(const Expression& expr, long long value) {
  return integer_value(expr) == std::optional<long long>(value);
}

std::optional<long long> negative_integer_exponent(const Expression& expr) {
  if (expr.type() != NodeType::Pow) return std::nullopt;
  const auto args = expr.args();
  if (args.size() != 2) return std::nullopt;
  const auto value = integer_value(args[1]);
  if (!value || *value >= 0) return std::nullopt;
  return -(*value);
}

std::optional<long long> even_exponent_at_least_two(const Expression& expr) {
  if (expr.type() != NodeType::Pow) return std::nullopt;
  const auto args = expr.args();
  if (args.size() != 2) return std::nullopt;
  const auto value = integer_value(args[1]);
  if (!value || *value < 2 || *value % 2 != 0) return std::nullopt;
  return value;
}

}  // namespace symmath::internal
