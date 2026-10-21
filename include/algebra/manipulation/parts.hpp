#pragma once
// ── Expression part extraction (structural) ───────────────────────────────────
// Numerator(x/y) -> x, Numerator(x) -> x, Numerator(x^-1) -> 1
// Denominator(x/y) -> y, Denominator(x) -> 1, Denominator(x^-1) -> x
//
// part(e, n): Access structural children.
//   Apply(f, a, b): part 0 = a, part 1 = b (0-indexed arguments)
//   Add/Sub/Mul/Div/Pow(a, b): part 0 = a, part 1 = b
//   Neg(a): part 0 = a
// Throws std::out_of_range if n is out of bounds.

#include <algebra/expr/expr.hpp>
#include <cstddef>

namespace algebra {

[[nodiscard]] auto numerator(const Expr& e) -> UExpr;

[[nodiscard]] auto denominator(const Expr& e) -> UExpr;

[[nodiscard]] auto part(const Expr& e, std::size_t n) -> UExpr;

}  // namespace algebra
