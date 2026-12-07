#pragma once
#include <algebra/expr/expr.hpp>
#include <algebra/derivative/derivative_detail.hpp>
#include <algebra/manipulation/manipulation.hpp>

#include <string>
#include <string_view>

namespace algebra {

// ── Symbolic differentiation ───────────────────────────────────────────────────
// Computes d/d`var` of the expression tree, then simplifies the result.
//
// Rules:
//   Number                → 0
//   Variable              → 1 (if == var), else 0
//   Neg(f)                → -f'
//   f + g                 → f' + g'
//   f - g                 → f' - g'
//   f * g                 → f' * g + f * g'          (product rule)
//   f / g                 → (f' * g - f * g') / g^2  (quotient rule)
//   f^n (n constant)      → n * f^(n-1) * f'         (power rule)
//   sin(f)                → cos(f) * f'              (chain rule)
//   cos(f)                → -sin(f) * f'
//   tan(f)                → f' / cos(f)^2
//   sec(f)                → sec(f) * tan(f) * f'
//   csc(f)                → -csc(f) * cot(f) * f'
//   cot(f)                → -f' / sin(f)^2
//   asin(f)               → f' / sqrt(1 - f^2)
//   acos(f)               → -f' / sqrt(1 - f^2)
//   atan(f)               → f' / (1 + f^2)
//   sinh(f)               → cosh(f) * f'
//   cosh(f)               → sinh(f) * f'
//   tanh(f)               → f' / cosh(f)^2
//   exp(f)                → exp(f) * f'
//   log(f)                → f' / f
//   sqrt(f)               → f' / (2 * sqrt(f))
//   abs(f)                → sign(f) * f'
//   floor(f), ceil(f)     → not differentiable (reported via *err)
//   pi, e                 → 0  (reserved mathematical constants)

[[nodiscard]] auto derivative(UExpr e, std::string_view var,
                            std::string* err = nullptr)
    -> UExpr;

} // namespace algebra
