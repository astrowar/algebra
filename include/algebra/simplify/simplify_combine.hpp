#pragma once
// ── Simplification — like-term combining strategies (internal) ────────────────
// Product combining (like monomials) and sum combining (group by term key,
// sort by degree). Part of the split of the former simplify_detail.hpp.
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/simplify/simplify_flatten.hpp>
#include <algebra/simplify/simplify_term.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace simplify {
// ── Combine strategies ────────────────────────────────────────────────────────

// Combine like variables in a product: (ca·x^pa) * (cb·x^pb) → (ca*cb)·x^(pa+pb).
// Returns the combined node when both factors are like monomials (or a pure
// coefficient times a monomial), nullopt otherwise.
std::optional<UExpr> combine_mul_terms(const Expr& lhs, const Expr& rhs);

// Flatten a nested Mul tree into a flat list of non-Number factors.
void mul_non_num_parts(const Expr& t, std::vector<const Expr*>& out);

// Flatten a sum, combine like terms (by key), and rebuild a left-leaning Add
// tree sorted by degree (descending).
UExpr combine_add_terms(UExpr node);

// Merge Div terms of a sum that share an identical denominator:
//   a/d + b/d → (a + b)/d
// Takes ownership of `node` and returns the (rebuilt) sum together with a
// flag set when a merge happened; non-Add nodes pass through unchanged
// (flag false). When the flag is true the caller should run another
// bottom-up pass on the result so the fresh numerator (and any a/a it
// creates) gets reduced.
std::pair<UExpr, bool> merge_fractions(UExpr node);

// Gather a sum of fractions over numeric denominators onto one common
// denominator: x/2 + x/3 → 5x/6. Every term (after unwrapping one level of
// Neg) must be a Div whose denominator is a Number — anything else returns
// nullopt and the sum is left alone. The collection is exact (the
// rational-tier polynomial machinery), so the result is a single Div of
// polynomials. Takes the sum by const reference: the input is only read
// (cloned for flattening), never consumed.
std::optional<UExpr> gather_fractions(const UExpr& node);

// Cancel common factors between the numerator and denominator of a
// scalar-times-monomial quotient: 2x/(3x) → 2/3, 2x/(2y) → x/y.
// Both sides must be Number / Variable / Pow(Variable, Number) / Mul
// thereof (a scalar times a monomial); anything richer (e.g. (x+1)/(x-1))
// returns nullopt and the quotient is left alone. Returns the rebuilt
// (structurally different) quotient, or nullopt when nothing cancels.
std::optional<UExpr> cancel_division_factors(const Expr& div);

}  // namespace simplify
}  // namespace detail
} // namespace algebra
