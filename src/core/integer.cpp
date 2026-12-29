// Implementação do inteiro arbitrário (D7, opção B).
//
// Tudo aqui é puro: nenhuma função altera seus operandos nem usa estado global. A aritmética de
// magnitude opera em 64 bits sobre palavras de 32 bits, o que nunca transborda — é a razão de a
// base ser 2^32 e não 2^16 (mais iterações) ou 2^64 (produto estouraria em 128).
#include "symmath/core/integer.hpp"
#include "symmath/core/trap.hpp"

#include <algorithm>
#include <numeric>
#include <ostream>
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
  cap_ = static_cast<std::uint32_t>(kInlineCapacity);   // volta ao regime inline (invariante do cap_)
}

void Limbs::grow_to(std::size_t count) {
  if (count > kSizeMask) reject("integer/Limbs: contagem de words acima do contrato dos limbs inline");
  if (count <= kInlineCapacity) return;             // cabe inline
  // [ALLOC-R3] CRESCIMENTO AMORTIZADO: buffer existente é REUSADO quando a capacidade basta
  // (cadeias de push_back/resize deixam de realocar a cada word); caso contrário o buffer novo
  // dobra a capacidade antiga (geométrico ⇒ O(log n) realocações, folga teto ~2×).
  // A cauda além do tamanho antigo fica NÃO inicializada: todo chamador escreve o intervalo
  // [size_anterior, count) antes de qualquer leitura (resize preenche com fill, push_back grava
  // a palavra nova) e nenhum acesso expõe bytes após end(). Antes: new[count]() zerava TUDO a
  // cada passo — medida em evidence/red_r3.log e no harness evidence/alloc_bench.cpp.
  if (heap_words_ != nullptr && count <= cap_) return;
  std::size_t target = std::max(count, static_cast<std::size_t>(cap_) * 2u);
  std::uint32_t* replacement = new std::uint32_t[target];
  const std::size_t carried = size();
  for (std::size_t index = 0; index < carried; ++index) replacement[index] = data()[index];
  delete[] heap_words_;
  heap_words_ = replacement;
  cap_ = static_cast<std::uint32_t>(target);
}

Limbs::Limbs(const Limbs& other) : meta_(other.meta_) {
  const std::size_t count = other.size();
  // [INLINE-LIMBS/FIX-HANG] O dono dos dados é decidido pela PROPRIEDADE (heap_words_), não pelo
  // tamanho: grow_to aloca heap quando o tamanho REQUERIDO passa de 2 e trim()/pop_back() podem
  // devolver o size a ≤2 mantendo os dados NO heap — despachar por size() aqui copiava os
  // inline_words_ zerados e silenciava o valor (gcd de kPiLo entrava em loop no init estático).
  if (other.heap_words_ != nullptr) {
    // Copia aloca EXATO (não herda a folga da origem): pico de memória sem desperdício; a
    // amortização vive na MUTAÇÃO subsequente do destino (grow_to/atribuições reusam o que há).
    heap_words_ = new std::uint32_t[count]();
    cap_ = static_cast<std::uint32_t>(count);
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
    heap_words_ = other.heap_words_;                 // roubo do buffer heap (capacidade junto)
    cap_ = other.cap_;
    other.heap_words_ = nullptr;
  } else {
    for (std::size_t index = 0; index < other.size(); ++index)
      inline_words_[index] = other.inline_words_[index];
  }
  other.meta_ = 0;                                  // movido-from permanece válido e vazio
  other.cap_ = static_cast<std::uint32_t>(kInlineCapacity);
}

Limbs& Limbs::operator=(const Limbs& other) {
  if (this == &other) return *this;
  const std::size_t count = other.size();
  // [ALLOC-R3] PRESERVAÇÃO DE CAPACIDADE: destino mantém o próprio buffer quando ele comporta a
  // cópia — laços que reaplicam operação sobre o mesmo acumulador deixam de realocar por volta.
  // O dispatch DA ORIGEM continua pela PROPRIEDADE (heap_words_), nunca por size (FIX-HANG).
  if (heap_words_ != nullptr && count <= cap_) {
    for (std::size_t index = 0; index < count; ++index) heap_words_[index] = other.data()[index];
    meta_ = other.meta_;
    return *this;
  }
  // Constrói o substituto ANTES de libertar o buffer antigo — auto-atribuição e aliases seguros.
  std::uint32_t* fresh = nullptr;
  std::uint32_t fresh_cap = static_cast<std::uint32_t>(kInlineCapacity);
  // [INLINE-LIMBS/FIX-HANG] Idem ao copia-construtor: propriedade decide o ramo, não o tamanho.
  if (other.heap_words_ != nullptr) {
    fresh = new std::uint32_t[count]();
    fresh_cap = static_cast<std::uint32_t>(count);
    for (std::size_t index = 0; index < count; ++index) fresh[index] = other.data()[index];
  }
  discard_heap();
  meta_ = other.meta_;
  for (std::size_t index = 0; index < kInlineCapacity; ++index)
    inline_words_[index] = other.inline_words_[index];
  heap_words_ = fresh;
  cap_ = fresh ? fresh_cap : static_cast<std::uint32_t>(kInlineCapacity);
  return *this;
}

Limbs& Limbs::operator=(Limbs&& other) noexcept {
  if (this == &other) return *this;
  const std::size_t count = other.size();
  // [ALLOC-R3] Move com PRESERVAÇÃO: quando o destino já tem buffer suficiente, os words do
  // temporário são COPIADOS para o buffer quente do destino (que sobrevive à próxima atribuição)
  // e o buffer do temporário é libertado; sem buffer aproveitável, rouba-se o buffer de origem.
  //_DISPATCH-por-propriedade preservado: o ramo da ORIGEM é decidido por heap_words_.
  if (other.heap_words_ == nullptr) {
    if (heap_words_ != nullptr && count <= cap_) {
      for (std::size_t index = 0; index < count; ++index) heap_words_[index] = other.data()[index];
    } else {
      discard_heap();
      for (std::size_t index = 0; index < kInlineCapacity; ++index)
        inline_words_[index] = other.inline_words_[index];
    }
  } else if (heap_words_ != nullptr && cap_ >= count) {
    for (std::size_t index = 0; index < count; ++index) heap_words_[index] = other.heap_words_[index];
    delete[] other.heap_words_;
    other.heap_words_ = nullptr;
  } else {
    delete[] heap_words_;
    heap_words_ = other.heap_words_;               // roubo do buffer heap (capacidade junto)
    cap_ = other.cap_;
    other.heap_words_ = nullptr;
  }
  meta_ = other.meta_;
  other.meta_ = 0;
  other.cap_ = static_cast<std::uint32_t>(kInlineCapacity);
  return *this;
}

std::uint32_t& Limbs::at(std::size_t index) {
  // Exception-free: índice fora do bound é invariante quebrada — trap via canal único
  // (core/trap.hpp). Chamadores validam o bound ANTES de chamar (prevenção, não captura).
  if (index >= size()) reject("integer/Limbs::at: índice fora do intervalo");
  return data()[index];
}

const std::uint32_t& Limbs::at(std::size_t index) const {
  if (index >= size()) reject("integer/Limbs::at: índice fora do intervalo");
  return data()[index];
}

std::uint32_t Limbs::back() const { return at(size() - 1); }

void Limbs::pop_back() {
  if (empty()) reject("integer/Limbs::pop_back: armazenamento vazio");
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

/**
 * @details Remove palavras zero do topo da magnitude.
 * @param magnitude Magnitude ajustada in place.
 */
void trim(Limbs& magnitude) {
  while (!magnitude.empty() && magnitude.back() == 0u) magnitude.pop_back();
}

/**
 * @details Compara duas magnitudes sem sinal.
 * @param a Primeira magnitude.
 * @param b Segunda magnitude.
 * @return -1, 0 ou +1 por tamanho e palavras.
 */
int compare_magnitude(const Limbs& a, const Limbs& b) {
  if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
  for (std::size_t i = a.size(); i-- > 0;) {          // do mais significativo ao menos
    if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
  }
  return 0;
}

/**
 * @details Soma duas magnitudes sem sinal.
 * @param a Primeira magnitude.
 * @param b Segunda magnitude.
 * @return Soma como nova magnitude.
 */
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

/**
 * @details Subtrai duas magnitudes sem sinal.
 * @param a Minuendo, com magnitude maior ou igual.
 * @param b Subtraendo.
 * @return Diferença como nova magnitude.
 */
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

/**
 * @details Multiplica duas magnitudes sem sinal.
 * @param a Primeiro fator.
 * @param b Segundo fator.
 * @return Produto como nova magnitude.
 */
Limbs mul_magnitude(const Limbs& a, const Limbs& b) {
  if (a.empty() || b.empty()) return {};
  // [ALLOC-R3] SCRATCH REUTILIZÁVEL POR OPERAÇÃO: os acumuladores do produto vivem num buffer
  // estático que sobrevive entre multiplicações SUCCESSIVAS (assign preserva capacidade).
  // Regra do dono: o scratch NUNCA é compartilhado com nós imutáveis da AST — vive separado
  // de Expression/Node e não há estado global mutável visível publicamente (contrato
  // single-thread da casa ⇒ determinismo intacto). Antes: um vector novo por multiplicação
  // (~98% do churn do expandⁿ³⁸⁴ vinha desta camada de Limbs/acumuladores).
  // [PORT-ESP32] Era `thread_local`: ctor de TLS roda em __libc_init_array ANTES do scheduler e
  // em baremetal (ESP32-S3) isto travava exatamente aqui (LoadProhibited medido em hardware).
  // Com o contrato single-thread explícito o `static` simples é EQUIVALENTE: mesmo conteúdo,
  // mesma capacidade preservada, construção adiada para o primeiro uso real. Saída idêntica.
  static std::vector<Word> accumulators;
  accumulators.assign(a.size() + b.size(), 0u);   // zera [0,n) preservando a capacidade alocada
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

Integer Integer::from_unsigned(unsigned long long value) {
  Integer result;
  if (value != 0ull) {
    result.magnitude_.push_back(static_cast<std::uint32_t>(value & kLimbMask));
    if (value >> kLimbBits) result.magnitude_.push_back(static_cast<std::uint32_t>(value >> kLimbBits));
  }
  return result;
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

// [ALLOC-R3] Helpers de divisão longa sobre ARRANÇOS planos (substituem os antigos
// bit_at/set_bit/shift_left_bits, que reconstruíam Inteiros inteiros a cada bit — centenas de
// alocações por divmod). Mesma aritmética de magnitude, mesma convenção de sinal: resultado
// OBSERVÁVEL IDÊNTICO, contabilidade de heap drasticamente menor (pin alloc_stress).
namespace {

/**
 * @details Conta os bits significativos de um arranjo de palavras.
 * @param words Palavras em ordem pequena-endiana.
 * @param count Quantidade de palavras.
 * @return Número de bits significativos.
 */
std::size_t span_bit_length(const std::uint32_t* words, std::size_t count) {
  if (count == 0) return 0;
  std::size_t bits = (count - 1) * kLimbBits;
  std::uint32_t rest = words[count - 1];
  while (rest != 0u) {
    ++bits;
    rest >>= 1u;
  }
  return bits;
}

/**
 * @details Compara dois arranjos de palavras com zeros implícitos além do fim.
 * @param a Primeiro arranjo.
 * @param la Comprimento de a.
 * @param b Segundo arranjo.
 * @param lb Comprimento de b.
 * @return -1, 0 ou +1.
 */
int compare_padded(const std::uint32_t* a, std::size_t la,
                   const std::uint32_t* b, std::size_t lb) {
  const std::size_t wider = la > lb ? la : lb;
  for (std::size_t i = wider; i-- > 0;) {
    const std::uint32_t aw = i < la ? a[i] : 0u;
    const std::uint32_t bw = i < lb ? b[i] : 0u;
    if (aw != bw) return aw < bw ? -1 : 1;
  }
  return 0;
}

/**
 * @details Desloca um arranjo de palavras uma posição para a esquerda.
 * @param words Arranjo deslocado in place.
 * @param count Quantidade de palavras.
 * @note Bit 0 vai para bit 1; o deslocamento para fora do fim é descartado.
 */
void shift_left_one(std::uint32_t* words, std::size_t count) {
  std::uint32_t carry_over = 0;
  for (std::size_t i = 0; i < count; ++i) {
    const std::uint32_t current = words[i];
    words[i] = (current << 1u) | carry_over;
    carry_over = current >> (kLimbBits - 1u);
  }
}

/**
 * @details Subtrai um arranjo de outro in place com empréstimo encadeado.
 * @param dst Arranjo subtraído, com magnitude maior ou igual.
 * @param ld Comprimento de dst.
 * @param b Subtraendo.
 * @param lb Comprimento de b.
 */
void sub_padded(std::uint32_t* dst, std::size_t ld,
                const std::uint32_t* b, std::size_t lb) {
  std::uint64_t borrow = 0;
  for (std::size_t i = 0; i < ld; ++i) {
    const std::uint64_t current = dst[i];
    const std::uint64_t subtrahend = (i < lb ? b[i] : 0u) + borrow;
    if (current >= subtrahend) {
      dst[i] = static_cast<std::uint32_t>(current - subtrahend);
      borrow = 0;
    } else {
      dst[i] = static_cast<std::uint32_t>((current + (1ull << kLimbBits)) - subtrahend);
      borrow = 1;
    }
  }
}

}  // namespace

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
  // [PERF] Ambos single-limb: produto uint64 direto (1 ou 2 limbs), sem o
  // scratch de mul_magnitude nem a copia/trim do acumulador.
  if (limbs() == 1u && other.limbs() == 1u) {
    const std::uint64_t product =
        static_cast<std::uint64_t>(magnitude_[0]) * static_cast<std::uint64_t>(other.magnitude_[0]);
    result.magnitude_.push_back(static_cast<std::uint32_t>(product & kLimbMask));
    const std::uint32_t high = static_cast<std::uint32_t>(product >> kLimbBits);
    if (high != 0u) result.magnitude_.push_back(high);
    result.magnitude_.set_negative(magnitude_.is_negative() != other.magnitude_.is_negative());
    return result;
  }
  result.magnitude_ = mul_magnitude(magnitude_, other.magnitude_);
  result.magnitude_.set_negative(magnitude_.is_negative() != other.magnitude_.is_negative());
  return result;
}

IntegerDivision Integer::divmod(const Integer& divisor) const {
  if (divisor.is_zero()) reject("Integer::divmod: divisao por zero");

  const std::size_t la = magnitude_.size();
  const std::size_t lb = divisor.magnitude_.size();
  // |dividendo| < |divisor|: quociente zero e resto o próprio dividendo (mesma regra do antes).
  if (la < lb || (la == lb && compare_magnitude(magnitude_, divisor.magnitude_) < 0))
    return IntegerDivision{Integer{}, *this};

  // [PERF] Divisor de UMA limb: divisao 64-bit palavra a palavra, O(la).
  if (lb == 1u) {
    const std::uint32_t d = divisor.magnitude_[0];
    Integer quotient;
    quotient.magnitude_.resize(la);
    std::uint64_t rem = 0;
    for (std::size_t i = la; i-- > 0;) {
      const std::uint64_t cur = (rem << kLimbBits) | magnitude_[i];
      quotient.magnitude_[i] = static_cast<std::uint32_t>(cur / d);
      rem = cur % d;
    }
    while (!quotient.magnitude_.empty() && quotient.magnitude_.back() == 0u)
      quotient.magnitude_.pop_back();
    quotient.magnitude_.set_negative(magnitude_.is_negative() != divisor.magnitude_.is_negative());
    if (quotient.magnitude_.empty()) quotient.magnitude_.clear_sign();
    Integer remainder;
    if (rem != 0u) {
      remainder.magnitude_.push_back(static_cast<std::uint32_t>(rem));
      remainder.magnitude_.set_negative(magnitude_.is_negative());
    }
    return IntegerDivision{std::move(quotient), std::move(remainder)};
  }

  // [ALLOC-R3] Divisão longa binária restaurada em ARRANÇOS planos com scratch estático
  // reusado entre operações: desce bit a bit de |dividendo|, deslocando o resto e subtraindo
  // quando couber. O MESMO algoritmo de antes (mesmos resultados bit a bit), porém sem
  // reconstruir Inteiros a cada passo — era a fonte das centenas de alocações por divmod
  // (gcd/redução de racionais caíam num mar de grow_to/cópias). Scratch separado da AST
  // (regra do dono): vive fora de qualquer nó imutável, invisível publicamente.
  // [PORT-ESP32] `static`, não `thread_local`: ver a nota em mul_magnitude — ctor de TLS rodava
  // pré-scheduler e crashava em Integer::divmod no ESP32-S3; contrato single-thread ⇒ igual.
  // [PERF] Knuth Algorithm D (divisores multi-limb): O(la*lb) em vez de
  // O(la*bits*la) da divisao binaria bit a bit -- dominava `gaussian` (99%).
  const std::size_t n = lb;
  const std::size_t m = la - lb;
  unsigned shift = 0;
  for (std::uint32_t top = divisor.magnitude_[lb - 1]; top < 0x80000000u; top <<= 1) ++shift;
  std::vector<std::uint32_t> v(n + 1u, 0u);
  std::vector<std::uint32_t> u(m + n + 1u, 0u);
  for (std::size_t i = 0; i < lb; ++i) {
    const std::uint64_t val = static_cast<std::uint64_t>(divisor.magnitude_[i]) << shift;
    v[i] |= static_cast<std::uint32_t>(val);  // parte alta de i-1 ja acumulada em v[i]
    if (shift != 0u && i + 1u <= n) v[i + 1u] |= static_cast<std::uint32_t>(val >> 32u);
  }
  for (std::size_t i = 0; i < la; ++i) {
    const std::uint64_t val = static_cast<std::uint64_t>(magnitude_[i]) << shift;
    u[i] |= static_cast<std::uint32_t>(val);
    if (shift != 0u && i + 1u <= m + n) u[i + 1u] |= static_cast<std::uint32_t>(val >> 32u);
  }
  std::vector<std::uint32_t> q(m + 1u, 0u);
  for (std::size_t jj = m + 1u; jj-- > 0;) {
    const std::uint64_t numer = (static_cast<std::uint64_t>(u[jj + n]) << 32u) | u[jj + n - 1u];
    std::uint64_t qhat = numer / v[n - 1u];
    std::uint64_t rhat = numer % v[n - 1u];
    while (qhat >= (std::uint64_t{1} << 32u) ||
           qhat * v[n - 2u] > ((rhat << 32u) | u[jj + n - 2u])) {
      --qhat;
      rhat += v[n - 1u];
      if (rhat >= (std::uint64_t{1} << 32u)) break;
    }
    std::int64_t borrow = 0;
    for (std::size_t i = 0; i < n; ++i) {
      const std::uint64_t p = qhat * v[i];
      const std::int64_t t = static_cast<std::int64_t>(u[jj + i]) - static_cast<std::int64_t>(p & kLimbMask) - borrow;
      u[jj + i] = static_cast<std::uint32_t>(t & static_cast<std::int64_t>(kLimbMask));
      borrow = static_cast<std::int64_t>(p >> 32u) - (t >> 32u);
    }
    std::int64_t t = static_cast<std::int64_t>(u[jj + n]) - borrow;
    u[jj + n] = static_cast<std::uint32_t>(t & static_cast<std::int64_t>(kLimbMask));
    if (t < 0) {
      --qhat;
      std::uint64_t carry = 0;
      for (std::size_t i = 0; i < n; ++i) {
        const std::uint64_t sum = static_cast<std::uint64_t>(u[jj + i]) + v[i] + carry;
        u[jj + i] = static_cast<std::uint32_t>(sum);
        carry = sum >> 32u;
      }
      u[jj + n] = static_cast<std::uint32_t>(static_cast<std::uint64_t>(u[jj + n]) + carry);
    }
    q[jj] = static_cast<std::uint32_t>(qhat);
  }
  std::vector<std::uint32_t> remainder_scratch(n, 0u);
  {
    std::uint64_t carry = 0;
    for (std::size_t i = n; i-- > 0;) {
      const std::uint64_t cur = (carry << 32u) | u[i];
      remainder_scratch[i] = static_cast<std::uint32_t>(cur >> shift);
      carry = cur & ((std::uint64_t{1} << shift) - 1u);
    }
  }
  std::vector<std::uint32_t> quotient_scratch = q;

  auto populate = [](Limbs& destination, const std::vector<std::uint32_t>& source) {
    std::size_t significant = source.size();
    while (significant > 0 && source[significant - 1] == 0u) --significant;
    destination.resize(significant, 0u);            // resize só crese; aqui escreve tudo na sequência
    for (std::size_t index = 0; index < significant; ++index)
      destination[index] = source[index];
  };

  Integer quotient;
  populate(quotient.magnitude_, quotient_scratch);
  quotient.magnitude_.set_negative(magnitude_.is_negative() != divisor.magnitude_.is_negative());
  if (quotient.magnitude_.empty()) quotient.magnitude_.clear_sign();

  Integer remainder;
  populate(remainder.magnitude_, remainder_scratch);
  // O resto acompanha o sinal do DIVIDENDO — convenção documentada no header.
  remainder.magnitude_.set_negative(magnitude_.is_negative() && !remainder.is_zero());

  return IntegerDivision{std::move(quotient), std::move(remainder)};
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
  // [PERF] Ambos single-limb: gcd uint32 direto, sem Integer temporarios nem divmod.
  if (a.limbs() == 1u && b.limbs() == 1u) {
    const std::uint32_t g = std::gcd(a.magnitude_[0], b.magnitude_[0]);
    Integer result;
    if (g != 0u) result.magnitude_.push_back(g);
    return result;
  }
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
  // [ALLOC-R3] Extração decimal por Pedaços de base 10^9: cada passada divide a magnitude de
  // working por 10^9 varrendo as words de cima a baixo com aritmética uint64 (cabe: resto
  // < 10^9 < 2^30, resto<<32|word < 2^62). Um número de d dígitos fazia antes d divmods
  // completos (cada um bit-a-bit com alocações) — agora são ⌈d/9⌉ passadas线ares sem nenhuma
  // alocação interna (scratch estático reusado). Saída decimal IDÊNTICA dígito a dígito.
  // [PORT-ESP32] `static`, não `thread_local`: ver a nota em mul_magnitude (ctor de TLS rodava
  // pré-scheduler; contrato single-thread da casa ⇒ comportamento no host IDÊNTICO).
  constexpr std::uint32_t kChunkBase = 1'000'000'000u;   // 10^9
  static std::vector<std::uint32_t> working;
  static std::vector<std::uint32_t> chunks;        // restos por passada (least-signific first)
  working.assign(magnitude_.begin(), magnitude_.end());
  chunks.clear();
  while (!working.empty()) {
    std::uint32_t carry = 0;
    for (std::size_t i = working.size(); i-- > 0;) {
      const std::uint64_t current = (static_cast<std::uint64_t>(carry) << kLimbBits) | working[i];
      working[i] = static_cast<std::uint32_t>(current / kChunkBase);
      carry = static_cast<std::uint32_t>(current % kChunkBase);
    }
    chunks.push_back(carry);
    std::size_t significant = working.size();
    while (significant > 0 && working[significant - 1] == 0u) --significant;
    working.resize(significant);
  }
  // Montagem: último chunk (mais significativo) sem padding; demais com 9 dígitos Zero-padded.
  std::string digits;
  digits.reserve((bit_length() * 3) / 10 + 2u);          // ~log10(2^bits)+1, sem realocação sucessiva
  char buffer[16];
  auto append_chunk = [&](std::uint32_t chunk, bool pad_nine) {
    char local[10];
    std::size_t length = 0;
    if (pad_nine) {
      for (std::size_t place = 9; place-- > 0;) {
        local[length++] = static_cast<char>('0' + (chunk % 10u));
        chunk /= 10u;
      }
    } else {
      if (chunk == 0u) local[length++] = '0';
      while (chunk != 0u) {
        local[length++] = static_cast<char>('0' + (chunk % 10u));
        chunk /= 10u;
      }
    }
    for (std::size_t place = length; place-- > 0;) digits.push_back(local[place]);
  };
  for (std::size_t index = chunks.size(); index-- > 0;)
    append_chunk(chunks[index], index + 1 < chunks.size());
  (void)buffer;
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



// --- métodos extraídos do header (declarações ficam no .hpp) ---

bool Limbs::empty() const { return size() == 0; }

std::size_t Limbs::size() const { return meta_ & kSizeMask; }

std::uint32_t& Limbs::operator[](std::size_t index) { return at(index); }

const std::uint32_t& Limbs::operator[](std::size_t index) const { return at(index); }

bool Limbs::is_negative() const { return (meta_ & kSignBit) != 0; }

void Limbs::set_negative(bool negative) { meta_ = (meta_ & ~kSignBit) | (negative ? kSignBit : 0u); }

void Limbs::clear_sign() { meta_ &= ~kSignBit; }

const std::uint32_t* Limbs::begin() const { return data(); }

std::uint32_t* Limbs::begin() { return data(); }

const std::uint32_t* Limbs::end() const { return data() + size(); }

std::uint32_t* Limbs::end() { return data() + size(); }

std::uint32_t* Limbs::data() { return heap_words_ ? heap_words_ : inline_words_; }

const std::uint32_t* Limbs::data() const { return heap_words_ ? heap_words_ : inline_words_; }

SYMMATH_API bool Integer::is_zero() const { return magnitude_.empty(); }

SYMMATH_API bool Integer::is_negative() const { return magnitude_.is_negative(); }

SYMMATH_API std::size_t Integer::limbs() const { return magnitude_.size(); }

SYMMATH_API Integer Integer::operator-(const Integer& other) const { return *this + (-other); }

SYMMATH_API Integer Integer::abs() const { return magnitude_.is_negative() ? -(*this) : *this; }

SYMMATH_API bool operator==(const Integer& a, const Integer& b) { return a.compare(b) == 0; }

SYMMATH_API bool operator!=(const Integer& a, const Integer& b) { return !(a == b); }

SYMMATH_API bool operator<(const Integer& a, const Integer& b) { return a.compare(b) < 0; }

SYMMATH_API bool operator<=(const Integer& a, const Integer& b) { return a.compare(b) <= 0; }

SYMMATH_API bool operator>(const Integer& a, const Integer& b) { return b < a; }

SYMMATH_API bool operator>=(const Integer& a, const Integer& b) { return b <= a; }

}  // namespace symmath
namespace std {
SYMMATH_API std::size_t hash<symmath::Integer>::operator()(const symmath::Integer& value) const noexcept {
    return symmath::hash_integer(value);
  }
}  // namespace std

// [ROM-02] Instancia explicita de std::vector<Integer> (par com o extern template do header).
template class std::vector<symmath::Integer>;
