#pragma once
// ── Polynomial operations: division, GCD, remainder ──────────────────────────
// Public wrappers (polynomial_divide, polynomial_gcd, polynomial_remainder)
// over the internal CoefficientMap machinery. The core long-division algorithm
// works on monomial-ordered CoefficientMaps; for univariate polynomials it
// degenerates to standard polynomial long division.
//
//   polynomial_divide(a, b, var)  → pair<Expr, Expr> (quotient, remainder)
//   polynomial_gcd(a, b, var)    → Expr
//   polynomial_remainder(a, b, var) → Expr

#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/expr/expr.hpp>

#include <algorithm>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {
namespace detail {
namespace poly_ops {

using polynomial::CoefficientMap;
using polynomial::Monomial;

// The "leading" monomial under the layer's monomial order: `MonomialLess`
// (graded reverse lexicographic, `polynomial_detail.hpp`, R31) is the
// comparator the `CoefficientMap` is keyed on, so `rbegin()` is the max.
[[nodiscard]] auto leading_monomial(const CoefficientMap& m) -> const Monomial&;

[[nodiscard]] auto leading_coeff(const CoefficientMap& m) -> const Rational&;

// True when every variable in `divisor` appears in `dividend` with ≥ exponent.
[[nodiscard]] auto monomial_divides(const Monomial& divisor,
                                    const Monomial& dividend) -> bool;

// dividend / divisor as monomials (exponent subtraction; remove zeros).
[[nodiscard]] auto monomial_div(const Monomial& dividend,
                                const Monomial& divisor) -> Monomial;

// Polynomial long division: dividend = quotient * divisor + remainder.
// Requires that the leading term of divisor divides the leading term of
// dividend at every step (guaranteed for univariate polynomials).
// On coefficient overflow the quotient comes back empty and the dividend is
// returned as the remainder: an aborted expansion is "nothing proved", and the
// GCD loop reads the empty quotient as "stop".
auto divide(CoefficientMap dividend, const CoefficientMap& divisor)
    -> std::pair<CoefficientMap, CoefficientMap>;

// Euclidean GCD on the *global* monomial order: gcd(a, b) = gcd(b, a mod b);
// normalize leading coeff to 1. Correct for univariate inputs and whenever
// one side is a genuine multiple of the other; it is *not* a complete
// multivariate GCD — for that see `gcd_multivariate` (polynomial_gcd.hpp),
// which the public `polynomial_gcd` now uses.
[[nodiscard]] auto gcd(CoefficientMap a, CoefficientMap b)
    -> CoefficientMap;

}  // namespace poly_ops
}  // namespace detail

// ── Public API ────────────────────────────────────────────────────────────────

// Divide univariate polynomial `a` by `b` (both in `var`).
// Returns (quotient, remainder) as Expr trees.
// Refusal contract (never an exception): if a side is not a polynomial, the
// arithmetic overflows, or `b` simplifies to the zero polynomial, no division
// is performed and the two expanded inputs come back unchanged.
[[nodiscard]] auto polynomial_divide(UExpr a,
                                     UExpr b,
                                     std::string_view var)
    -> std::pair<UExpr, UExpr>;

// GCD of two univariate polynomials (monic normalization).
[[nodiscard]] auto polynomial_gcd(UExpr a,
                                  UExpr b,
                                  std::string_view var)
    -> UExpr;

// Remainder of polynomial `a` divided by `b`. On the same refusals as
// polynomial_divide the dividend is returned unchanged (no remainder was
// computed) — again reported, not thrown.
[[nodiscard]] auto polynomial_remainder(UExpr a,
                                        UExpr b,
                                        std::string_view var)
    -> UExpr;

}  // namespace algebra
