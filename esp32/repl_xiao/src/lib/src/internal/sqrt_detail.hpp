// sqrt_detail.hpp — shared exact-arithmetic square-root primitives (D6-move: PURE relocation from
// src/solver/solve_detail.* per owner queue item 2026-12-16 "move pure exact_sqrt"). Zero behavior
// change: bodies were moved verbatim; every caller sees identical results. Namespace follows the
// house convention of the internal detail pairs (see rat_detail.hpp): symmath::detail.
#pragma once

#include <optional>

#include "symmath/core/integer.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace detail {

/**
 * @details Calcula a raiz quadrada exata de um racional, quando existe.
 * @return Raiz exata, ou std::nullopt quando numerador e denominador não são ambos quadrados perfeitos ou o valor é negativo.
 */
std::optional<Rational> exact_sqrt(const Rational& value);

/**
 * @details Calcula a raiz quadrada inteira por defeito de um Integer não negativo.
 * @return Maior inteiro cuja quadrado não excede `value`.
 */
Integer isqrt_floor(const Integer& value);

}  // namespace detail
}  // namespace symmath
