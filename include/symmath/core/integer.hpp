// Inteiro arbitrário de precisão — decisão D7, opção B (implementação própria, base 2^32).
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

#include <functional>
#include <iosfwd>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace symmath {

struct IntegerDivision;

class Integer {
 public:
  Integer() = default;                       // zero
  explicit Integer(long long value);         // explícito: numeral escrito vira Integer por decisão
  explicit Integer(long long magnitude, bool negative);   // conveniência interna/documentada

  // Borda de parsing: aceita sinal opcional e dígitos decimais. Texto não é semântica aqui —
  // é como um número chega de fora (configuração, leitura de arquivo, REPL futuro).
  static Integer from_decimal(std::string_view digits);

  // --- consultas -------------------------------------------------------------
  bool is_zero() const { return magnitude_.empty(); }
  bool is_negative() const { return negative_; }
  int sign() const;                          // -1, 0, +1
  std::size_t limbs() const { return magnitude_.size(); }        // palavras de 32 bits
  int bit_length() const;                    // quantidade de bits da magnitude
  bool fits_long_long() const;               // cabe em long long?
  long long to_long_long() const;            // LANÇA std::overflow_error se não couber

  // --- aritmética (sempre devolvendo novo valor) ------------------------------
  Integer operator-() const;                 // inverte sinal (zero continua zero)
  Integer operator+(const Integer& other) const;
  Integer operator-(const Integer& other) const { return *this + (-other); }
  Integer operator*(const Integer& other) const;

  // Quociente e resto juntos: a divisão inteira é a peça de que `gcd` e a redução de racionais
  // precisam, então expomos os dois resultados sem ambiguidade sobre o sinal do resto. O tipo fica
  // FORA da classe porque um membro aninhado não pode conter o próprio tipo incompleto.
  IntegerDivision divmod(const Integer& divisor) const;   // LANÇA std::domain_error se divisor == 0

  // Definidas fora do header: dependem de IntegerDivision, completo só depois da classe.
  Integer operator/(const Integer& divisor) const;
  Integer operator%(const Integer& divisor) const;

  Integer abs() const { return negative_ ? -(*this) : *this; }
  Integer pow(unsigned exponent) const;      // exponenciação por quadrados binários
  friend Integer gcd(Integer a, Integer b);  // MDC de valores absolutos; gcd(0,0) = 0
  // Impressão decimal sem depender de fluxo — usada pelo formatador e por diagnotico.
  std::string to_decimal() const;

  // --- comparação ------------------------------------------------------------
  friend bool operator==(const Integer& a, const Integer& b) { return a.compare(b) == 0; }
  friend bool operator!=(const Integer& a, const Integer& b) { return !(a == b); }
  friend bool operator<(const Integer& a, const Integer& b) { return a.compare(b) < 0; }
  friend bool operator<=(const Integer& a, const Integer& b) { return a.compare(b) <= 0; }
  friend bool operator>(const Integer& a, const Integer& b) { return b < a; }
  friend bool operator>=(const Integer& a, const Integer& b) { return b <= a; }

 private:
  int compare(const Integer& other) const;   // ordena primeiro por sinal, depois magnitude
  int bit_at(int index) const;               // bit da magnitude, para a divisão longa
  void set_bit(int index, bool value);       // usado pela divisão longa
  void shift_left_bits(int count);           // idem
  friend std::size_t hash_integer(const Integer& value) noexcept;

  std::vector<std::uint32_t> magnitude_;     // ordem pequena-endiana; vazio == zero
  bool negative_ = false;                    // sempre false quando magnitude_ está vazia
};

// Impressão decimal (borda textual). Única forma de converter em string.
std::ostream& operator<<(std::ostream& os, const Integer& value);

// Hash definido fora do header para não vazar a representação no ponto público.
std::size_t hash_integer(const Integer& value) noexcept;

// Resultado de divisão inteira: quociente truncado e resto com o sinal do DIVIDENDO.
struct IntegerDivision { Integer quotient; Integer remainder; };

}  // namespace symmath

namespace std {
template <>
struct hash<symmath::Integer> {
  std::size_t operator()(const symmath::Integer& value) const noexcept {
    return symmath::hash_integer(value);
  }
};
}  // namespace std