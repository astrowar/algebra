#pragma once
// ── Polynomial TYPES — the shared contract of the polynomial layer ────────────
// Promoted out of polynomial_detail.hpp (TODO_PRIORITARIO.md P1/P2: public
// headers are contracts, private detail belongs to .cpp). These three names are
// referenced across module boundaries — equality tiers, manipulation passes and
// rational forms all take/return them — so they are PUBLIC vocabulary even
// though they live in a detail namespace: the namespace says "implementation
// machinery", the types say "the data these APIs exchange".
#include <algebra/numeric/numeric.hpp>

#include <cstdint>
#include <map>
#include <string>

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

}  // namespace polynomial
}  // namespace detail
}  // namespace algebra