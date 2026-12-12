// Literal: par de inteiros normalizado. Sem aritmetica neste estagio.
#include "symmath/core/literal.hpp"

#include <ostream>

namespace symmath {

long long igcd(long long a, long long b) {
  if (a < 0) a = -a;
  if (b < 0) b = -b;
  while (b != 0) {
    long long rest = a % b;
    a = b;
    b = rest;
  }
  return a == 0 ? 1 : a;
}

Literal::Literal(long long numerator) : numerator_(numerator), denominator_(1) {}

Literal::Literal(long long numerator, long long denominator) {
  if (denominator == 0) throw std::domain_error("Literal: denominador zero");
  if (denominator < 0) {
    numerator = -numerator;
    denominator = -denominator;
  }
  const long long divisor = igcd(numerator, denominator);
  numerator_ = numerator / divisor;
  denominator_ = denominator / divisor;
}

std::ostream& operator<<(std::ostream& os, const Literal& value) {
  if (value.is_integer()) return os << value.numerator();
  return os << value.numerator() << "/" << value.denominator();
}

}  // namespace symmath
