#pragma once
// ── Equality engine — elementary tier (§4d, Phase 5, internal) ───────────────
// try_elementary_tier: reached from the rational tier when extraction fails
// on a function application and the Rewrite tier is enabled. All reasoning is
// on the coerced exact rational trees; witnesses are verified by exact
// evaluation (try_eval) against the ORIGINAL trees' domain guards.
// Split out of elementary.hpp.
#include <algebra/domain.hpp>
#include <algebra/domain_coerce.hpp>
#include <algebra/equality_detail.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/elementary_rules.hpp>
#include <algebra/matching.hpp>
#include <algebra/numeric.hpp>
#include <algebra/rational.hpp>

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
[[nodiscard]] inline auto try_elementary_tier(EqualityResult& r, const Expr& a,
                                              const Expr& b,
                                              const std::function<bool(const Valuation&)>& universe,
                                              const EqualityContext& context,
                                              const EqualityOptions& options)
    -> EqualityResult {
    using E = Expr;
    auto ea = domain::to_exact(a);
    auto eb = domain::to_exact(b);
    if (!ea || !eb) {
        r.diagnostic = "exact tiers require exact (Int/Rational) constants; "
                       "a Real leaf gates them off (IEEE-754)";
        return r;
    }
    const auto da = domain::analyze_domain(**ea, context.functions);
    const auto db = domain::analyze_domain(**eb, context.functions);
    if (da.unresolved || db.unresolved) {
        r.diagnostic = "elementary tier: domain unresolved: "
            + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
        return r;
    }

    auto na = elementary_normalize(std::move(*ea), context, options.limits);
    auto nb = elementary_normalize(std::move(*eb), context, options.limits);

    bool values_equal = structurally_equal(*na, *nb);
    if (!values_equal) {
        auto diff = elementary_normalize(E::sub(na->clone(), nb->clone()),
                                         context, options.limits);
        values_equal = diff->is_number(Rational{0});
    }

    // Context sign regions and grid symbols (as in the rational tier).
    std::map<std::string, unsigned> regions;
    for (const auto& [sym, cs] : context.symbols) {
        unsigned allowed = 7u;
        for (auto c : cs) allowed &= EqualityContext::sign_regions(c);
        regions[sym] = allowed;
    }
    std::set<std::string> grid_symbols;
    for (const auto& s : na->free_variables()) grid_symbols.insert(s);
    for (const auto& s : nb->free_variables()) grid_symbols.insert(s);
    for (const auto& [s, cs] : context.symbols) grid_symbols.insert(s);

    if (values_equal) {
        if (options.domain_policy == DomainPolicy::SameDomain) {
            if (equality::same_domain_equivalence(da, db, context)) {
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::ElementaryIdentity;
                return r;
            }
            r.diagnostic = "elementary identity proved; same-domain equivalence "
                           "unresolved (guard sets differ and are not implied "
                           "by the context)";
            return r;
        }
        if (da.empty_domain || db.empty_domain ||
            !rational::common_domain_nonempty(da, db, universe, regions)) {
            r.diagnostic = "identity proved; empty or unproven nonempty "
                           "common domain";
            return r;
        }
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::ElementaryIdentity;
        auto [conds, note] = equality::common_domain_conditions(da, db, context);
        r.conditions = std::move(conds);
        r.domain_note = std::move(note);
        return r;
    }

    // Not provably equal: NotEqual only at a verified value witness.
    if (const auto w = rational::find_grid_value_witness(
            *na, *nb, da, db, universe, regions, grid_symbols,
            static_cast<std::size_t>(options.limits.max_search_states))) {
        r.status = EqualityStatus::NotEqual;
        r.method = ProofMethod::ElementaryIdentity;
        r.counterexample = std::move(*w);
        r.domain_note = "values differ at witness";
        return r;
    }
    r.diagnostic = "elementary tier: no identity found and no context-"
                   "admissible value witness within the resource limits";
    return r;
}

}  // namespace algebra::detail::elementary
