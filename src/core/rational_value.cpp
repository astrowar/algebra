// Rational: par de inteiros arbitrários normalizado (D7, opção B). A normalização acontece uma só
// vez, na construção; depois o valor é imutável e comparável sem trabalho extra.
#include "symmath/core/rational_value.hpp"
#include "symmath/core/trap.hpp"

#include <ostream>
#include <stdexcept>

namespace symmath {

// [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho.
Rational::~Rational() = default;
Rational::Rational(const Rational&) = default;
Rational::Rational(Rational&&) = default;
Rational& Rational::operator=(const Rational&) = default;
Rational& Rational::operator=(Rational&&) = default;

Rational::Rational(const Integer& numerator) : numerator_(numerator), denominator_{1} {}

Rational::Rational(const Integer& numerator, const Integer& denominator) {
  if (denominator.is_zero()) reject("Rational: denominador zero");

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

Rational::Rational(long long value) : numerator_{Integer{value}}, denominator_{1} {}

Rational::Rational(long long numerator, long long denominator)
    : Rational{Integer{numerator}, Integer{denominator}} {}

Integer igcd(const Integer& a, const Integer& b) { return gcd(a, b); }

#ifndef SYMMATH_NO_IO
std::ostream& operator<<(std::ostream& os, const Rational& value) {
  if (value.is_integer()) return os << value.numerator();
  return os << value.numerator() << "/" << value.denominator();
}

#endif  // SYMMATH_NO_IO

}  // namespace symmath
