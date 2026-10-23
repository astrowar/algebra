#pragma once
// ── Low-level structural normalization (public) ───────────────────────────────
// simplify_low(): the cheap half of `simplify` — the shape a polynomial pass
// needs before it can read the tree, and nothing else. One bottom-up walk, no
// rewrites, no assumptions:
//
//   - Sub becomes Add(Neg): a difference is a sum of signed terms.
//   - A minus moves out. A product carries at most one sign, hoisted to the top
//     of it (`x * -(a + 1)` → `-(x * (a + 1))`); when the product is a monomial
//     the -1 folds into the coefficient (`x * -(2x)` → `-2 * x^3`); a minus over
//     a sum is distributed to the leaves of that sum
//     (`-(a - (b - c))` → `-a + b - c`), so no term carries two signs and no
//     nested sum survives as one opaque chunk.
//   - Multiplicative factors merge: numbers fold into one coefficient and
//     powers of the same base add up (`x * x * x^2` → `x^4`).
//   - A sum is flattened and terms with the same power or product are joined
//     (`x^4 + 2x^3 - x^2 + 4 - 2x^3 + 4x^2` → `x^4 - 5 * x^2 + 4`), ordered by
//     descending degree like `simplify` orders them.
//
// What it deliberately never does: cancel anything across a Div, touch Div at
// all, rewrite a function call (`Apply` children are recursed into, never
// rewritten), fold a constant, apply a trig or elementary rule, or use a
// sign/domain assumption. Those are `simplify`'s job; this pass only puts the
// tree in the shape they (and `try_to_polynomial`) read.
//
// Because it rewrites nothing, it cannot be starved by a rewrite budget: it is
// the pass to call after a value-producing transform that stopped early. Like
// every transform here it is value-preserving by construction — the only
// rewrites it performs are the sign distribution over a sum and the merging of
// factors/like terms, both exact in the rationals.
#include <algebra/expr/expr.hpp>

namespace algebra {

auto simplify_low(UExpr e) -> UExpr;

}  // namespace algebra
