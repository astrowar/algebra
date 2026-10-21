#pragma once
// ── Polynomial → Expr conversion ─────────────────────────────────────────────
// Convert a CoefficientMap (polynomial detail) back into an Expr tree.
// Used by expand for integer power expansion, and by collect/factor for
// reconstructing results.
//
//   Empty map            → Number(0)
//   Empty monomial        → Number(coeff)   (constant term)
//   Single monomial c·x^n → Mul(Number(c), Pow(Variable(x), n))
//   Multiple monomials    → left-leaning Add chain
//
// Coefficients are Rational; they print as "3/2" etc. Negative coefficients
// produce a Neg wrapper around the term.

#include <algebra/expr/expr.hpp>
#include <algebra/polynomial/polynomial_detail.hpp>

#include <algorithm>
#include <memory>
#include <utility>

namespace algebra {
namespace detail {
namespace polynomial {

[[nodiscard]] auto from_polynomial(const CoefficientMap& m)
    -> UExpr;

}  // namespace polynomial
}  // namespace detail
}  // namespace algebra
