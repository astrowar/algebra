// sqrt_detail.cpp — implementations of the shared exact-arithmetic square-root primitives.
// See sqrt_detail.hpp for the contract. D6-move (owner queue 2026-12-16): PURE relocation from
// src/solver/solve_detail.cpp; bodies copied verbatim so behavior is byte-identical.
#include "internal/sqrt_detail.hpp"

namespace symmath {
namespace detail {

/**
 * @details Calcula a raiz quadrada inteira por defeito de um Integer não negativo.
 * @return Maior inteiro cuja quadrado não excede `value`.
 */
Integer isqrt_floor(const Integer& value) {
  if (value.is_zero()) return Integer{0};
  // REVIEW(defect)[confirmed]: isqrt_floor(Integer{-5}) -> nao termina (Newton com guess positiva e valor negativo oscila); expected guarda value < 0 (raiz floor indefinida) ou retorno nomeado.
  // Initial guess 2^ceil(bits/2) >= root; Newton with truncated division converges to the floor.
  Integer guess = Integer{2}.pow(static_cast<unsigned>((value.bit_length() + 1) / 2));
  while (true) {
    const Integer next = (guess + value / guess) / Integer{2};
    if (!(next < guess)) break;
    guess = next;
  }
  while (guess * guess > value) guess = guess - Integer{1};
  while ((guess + Integer{1}) * (guess + Integer{1}) <= value) guess = guess + Integer{1};
  return guess;
}

/**
 * @details Calcula a raiz quadrada exata de um racional, quando existe.
 * @return Raiz exata, ou std::nullopt quando numerador e denominador não são ambos quadrados perfeitos ou o valor é negativo.
 */
std::optional<Rational> exact_sqrt(const Rational& value) {
  if (value.is_negative()) return std::nullopt;
  const Integer root_num = isqrt_floor(value.numerator());
  const Integer root_den = isqrt_floor(value.denominator());
  if (root_num * root_num != value.numerator() || root_den * root_den != value.denominator())
    return std::nullopt;
  return Rational(root_num, root_den);
}

}  // namespace detail
}  // namespace symmath
