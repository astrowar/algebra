// Literal numérico estruturado — par de inteiros ARBITRÁRIOS normalizado (D7, opção B).
//
// Representação: numerador/denominador em `Integer`, com invariantes de forma canônica:
//   * denominador > 0;
//   * mdc(|numerador|, denominador) == 1;
//   * zero tem denominador 1.
//
// O que mudou em relação ao corpo anterior (`long long`): não existe mais teto. Casos que antes
// lançavam `std::overflow_error` agora são apenas números válidos —
//   Literal(LLONG_MIN, -1)  -> 2^63, representável como inteiro arbitrário
//   Literal(4, -2)          -> -2 (normalização de sinal e redução continuam valendo)
// A única exceção que continua lançando é entrada inválida de verdade: denominador zero.
//
// C1 vale aqui também: um `Literal` é imutável; a normalização acontece na construção e devolve
// novo valor, sem cache compartilhado nem estado global.
#pragma once

#include <functional>
#include <iosfwd>

#include "symmath/core/integer.hpp"

namespace symmath {

class Literal {
 public:
  Literal() = default;                                   // zero = 0/1
  Literal(const Integer& numerator);                     // n/1
  Literal(const Integer& numerator, const Integer& denominator);

  // Conveniências para o caso comum (inteiros pequenos). Explícitas de propósito: caminhos
  // canônicos são `number()`/`rational()`, e conversão implícita esconderia numeral onde o
  // leitor espera expressão.
  explicit Literal(long long value);
  explicit Literal(long long numerator, long long denominator);

  // Acessores: agora devolvem INTEROS, não long long. Quem precisar de `long long` deve chamar
  // `to_long_long()` explicitamente e aceitar que ele LANÇA fora do intervalo — é melhor que
  // truncar em silêncio, que era exatamente o comportamento que esta decisão veio eliminar.
  const Integer& numerator() const { return numerator_; }
  const Integer& denominator() const { return denominator_; }

  bool is_zero() const { return numerator_.is_zero(); }
  bool is_one() const { return numerator_ == Integer{1} && denominator_ == Integer{1}; }
  bool is_negative() const { return numerator_.is_negative(); }
  bool is_integer() const { return denominator_ == Integer{1}; }
  int sign() const { return numerator_.sign(); }

  friend bool operator==(const Literal& a, const Literal& b) {
    return a.numerator_ == b.numerator_ && a.denominator_ == b.denominator_;
  }
  friend bool operator!=(const Literal& a, const Literal& b) { return !(a == b); }
  // Conjunto completo, simétrico ao de Integer: ter só `<` obrigava o chamador a escrever
  // !(b < a), que é onde nascem os erros de sinal trocado.
  friend bool operator<=(const Literal& a, const Literal& b) { return !(b < a); }
  friend bool operator>(const Literal& a, const Literal& b) { return b < a; }
  friend bool operator>=(const Literal& a, const Literal& b) { return !(a < b); }

  friend bool operator<(const Literal& a, const Literal& b) {
    // Comparação cruzada exata: a/b < c/d ⇔ a*d < c*b com b,d > 0. Sem truncamento e sem
    // estimativa — os operandos são inteiros arbitrários.
    return (a.numerator_ * b.denominator_) < (b.numerator_ * a.denominator_);
  }

 private:
  Integer numerator_;
  Integer denominator_{1};
};

// MDC sobre inteiros arbitrários; mantém o nome histórico para os testes de normalização.
Integer igcd(const Integer& a, const Integer& b);

std::ostream& operator<<(std::ostream& os, const Literal& value);

}  // namespace symmath

namespace std {
template <>
struct hash<symmath::Literal> {
  std::size_t operator()(const symmath::Literal& value) const noexcept {
    return std::hash<symmath::Integer>{}(value.numerator()) ^
           (std::hash<symmath::Integer>{}(value.denominator()) << 1u);
  }
};
}  // namespace std