#pragma once
// ── Together: put expression over a common denominator ────────────────────────
// together(1/x + 1/y) → (x + y) / (x * y)
//
// Uses the internal try_to_rational_form machinery to combine all terms over
// a common denominator, then converts back to Expr form.

#include <algebra/expr/expr.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/rational/rational_extract.hpp>
#include <algebra/simplify/simplify.hpp>

#include <memory>

namespace algebra {

// Put a rational expression over a common denominator.
// Returns the input unchanged if it cannot be expressed as a rational function.
[[nodiscard]] auto together(UExpr e) -> UExpr;

}  // namespace algebra
