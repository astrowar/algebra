#pragma once
// ── Equality engine — elementary tier (§4d, Phase 5, internal) ───────────────
// try_elementary_tier: reached from the rational tier when extraction fails
// on a function application and the Rewrite tier is enabled. All reasoning is
// on the coerced exact rational trees; witnesses are verified by exact
// evaluation (try_eval) against the ORIGINAL trees' domain guards.
// Split out of elementary.hpp.
#include <algebra/domain/domain.hpp>
#include <algebra/domain/domain_coerce.hpp>
#include <algebra/equality/equality_detail.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/elementary/elementary_rules.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/proof/proof_recorder.hpp>
#include <algebra/rational/rational.hpp>
#include <algebra/equality/resource_budget.hpp>

#include <cstddef>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::elementary {
// ── 4d. Elementary tier (Phase 5) ────────────────────────────────────────────
// Reached from try_rational_tier when extraction fails on a function
// application and the Rewrite tier is enabled. All reasoning is on the
// coerced exact rational trees; witnesses are verified by exact evaluation
// (try_eval) against the ORIGINAL trees' domain guards.
[[nodiscard]] auto try_elementary_tier(EqualityResult& r, const Expr& a,
                                       const Expr& b,
                                       const std::function<bool(const Valuation&)>& universe,
                                       const EqualityContext& context,
                                       const EqualityOptions& options,
                                       equality::ResourceBudget& budget,
                                       detail::proof::ProofRecorder& rec)
    -> EqualityResult;

}  // namespace algebra::detail::elementary
