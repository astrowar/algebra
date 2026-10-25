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
//
// NOTE: this value-only adapter CANNOT tell a genuinely-coprime pair (the true
// gcd is 1) from a step that *refused* on a resource limit / overflow (which also
// degrades to 1). Callers that must distinguish the two should use
// `gcd_multivariate_checked` below.
[[nodiscard]] auto gcd_multivariate(const polynomial::CoefficientMap& a,
                                     const polynomial::CoefficientMap& b)
    -> polynomial::CoefficientMap;

// ── Checked GCD: completion is distinguishable from refusal ─────────────────
//
// A value-only gcd returning `1` is ambiguous: it is either the *completed*
// answer (the inputs are genuinely coprime over ℚ[V]) or a *refusal* (the
// fraction-field swell crossed the budget, or a coefficient left int64, so the
// algorithm degraded rather than proving anything). This type separates the two.
enum class GcdStatus {
    // Completed: the inputs share no nonconstant factor; the gcd is the constant 1.
    Coprime,
    // Completed: a nonconstant common divisor was found (the value is the gcd).
    Common,
    // Incomplete: an intermediate working map crossed kMaxGcdWorkMonomials.
    ResourceLimit,
    // Incomplete: exact-arithmetic overflow (a coefficient left int64).
    Overflow,
    // Incomplete: the candidate did not divide both inputs at the verification gate.
    VerificationFailed,
};

struct GcdResult {
    GcdStatus status = GcdStatus::Coprime;
    // The computed common divisor. For the two *completed* statuses this is the
    // (monic) gcd; for a refusal it is the neutral 1 — but the status, not the
    // value, carries the meaning. A refused result must never be read as "coprime".
    polynomial::CoefficientMap value;

    // True only when the algorithm ran to completion (Coprime or Common). A refusal
    // (ResourceLimit / Overflow / VerificationFailed) is `false`: the 1 in `value`
    // is a degradation, not a coprimality proof.
    [[nodiscard]] auto completed() const -> bool
        { return status == GcdStatus::Coprime || status == GcdStatus::Common; }
    [[nodiscard]] auto coprime() const -> bool { return status == GcdStatus::Coprime; }
    [[nodiscard]] auto common() const -> bool { return status == GcdStatus::Common; }
};

// The checked multivariate gcd. Maximality of a *completed* result is guaranteed
// by the algorithm's construction, not by the verification gate:
//   * the primitive-part gcd is the Euclidean algorithm over the fraction field
//     Frac(ℚ[rest])[x], which is *complete* over a field — it returns the
//     generator of the ideal (a, b), unique up to a unit, i.e. the greatest
//     common divisor over the field;
//   * Gauss's lemma lifts that to a gcd over the ring ℚ[rest][x] (recovered by
//     clearing denominators and dividing out the recursive content), and the
//     monic normalization fixes the unit.
// The final "divides both inputs" gate is a *soundness* filter only: it proves
// the candidate is a *common* divisor, and a common-divisor check alone does not
// prove it is the *greatest* one (any proper factor of the gcd also divides both).
// Maximality therefore rests on the field-Euclid + Gauss construction above.
// A *refusal* (ResourceLimit / Overflow / VerificationFailed) carries none of
// this: its value is the neutral 1, a degradation — not a gcd and not a
// coprimality proof.
[[nodiscard]] auto gcd_multivariate_checked(const polynomial::CoefficientMap& a,
                                             const polynomial::CoefficientMap& b)
    -> GcdResult;

}  // namespace algebra::detail::poly_ops
