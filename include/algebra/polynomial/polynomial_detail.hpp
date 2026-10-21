#pragma once
// ── Exact multivariate polynomials — internal arithmetic (Phase 3) ────────────
// Coefficient-map representation and its overflow-checked exact arithmetic,
// behind the equality engine's polynomial tier (Algebra_Equality_Engine_Design.md
// §7.1, Phase 3). Internal: included by <algebra/polynomial.hpp>.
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

namespace algebra {
namespace detail {
namespace polynomial {
// Monomial: variable name → nonnegative exponent (sorted by name).
using Monomial = std::map<std::string, std::int64_t>;

// Exact coefficient map: monomial → coefficient. Zero slots are never
// stored, so an empty map is the zero polynomial.
using CoefficientMap = std::map<Monomial, Rational>;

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

// Add the term mon·c to the map; false on overflow.
[[nodiscard]] auto add_term(CoefficientMap& m, const Monomial& mon,
                            const Rational& c) -> bool;

[[nodiscard]] auto add_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap>;

[[nodiscard]] auto sub_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap>;

[[nodiscard]] auto mul_map(const CoefficientMap& a, const CoefficientMap& b)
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
