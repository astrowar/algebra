// gauss_detail.cpp — definições extraídas do header correspondente
// (corpos inline movidos para .cpp; o header guarda só declarações).
#include "internal/gauss_detail.hpp"
#include <optional>
#include "internal/poly_canon.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath::detail {

/**
 * @details Testa se um par gaussiano é o zero de Q(i).
 * @return Verdadeiro quando parte real e imaginária são ambas zero.
 */
bool gauss_is_zero(const Gauss& value) { return value.re.is_zero() && value.im.is_zero(); }

/**
 * @details Colapsa um par gaussiano real para um racional, quando a parte imaginária é zero.
 * @return Parte real quando a parte imaginária é zero, ou std::nullopt para um gaussiano genuíno.
 */
std::optional<Rational> gauss_real_if_collapse(const Gauss& value) {
  if (value.im.is_zero()) return value.re;
  return std::nullopt;
}

/**
 * @details Nega um par gaussiano componente a componente.
 */
Gauss gauss_neg(const Gauss& value) {
  return Gauss{canon_rat_neg(value.re), canon_rat_neg(value.im)};
}

/**
 * @details Soma dois pares gaussianos componente a componente.
 */
Gauss gauss_add(const Gauss& a, const Gauss& b) {
  return Gauss{canon_rat_add(a.re, b.re), canon_rat_add(a.im, b.im)};
}

/**
 * @details Subtrai dois pares gaussianos componente a componente.
 */
Gauss gauss_sub(const Gauss& a, const Gauss& b) {
  return gauss_add(a, gauss_neg(b));
}

/**
 * @details Multiplica dois pares gaussianos em Q(i).
 */
Gauss gauss_mul(const Gauss& a, const Gauss& b) {
  const Rational re = canon_rat_add(canon_rat_mul(a.re, b.re), canon_rat_neg(canon_rat_mul(a.im, b.im)));
  const Rational im = canon_rat_add(canon_rat_mul(a.re, b.im), canon_rat_mul(a.im, b.re));
  return Gauss{re, im};
}

/**
 * @details Calcula o inverso exato de um par gaussiano por racionalização.
 * @return Inverso z⁻¹ = conj(z)/|z|², ou std::nullopt para o par zero.
 */
std::optional<Gauss> gauss_inv(const Gauss& z) {
  const Rational norm_sq = canon_rat_add(canon_rat_mul(z.re, z.re), canon_rat_mul(z.im, z.im));
  if (norm_sq.is_zero()) return std::nullopt;
  const auto re = canon_rat_div(z.re, norm_sq);
  const auto im = canon_rat_div(canon_rat_neg(z.im), norm_sq);
  if (!re || !im) return std::nullopt;
  return Gauss{*re, *im};
}

/**
 * @details Divide dois pares gaussianos em Q(i).
 * @return a/b, ou std::nullopt quando o divisor é o par zero.
 */
std::optional<Gauss> gauss_div(const Gauss& a, const Gauss& b) {
  const auto inverted = gauss_inv(b);
  if (!inverted) return std::nullopt;
  return gauss_mul(a, *inverted);
}

/**
 * @details Eleva um par gaussiano a um expoente inteiro não negativo por expoente binário.
 * @return Potência do par.
 */
// REVIEW(contract)[likely]: gauss_pow(0, 0) -> Gauss{1, 0} (loop zero iteracoes); expected nullopt sob DEC-13 como nos chamadores que guardam 0^0 antes de chamar.
std::optional<Gauss> gauss_pow(const Gauss& base, unsigned long long exponent) {
  Gauss result{Rational{1}, Rational{}};
  Gauss accumulator = base;
  while (exponent != 0) {
    if (exponent & 1ULL) result = gauss_mul(result, accumulator);
    accumulator = gauss_mul(accumulator, accumulator);
    exponent >>= 1;
  }
  return result;
}

}  // namespace symmath::detail
