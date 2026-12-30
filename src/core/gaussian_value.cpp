// gaussian_value.cpp — corpo da fachada Q(i). Aritmética: TODA em internal/gauss_detail.hpp sobre
// canon_rat_* (dona única; este TU é somente a borda pública + colapsos REP01). Ver header.
#include "symmath/core/gaussian_value.hpp"

#include "internal/gauss_detail.hpp"
#include "symmath/core/numeric_core.hpp"   // borda gaussian->double passa pela mesma borda declarationada

namespace symmath {

GaussianValue::~GaussianValue() = default;
GaussianValue::GaussianValue(const GaussianValue&) = default;
GaussianValue::GaussianValue(GaussianValue&&) noexcept = default;
GaussianValue& GaussianValue::operator=(const GaussianValue&) = default;
GaussianValue& GaussianValue::operator=(GaussianValue&&) noexcept = default;

bool operator==(const GaussianValue& left, const GaussianValue& right) {
  return left.real_ == right.real_ && left.imaginary_ == right.imaginary_;
}

GaussianValue::GaussianValue(Rational real_part, Rational imaginary_part)
    : real_(std::move(real_part)), imaginary_(std::move(imaginary_part)) {}

GaussianValue gaussian_value(Rational real_part, Rational imaginary_part) {
  return GaussianValue(std::move(real_part), std::move(imaginary_part));
}

namespace {
/**
 * @details Converte um GaussianValue no par interno do detalhe.
 * @param value Valor convertido.
 * @return Par (re, im).
 */
detail::Gauss to_pair(const GaussianValue& value) {
  return detail::Gauss{value.real_part(), value.imaginary_part()};
}
/**
 * @details Constrói um GaussianValue a partir de um par interno.
 * @param pair Par (re, im).
 * @return Valor em Q(i).
 */
GaussianValue from_pair(const detail::Gauss& pair) {
  return gaussian_value(pair.re, pair.im);
}
}  // namespace

bool GaussianValue::is_zero() const { return detail::gauss_is_zero(to_pair(*this)); }

GaussianValue gaussian_neg(const GaussianValue& value) {
  return from_pair(detail::gauss_neg(to_pair(value)));
}

GaussianValue gaussian_add(const GaussianValue& left, const GaussianValue& right) {
  return from_pair(detail::gauss_add(to_pair(left), to_pair(right)));
}

GaussianValue gaussian_sub(const GaussianValue& left, const GaussianValue& right) {
  return from_pair(detail::gauss_sub(to_pair(left), to_pair(right)));
}

GaussianValue gaussian_mul(const GaussianValue& left, const GaussianValue& right) {
  return from_pair(detail::gauss_mul(to_pair(left), to_pair(right)));
}

std::optional<GaussianValue> gaussian_div(const GaussianValue& numerator,
                                          const GaussianValue& denominator) {
  const auto quotient = detail::gauss_div(to_pair(numerator), to_pair(denominator));
  if (!quotient) return std::nullopt;   // divisor zero: AUSÊNCIA nomeada, nunca inf/NaN
  return from_pair(*quotient);
}

// REVIEW(contract)[likely]: gaussian_pow has no exponent cap (unlike exact_power <=64 / interval pow <=1024); exponent near ULL_MAX squares rationals 64 times, bit length doubling each time, so it exhausts memory instead of refusing.
std::optional<GaussianValue> gaussian_pow(const GaussianValue& base, unsigned long long exponent) {
  const auto powered = detail::gauss_pow(to_pair(base), exponent);
  if (!powered) return std::nullopt;
  return from_pair(*powered);
}

std::optional<GaussianValue> gaussian_pow_signed(const GaussianValue& base, long long exponent) {
  if (exponent >= 0)
    return gaussian_pow(base, static_cast<unsigned long long>(exponent));
  const auto positive = gaussian_pow(base, 0ULL - static_cast<unsigned long long>(exponent));
  if (!positive) return std::nullopt;   // base zero elevado a negativo: ausência (0^negativo)
  const auto inverted = detail::gauss_inv(to_pair(*positive));
  if (!inverted) return std::nullopt;   // potência positiva zero (base zero): ausência
  return from_pair(*inverted);
}

std::optional<Rational> gaussian_collapsed_rational(const GaussianValue& value) {
  return detail::gauss_real_if_collapse(to_pair(value));
}

std::optional<double> gaussian_to_double(const GaussianValue& value) {
  // Borda declarationada: double carrega o mundo REAL — im != 0 é AUSÊNCIA (não se descarta a
  // parte imaginária em silêncio; precedência promote_mixed/to_double da facade vizinha).
  const auto collapsed = gaussian_collapsed_rational(value);
  if (!collapsed) return std::nullopt;
  return NumericValue(*collapsed).to_double();
}

}  // namespace symmath