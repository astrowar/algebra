// Implementação da borda textual única. Ver internal/text.hpp para o porquê de centralizar aqui.
#include "internal/text.hpp"

#include <cmath>

// A conversão de float do libc só entra quando o build autoriza: ela puxa __gdtoa e a família
// __pformat_emit_* (~10 KB medidos), peso que um visor de calculadora não tem como pagar. Com
// SYMMATH_NO_LIBC_FLOAT desligado, valores fora do intervalo coberto por aritmética inteira devolvem
// false — e quem chama reporta ausência em vez de imprimir número inventado.
#ifndef SYMMATH_NO_LIBC_FLOAT
#  include <cstdio>
#endif

#include "symmath/core/integer.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace text {

void Buffer::integer(long long value) {
  if (value == 0) {
    out_.push_back('0');
    return;
  }
  const bool negative = value < 0;
  // Magnitude em unsigned: negar o inteiro mais negativo representável seria overflow silencioso.
  unsigned long long magnitude =
      negative ? ~static_cast<unsigned long long>(value) + 1ull : static_cast<unsigned long long>(value);
  char digits[24];
  std::size_t count = 0;
  while (magnitude != 0 && count < sizeof(digits)) {
    digits[count++] = static_cast<char>('0' + (magnitude % 10u));
    magnitude /= 10u;
  }
  if (negative) out_.push_back('-');
  for (std::size_t index = count; index > 0; --index) out_.push_back(digits[index - 1]);
}

void Buffer::integer(const Integer& value) {
  // Integer já sabe se escrever em decimal sem fluxo: reaproveitar evita uma segunda regra de
  // formatação para inteiros arbitrários (D7).
  out_.append(value.to_decimal());
}

void Buffer::rational(const Rational& value) {
  if (value.is_integer()) {
    integer(value.numerator());
    return;
  }
  integer(value.numerator());
  character('/');
  integer(value.denominator());
}

namespace {

// Formatação decimal sem facility de ponto flutuante do libc.
//
// Por quê: "%.*f" puxa __gdtoa e a família __pformat_emit_* para o firmware — sozinho isso pesa mais
// que metade da biblioteca (medido no binário: gdtoa ~5,5 KB + emit_float/xfloat ~4 KB). Um visor de
// calculadora imprime poucas casas de números pequenos; vale escrever os dígitos na mão.
//
// Limites honestos: o caminho exato cobre magnitude até 1e18 com até 18 casas (onde um unsigned long
// long basta). Fora disso devolve ao snprintf de reserva, que continua existindo ISOLADO nesta função.
bool within_exact_range(double value) { return value >= -1e18 && value <= 1e18; }

}  // namespace

bool format_fixed(double value, unsigned decimals, std::string& out) {
  if (std::isnan(value)) {
    out = "nan";
    return true;
  }
  if (std::isinf(value)) {
    out = value > 0 ? "inf" : "-inf";
    return true;
  }
  if (decimals > 18 || !within_exact_range(value)) {
#ifndef SYMMATH_NO_LIBC_FLOAT
    // Reserva documentada: fora do intervalo coberto por aritmética inteira, o libc entra aqui — e só aqui.
    char buffer[64];
    const int written = std::snprintf(buffer, sizeof(buffer), "%.*f", static_cast<int>(decimals), value);
    if (written <= 0 || static_cast<std::size_t>(written) >= sizeof(buffer)) return false;
    out.assign(buffer, static_cast<std::size_t>(written));
    return true;
#else
    return false;   // sem facility de float no build: melhor "não sei" do que dígito errado
#endif
  }

  // Potências de 10 tabeladas: evita pow() (outra dependência de float) e mantém o arredondamento em
  // um único sítio. Arredonda em meio-para-cima, que é o comportamento esperado do visor.
  static constexpr unsigned long long kScale[19] = {
      1ull, 10ull, 100ull, 1000ull, 10000ull, 100000ull, 1000000ull, 10000000ull, 100000000ull,
      1000000000ull, 10000000000ull, 100000000000ull, 1000000000000ull, 10000000000000ull,
      100000000000000ull, 1000000000000000ull, 10000000000000000ull, 100000000000000000ull,
      1000000000000000000ull};

  const bool negative = value < 0;
  const double magnitude = negative ? -value : value;
  unsigned long long total =
      static_cast<unsigned long long>(magnitude * static_cast<double>(kScale[decimals]) + 0.5);

  Buffer scratch;
  if (negative) out.push_back('-');
  scratch.integer(total / kScale[decimals]);
  out.append(scratch.str());
  if (decimals == 0) return true;

  out.push_back('.');
  unsigned long long rest = total % kScale[decimals];
  unsigned long long divisor = kScale[decimals - 1];
  while (divisor != 0) {
    out.push_back(static_cast<char>('0' + static_cast<int>(rest / divisor)));
    rest %= divisor;
    divisor /= 10ull;
  }
  return true;
}

void Buffer::fixed(double value, unsigned decimals) {
  std::string rendered;
  if (!format_fixed(value, decimals, rendered)) {
    out_.append("?");   // marcavisível: melhor "?" do que um número truncado parecendo válido
    return;
  }
  out_.append(rendered);
}

std::size_t decimal_length(unsigned long long value) noexcept {
  std::size_t length = 1;
  while (value >= 10ull) {
    value /= 10ull;
    ++length;
  }
  return length;
}

std::size_t write_unsigned(char* buffer, std::size_t capacity, unsigned long long value) noexcept {
  if (buffer == nullptr || capacity == 0) return 0;
  const std::size_t needed = decimal_length(value);
  if (capacity < needed) return 0;   // quem chama confere antes; nada de truncar em silêncio
  std::size_t index = needed;
  do {
    buffer[--index] = static_cast<char>('0' + static_cast<int>(value % 10ull));
    value /= 10ull;
  } while (value != 0 && index > 0);
  return needed;
}

}  // namespace text
}  // namespace symmath
