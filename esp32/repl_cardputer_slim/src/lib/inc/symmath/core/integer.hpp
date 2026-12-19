// Inteiro arbitrário de precisão — decisão D7, opção B (implementação própria, base 2^32).
// [PAYLOAD] inteiro arbitrário do motor de prova. Face de usuário de número:
// core/numeric_core.hpp [FACADE] — ver docs/api_map.md.
//
// POR QUE EXISTE: `Rational` guarda um par de inteiros normalizado. Enquanto o corpo era
// `long long`, todo cálculo acima de 2^63 lançava exceção — honesto, mas insuficiente para
// fatoração e forma canônica de polinômio (roadmap passo 1), que vivem de coeficientes
// arbitrários. Este tipo elimina o teto sem trazer dependência externa.
//
// CONTRATO (consequência direta de C1):
//   * valor IMUTÁVEL — nenhuma operação altera os operandos; todas devolvem NOVO Integer;
//   * SEM estado global nem cache compartilhado — determinismo total;
//   * texto entra/sai apenas nas bordas (`from_decimal` / `operator<<`), nunca na semântica (C2);
//   * entrada inválida (denominador zero, dígito não decimal) lança em `from_decimal`.
//
// REPRESENTAÇÃO: sinal separado + magnitudes de 32 bits em ordem pequena-endiana. Sinal separado
// evita o caso clássico de `LLONG_MIN` ter magnitude ímpar dentro do intervalo assinado.
#pragma once
#include "symmath/core/api.hpp"

#include <functional>
#include <iosfwd>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace symmath {

/* [INLINE-LIMBS] Arbitragem do dono (dez/2026, Option 2 da fila NODE-UNION): medido antes, Integer
 * carregava std::vector<uint32> (24B de ponteiros) PARA CADA literal — toda constante pequena
 * pagava alocação heap. Agora: até 2 LIMBS (≤64 bits não-sinalizados, exatamente o domínio de
 * fits_long_long) vivem INLINE, zero heap; acima disso, buffer heap explícito com o MESMO
 * comportamento observável. O bit de SINAL mora no word de metadados (bit alto) para que
 * sizeof(Integer) caia de 32→24 e sizeof(Rational) de 64→48 — o ganho de bytes exigia embutir o
 * sinal aqui em vez de membro separado (padding devolveria os 8B). Contratos idênticos aos do
 * vector antes: ordem pequena-endiana, vazio==zero, at() LANÇA fora do bound (comportamento
 * preservado), contagem limitada a 2^31−1 limbs (recusa nomeada; antes os guards eram int64). */
class Limbs {
 public:
  Limbs() = default;
  Limbs(std::size_t count, std::uint32_t fill);   // usado pelo caminho de shift (preenchimento)
  Limbs(const Limbs& other);
  Limbs(Limbs&& other) noexcept;
  Limbs& operator=(const Limbs& other);
  Limbs& operator=(Limbs&& other) noexcept;
  ~Limbs();

  bool empty() const { return size() == 0; }
  std::size_t size() const { return meta_ & kSizeMask; }

  std::uint32_t& at(std::size_t index);
  const std::uint32_t& at(std::size_t index) const;
  std::uint32_t& operator[](std::size_t index) { return at(index); }
  const std::uint32_t& operator[](std::size_t index) const { return at(index); }

  std::uint32_t back() const;
  void pop_back();
  void push_back(std::uint32_t limb);
  void resize(std::size_t count, std::uint32_t fill = 0u);

  // Sinal hospedado no bit alto do meta-word (ver comentário da classe).
  bool is_negative() const { return (meta_ & kSignBit) != 0; }
  void set_negative(bool negative) { meta_ = (meta_ & ~kSignBit) | (negative ? kSignBit : 0u); }
  void clear_sign() { meta_ &= ~kSignBit; }

  const std::uint32_t* begin() const { return data(); }
  std::uint32_t* begin() { return data(); }
  const std::uint32_t* end() const { return data() + size(); }
  std::uint32_t* end() { return data() + size(); }

 private:
  static constexpr std::size_t kInlineCapacity = 2;          // ≤64 bits sem heap
  static constexpr std::uint32_t kSizeMask = 0x7FFF'FFFFu;   // limbs ≤ 2^31−1
  static constexpr std::uint32_t kSignBit = 0x8000'0000u;

  std::uint32_t inline_words_[kInlineCapacity] = {0u, 0u};
  std::uint32_t* heap_words_ = nullptr;                      // nullptr ⇒ armazenamento inline
  std::uint32_t meta_ = 0;                                  // [limbs:31][sinal:1]
  /* [ALLOC-R3] Capacidade ALOCADA do buffer heap (growth amortizado). Quando heap_words_ ==
   * nullptr vale kInlineCapacity. Vive no padding que o alinhamento de heap_words_ já exigia
   * (sizeof(Limbs) permanece 24). INVARIANTE: heap_words_ != nullptr ⇒ capacidade ≥ size.
   * Cresce por DOBRAMENTO geométrico (teto de folga ~2×) e é PRESERVADA entre cópias/atribuições
   * quando o destino já tem buffer suficiente — o churn de laços que reaplicam operações sobre o
   * mesmo acumulador cai de O(n²) realocações para amortizado. Bytes além de size() podem viver
   * NÃO inicializados: todo consumidor escreve [size_velho, size_novo) antes de ler (resize
   * preenche, push_back grava a palavra nova) e nenhum caminho expõe bytes após end(). */
  std::uint32_t cap_ = static_cast<std::uint32_t>(kInlineCapacity);

  std::uint32_t* data() { return heap_words_ ? heap_words_ : inline_words_; }
  const std::uint32_t* data() const { return heap_words_ ? heap_words_ : inline_words_; }
  void discard_heap();
  void grow_to(std::size_t count);
};

struct IntegerDivision;

class Integer {
 public:
  SYMMATH_API Integer() = default;                       // zero
  // [ROM-01] Membros especiais fora de linha (definidos com = default em integer.cpp).
  // A copia aloca limbs: nao e noexcept incondicional (igual ao gerado implicitamente).
  SYMMATH_API ~Integer();
  SYMMATH_API Integer(const Integer&);
  SYMMATH_API Integer(Integer&&);
  SYMMATH_API Integer& operator=(const Integer&);
  SYMMATH_API Integer& operator=(Integer&&);
  SYMMATH_API explicit Integer(long long value);         // explícito: numeral escrito vira Integer por decisão
  SYMMATH_API explicit Integer(long long magnitude, bool negative);   // conveniência interna/documentada

  // Borda de parsing: aceita sinal opcional e dígitos decimais. Texto não é semântica aqui —
  // é como um número chega de fora (configuração, leitura de arquivo, REPL futuro).
  SYMMATH_API static Integer from_decimal(std::string_view digits);

  // --- consultas -------------------------------------------------------------
  SYMMATH_API bool is_zero() const { return magnitude_.empty(); }
  // [INLINE-LIMBS] predicado keepsama nome/semântica; o sinal vive no meta-word dos Limbs.
  SYMMATH_API bool is_negative() const { return magnitude_.is_negative(); }
  SYMMATH_API int sign() const;                          // -1, 0, +1
  SYMMATH_API std::size_t limbs() const { return magnitude_.size(); }        // palavras de 32 bits
  SYMMATH_API int bit_length() const;                    // quantidade de bits da magnitude
  SYMMATH_API bool fits_long_long() const;               // cabe em long long?
  SYMMATH_API long long to_long_long() const;            // LANÇA std::overflow_error se não couber

  // --- aritmética (sempre devolvendo novo valor) ------------------------------
  SYMMATH_API Integer operator-() const;                 // inverte sinal (zero continua zero)
  SYMMATH_API Integer operator+(const Integer& other) const;
  SYMMATH_API Integer operator-(const Integer& other) const { return *this + (-other); }
  SYMMATH_API Integer operator*(const Integer& other) const;

  // Quociente e resto juntos: a divisão inteira é a peça de que `gcd` e a redução de racionais
  // precisam, então expomos os dois resultados sem ambiguidade sobre o sinal do resto. O tipo fica
  // FORA da classe porque um membro aninhado não pode conter o próprio tipo incompleto.
  SYMMATH_API IntegerDivision divmod(const Integer& divisor) const;   // LANÇA std::domain_error se divisor == 0

  // Definidas fora do header: dependem de IntegerDivision, completo só depois da classe.
  SYMMATH_API Integer operator/(const Integer& divisor) const;
  SYMMATH_API Integer operator%(const Integer& divisor) const;

  SYMMATH_API Integer abs() const { return magnitude_.is_negative() ? -(*this) : *this; }
  SYMMATH_API Integer pow(unsigned exponent) const;      // exponenciação por quadrados binários
  SYMMATH_API friend Integer gcd(Integer a, Integer b);  // MDC de valores absolutos; gcd(0,0) = 0
  // Impressão decimal sem depender de fluxo — usada pelo formatador e por diagnotico.
  // [POLÍTICA DE STRINGS docs/politica_strings.md] Borda de apresentação declarada.
  SYMMATH_API std::string to_decimal() const;

  // --- comparação ------------------------------------------------------------
  SYMMATH_API friend bool operator==(const Integer& a, const Integer& b) { return a.compare(b) == 0; }
  SYMMATH_API friend bool operator!=(const Integer& a, const Integer& b) { return !(a == b); }
  SYMMATH_API friend bool operator<(const Integer& a, const Integer& b) { return a.compare(b) < 0; }
  SYMMATH_API friend bool operator<=(const Integer& a, const Integer& b) { return a.compare(b) <= 0; }
  SYMMATH_API friend bool operator>(const Integer& a, const Integer& b) { return b < a; }
  SYMMATH_API friend bool operator>=(const Integer& a, const Integer& b) { return b <= a; }

 private:
  int compare(const Integer& other) const;   // ordena primeiro por sinal, depois magnitude

  friend std::size_t hash_integer(const Integer& value) noexcept;

  Limbs magnitude_;    // [INLINE-LIMBS] palavras little-endian + sinal no meta-word; vazio == zero
};

// Impressão decimal (borda textual). Única forma de converter em string.
#ifdef SYMMATH_NO_IO
// Perfil embarcado: sem stream. Use to_decimal() e escreva no seu visor.
#else
SYMMATH_API std::ostream& operator<<(std::ostream& os, const Integer& value);
#endif

// Hash definido fora do header para não vazar a representação no ponto público.
SYMMATH_API std::size_t hash_integer(const Integer& value) noexcept;

// Resultado de divisão inteira: quociente truncado e resto com o sinal do DIVIDENDO.
struct IntegerDivision { Integer quotient; Integer remainder; };

}  // namespace symmath

// [ROM-02] Extern template: a instancia explicita vive em src/core/integer.cpp.
extern template class std::vector<symmath::Integer>;

namespace std {
template <>
struct hash<symmath::Integer> {
  SYMMATH_API std::size_t operator()(const symmath::Integer& value) const noexcept {
    return symmath::hash_integer(value);
  }
};
}  // namespace std
