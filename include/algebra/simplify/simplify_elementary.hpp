#pragma once
// ── Simplification — elementary-function folds (Phase 5, internal) ───────────
// Context-free folds: single-argument elementary rules (zero/±1/pi-multiple
// values, log/exp inverses, odd/even symmetry, abs rules) and the
// Pythagorean identity sin(u)^2 + cos(u)^2 → 1. Part of the split of the
// former simplify_detail.hpp.
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/simplify/simplify_combine.hpp>
#include <algebra/simplify/simplify_flatten.hpp>
#include <algebra/simplify/simplify_pi.hpp>
#include <algebra/simplify/simplify_term.hpp>

#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace simplify {
// Single-argument elementary-function rules (Phase 5): unconditional,
// domain-preserving folds. Context-dependent rules (sign-dependent abs,
// log/sqrt of products, tan → sin/cos) live in the equality engine's
// elementary pass (elementary.hpp).
std::optional<UExpr> fold_elementary(const Expr& node,
                                     const Expr& arg);

// sin(u)^2 + cos(u)^2 → 1  (and -sin(u)^2 - cos(u)^2 → -1): the two terms must
// carry equal unit coefficients and structurally equal arguments (after
// canonicalize, so sin(x*x)^2 matches sin(x^2)^2). Repeated until stable.
UExpr pythagorean_fold(UExpr node);

}  // namespace simplify
}  // namespace detail
} // namespace algebra
