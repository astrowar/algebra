// Rational: par de inteiros arbitrários normalizado (D7, opção B). A normalização acontece uma só
// vez, na construção; depois o valor é imutável e comparável sem trabalho extra.
#include "symmath/core/rational_value.hpp"
#include "symmath/core/trap.hpp"

#include "internal/sqrt_detail.hpp"  // [L-EXACT-SQRT] dono único da matemática (detail::exact_sqrt)

#include <numeric>

namespace symmath {

// [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho.
Rational::~Rational() = default;
Rational::Rational(const Rational&) = default;
Rational::Rational(Rational&&) = default;
Rational& Rational::operator=(const Rational&) = default;
Rational& Rational::operator=(Rational&&) = default;

// [ROM-01 C] Corpo explicito equivalente ao NSDMI anterior: numerador zero (Integer padrao),
// denominador 1 — o mesmo "zero = 0/1" documentado.
Rational::Rational() : denominator_{1} {}

bool Rational::is_zero() const { return numerator_.is_zero(); }
bool Rational::is_one() const {
  return numerator_ == Integer{1} && denominator_ == Integer{1};
}
bool Rational::is_negative() const { return numerator_.is_negative(); }
bool Rational::is_integer() const { return denominator_ == Integer{1}; }
int Rational::sign() const { return numerator_.sign(); }

bool operator==(const Rational& a, const Rational& b) {
  return a.numerator_ == b.numerator_ && a.denominator_ == b.denominator_;
}
bool operator!=(const Rational& a, const Rational& b) { return !(a == b); }
// Comparacao cruzada exata: a/b < c/d <=> a*d < c*b com b,d > 0. Sem truncamento e sem
// estimativa — os operandos sao inteiros arbitrarios.
bool operator<(const Rational& a, const Rational& b) {
  return (a.numerator_ * b.denominator_) < (b.numerator_ * a.denominator_);
}

Rational::Rational(const Integer& numerator) : numerator_(numerator), denominator_{1} {}

Rational::Rational(const Integer& numerator, const Integer& denominator) {
  if (denominator.is_zero()) reject("Rational: denominador zero");

  // [PERF] Fast-paths sem gcd/divisoes: zero e denominador ±1 sao os casos
  // dominantes em CanonPoly e nao precisam de normalizacao Euclidiana.
  if (numerator.is_zero()) {
    numerator_ = Integer{};
    denominator_ = Integer{1};
    return;
  }
  if (denominator == Integer{1} || denominator == Integer{-1}) {
    numerator_ = denominator == Integer{-1} ? -numerator : numerator;
    denominator_ = Integer{1};
    return;
  }

  // [PERF] Both operands fit in long long: normalize with uint64 gcd
  // instead of the big-int Euclid loop (divmod per step). Covers the
  // dominant small-coefficient cases; larger magnitudes fall through.
  if (numerator.fits_long_long() && denominator.fits_long_long()) {
    const auto magnitude_of = [](long long v) -> unsigned long long {
      return v < 0 ? static_cast<unsigned long long>(-(v + 1)) + 1ull
                   : static_cast<unsigned long long>(v);
    };
    unsigned long long n_mag = magnitude_of(numerator.to_long_long());
    unsigned long long d_mag = magnitude_of(denominator.to_long_long());
    const unsigned long long g = std::gcd(n_mag, d_mag);
    n_mag /= g;
    d_mag /= g;
    Integer num = Integer::from_unsigned(n_mag);
    if (numerator.is_negative() != denominator.is_negative() && n_mag != 0ull)
      num = -num;
    numerator_ = num;
    denominator_ = Integer::from_unsigned(d_mag);
    return;
  }

  // Sinal vive no numerador: -3/2 e 3/-2 são o MESMO número e precisam ser iguais.
  Integer normalized = denominator.is_negative() ? -numerator : numerator;
  Integer magnitude_d = denominator.abs();

  const Integer divisor = gcd(normalized.abs(), magnitude_d);
  if (!divisor.is_zero()) {
    normalized = normalized / divisor;
    magnitude_d = magnitude_d / divisor;
  }
  if (normalized.is_zero()) magnitude_d = Integer{1};   // zero é sempre 0/1

  numerator_ = normalized;
  denominator_ = magnitude_d;
}

Rational::Rational(long long value) : numerator_{Integer{value}}, denominator_{1} {}

Rational::Rational(long long numerator, long long denominator)
    : Rational{Integer{numerator}, Integer{denominator}} {}

Rational Rational::from_normalized(const Integer& numerator, const Integer& denominator) {
  // Pré-condição do chamador (documentada no header): gcd == 1 e denominador > 0.
  // Sem verificação — o ganho é justamente pular o gcd Euclidiano sobre potências.
  Rational r;
  r.numerator_ = numerator;
  r.denominator_ = denominator;
  return r;
}

Integer igcd(const Integer& a, const Integer& b) { return gcd(a, b); }

// [L-EXACT-SQRT] Face pública: delega à implementação única interna. A classificação
// da recusa usa só o sinal (negativo) — existência é decidida por detail::exact_sqrt.

ExactSqrtResult exact_sqrt_report(const Rational& value) {
  ExactSqrtResult result;
  if (value.is_negative()) {
    result.refusal = ExactSqrtRefusal::NegativeRadicand;
    return result;
  }
  const auto root = detail::exact_sqrt(value);
  if (!root) {
    result.refusal = ExactSqrtRefusal::NotPerfectSquare;
    return result;
  }
  result.root = *root;
  result.refusal = ExactSqrtRefusal::None;
  return result;
}

ExactSqrtResult exact_sqrt_report(const Integer& value) { return exact_sqrt_report(Rational(value)); }

std::optional<Rational> exact_sqrt(const Rational& value) { return exact_sqrt_report(value).root; }

std::optional<Rational> exact_sqrt(const Integer& value) { return exact_sqrt_report(value).root; }


// --- métodos extraídos do header (declarações ficam no .hpp) ---

SYMMATH_API const Integer& Rational::numerator() const { return numerator_; }

SYMMATH_API const Integer& Rational::denominator() const { return denominator_; }

SYMMATH_API bool operator<=(const Rational& a, const Rational& b) { return !(b < a); }

SYMMATH_API bool operator>(const Rational& a, const Rational& b) { return b < a; }

SYMMATH_API bool operator>=(const Rational& a, const Rational& b) { return !(a < b); }

}  // namespace symmath
namespace std {
SYMMATH_API std::size_t hash<symmath::Rational>::operator()(const symmath::Rational& value) const noexcept {
    return std::hash<symmath::Integer>{}(value.numerator()) ^
           (std::hash<symmath::Integer>{}(value.denominator()) << 1u);
  }
}  // namespace std

// [ROM-02] Instancia explicita de std::vector<Rational> (par com o extern template do header).
template class std::vector<symmath::Rational>;
