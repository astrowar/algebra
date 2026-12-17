// Implementação do inteiro arbitrário (D7, opção B).
//
// Tudo aqui é puro: nenhuma função altera seus operandos nem usa estado global. A aritmética de
// magnitude opera em 64 bits sobre palavras de 32 bits, o que nunca transborda — é a razão de a
// base ser 2^32 e não 2^16 (mais iterações) ou 2^64 (produto estouraria em 128).
#include "symmath/core/integer.hpp"
#include "symmath/core/trap.hpp"

#include <algorithm>
#include <ostream>
#include <stdexcept>
#include <string>

namespace symmath {

namespace {

constexpr std::uint64_t kLimbMask = 0xFFFF'FFFFu;
constexpr std::uint64_t kLimbBits = 32;                    // bits por palavra (sem sinal)

using Word = std::uint64_t;

void trim(std::vector<std::uint32_t>& magnitude) {
  while (!magnitude.empty() && magnitude.back() == 0u) magnitude.pop_back();
}

int compare_magnitude(const std::vector<std::uint32_t>& a, const std::vector<std::uint32_t>& b) {
  if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
  for (std::size_t i = a.size(); i-- > 0;) {          // do mais significativo ao menos
    if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
  }
  return 0;
}

std::vector<std::uint32_t> add_magnitude(const std::vector<std::uint32_t>& a,
                                         const std::vector<std::uint32_t>& b) {
  std::vector<std::uint32_t> result;
  result.resize(std::max(a.size(), b.size()) + 1, 0u);
  Word carry = 0;
  for (std::size_t i = 0; i < result.size(); ++i) {
    const Word sum = carry + (i < a.size() ? a[i] : 0u) + (i < b.size() ? b[i] : 0u);
    result.at(i) = static_cast<std::uint32_t>(sum & kLimbMask);
    carry = sum >> kLimbBits;
  }
  trim(result);
  return result;
}

// Pré-condição do chamador: |a| >= |b|. Empréstimo explícito de 0/1 por palavra.
std::vector<std::uint32_t> sub_magnitude(const std::vector<std::uint32_t>& a,
                                         const std::vector<std::uint32_t>& b) {
  std::vector<std::uint32_t> result = a;
  std::uint64_t borrow = 0;
  for (std::size_t i = 0; i < result.size(); ++i) {
    const std::uint64_t current = result[i];
    const std::uint64_t subtrahend = (i < b.size() ? b[i] : 0u) + borrow;
    if (current >= subtrahend) {
      result.at(i) = static_cast<std::uint32_t>(current - subtrahend);
      borrow = 0;
    } else {
      result[i] = static_cast<std::uint32_t>((current + (1ull << kLimbBits)) - subtrahend);
      borrow = 1;
    }
  }
  trim(result);
  return result;
}

std::vector<std::uint32_t> mul_magnitude(const std::vector<std::uint32_t>& a,
                                         const std::vector<std::uint32_t>& b) {
  if (a.empty() || b.empty()) return {};
  std::vector<Word> accumulators(a.size() + b.size(), 0u);
  for (std::size_t i = 0; i < a.size(); ++i) {
    Word carry = 0;
    for (std::size_t j = 0; j < b.size(); ++j) {
      const Word partial = accumulators[i + j] + static_cast<Word>(a[i]) * b[j] + carry;
      accumulators.at(i + j) = static_cast<std::uint32_t>(partial & kLimbMask);
      carry = partial >> kLimbBits;
    }
    std::size_t k = i + b.size();
    while (carry != 0u) {
      const Word total = accumulators[k] + carry;
      accumulators.at(k) = static_cast<std::uint32_t>(total & kLimbMask);
      carry = total >> kLimbBits;
      ++k;
    }
  }
  /* [PORT-Msvc / SEM TRUNCAMENTO-SILENCIOSO] Cada escrita nos ciclos acima guarda com máscara
   * kLimbMask, logo todo acumulador já cabe num limb — é o invariante que torna esta cópia precisa.
   * O compilador não o vê (C4244 sob /WX), então o invariante vira VERIFICAÇÃO em vez de confiação:
   * valor fora do limb é bug de aritmética, e bugs de aritmética falham alto em vez de publicarem um
   * número truncado. Medida antes: warning C4244 convertendo Word(uint64) para uint32 aqui. */
  std::vector<std::uint32_t> result(accumulators.size(), 0u);
  for (std::size_t i = 0; i < accumulators.size(); ++i) {
    const Word value = accumulators.at(i);
    if (value > kLimbMask) reject("integer/mul_magnitude: acumulador fora do invariante do limb");
    result.at(i) = static_cast<std::uint32_t>(value);
  }
  trim(result);
  return result;
}

}  // namespace

// [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho.
Integer::~Integer() = default;
Integer::Integer(const Integer&) = default;
Integer::Integer(Integer&&) = default;
Integer& Integer::operator=(const Integer&) = default;
Integer& Integer::operator=(Integer&&) = default;

Integer::Integer(long long value) {
  if (value == 0) return;
  negative_ = value < 0;
  // Magnitude sem sinal: -(value+1)+1 evita negar LLONG_MIN com overflow.
  unsigned long long remaining =
      value < 0 ? static_cast<unsigned long long>(-(value + 1)) + 1ull
                : static_cast<unsigned long long>(value);
  while (remaining != 0ull) {
    magnitude_.push_back(static_cast<std::uint32_t>(remaining & kLimbMask));
    remaining >>= kLimbBits;
  }
}

Integer::Integer(long long magnitude, bool negative) : Integer(magnitude) {
  if (magnitude < 0) reject("Integer: magnitude deve nao negativa");
  negative_ = negative && !is_zero();
}

Integer Integer::from_decimal(std::string_view digits) {
  if (digits.empty()) reject("Integer::from_decimal: entrada vazia");
  std::size_t position = 0;
  bool negative = false;
  if (digits.front() == '+' || digits.front() == '-') {
    negative = digits.front() == '-';
    position = 1;
  }
  if (position == digits.size())
    reject("Integer::from_decimal: apenas o sinal");

  Integer result;
  const Integer ten{10};
  for (; position < digits.size(); ++position) {
    const char digit = digits.at(position);
    if (digit < '0' || digit > '9')
      reject(std::string("Integer::from_decimal: digito invalido '") + digit + "'");
    result = result * ten + Integer(static_cast<long long>(digit - '0'));
  }
  return negative ? -result : result;
}

int Integer::sign() const { return is_zero() ? 0 : (negative_ ? -1 : 1); }

int Integer::bit_length() const {
  if (magnitude_.empty()) return 0;
  int bits = static_cast<int>((magnitude_.size() - 1) * kLimbBits);
  std::uint32_t rest = magnitude_.back();
  while (rest != 0u) {
    ++bits;
    rest >>= 1u;
  }
  return bits;
}

bool Integer::fits_long_long() const {
  if (magnitude_.empty()) return true;
  if (magnitude_.size() == 1) return true;
  if (magnitude_.size() != 2) return false;
  // Negativos admitem magnitude até 2^63 — é exatamente LLONG_MIN. Ignorar isso fazia o caso
  // mais óbvio do intervalo falhar ao contrário, e foi o teste que revelou.
  const std::uint64_t limit = negative_ ? 0x8000'0000'0000'0000ull : 0x7FFF'FFFF'FFFF'FFFFull;
  const std::uint64_t combined =
      (static_cast<std::uint64_t>(magnitude_[1]) << kLimbBits) | magnitude_[0];
  return combined <= limit;
}

long long Integer::to_long_long() const {
  if (!fits_long_long())
    reject_overflow("Integer: valor nao representavel em long long");
  unsigned long long magnitude = 0;
  for (std::size_t i = magnitude_.size(); i-- > 0;)
    magnitude = (magnitude << kLimbBits) | magnitude_.at(i);
  if (is_zero()) return 0;
  if (!negative_) return static_cast<long long>(magnitude);
  // -(2^63) é exatamente LLONG_MIN e continua sendo caso válido.
  return magnitude == 9223372036854775808ull ? (-9223372036854775807LL - 1)
                                             : -static_cast<long long>(magnitude);
}

int Integer::compare(const Integer& other) const {
  if (sign() != other.sign()) return sign() < other.sign() ? -1 : 1;
  const int order = compare_magnitude(magnitude_, other.magnitude_);
  if (order == 0) return 0;
  return negative_ ? -order : order;   // negativos invertem a ordem das magnitudes
}

int Integer::bit_at(int index) const {
  if (index < 0 || index >= bit_length()) return 0;
  const std::size_t limb = static_cast<std::size_t>(index) / kLimbBits;
  const std::uint32_t shift = static_cast<std::uint32_t>(index) % kLimbBits;
  return static_cast<int>((magnitude_.at(limb) >> shift) & 1u);
}

void Integer::set_bit(int index, bool value) {
  if (index < 0) reject("Integer::set_bit: indice negativo");
  const std::size_t needed = static_cast<std::size_t>(index) / kLimbBits + 1;
  magnitude_.resize(std::max(magnitude_.size(), needed), 0u);
  const std::size_t limb = static_cast<std::size_t>(index) / kLimbBits;
  const std::uint32_t shift = static_cast<std::uint32_t>(index) % kLimbBits;
  const std::uint32_t mask = 1u << shift;
  magnitude_.at(limb) = value ? (magnitude_.at(limb) | mask) : (magnitude_.at(limb) & ~mask);
  trim(magnitude_);
}

void Integer::shift_left_bits(int count) {
  if (count == 0) return;
  if (count < 0) reject("Integer::shift_left_bits: contagem negativa");
  const std::size_t whole_limbs = static_cast<std::size_t>(count) / kLimbBits;
  const std::uint32_t inner = static_cast<std::uint32_t>(count) % kLimbBits;
  std::vector<std::uint32_t> shifted(magnitude_.size() + whole_limbs + 1u, 0u);
  for (std::size_t i = 0; i < magnitude_.size(); ++i) shifted.at(i + whole_limbs) = magnitude_.at(i);
  if (inner != 0u) {
    for (std::size_t i = shifted.size(); i-- > 0;) {
      const Word combined = (static_cast<Word>(shifted.at(i)) << inner) |
                            (i > 0 ? static_cast<Word>(shifted.at(i - 1)) >> (kLimbBits - inner) : 0u);
      shifted.at(i) = static_cast<std::uint32_t>(combined & kLimbMask);
    }
  }
  trim(shifted);
  magnitude_ = shifted;
}

Integer Integer::operator-() const {
  Integer result = *this;
  if (!result.is_zero()) result.negative_ = !result.negative_;
  return result;
}

Integer Integer::operator+(const Integer& other) const {
  if (is_zero()) return other;
  if (other.is_zero()) return *this;
  Integer result;
  if (negative_ == other.negative_) {
    result.magnitude_ = add_magnitude(magnitude_, other.magnitude_);
    result.negative_ = negative_;
  } else {
    const int order = compare_magnitude(magnitude_, other.magnitude_);
    if (order == 0) return Integer{};                 // x + (-x) == 0
    if (order > 0) {
      result.magnitude_ = sub_magnitude(magnitude_, other.magnitude_);
      result.negative_ = negative_;
    } else {
      result.magnitude_ = sub_magnitude(other.magnitude_, magnitude_);
      result.negative_ = other.negative_;
    }
  }
  trim(result.magnitude_);
  if (result.magnitude_.empty()) result.negative_ = false;
  return result;
}

Integer Integer::operator*(const Integer& other) const {
  Integer result;
  if (is_zero() || other.is_zero()) return result;
  result.magnitude_ = mul_magnitude(magnitude_, other.magnitude_);
  result.negative_ = negative_ != other.negative_;
  return result;
}

IntegerDivision Integer::divmod(const Integer& divisor) const {
  if (divisor.is_zero()) reject("Integer::divmod: divisao por zero");

  const Integer absolute = abs();
  const Integer divisor_absolute = divisor.abs();
  if (absolute.compare(divisor_absolute) < 0) return IntegerDivision{Integer{}, *this};

  // Divisão longa binária restaurada: desce bit a bit de |dividendo|, deslocando o resto e
  // subtraindo quando couber. Usa apenas operações puras definidas acima.
  Integer quotient;
  Integer remainder;
  for (int bit = absolute.bit_length() - 1; bit >= 0; --bit) {
    remainder.shift_left_bits(1);
    if (absolute.bit_at(bit) != 0) remainder.set_bit(0, true);
    if (remainder.compare(divisor_absolute) >= 0) {
      remainder = remainder - divisor_absolute;
      quotient.set_bit(bit, true);
    }
  }
  quotient.negative_ = negative_ != divisor.negative_;
  if (quotient.magnitude_.empty()) quotient.negative_ = false;
  trim(quotient.magnitude_);

  IntegerDivision result{quotient, remainder};
  // O resto acompanha o sinal do dividendo — convenção documentada no header.
  result.remainder.negative_ = negative_ && !remainder.is_zero();
  return result;
}

Integer Integer::operator/(const Integer& divisor) const { return divmod(divisor).quotient; }

Integer Integer::operator%(const Integer& divisor) const { return divmod(divisor).remainder; }

Integer Integer::pow(unsigned exponent) const {
  Integer result{1};
  Integer base = *this;
  unsigned remaining = exponent;
  while (remaining != 0u) {
    if ((remaining & 1u) != 0u) result = result * base;
    base = base * base;
    remaining >>= 1u;
  }
  return result;
}

Integer gcd(Integer a, Integer b) {
  while (!b.is_zero()) {
    const Integer rest = a % b;
    a = b;
    b = rest;
  }
  return a.abs();
}

std::string Integer::to_decimal() const {
  if (is_zero()) return "0";
  const bool negative = negative_;
  Integer rest = abs();
  const Integer ten{10};
  std::string digits;
  while (!rest.is_zero()) {
    const IntegerDivision step = rest.divmod(ten);
    digits.insert(digits.begin(), static_cast<char>('0' + static_cast<int>(step.remainder.to_long_long())));
    rest = step.quotient;
  }
  return negative ? "-" + digits : digits;
}

std::size_t hash_integer(const Integer& value) noexcept {
  std::size_t seed = static_cast<std::size_t>(value.sign()) * 2654435761u;
  for (const std::uint32_t limb : value.magnitude_)
    seed = seed * 31u + static_cast<std::size_t>(limb);
  return seed;
}

#ifndef SYMMATH_NO_IO
std::ostream& operator<<(std::ostream& os, const Integer& value) {
  return os << value.to_decimal();
}

#endif  // SYMMATH_NO_IO


}  // namespace symmath

// [ROM-02] Instancia explicita de std::vector<Integer> (par com o extern template do header).
template class std::vector<symmath::Integer>;
