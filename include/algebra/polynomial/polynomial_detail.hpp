#pragma once
// ── Exact multivariate polynomials — internal arithmetic (Phase 3) ────────────
// Coefficient-map representation and its overflow-checked exact arithmetic,
// behind the equality engine's polynomial tier (ARCHITECTURE.md §"Equality
// engine"; API.md Part II — Polynomials). Internal: included by
// <algebra/polynomial.hpp>.
//
//   Monomial        variable name → nonnegative exponent (sorted by name).
//   CoefficientMap  monomial → exact coefficient (zero slots never stored).
//
// All arithmetic is overflow-checked: a step that would leave the exact int64
// range reports failure (nullopt) so the caller degrades to Unknown. The tier
// never relies on a value it cannot certify.

#include <algebra/numeric/numeric.hpp>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace algebra {
namespace detail {
namespace polynomial {
// Monomial: variable name → nonnegative exponent (sorted by name).
using Monomial = std::map<std::string, std::int64_t>;

// The order the whole polynomial layer runs on: graded reverse lexicographic,
// with the alphabetical order of the names as the variable priority (x ≻ y ≻ z,
// deterministically, because a name is the only priority a parsed expression
// gives us). Total degree first; among equal degrees the monomial with the
// SMALLER exponent in the alphabetically-last differing variable is the larger.
//
// This is not a stylistic choice. The default `std::less<Monomial>` compares
// exponent maps lexicographically, which is not translation invariant:
// {y:2} > {x:2} but {x:1,y:2} < {x:3}. Every division step multiplies by a
// monomial, so an order that can flip under multiplication makes "leading
// term" mean nothing, and dividing `(x+y)^2` by `x+y` then stops at a nonzero
// remainder for a divisor that divides exactly (ISSUES.md R31). grevlex is a
// well order and is translation invariant, so a single divisor is a Groebner
// basis of the ideal it generates: the remainder comes back empty exactly when
// the division is exact, which is what gcd, cancel and factor all read.
struct MonomialLess {
    [[nodiscard]] auto operator()(const Monomial& a, const Monomial& b) const
        -> bool;
};

// Exact coefficient map: monomial → coefficient. Zero slots are never
// stored, so an empty map is the zero polynomial.
using CoefficientMap = std::map<Monomial, Rational, MonomialLess>;

// ── Degree readers ───────────────────────────────────────────────────────────
// Exponents are int64, so every degree the map reports is int64. Callers that
// index an array by degree decide their own ceiling and refuse above it —
// narrowing a degree into `int` is what made `collect` treat x^4294967297 as
// degree 1 (ISSUES.md R24), and four separate walkers used to recompute these
// sums by hand.

// Exponent of `var` in the monomial (0 when it does not mention `var`).
[[nodiscard]] auto degree_of_var(const Monomial& m, std::string_view var)
    -> std::int64_t;

// Total degree of the monomial: the sum of its exponents.
[[nodiscard]] auto monomial_degree(const Monomial& m) -> std::int64_t;

// Largest total degree in the map (0 for the zero polynomial).
[[nodiscard]] auto max_total_degree(const CoefficientMap& m) -> std::int64_t;

// Degree of the polynomial in one variable: the largest exponent of `var` over
// its monomials (0 for the zero polynomial). NOT the first one found — a map is
// sorted by monomial, so "first positive" reported x^2+x+1 as degree 1 and made
// the partial-fraction system singular.
[[nodiscard]] auto degree_in_var(const CoefficientMap& m, std::string_view var)
    -> std::int64_t;

// ── Overflow-checked coefficient arithmetic ───────────────────────────────────
// Rational multiplies raw int64 factors; the guards below ensure the factors
// stay in range before every operation. A step that would leave the range
// reports failure and the caller degrades to Unknown.

[[nodiscard]] auto fits_mul(std::int64_t a, std::int64_t b) -> bool;

[[nodiscard]] auto fits_add(std::int64_t a, std::int64_t b) -> bool;

[[nodiscard]] auto safe_mul(const Rational& a, const Rational& b)
    -> std::optional<Rational>;

[[nodiscard]] auto safe_add(const Rational& a, const Rational& b)
    -> std::optional<Rational>;

[[nodiscard]] auto safe_sub(const Rational& a, const Rational& b)
    -> std::optional<Rational>;

// ── Map operations (all overflow-checked) ─────────────────────────────────────

// Fast-path predicates shared by the map ops and the gcd fast paths: a nonzero
// constant is the multiplicative unit, the constant 1 the identity. Inlined (a
// one-line test each) so every caller gets them without a shared TU.
[[nodiscard]] inline auto is_unit(const CoefficientMap& m) -> bool {
    return m.size() == 1 && m.begin()->first.empty()
        && m.begin()->second != Rational{0};
}
[[nodiscard]] inline auto is_one(const CoefficientMap& m) -> bool {
    return m.size() == 1 && m.begin()->first.empty()
        && m.begin()->second == Rational{1};
}

// Add the term mon·c to the map; false on overflow.
[[nodiscard]] auto add_term(CoefficientMap& m, const Monomial& mon,
                            const Rational& c) -> bool;

[[nodiscard]] auto add_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap>;

[[nodiscard]] auto sub_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap>;

[[nodiscard]] auto mul_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap>;

// m^k for k ≥ 0, by repeated mul_map. Coefficients stay exact: an intermediate
// product that would overflow int64 gives nullopt, so the caller refuses instead
// of rebuilding from a truncated map (this used to be hand-written at both of
// `apart`'s sites, with an arbitrary 2^31-1 ceiling on the exponent). k == 0 is
// the constant 1; the zero map to a positive power is the zero map (empty).
// The exponent is int64 and has no ceiling of its own — it is a factor
// multiplicity, and the map (which mul_map guards) runs out of range long before
// a legitimate k does.
[[nodiscard]] auto pow_map(const CoefficientMap& base, std::int64_t k)
    -> std::optional<CoefficientMap>;

// t^i for integer-valued t; nullopt when intermediates would overflow.
// 0^0 = 1, matching the evaluator's convention.
[[nodiscard]] auto safe_pow_int(const Rational& t, std::int64_t i)
    -> std::optional<Rational>;

// Substitute t for x in the map; nullopt on overflow, empty map = zero.
[[nodiscard]] auto substitute(const CoefficientMap& m, const std::string& x,
                              const Rational& t) -> std::optional<CoefficientMap>;

}  // namespace polynomial
}  // namespace detail

}  // namespace algebra
