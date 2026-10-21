#pragma once
// ── Equality engine — polynomial tier (§4b, Phase 3, internal) ──────────────
// try_polynomial_tier: exact coefficient maps (polynomial.hpp); equal maps
// prove Equal, distinct maps prove NotEqual at a verified witness. Falls
// through to the rational tier when a side is non-polynomial and Rational is
// enabled. Split out of equality_detail.hpp; the §4 helpers come from
// <algebra/equality_detail.hpp>.
#include <algebra/domain/domain.hpp>
#include <algebra/equality/equality_detail.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/proof/proof_recorder.hpp>
#include <algebra/rational/rational.hpp>
#include <algebra/equality/resource_budget.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::equality {
// ── 4b. Polynomial tier (Phase 3) ─────────────────────────────────────────────
// Reached when the canonical forms differ. Both sides are coerced to exact
// rational arithmetic and translated into coefficient maps (polynomial.hpp):
//
//   - equal maps    → Equal (Polynomial). Both sides are then total
//                     functions (polynomials have no domain guards), so
//                     domain equivalence is trivial under either policy.
//   - distinct maps → NotEqual (Polynomial) at an explicit valuation where
//                     both sides evaluate to exact, different values; the
//                     point is re-verified by exact evaluation (try_eval).
//
// Expressions outside the polynomial grammar (variable denominator, function
// call, negative/symbolic exponent) fall through to the rational tier
// (Phase 4) when it is enabled; otherwise Unknown.
[[nodiscard]] auto try_rational_tier(EqualityResult& r, const Expr& a,
                                     const Expr& b,
                                     const std::function<bool(const Valuation&)>& universe,
                                     const EqualityContext& context,
                                     const EqualityOptions& options,
                                     ResourceBudget& budget,
                                     detail::proof::ProofRecorder& rec)
    -> EqualityResult;

[[nodiscard]] auto try_polynomial_tier(EqualityResult& r, const Expr& a,
                                       const Expr& b,
                                       const std::function<bool(const Valuation&)>& universe,
                                       const EqualityContext& context,
                                       const EqualityOptions& options,
                                       ResourceBudget& budget,
                                       detail::proof::ProofRecorder& rec)
    -> EqualityResult;
}  // namespace algebra::detail::equality
