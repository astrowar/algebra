// Literal: par de inteiros normalizado, sem aritmetica e sem comportamento silencioso.
#include "symmath/core/literal.hpp"

#include <climits>
#include <cstdint>
#include <ostream>
#include <stdexcept>

namespace symmath {

namespace {

constexpr unsigned long long kMaxMagnitude = 9223372036854775807ull;   // LLONG_MAX

// |v| como grandeza sem sinal: evita a negacao com overflow em LLONG_MIN.
unsigned long long magnitude_of(long long value) {
  return value < 0 ? static_cast<unsigned long long>(-(value + 1)) + 1ull
                   : static_cast<unsigned long long>(value);
}

// MDC em magnitudes sem sinal — nunca usa longa com sinal, logo nao transborda.
unsigned long long gcd_magnitude(unsigned long long a, unsigned long long b) {
  while (b != 0ull) {
    const unsigned long long rest = a % b;
    a = b;
    b = rest;
  }
  return a == 0ull ? 1ull : a;
}

long long signed_from_magnitude(unsigned long long magnitude, bool negative) {
  if (magnitude == 0ull) return 0;
  if (!negative) {
    if (magnitude > kMaxMagnitude) throw std::overflow_error("Literal: valor fora do intervalo");
    return static_cast<long long>(magnitude);
  }
  // -(2^63) eh exatamente LLONG_MIN e precisa ser aceito.
  if (magnitude > kMaxMagnitude) {
    if (magnitude == kMaxMagnitude + 1ull) return LLONG_MIN;
    throw std::overflow_error("Literal: valor fora do intervalo");
  }
  return -static_cast<long long>(magnitude);
}

}  // namespace

long long igcd(long long a, long long b) {
  const unsigned long long result = gcd_magnitude(magnitude_of(a), magnitude_of(b));
  return result > kMaxMagnitude ? LLONG_MAX : static_cast<long long>(result);
}

Literal::Literal(long long numerator) : numerator_(numerator), denominator_(1) {}

Literal::Literal(long long numerator, long long denominator) {
  if (denominator == 0) throw std::domain_error("Literal: denominador zero");

  const bool negative_sign = (numerator < 0) != (denominator < 0);
  const unsigned long long magnitude_n = magnitude_of(numerator);
  const unsigned long long magnitude_d = magnitude_of(denominator);

  const unsigned long long divisor = gcd_magnitude(magnitude_n, magnitude_d);
  const unsigned long long reduced_n = magnitude_n / divisor;
  const unsigned long long reduced_d = magnitude_d / divisor;

  numerator_ = signed_from_magnitude(reduced_n, negative_sign);
  denominator_ = signed_from_magnitude(reduced_d, false);
  if (numerator_ == 0) denominator_ = 1;
}

int Literal::compare_scaled(const Literal& left, const Literal& right) {
#if defined(__SIZEOF_INT128__)
  // __int128 é extensão não-ISO: silencia -Wpedantic localmente em vez de rebaixar o
  // aviso global (que esconderia diagnosticos reais).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#endif
  const __int128 a = static_cast<__int128>(left.numerator_) * right.denominator_;
  const __int128 b = static_cast<__int128>(right.numerator_) * left.denominator_;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
  return a < b ? -1 : (a == b ? 0 : 1);
#else
  // Sem 128 bits disponiveis a comparacao cruzada pode transbordar; o contrato passa a
  // exigir cuidado do chamador ate D7 (inteiros arbitrarios) eliminar o caso.
  return (left.numerator_ * right.denominator_) < (right.numerator_ * left.denominator_) ? -1 : 0;
#endif
}

std::ostream& operator<<(std::ostream& os, const Literal& value) {
  if (value.is_integer()) return os << value.numerator();
  return os << value.numerator() << "/" << value.denominator();
}

}  // namespace symmath
