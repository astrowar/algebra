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

// ===== [INLINE-LIMBS] implementação do armazenamento de magnitude =========================
// Contratos idênticos ao vector anterior: at() LANÇA std::out_of_range fora do bound; resize só
// crese (encolher trunca); contagem acima de 2^31−1 limbs é RECUSA nomeada (trap), nunca wrap.
Limbs::Limbs(std::size_t count, std::uint32_t fill) { resize(count, fill); }

Limbs::~Limbs() { delete[] heap_words_; }

void Limbs::discard_heap() {
  delete[] heap_words_;
  heap_words_ = nullptr;
}

void Limbs::grow_to(std::size_t count) {
  if (count > kSizeMask) reject("integer/Limbs: contagem de words acima do contrato dos limbs inline");
  if (count <= kInlineCapacity) return;             // cabe inline
  std::uint32_t* replacement = new std::uint32_t[count]();
  const std::size_t carried = size();
  for (std::size_t index = 0; index < carried; ++index) replacement[index] = data()[index];
  discard_heap();
  heap_words_ = replacement;
}

Limbs::Limbs(const Limbs& other) : meta_(other.meta_) {
  const std::size_t count = other.size();
  // [INLINE-LIMBS/FIX-HANG] O dono dos dados é decidido pela PROPRIEDADE (heap_words_), não pelo
  // tamanho: grow_to aloca heap quando o tamanho REQUERIDO passa de 2 e trim()/pop_back() podem
  // devolver o size a ≤2 mantendo os dados NO heap — despachar por size() aqui copiava os
  // inline_words_ zerados e silenciava o valor (gcd de kPiLo entrava em loop no init estático).
  if (other.heap_words_ != nullptr) {
    heap_words_ = new std::uint32_t[count]();
    for (std::size_t index = 0; index < count; ++index) heap_words_[index] = other.data()[index];
  } else {
    // [BUG-CATCHED-Pelos-tests] o ramo inline PRECISA copiar as palavras — antes só o heap era
    // tratado e toda cópia pequena virava zero (math_ode_families pegou na hora: 21 falhas).
    for (std::size_t index = 0; index < kInlineCapacity; ++index)
      inline_words_[index] = other.inline_words_[index];
  }
}

Limbs::Limbs(Limbs&& other) noexcept : meta_(other.meta_) {
  if (other.heap_words_ != nullptr) {
    heap_words_ = other.heap_words_;                 // roubo do buffer heap
    other.heap_words_ = nullptr;
  } else {
    for (std::size_t index = 0; index < other.size(); ++index)
      inline_words_[index] = other.inline_words_[index];
  }
  other.meta_ = 0;                                  // movido-from permanece válido e vazio
}

Limbs& Limbs::operator=(const Limbs& other) {
  if (this == &other) return *this;
  // Constrói o substituto ANTES de libertar o buffer antigo — auto-atribuição e aliases seguros.
  const std::size_t count = other.size();
  std::uint32_t* fresh = nullptr;
  // [INLINE-LIMBS/FIX-HANG] Idem ao copia-construtor: propriedade decide o ramo, não o tamanho.
  if (other.heap_words_ != nullptr) {
    fresh = new std::uint32_t[count]();
    for (std::size_t index = 0; index < count; ++index) fresh[index] = other.data()[index];
  }
  discard_heap();
  meta_ = other.meta_;
  for (std::size_t index = 0; index < kInlineCapacity; ++index)
    inline_words_[index] = other.inline_words_[index];
  heap_words_ = fresh;
  return *this;
}

Limbs& Limbs::operator=(Limbs&& other) noexcept {
  if (this == &other) return *this;
  discard_heap();
  meta_ = other.meta_;
  if (other.heap_words_ != nullptr) {
    heap_words_ = other.heap_words_;
    other.heap_words_ = nullptr;
  } else {
    for (std::size_t index = 0; index < kInlineCapacity; ++index)
      inline_words_[index] = other.inline_words_[index];
  }
  other.meta_ = 0;
  return *this;
}

std::uint32_t& Limbs::at(std::size_t index) {
#ifndef SYMMATH_NO_EXCEPTIONS
  if (index >= size()) throw std::out_of_range("integer/Limbs::at: índice fora do intervalo");
#else
  // Perfil embarcado (-fno-exceptions): contrato idêntico via canal único de trap (core/trap.hpp).
  if (index >= size()) reject("integer/Limbs::at: índice fora do intervalo");
#endif
  return data()[index];
}

const std::uint32_t& Limbs::at(std::size_t index) const {
#ifndef SYMMATH_NO_EXCEPTIONS
  if (index >= size()) throw std::out_of_range("integer/Limbs::at: índice fora do intervalo");
#else
  if (index >= size()) reject("integer/Limbs::at: índice fora do intervalo");
#endif
  return data()[index];
}

std::uint32_t Limbs::back() const { return at(size() - 1); }

void Limbs::pop_back() {
#ifndef SYMMATH_NO_EXCEPTIONS
  if (empty()) throw std::out_of_range("integer/Limbs::pop_back: armazenamento vazio");
#else
  if (empty()) reject("integer/Limbs::pop_back: armazenamento vazio");
#endif
  meta_ = (meta_ & ~kSizeMask) | static_cast<std::uint32_t>(size() - 1);
}

void Limbs::push_back(std::uint32_t limb) {
  grow_to(size() + 1);
  data()[size()] = limb;
  meta_ = (meta_ & ~kSizeMask) | static_cast<std::uint32_t>(size() + 1);
}

void Limbs::resize(std::size_t count, std::uint32_t fill) {
  grow_to(count);
  const std::size_t previous = size();
  for (std::size_t index = previous; index < count; ++index) data()[index] = fill;
  meta_ = (meta_ & ~kSizeMask) | static_cast<std::uint32_t>(count);
}

namespace {

constexpr std::uint64_t kLimbMask = 0xFFFF'FFFFu;
constexpr std::uint64_t kLimbBits = 32;                    // bits por palavra (sem sinal)

using Word = std::uint64_t;

void trim(Limbs& magnitude) {
  while (!magnitude.empty() && magnitude.back() == 0u) magnitude.pop_back();
}

int compare_magnitude(const Limbs& a, const Limbs& b) {
  if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
  for (std::size_t i = a.size(); i-- > 0;) {          // do mais significativo ao menos
    if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
  }
  return 0;
}

Limbs add_magnitude(const Limbs& a, const Limbs& b) {
  Limbs result;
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
Limbs sub_magnitude(const Limbs& a, const Limbs& b) {
  Limbs result = a;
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

Limbs mul_magnitude(const Limbs& a, const Limbs& b) {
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
  Limbs result(accumulators.size(), 0u);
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
  magnitude_.set_negative(value < 0);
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
  magnitude_.set_negative(negative && !is_zero());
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

int Integer::sign() const { return is_zero() ? 0 : (magnitude_.is_negative() ? -1 : 1); }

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
  const std::uint64_t limit = magnitude_.is_negative() ? 0x8000'0000'0000'0000ull : 0x7FFF'FFFF'FFFF'FFFFull;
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
  if (!magnitude_.is_negative()) return static_cast<long long>(magnitude);
  // -(2^63) é exatamente LLONG_MIN e continua sendo caso válido.
  return magnitude == 9223372036854775808ull ? (-9223372036854775807LL - 1)
                                             : -static_cast<long long>(magnitude);
}

int Integer::compare(const Integer& other) const {
  if (sign() != other.sign()) return sign() < other.sign() ? -1 : 1;
  const int order = compare_magnitude(magnitude_, other.magnitude_);
  if (order == 0) return 0;
  return magnitude_.is_negative() ? -order : order;   // negativos invertem a ordem das magnitudes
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
  Limbs shifted(magnitude_.size() + whole_limbs + 1u, 0u);
  for (std::size_t i = 0; i < magnitude_.size(); ++i) shifted.at(i + whole_limbs) = magnitude_.at(i);
  if (inner != 0u) {
    for (std::size_t i = shifted.size(); i-- > 0;) {
      const Word combined = (static_cast<Word>(shifted.at(i)) << inner) |
                            (i > 0 ? static_cast<Word>(shifted.at(i - 1)) >> (kLimbBits - inner) : 0u);
      shifted.at(i) = static_cast<std::uint32_t>(combined & kLimbMask);
    }
  }
  trim(shifted);
  magnitude_ = std::move(shifted);
}

Integer Integer::operator-() const {
  Integer result = *this;
  if (!result.is_zero()) result.magnitude_.set_negative(!result.magnitude_.is_negative());
  return result;
}

Integer Integer::operator+(const Integer& other) const {
  if (is_zero()) return other;
  if (other.is_zero()) return *this;
  Integer result;
  if (magnitude_.is_negative() == other.magnitude_.is_negative()) {
    result.magnitude_ = add_magnitude(magnitude_, other.magnitude_);
    result.magnitude_.set_negative(magnitude_.is_negative());
  } else {
    const int order = compare_magnitude(magnitude_, other.magnitude_);
    if (order == 0) return Integer{};                 // x + (-x) == 0
    if (order > 0) {
      result.magnitude_ = sub_magnitude(magnitude_, other.magnitude_);
      result.magnitude_.set_negative(magnitude_.is_negative());
    } else {
      result.magnitude_ = sub_magnitude(other.magnitude_, magnitude_);
      result.magnitude_.set_negative(other.magnitude_.is_negative());
    }
  }
  trim(result.magnitude_);
  if (result.magnitude_.empty()) result.magnitude_.clear_sign();
  return result;
}

Integer Integer::operator*(const Integer& other) const {
  Integer result;
  if (is_zero() || other.is_zero()) return result;
  result.magnitude_ = mul_magnitude(magnitude_, other.magnitude_);
  result.magnitude_.set_negative(magnitude_.is_negative() != other.magnitude_.is_negative());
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
  quotient.magnitude_.set_negative(magnitude_.is_negative() != divisor.magnitude_.is_negative());
  if (quotient.magnitude_.empty()) quotient.magnitude_.clear_sign();
  trim(quotient.magnitude_);

  IntegerDivision result{quotient, remainder};
  // O resto acompanha o sinal do dividendo — convenção documentada no header.
  result.remainder.magnitude_.set_negative(magnitude_.is_negative() && !remainder.is_zero());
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
  const bool negative = magnitude_.is_negative();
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
