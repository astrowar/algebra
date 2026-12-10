#pragma once
// ── Equality engine — context helpers (§4, internal) ─────────────────────────
// make_universe_filter, guard implication/discharge, same-domain equivalence,
// common-domain conditions, has_apply. The tier internals split out beside
// this header (pulled in at the bottom, in dependency order):
//   equality_rational_tier.hpp  §4c try_rational_tier (Phase 4)
//   equality_poly_tier.hpp      §4b try_polynomial_tier (Phase 3)
// The §1–§3 types come from <algebra/equality_types.hpp>.
#include <algebra/domain/domain.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/rational/rational.hpp>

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
// ── 4. Context helpers ────────────────────────────────────────────────────────

// Batch C axiom premisses: fold every LITERAL f(knot) call of both sides
// through the context's declared bundles (rules/axiom_eval.hpp). Trees that do
// not change are returned unchanged and `changed` stays false — symbolic calls
// never rewrite, so the pipeline answers them honestly downstream.
struct AxiomPremissResult {
    UExpr left;
    UExpr right;
    bool        changed = false;
    std::string note;        // provenance: which calls folded via which ids
};
[[nodiscard]] auto apply_axiom_premisses(const Expr& a, const Expr& b,
                                         const EqualityContext& ctx)
    -> AxiomPremissResult;

// Total node depth (leaf = 1). The preflight recursion gate (RB-20): every
// recursive pass in the pipeline is O(depth), so refusing an over-deep tree
// up front bounds the work — it is a resource stop, not a mathematical claim.
[[nodiscard]] auto expr_depth(const Expr& e) -> int;

// A valuation satisfies the context universe iff it meets every closed-set
// symbol constraint and every rich assumption.
[[nodiscard]] auto make_universe_filter(const EqualityContext& ctx)
    -> std::function<bool(const Valuation&)>;

// Sound but intentionally incomplete: literal match against the context.
[[nodiscard]] auto guard_implied_by_context(const DomainGuard& g,
                                            const EqualityContext& ctx)
    -> bool;

// A guard is DISCHARGED when it is a context-free mathematical fact
// (guard_trivially_true: even powers ≥ 0, sqrt/abs ≥ 0, exp > 0) or implied
// by the context. Discharged guards never block Equal and are never carried
// as conditions.
[[nodiscard]] auto guard_discharged(const DomainGuard& g,
                                    const EqualityContext& ctx)
    -> bool;

// SameDomain obligation: proven domain equivalence — identical guard sets or
// every guard of both sides discharged (trivially true or context-implied).
[[nodiscard]] auto same_domain_equivalence(const domain::DomainInfo& da,
                                           const domain::DomainInfo& db,
                                           const EqualityContext& ctx)
    -> bool;

// CommonDomain obligation, part 2: the guards that must be carried as
// explicit conditions (not discharged, deduplicated by key), plus the domain
// note when the original domains differ.
[[nodiscard]] auto common_domain_conditions(const domain::DomainInfo& da,
                                            const domain::DomainInfo& db,
                                            const EqualityContext& ctx)
    -> std::pair<std::vector<DomainGuard>, std::string>;

// True when the tree contains a function application.
[[nodiscard]] auto has_apply(const Expr& e) -> bool;
}  // namespace algebra::detail::equality

#include <algebra/equality/equality_rational_tier.hpp>
#include <algebra/equality/equality_poly_tier.hpp>
