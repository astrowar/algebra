#pragma once
// ── Exactness: to_exact (gate for the equality engine's exact tiers) ─────────
// The exact tiers (canonical / polynomial / rational / elementary) and the
// exact evaluation (try_eval) reason over ℚ. A tree whose Number leaves are
// all Int or Rational is already exact; a tree containing any Real leaf is
// not (Real constants are IEEE-754 values, so "exact" would be a lie).
// to_exact is the CT-03 gate: such a query reports Unknown with a
// diagnostic instead of guessing.

#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>

#include <memory>
#include <optional>

namespace algebra::detail::domain {

// Does the subtree contain a Number leaf of Real kind?
[[nodiscard]] auto has_real_leaf(const Expr& e) -> bool;

// The exact (Int/Rational-leaf) view of e, or nullopt when e contains a
// Real leaf. When e is exact, the result is structurally identical to e.
[[nodiscard]] auto to_exact(const Expr& e) -> std::optional<UExpr>;

}  // namespace algebra::detail::domain
