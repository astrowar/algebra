#pragma once
// ── Simplification ─────────────────────────────────────────────────────────────
// simplify(): bottom-up rewrite of an expression using algebraic rules.
//
// The driver (rec) below handles dispatch per operator. The heavier pieces —
// term analysis (degree/key/coefficient), Add-tree flattening, and the two
// "combine like terms" strategies — live in <algebra/simplify/simplify_detail.hpp>.
//
//   - Neg: double negation, constant fold
//   - Identities: 0/1 rules for all operators
//   - Constant folding: both operands numeric (kind-promoting: Int/Int → Int
//     when exact else Rational, anything with a Real operand → Real)
//   - x * x → x^2  (like-variable combining in Mul)
//   - a / a → 1; Div common-factor cancel (2x/(3x) → 2/3, 2x/(2y) → x/y)
//   - Add: fraction merge (a/d + b/d → (a+b)/d), flatten, combine like
//          terms, sort by degree (descending), Pythagorean identity
//          sin(u)^2 + cos(u)^2 → 1, then common-denominator gather for sums
//          of fractions over numeric denominators (x/2 + x/3 → 5x/6); any
//          change re-enters the driver so fresh sub-trees get reduced
//   - Apply: constant-fold fact(n) and sqrt(n), sqrt(u^2) → abs(u), and the
//            single-argument elementary rules (zero/±1/pi-multiple values,
//            log/exp inverses, odd/even symmetry, abs rules)

#include <algebra/canonicalize/canonicalize_detail.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/rewrite/rewrite_common.hpp>
#include <algebra/simplify/simplify_detail.hpp>

namespace algebra {

auto simplify(UExpr e) -> UExpr;

} // namespace algebra
