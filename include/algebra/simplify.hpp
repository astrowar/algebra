#pragma once
// ── Simplification ─────────────────────────────────────────────────────────────
// simplify(): bottom-up rewrite of an expression using algebraic rules.
//
// The driver (rec) below handles dispatch per operator. The heavier pieces —
// term analysis (degree/key/coefficient), Add-tree flattening, and the two
// "combine like terms" strategies — live in <algebra/simplify_detail.hpp>.
//
//   - Neg: double negation, constant fold
//   - Identities: 0/1 rules for all operators
//   - Constant folding: both operands numeric (kind-promoting: Int/Int → Int
//     when exact else Rational, anything with a Real operand → Real)
//   - x * x → x^2  (like-variable combining in Mul)
//   - Add: flatten, combine like terms, sort by degree (descending),
//          then the Pythagorean identity sin(u)^2 + cos(u)^2 → 1
//   - Apply: constant-fold fact(n) and sqrt(n), sqrt(u^2) → abs(u), and the
//            single-argument elementary rules (zero/±1/pi-multiple values,
//            log/exp inverses, odd/even symmetry, abs rules)

#include <algebra/canonicalize_detail.hpp>
#include <algebra/expr.hpp>
#include <algebra/rewrite_common.hpp>
#include <algebra/simplify_detail.hpp>

namespace algebra {

auto simplify(UExpr e) -> UExpr;

} // namespace algebra
