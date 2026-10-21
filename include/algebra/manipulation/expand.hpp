#pragma once
// ── Expand ─────────────────────────────────────────────────────────────────────
// Distributes products over sums, and expands integer powers to polynomial
// form via the CoefficientMap machinery.
//   Mul(A, Add(B, C)) → Add(Mul(A,B), Mul(A,C))
//   Mul(Add(B, C), A) → Add(Mul(B,A), Mul(C,A))
//   Pow(base, k)  [k nonneg int] → polynomial expansion (from_polynomial)

#include <algebra/polynomial/polynomial.hpp>
#include <algebra/simplify/simplify.hpp>

namespace algebra {

auto expand(UExpr e) -> UExpr;

} // namespace algebra
