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
  /**
   * @details Cria uma magnitude vazia, equivalente a zero.
   */
  Limbs() = default;
  /**
   * @details Cria uma magnitude com count palavras preenchidas.
   * @param count Quantidade de palavras de 32 bits.
   * @param fill Valor inicial de cada palavra.
   */
  Limbs(std::size_t count, std::uint32_t fill);
  /**
   * @details Copia uma magnitude.
   * @param other Magnitude copiada.
   */
  Limbs(const Limbs& other);
  /**
   * @details Move uma magnitude, deixando a origem vazia.
   * @param other Magnitude movida.
   */
  Limbs(Limbs&& other) noexcept;
  /**
   * @details Atribui uma cópia de uma magnitude.
   * @param other Magnitude copiada.
   * @return Referência ao destino.
   */
  Limbs& operator=(const Limbs& other);
  /**
   * @details Atribui por movimento, deixando a origem vazia.
   * @param other Magnitude movida.
   * @return Referência ao destino.
   */
  Limbs& operator=(Limbs&& other) noexcept;
  /**
   * @details Libera o buffer heap da magnitude, se houver.
   */
  ~Limbs();

  /**
   * @details Testa se a magnitude está vazia.
   * @return true quando não há palavras.
   */
  bool empty() const;
  /**
   * @details Retorna a quantidade de palavras.
   * @return Número de palavras de 32 bits.
   */
  std::size_t size() const;

  /**
   * @details Acessa uma palavra mutável por índice.
   * @param index Índice da palavra.
   * @return Referência à palavra.
   * @note Índice fora do limite recusa via trap.
   */
  std::uint32_t& at(std::size_t index);
  /**
   * @details Acessa uma palavra constante por índice.
   * @param index Índice da palavra.
   * @return Referência constante à palavra.
   * @note Índice fora do limite recusa via trap.
   */
  const std::uint32_t& at(std::size_t index) const;
  /**
   * @details Acessa uma palavra mutável por operador de índice.
   * @param index Índice da palavra.
   * @return Referência à palavra.
   */
  std::uint32_t& operator[](std::size_t index);
  /**
   * @details Acessa uma palavra constante por operador de índice.
   * @param index Índice da palavra.
   * @return Referência constante à palavra.
   */
  const std::uint32_t& operator[](std::size_t index) const;

  /**
   * @details Retorna a última palavra da magnitude.
   * @return Palavra mais significativa.
   */
  std::uint32_t back() const;
  /**
   * @details Remove a última palavra da magnitude.
   * @note Magnitude vazia recusa via trap.
   */
  void pop_back();
  /**
   * @details Acrescenta uma palavra ao fim da magnitude.
   * @param limb Palavra acrescentada.
   */
  void push_back(std::uint32_t limb);
  /**
   * @details Redimensiona a magnitude preenchendo com fill.
   * @param count Novo tamanho.
   * @param fill Valor das palavras novas.
   */
  void resize(std::size_t count, std::uint32_t fill = 0u);

  /**
   * @details Testa se o sinal hospedado na magnitude é negativo.
   * @return true quando o sinal está marcado.
   */
  bool is_negative() const;
  /**
   * @details Define o sinal da magnitude.
   * @param negative true para negativo.
   */
  void set_negative(bool negative);
  /**
   * @details Limpa o sinal da magnitude.
   */
  void clear_sign();

  /**
   * @details Retorna o início da magnitude como ponteiro constante.
   * @return Ponteiro para a primeira palavra.
   */
  const std::uint32_t* begin() const;
  /**
   * @details Retorna o início da magnitude como ponteiro mutável.
   * @return Ponteiro para a primeira palavra.
   */
  std::uint32_t* begin();
  /**
   * @details Retorna o fim da magnitude como ponteiro constante.
   * @return Ponteiro após a última palavra.
   */
  const std::uint32_t* end() const;
  /**
   * @details Retorna o fim da magnitude como ponteiro mutável.
   * @return Ponteiro após a última palavra.
   */
  std::uint32_t* end();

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

  /**
   * @details Retorna o armazenamento mutável das palavras.
   * @return Ponteiro para as palavras, inline ou em heap.
   */
  std::uint32_t* data();
  /**
   * @details Retorna o armazenamento constante das palavras.
   * @return Ponteiro constante para as palavras.
   */
  const std::uint32_t* data() const;
  /**
   * @details Libera o buffer heap e volta ao armazenamento inline.
   */
  void discard_heap();
  /**
   * @details Garante capacidade para count palavras, dobrando o buffer quando necessário.
   * @param count Capacidade desejada.
   * @note Contagem acima de 2^31-1 recusa via trap.
   */
  void grow_to(std::size_t count);
};;

struct IntegerDivision;

class Integer {
 public:
  /**
   * @details Cria o inteiro zero.
   */
  SYMMATH_API Integer() = default;
  /**
   * @details Destrói o inteiro, liberando a magnitude.
   */
  SYMMATH_API ~Integer();
  /**
   * @details Copia um inteiro.
   * @param other Inteiro copiado.
   */
  SYMMATH_API Integer(const Integer&);
  /**
   * @details Move um inteiro.
   * @param other Inteiro movido.
   */
  SYMMATH_API Integer(Integer&&);
  /**
   * @details Atribui uma cópia de um inteiro.
   * @param other Inteiro copiado.
   * @return Referência ao destino.
   */
  SYMMATH_API Integer& operator=(const Integer&);
  /**
   * @details Atribui por movimento.
   * @param other Inteiro movido.
   * @return Referência ao destino.
   */
  SYMMATH_API Integer& operator=(Integer&&);
  /**
   * @details Cria um inteiro a partir de um long long.
   * @param value Valor inicial.
   */
  SYMMATH_API explicit Integer(long long value);
  /**
   * @details Cria um inteiro a partir de magnitude não negativa e sinal.
   * @param magnitude Magnitude absoluta.
   * @param negative true para negativo.
   * @note Magnitude negativa recusa via trap.
   */
  SYMMATH_API explicit Integer(long long magnitude, bool negative);
  /**
   * @details Cria um inteiro não negativo a partir de um unsigned long long.
   * @param value Valor inicial (até 2^64−1, incluindo magnitudes acima de LLONG_MAX).
   */
  SYMMATH_API static Integer from_unsigned(unsigned long long value);

  /**
   * @details Analisa um inteiro a partir de dígitos decimais com sinal opcional.
   * @param digits Texto decimal.
   * @return Inteiro analisado.
   * @note Entrada vazia, só sinal ou dígito inválido recusa via trap.
   */
  SYMMATH_API static Integer from_decimal(std::string_view digits);

  /**
   * @details Testa se o inteiro é zero.
   * @return true quando a magnitude é vazia.
   */
  SYMMATH_API bool is_zero() const;
  /**
   * @details Testa se o inteiro é negativo.
   * @return true quando o sinal está marcado.
   */
  SYMMATH_API bool is_negative() const;
  /**
   * @details Retorna o sinal do inteiro.
   * @return -1, 0 ou +1.
   */
  SYMMATH_API int sign() const;
  /**
   * @details Retorna a quantidade de palavras de 32 bits da magnitude.
   * @return Número de limbs.
   */
  SYMMATH_API std::size_t limbs() const;
  /**
   * @details Retorna o comprimento em bits da magnitude.
   * @return Número de bits; 0 para zero.
   */
  SYMMATH_API int bit_length() const;
  /**
   * @details Testa se o valor cabe em long long.
   * @return true quando representável, incluindo LLONG_MIN.
   */
  SYMMATH_API bool fits_long_long() const;
  /**
   * @details Converte o valor para long long.
   * @return Valor convertido.
   * @note Não representável recusa via trap de overflow.
   */
  SYMMATH_API long long to_long_long() const;

  /**
   * @details Retorna o oposto do inteiro.
   * @return Novo inteiro com sinal invertido; zero permanece zero.
   */
  SYMMATH_API Integer operator-() const;
  /**
   * @details Soma dois inteiros devolvendo um novo valor.
   * @param other Operando somado.
   * @return Soma, sem alterar os operandos.
   */
  SYMMATH_API Integer operator+(const Integer& other) const;
  /**
   * @details Subtrai outro inteiro devolvendo um novo valor.
   * @param other Operando subtraído.
   * @return Diferença, sem alterar os operandos.
   */
  SYMMATH_API Integer operator-(const Integer& other) const;
  /**
   * @details Multiplica dois inteiros devolvendo um novo valor.
   * @param other Fator multiplicado.
   * @return Produto, sem alterar os operandos.
   */
  SYMMATH_API Integer operator*(const Integer& other) const;

  /**
   * @details Divide por outro inteiro devolvendo quociente e resto juntos.
   * @param divisor Divisor.
   * @return Quociente truncado e resto com o sinal do dividendo.
   * @note Divisor zero recusa via trap.
   */
  SYMMATH_API IntegerDivision divmod(const Integer& divisor) const;

  /**
   * @details Retorna o quociente truncado da divisão inteira.
   * @param divisor Divisor.
   * @return Quociente truncado.
   * @note Divisor zero recusa via trap.
   */
  SYMMATH_API Integer operator/(const Integer& divisor) const;
  /**
   * @details Retorna o resto da divisão inteira com o sinal do dividendo.
   * @param divisor Divisor.
   * @return Resto.
   * @note Divisor zero recusa via trap.
   */
  SYMMATH_API Integer operator%(const Integer& divisor) const;

  /**
   * @details Retorna o valor absoluto do inteiro.
   * @return Novo inteiro não negativo.
   */
  SYMMATH_API Integer abs() const;
  /**
   * @details Eleva o inteiro a uma potência inteira por quadrados binários.
   * @param exponent Expoente não negativo.
   * @return Potência calculada.
   */
  SYMMATH_API Integer pow(unsigned exponent) const;
  /**
   * @details Calcula o máximo divisor comum dos valores absolutos.
   * @param a Primeiro inteiro.
   * @param b Segundo inteiro.
   * @return MDC; gcd(0, 0) é 0.
   */
  SYMMATH_API friend Integer gcd(Integer a, Integer b);
  /**
   * @details Converte o inteiro para sua representação decimal.
   * @return Texto decimal com sinal quando negativo.
   */
  SYMMATH_API std::string to_decimal() const;

  /**
   * @details Testa igualdade numérica entre inteiros.
   * @param a Primeiro inteiro.
   * @param b Segundo inteiro.
   * @return true quando representam o mesmo valor.
   */
  SYMMATH_API friend bool operator==(const Integer& a, const Integer& b);
  /**
   * @details Testa desigualdade numérica entre inteiros.
   * @param a Primeiro inteiro.
   * @param b Segundo inteiro.
   * @return true quando os valores diferem.
   */
  SYMMATH_API friend bool operator!=(const Integer& a, const Integer& b);
  /**
   * @details Testa se a é menor que b.
   * @param a Primeiro inteiro.
   * @param b Segundo inteiro.
   * @return true quando a < b.
   */
  SYMMATH_API friend bool operator<(const Integer& a, const Integer& b);
  /**
   * @details Testa se a é menor ou igual a b.
   * @param a Primeiro inteiro.
   * @param b Segundo inteiro.
   * @return true quando a <= b.
   */
  SYMMATH_API friend bool operator<=(const Integer& a, const Integer& b);
  /**
   * @details Testa se a é maior que b.
   * @param a Primeiro inteiro.
   * @param b Segundo inteiro.
   * @return true quando a > b.
   */
  SYMMATH_API friend bool operator>(const Integer& a, const Integer& b);
  /**
   * @details Testa se a é maior ou igual a b.
   * @param a Primeiro inteiro.
   * @param b Segundo inteiro.
   * @return true quando a >= b.
   */
  SYMMATH_API friend bool operator>=(const Integer& a, const Integer& b);

 private:
  /**
   * @details Compara com outro inteiro por sinal e magnitude.
   * @param other Inteiro comparado.
   * @return -1, 0 ou +1.
   */
  int compare(const Integer& other) const;

  /**
   * @details Calcula o hash de um inteiro.
   * @param value Inteiro hasheado.
   * @return Valor de hash.
   */
  friend std::size_t hash_integer(const Integer& value) noexcept;

  Limbs magnitude_;    // [INLINE-LIMBS] palavras little-endian + sinal no meta-word; vazio == zero
};;

// Impressão decimal (borda textual). Única forma de converter em string.
#ifdef SYMMATH_NO_IO
// Perfil embarcado: sem stream. Use to_decimal() e escreva no seu visor.
#else
/**
 * @details Imprime o inteiro decimal em um stream.
 * @param os Stream de saída.
 * @param value Inteiro impresso.
 * @return O stream.
 */
SYMMATH_API std::ostream& operator<<(std::ostream& os, const Integer& value);
#endif

/**
 * @details Calcula o hash de um inteiro.
 * @param value Inteiro hasheado.
 * @return Valor de hash derivado de sinal e palavras.
 */
SYMMATH_API std::size_t hash_integer(const Integer& value) noexcept;

// Resultado de divisão inteira: quociente truncado e resto com o sinal do DIVIDENDO.
struct IntegerDivision { Integer quotient; Integer remainder; };;

}  // namespace symmath

// [ROM-02] Extern template: a instancia explicita vive em src/core/integer.cpp.
extern template class std::vector<symmath::Integer>;

namespace std {
template <>
struct hash<symmath::Integer> {
  SYMMATH_API std::size_t operator()(const symmath::Integer& value) const noexcept;
};;
}  // namespace std
