// Literal: par de inteiros arbitrários normalizado (D7, opção B). A normalização acontece uma só
// vez, na construção; depois o valor é imutável e comparável sem trabalho extra.
#include "symmath/core/literal.hpp"
#include "symmath/core/trap.hpp"

#include <ostream>
#include <stdexcept>

namespace symmath {

Literal::Literal(const Integer& numerator) : numerator_(numerator), denominator_{1} {}

Literal::Literal(const Integer& numerator, const Integer& denominator) {
  if (denominator.is_zero()) reject("Literal: denominador zero");

  // Sinal vive no numerador: -3/2 e 3/-2 são o MESMO número e precisam ser iguais.
  Integer normalized = denominator.is_negative() ? -numerator : numerator;
  Integer magnitude_d = denominator.abs();

  const Integer divisor = gcd(normalized.abs(), magnitude_d);
  if (!divisor.is_zero()) {
    normalized = normalized / divisor;
    magnitude_d = magnitude_d / divisor;
  }
  if (normalized.is_zero()) magnitude_d = Integer{1};   // zero é sempre 0/1

  numerator_ = normalized;
  denominator_ = magnitude_d;
}

Literal::Literal(long long value) : numerator_{Integer{value}}, denominator_{1} {}

Literal::Literal(long long numerator, long long denominator)
    : Literal{Integer{numerator}, Integer{denominator}} {}

Integer igcd(const Integer& a, const Integer& b) { return gcd(a, b); }

std::ostream& operator<<(std::ostream& os, const Literal& value) {
  if (value.is_integer()) return os << value.numerator();
  return os << value.numerator() << "/" << value.denominator();
}

}  // namespace symmath