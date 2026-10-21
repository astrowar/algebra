#pragma once
// ── Rational functions — extraction (Phase 4) ─────────────────────────────────
// try_to_rational_form: Expr → bounded exact (num, den) pair (§4.1).
// Split out of rational.hpp.
#include <algebra/domain/domain.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/rational/rational_form.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>

namespace algebra::detail::rational {
// Convert a supported arithmetic expression into an exact (numerator,
// denominator) pair (§4.1). Returns false when the expression is outside
// the rational grammar or the exact arithmetic would overflow / exceed the
// limits — the caller reports Unknown, never a false proof.
//
//   number            c/1
//   variable          x/1
//   -e                -(n)/d
//   a/b ± c/d         (ad ± cb)/(bd)
//   (a/b)·(c/d)       (ac)/(bd)
//   (a/b)/(c/d)       (ad)/(bc)      (divisor-nonzero guard stays in the tree)
//   (a/b)^k, k>0      a^k/b^k
//   (a/b)^k, k<0      b^{-k}/a^{-k}  (base-nonzero guard stays in the tree)
//   Apply             fail           (functions are not rational here)
[[nodiscard]] auto try_to_rational_form(const Expr& e,
                                        RationalForm& out,
                                        int max_monomials = 4096,
                                        int max_degree = 512) -> bool;
}  // namespace algebra::detail::rational
