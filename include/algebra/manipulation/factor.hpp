#pragma once
// ── Factor ─────────────────────────────────────────────────────────────────────
// Attempt to factor a polynomial expression. Tries, in order:
//   1. Difference of squares: x^2 - a^2 → (x-a)(x+a)
//      (includes x^2 - c where c is a perfect square)
//   2. Quadratic: ax^2 + bx + c with perfect-square discriminant
//      → a * (x - r1) * (x - r2)
//   3. Fallback: return unchanged.
//
// For non-polynomial inputs the expression is returned unchanged.

#include <algebra/expr/expr.hpp>
#include <algebra/expr/expr_eval.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/simplify/simplify.hpp>

#include <map>
#include <memory>
#include <string>

namespace algebra {

struct FactorResult {
    UExpr factored;
    bool      changed = false;
    std::string method;
};

[[nodiscard]] auto factor(UExpr e) -> FactorResult;

} // namespace algebra
