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

// Exact square root of a rational when it exists (numerator and denominator both perfect squares).
std::optional<Rational> exact_sqrt(const Rational& value);

// Integer floor square root by Newton iteration over arbitrary Integer (no int64 on the path).
Integer isqrt_floor(const Integer& value);

}  // namespace detail
}  // namespace symmath