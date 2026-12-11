#pragma once
// ── Polynomial TYPES — the shared contract of the polynomial layer ────────────
// Promoted out of polynomial_detail.hpp (TODO_PRIORITARIO.md P1/P2: public
// headers are contracts, private detail belongs to .cpp). These three names are
// referenced across module boundaries — equality tiers, manipulation passes and
// rational forms all take/return them — so they are PUBLIC vocabulary even
// though they live in a detail namespace: the namespace says "implementation
// machinery", the types say "the data these APIs exchange".
#include <algebra/expr/symbol_store.hpp>
#include <algebra/numeric/numeric.hpp>

#include <cstdint>
#include <map>

namespace algebra {
namespace detail {
namespace polynomial {

// Monomial: variable IDENTITY → nonnegative exponent (ordered by MonomialLess).
//
// The key is a SymbolId, NOT a name (TODO_PRIORITARIO.md P4): the whole polynomial
// layer used to carry `map<string,int64>` — every operation instantiated a string-keyed
// tree, and the same variable could be addressed by two different strings. Identities are
// what the registry hands out; names are DECODED at the edges (printing, error text), the
// one exception being variable PRIORITY inside MonomialLess, which is by definition an
// ordering convention over names and now lives in exactly ONE function.
using Monomial = std::map<SymbolId, std::int64_t>;

// The order the whole polynomial layer runs on: graded reverse lexicographic,
// with the alphabetical order of the names as the variable priority (x ≻ y ≻ z,
// deterministically, because a name is the only priority a parsed expression
// gives us). Total degree first; among equal degrees the monomial with the
// SMALLER exponent in the alphabetically-last differing variable is the larger.
//
// With identity keys the walk cannot ride the map's own iteration order (that follows
// ids), so the comparator builds the variable list explicitly and orders it by NAME —
// the priority convention lives in ONE function (polynomial_detail.cpp).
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
// VARIABLE PRIORITY over identities: true when `a` sorts before `b` alphabetically by
// name. This is the single entry point through which the polynomial layer turns an id
// back into an ordered thing — every "which variable comes first/last?" question goes
// here, so decoded names never spread across modules (P4).
[[nodiscard]] auto var_less(SymbolId a, SymbolId b) -> bool;

struct MonomialLess {
    [[nodiscard]] auto operator()(const Monomial& a, const Monomial& b) const
        -> bool;
};

// Exact coefficient map: monomial → coefficient. Zero slots are never
// stored, so an empty map is the zero polynomial.
using CoefficientMap = std::map<Monomial, Rational, MonomialLess>;

// The MAIN variable of a coefficient map under grevlex: the greatest by name among the
// variables present (kNoSymbol when the polynomial is constant). Same convention as
// MonomialLess, stated once.
[[nodiscard]] auto main_variable(const CoefficientMap& m) -> SymbolId;

}  // namespace polynomial
}  // namespace detail
}  // namespace algebra