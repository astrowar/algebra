// Implementação da borda textual única. Ver internal/text.hpp para o porquê de centralizar aqui.
#include "internal/text.hpp"

#include <cmath>

// PROFILE POLICY (docs/size_ledger.md §13, "PROFILE POLICY: decimal digit publication"):
// the library publishes NO decimal digits through the libc in ANY profile. Publishing decimal digits for
// presentation belongs to the FRONTEND; the library keeps only the diagnostic minimum: true digits inside
// the reach of integer arithmetic and honest absence outside it. Two reasons: "%.*f" drags __gdtoa and
// the __pformat_emit_* family into the image (~10 KB measured), and its presence created behaviour that
// branched per build profile — the same value received digits on host and absence on flash. With the
// fallback removed, observable behaviour is identical in both profiles.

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

// Decimal formatting WITHOUT a libc floating-point facility (PROFILE POLICY, see the file header).
//
// Why no "%.*f": it drags __gdtoa and the __pformat_emit_* family into the image — alone they weigh more
// than half of the library (measured in the binary: gdtoa ≈5.5 KB + emit_float/xfloat ≈4 KB). A
// calculator display prints a few decimals of small numbers; writing the digits by hand is cheaper.
//
// Honest limits (SHC-186 re-measured): the exact path multiplies |x|·10^d+0.5 in u64, so it covers only
// |x| ≤ floor((2^64−1)/10^d) — for d=6 that is ≈1.84e13; for d=18 that is |x| < 19. Above the REAL
// ceiling (not the previously declared 1e18, which measured width without the scale factor) the library
// publishes NO digits at all: the historical snprintf fallback was removed so that every profile answers
// the same way. The caller reports the absence it receives — '?' in the buffer, the empty string from
// Numeric::to_string, or the named label '<numeric-fora-de-range>' on the dump face. Never a silent zero:
// the measured defect '~0.000000' for approximate(1e15) stays dead precisely because this module refuses
// to print what it cannot state truthfully.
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
  // Beyond the reach of truthful integer arithmetic: answer honestly instead of printing digits.
  if (decimals > 18 || !within_exact_range(value)) return false;

  // Potências de 10 tabeladas: evita pow() (outra dependência de float) e mantém o arredondamento em
  // um único sítio. Arredonda em meio-para-cima, que é o comportamento esperado do visor.
  static constexpr unsigned long long kScale[19] = {
      1ull, 10ull, 100ull, 1000ull, 10000ull, 100000ull, 1000000ull, 10000000ull, 100000000ull,
      1000000000ull, 10000000000ull, 100000000000ull, 1000000000000ull, 10000000000000ull,
      100000000000000ull, 1000000000000000ull, 10000000000000000ull, 100000000000000000ull,
      1000000000000000000ull};

  const bool negative = value < 0;
  const double magnitude = negative ? -value : value;
  // SCALE GUARD [SHC-186]: before narrowing into u64, require that |x|·10^d+0.5 fits in u64; otherwise
  // the integer part would COLLAPSE-A-ZERO-SILENTLY (measured in c36: approximate(1e15) → '~0.000000';
  // d=6 ceiling floor((2^64−1)/10^6)=18446744073709 OK, +2 ulp printed '0.000000'; d=18 lied for |x|≥19).
  // On trigger the honest absence channel takes over; the '~' marker survives untouched here because the
  // caller puts it ON TOP of whatever this layer produces.
  constexpr double kU64UpperExclusive = 18446744073709551616.0;   // 2^64 as double (exact boundary)
  if (magnitude * static_cast<double>(kScale[decimals]) + 0.5 >= kU64UpperExclusive) return false;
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

// --- métodos extraídos do header (declarações ficam no .hpp) ---
namespace text {

void Buffer::view(std::string_view value) { out_.append(value.data(), value.size()); }

void Buffer::character(char value) { out_.push_back(value); }

const std::string& Buffer::str() const { return out_; }

std::string Buffer::take() { return std::move(out_); }

std::size_t Buffer::size() const { return out_.size(); }

}  // namespace text
}  // namespace symmath
