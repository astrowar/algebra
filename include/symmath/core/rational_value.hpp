// Rational — o VALOR numérico exato do projeto: quociente de dois inteiros arbitrários normalizado.
#pragma once
#include "symmath/core/api.hpp"

#include <functional>
#include <iosfwd>

#include "symmath/core/integer.hpp"

namespace symmath {

class Rational {
 public:
  SYMMATH_API Rational() = default;                                   // zero = 0/1
  // [ROM-01] Membros especiais fora de linha (definidos com = default em rational_value.cpp).
  SYMMATH_API ~Rational();
  SYMMATH_API Rational(const Rational&);
  SYMMATH_API Rational(Rational&&);
  SYMMATH_API Rational& operator=(const Rational&);
  SYMMATH_API Rational& operator=(Rational&&);
  SYMMATH_API Rational(const Integer& numerator);                     // n/1
  SYMMATH_API Rational(const Integer& numerator, const Integer& denominator);

  // Conveniências para o caso comum (inteiros pequenos). Explícitas de propósito: caminhos
  // canônicos são `number()`/`rational()`, e conversão implícita esconderia numeral onde o
  // leitor espera expressão.
  SYMMATH_API explicit Rational(long long value);
  SYMMATH_API explicit Rational(long long numerator, long long denominator);

  // Acessores: agora devolvem INTEROS, não long long. Quem precisar de `long long` deve chamar
  // `to_long_long()` explicitamente e aceitar que ele LANÇA fora do intervalo — é melhor que
  // truncar em silêncio, que era exatamente o comportamento que esta decisão veio eliminar.
  SYMMATH_API const Integer& numerator() const { return numerator_; }
  SYMMATH_API const Integer& denominator() const { return denominator_; }

  SYMMATH_API bool is_zero() const { return numerator_.is_zero(); }
  SYMMATH_API bool is_one() const { return numerator_ == Integer{1} && denominator_ == Integer{1}; }
  SYMMATH_API bool is_negative() const { return numerator_.is_negative(); }
  SYMMATH_API bool is_integer() const { return denominator_ == Integer{1}; }
  SYMMATH_API int sign() const { return numerator_.sign(); }

  SYMMATH_API friend bool operator==(const Rational& a, const Rational& b) {
    return a.numerator_ == b.numerator_ && a.denominator_ == b.denominator_;
  }
  SYMMATH_API friend bool operator!=(const Rational& a, const Rational& b) { return !(a == b); }
  // Conjunto completo, simétrico ao de Integer: ter só `<` obrigava o chamador a escrever
  // !(b < a), que é onde nascem os erros de sinal trocado.
  SYMMATH_API friend bool operator<=(const Rational& a, const Rational& b) { return !(b < a); }
  SYMMATH_API friend bool operator>(const Rational& a, const Rational& b) { return b < a; }
  SYMMATH_API friend bool operator>=(const Rational& a, const Rational& b) { return !(a < b); }

  SYMMATH_API friend bool operator<(const Rational& a, const Rational& b) {
    // Comparação cruzada exata: a/b < c/d ⇔ a*d < c*b com b,d > 0. Sem truncamento e sem
    // estimativa — os operandos são inteiros arbitrários.
    return (a.numerator_ * b.denominator_) < (b.numerator_ * a.denominator_);
  }

 private:
  Integer numerator_;
  Integer denominator_{1};
};

// MDC sobre inteiros arbitrários; mantém o nome histórico para os testes de normalização.
SYMMATH_API Integer igcd(const Integer& a, const Integer& b);

#ifdef SYMMATH_NO_IO
// Perfil embarcado: numerador/denominador ficam acessíveis; impressão é tarefa do visor.
#else
SYMMATH_API std::ostream& operator<<(std::ostream& os, const Rational& value);
#endif

}  // namespace symmath

namespace std {
template <>
struct hash<symmath::Rational> {
  SYMMATH_API std::size_t operator()(const symmath::Rational& value) const noexcept {
    return std::hash<symmath::Integer>{}(value.numerator()) ^
           (std::hash<symmath::Integer>{}(value.denominator()) << 1u);
  }
};
}  // namespace std
