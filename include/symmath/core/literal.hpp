// Literal numerico estruturado — sem representacao textual na semantica.
//
// Um numero e um par de inteiros normalizado (denominador positivo, gcd == 1).
// Neste estagio nao existe aritmetica: apenas construcao, comparacao e leitura,
// o suficiente para que a AST carregue constantes de forma tipada.
#pragma once

#include <functional>
#include <iosfwd>

namespace symmath {

class Literal {
 public:
  Literal() = default;
  Literal(long long numerator);
  Literal(long long numerator, long long denominator);

  long long numerator() const { return numerator_; }
  long long denominator() const { return denominator_; }

  bool is_zero() const { return numerator_ == 0; }
  bool is_one() const { return numerator_ == 1 && denominator_ == 1; }
  bool is_negative() const { return numerator_ < 0; }
  bool is_integer() const { return denominator_ == 1; }
  int sign() const { return (numerator_ > 0) - (numerator_ < 0); }

  friend bool operator==(const Literal& a, const Literal& b) {
    return a.numerator_ == b.numerator_ && a.denominator_ == b.denominator_;
  }
  friend bool operator!=(const Literal& a, const Literal& b) { return !(a == b); }
  friend bool operator<(const Literal& a, const Literal& b) {
    return a.numerator_ * b.denominator_ < b.numerator_ * a.denominator_;
  }

 private:
  long long numerator_ = 0;
  long long denominator_ = 1;
};

long long igcd(long long a, long long b);

std::ostream& operator<<(std::ostream& os, const Literal& value);

}  // namespace symmath

namespace std {
template <>
struct hash<symmath::Literal> {
  std::size_t operator()(const symmath::Literal& value) const noexcept {
    return std::hash<long long>()(value.numerator()) * 31 +
           std::hash<long long>()(value.denominator());
  }
};
}  // namespace std
