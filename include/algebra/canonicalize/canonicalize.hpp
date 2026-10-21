#pragma once
// ── Canonicalization ───────────────────────────────────────────────────────────
// canonicalize(e) rewrites an expression into a deterministic, idempotent,
// semantics-preserving canonical form. It is *structural standardization*,
// deliberately distinct from simplify/expand:
//
//   - Add / Mul: flatten nested chains (associativity) and sort operands by a
//     stable key (commutativity) → stable, unique operand order.
//   - Identity elimination (universal): drop 0 from a sum, 1 from a product.
//   - Double negation (universal): -(-x) -> x.
//   - Sign normalization (universal, domain-preserving):
//       0 - x   -> -x          (a - a -> 0 when a has no division)
//       (-1) * x -> -x          (a -1 factor is a sign, not a coefficient)
//     Sub stays a first-class operator; it is NOT rewritten as Add(a, -b).
//
// It does NOT:
//   - expand products over sums            (CA-08: (x+1)*(x+2) stays factored)
//   - combine like terms                   (CA-07: that belongs to simplify)
//   - reorder Apply arguments              (CA-10: no function symmetry assumed)
//   - apply conditional rules              (CA-11 x/x=1, CA-12 sqrt(x^2)=x)
//     because no domain assumptions are made — such sub-trees are left intact.
//   - apply exponent rules                 (x^0, 0^x, x*x -> x^2 stay in simplify)
//
// Ordering policy: variable-bearing operands first, then pure constants; ties
// and groups are broken by an injective structural S-expression key.

// Internal helpers (sort key, operand order, gather/build) live in
// <algebra/canonicalize_detail.hpp>.

#include <algebra/canonicalize/canonicalize_detail.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/rewrite/rewrite_common.hpp>

#include <memory>
#include <utility>
#include <vector>

namespace algebra {

// Rewrite an expression into its canonical form (see file header for contract).
[[nodiscard]] auto canonicalize(UExpr node) -> UExpr;

} // namespace algebra
