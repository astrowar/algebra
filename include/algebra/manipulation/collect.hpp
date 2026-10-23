#pragma once
// ── Collect ─────────────────────────────────────────────────────────────────────
// Collect terms in a common variable:
//   collect(x*y + x*z + w, "x") → x * (y + z) + w
//
// Algorithm: expand, group terms by degree in `var`, rebuild as
//   c_0 + var * c_1 + var^2 * c_2 + ...
// For non-polynomial inputs the expression is returned unchanged.

#include <algebra/expr/expr.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/simplify/simplify.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <string_view>
#include <vector>

namespace algebra {

namespace detail {
namespace collect {

// Count occurrences of `var` as a multiplicative factor in `node`.
// Returns -1 when the node has an exponent that cannot serve as a degree index
// (huge or negative): callers then leave the expression alone instead of
// grouping it by a narrowed, implementation-defined degree.
auto degree_in(const Expr& node, std::string_view var) -> int;

// Factor out var^d from `node`; return the remaining expression.
// If d==0, returns a clone of node.
auto strip_var(const Expr& node, int d, std::string_view var)
    -> UExpr;

}  // namespace collect
}  // namespace detail

[[nodiscard]] auto collect(UExpr e, std::string_view var)
    -> UExpr;

} // namespace algebra
