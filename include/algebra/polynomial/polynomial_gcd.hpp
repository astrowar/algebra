#pragma once
// ── Multivariate polynomial GCD (R31) ───────────────────────────────────────
// The leading-term Euclidean `poly_ops::gcd` is a *univariate* algorithm: it
// works when one polynomial is a genuine multiple of the other, but it stops
// the moment the leading term of the divisor does not divide the leading term
// of the remainder. Over several variables that stall is the *generic* case
// — `x^2y + xy^2` and `x^2 - y^2` both carry `x + y`, yet neither leading term
// divides the other, so the loop returned 1.
//
// This header adds the correct multivariate GCD, by the standard recursive
// decomposition: the gcd over ℚ[V] is the product of
//   (a) the gcd of the contents (the gcd of the coefficient polynomials in the
//       remaining variables — a *smaller* problem, recursing down to a field),
//   (b) the gcd of the primitive parts, computed with the subresultant
//       pseudo-remainder sequence so the coefficients never leave ℚ[V].
// A final verification gate makes the function *sound*: it either returns a
// common divisor that was checked to divide both sides, or 1 — it never
// returns a polynomial that does not divide both.
//
// The value is preserved throughout: the algorithm is exact (Rational
// coefficients, guarded arithmetic) and a step that would overflow or leave
// the polynomial grammar degrades to the honest answer 1.

#include <algebra/polynomial/polynomial_detail.hpp>

#include <string_view>
#include <vector>

namespace algebra::detail::poly_ops {

// Univariate-in-x view: x-exponent → coefficient (a polynomial in the
// remaining variables). Ascending key, so degree in x is rbegin()->first and
// the leading coefficient is rbegin()->second.
using Univariate = std::map<std::int64_t, polynomial::CoefficientMap>;

// Split a polynomial into its coefficients in `x` (each a polynomial in the
// other variables). Exponents that would leave the int64 range refuse.
[[nodiscard]] auto to_univariate(const polynomial::CoefficientMap& m,
                                 std::string_view x)
    -> std::optional<Univariate>;

// Re-expand an x-univariate polynomial into the full coefficient map.
[[nodiscard]] auto from_univariate(const Univariate& u, std::string_view x)
    -> polynomial::CoefficientMap;

// Highest power of x actually present (0 for the zero polynomial).
[[nodiscard]] auto x_degree(const Univariate& u) -> std::int64_t;

// Pseudo-remainder of `f` over `g` in R[x]: the unique remainder of degree in
// x below `g`, staying in R (no fraction coefficients) — the plain prem the
// subresultant sequence is built from. Refuses (nullopt) on overflow.
[[nodiscard]] auto pseudo_remainder(const Univariate& f, const Univariate& g)
    -> std::optional<Univariate>;

// The gcd of the R-coefficients of `u` (its content), as a CoefficientMap in
// the remaining variables — the recursion that makes a multivariate gcd work.
// A zero polynomial contributes an empty content (the neutral 1).
[[nodiscard]] auto content(const Univariate& u) -> polynomial::CoefficientMap;

// Make a CoefficientMap monic with a positive leading coefficient: divide by
// the leading coefficient (guarded) and flip the sign if it went negative.
[[nodiscard]] auto make_monic(polynomial::CoefficientMap m)
    -> polynomial::CoefficientMap;

// gcd of two polynomials over ℚ in *any* number of variables. Sound: the
// result always divides both inputs (verified), or is 1 when nothing common
// was found or a step was refused. Monic-normalized.
[[nodiscard]] auto gcd_multivariate(polynomial::CoefficientMap a,
                                     polynomial::CoefficientMap b)
    -> polynomial::CoefficientMap;

}  // namespace algebra::detail::poly_ops
