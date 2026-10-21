#pragma once
// ── Equality engine — rational tier (§4c, Phase 4, internal) ─────────────────
// try_rational_tier: exact (num, den) polynomial pairs (rational.hpp); the
// cross product Δ = P1·Q2 − P2·Q1 decides value equality on the common
// domain. Reached when at least one side is outside the polynomial grammar;
// on a function application it may reach the elementary tier (§4d, Phase 5).
// Split out of equality_detail.hpp; the §4 helpers come from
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

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::elementary {
// §4d (Phase 5) — defined in <algebra/elementary.hpp>, pulled in by
// <algebra/equality.hpp> after this header.
[[nodiscard]] auto try_elementary_tier(EqualityResult& r, const Expr& a,
                                       const Expr& b,
                                       const std::function<bool(const Valuation&)>& universe,
                                       const EqualityContext& context,
                                       const EqualityOptions& options,
                                       equality::ResourceBudget& budget,
                                       detail::proof::ProofRecorder& rec)
    -> EqualityResult;
}  // namespace algebra::detail::elementary

namespace algebra::detail::equality {
// ── 4c. Rational tier (Phase 4) ──────────────────────────────────────────────
// Reached when at least one side is outside the polynomial grammar. Both
// sides are coerced to exact rational arithmetic and extracted into bounded
// (numerator, denominator) polynomial pairs (rational.hpp, §4.1). The
// cross product Δ = P1·Q2 − P2·Q1 is exact:
//
//   - Δ = 0     → the values agree on the common domain. Equal then requires
//                 the domain obligation: SameDomain equivalence (identical
//                 guard sets or context-implied guards) or a verified
//                 nonempty common domain (CommonDomain, with the unimplied
//                 guards carried as conditions).
//   - Δ ≠ 0     → NotEqual ONLY at a verified value witness: a valuation
//                 where both originals are defined, the universe holds, and
//                 the exact values differ. A nonzero Δ alone never
//                 disproves under assumptions (§10.3).
//
// Original-domain guards are read from the original trees (analyze_domain),
// so extraction and cancellation can never erase an exclusion (§3.3).
// Unsupported syntax (function application, non-integer exponent), zero
// denominators (undefined everywhere), and resource exhaustion are Unknown.
[[nodiscard]] auto try_rational_tier(EqualityResult& r, const Expr& a,
                                     const Expr& b,
                                     const std::function<bool(const Valuation&)>& universe,
                                     const EqualityContext& context,
                                     const EqualityOptions& options,
                                     ResourceBudget& budget,
                                     detail::proof::ProofRecorder& rec)
    -> EqualityResult;

}  // namespace algebra::detail::equality
