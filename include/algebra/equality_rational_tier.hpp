#pragma once
// ── Equality engine — rational tier (§4c, Phase 4, internal) ─────────────────
// try_rational_tier: exact (num, den) polynomial pairs (rational.hpp); the
// cross product Δ = P1·Q2 − P2·Q1 decides value equality on the common
// domain. Reached when at least one side is outside the polynomial grammar;
// on a function application it may reach the elementary tier (§4d, Phase 5).
// Split out of equality_detail.hpp; the §4 helpers come from
// <algebra/equality_detail.hpp>.
#include <algebra/domain.hpp>
#include <algebra/equality_detail.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/rational.hpp>
#include <algebra/resource_budget.hpp>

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
[[nodiscard]] inline auto try_elementary_tier(EqualityResult& r, const Expr& a,
                                              const Expr& b,
                                              const std::function<bool(const Valuation&)>& universe,
                                              const EqualityContext& context,
                                              const EqualityOptions& options,
                                              equality::ResourceBudget& budget)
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
[[nodiscard]] inline auto try_rational_tier(EqualityResult& r, const Expr& a,
                                            const Expr& b,
                                            const std::function<bool(const Valuation&)>& universe,
                                            const EqualityContext& context,
                                            const EqualityOptions& options,
                                            ResourceBudget& budget)
    -> EqualityResult {
    const auto ea = domain::to_exact(a);
    const auto eb = domain::to_exact(b);
    if (!ea || !eb) {
        r.diagnostic = "exact tiers require exact (Int/Rational) constants; "
                       "a Real leaf gates them off (IEEE-754)";
        r.reason = UnknownReason::UnsupportedSemantics;
        return r;
    }
    const auto da = domain::analyze_domain(**ea, context.functions);
    const auto db = domain::analyze_domain(**eb, context.functions);

    rational::RationalForm fa, fb;
    if (!rational::try_to_rational_form(**ea, fa, options.limits.max_poly_monomials,
                                        options.limits.max_poly_degree) ||
        !rational::try_to_rational_form(**eb, fb, options.limits.max_poly_monomials,
                                        options.limits.max_poly_degree)) {
        // Phase 5: function applications are not rational — try the
        // elementary tier (context-aware identity rewriting + witnesses).
        if (tier_at_least(options.max_tier, ProofTier::Rewrite)
            && (has_apply(**ea) || has_apply(**eb)))
            return elementary::try_elementary_tier(r, a, b, universe, context,
                                                   options, budget);
        r.diagnostic = "rational extraction failed (unsupported syntax or "
                       "exact-arithmetic/resource limits)";
        // A function application means the grammar itself is the obstacle;
        // an Apply-free exact tree can only fail on overflow or the
        // monomial/degree bounds.
        r.reason = (has_apply(**ea) || has_apply(**eb))
            ? UnknownReason::UnsupportedExpression
            : UnknownReason::ResourceLimit;
        return r;
    }
    // Zero denominator: undefined everywhere — never Equal (§10.1). Under
    // SameDomain the domain witness already decided; here: Unknown.
    if (fa.zero_denominator() || fb.zero_denominator()) {
        r.diagnostic = "expression undefined everywhere (zero denominator)";
        r.reason = UnknownReason::EmptyDomain;
        return r;
    }

    auto d1 = polynomial::mul_map(fa.num, fb.den);
    auto d2 = polynomial::mul_map(fb.num, fa.den);
    std::optional<polynomial::CoefficientMap> delta;
    if (d1 && d2) delta = polynomial::sub_map(*d1, *d2);
    if (!delta) {
        r.diagnostic = "exact rational comparison exceeded limits";
        r.reason = UnknownReason::ArithmeticLimit;
        return r;
    }

    // Context sign regions for witness construction (as in Phase 3).
    std::map<std::string, unsigned> regions;
    for (const auto& [sym, cs] : context.symbols) {
        unsigned allowed = 7u;
        for (auto c : cs) allowed &= EqualityContext::sign_regions(c);
        regions[sym] = allowed;
    }
    // Symbols the witness search may vary: free variables + context symbols.
    std::set<std::string> grid_symbols;
    for (const auto& s : (*ea)->free_variables()) grid_symbols.insert(s);
    for (const auto& s : (*eb)->free_variables()) grid_symbols.insert(s);
    for (const auto& [s, cs] : context.symbols) grid_symbols.insert(s);

    if (delta->empty()) {
        // Values agree on the common domain — discharge the domain
        // obligation (§5 + §6).
        if (da.unresolved || db.unresolved) {
            r.diagnostic = "value equality proved; domain unresolved: "
                + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
            r.reason = UnknownReason::UnprovenDomain;
            return r;
        }
        if (options.domain_policy == DomainPolicy::SameDomain) {
            if (same_domain_equivalence(da, db, context)) {
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Rational;
                return r;
            }
            r.diagnostic = "value equality proved; same-domain equivalence "
                           "unresolved (guard sets differ and are not implied "
                           "by the context)";
            r.reason = UnknownReason::UnprovenDomain;
            return r;
        }
        // CommonDomain (§3.2): an empty or unproven-nonempty common domain
        // is Unknown, not a vacuous Equal.
        if (da.empty_domain || db.empty_domain ||
            !rational::common_domain_nonempty(da, db, universe, regions, budget)) {
            r.diagnostic = "empty or unproven nonempty common domain";
            r.reason = UnknownReason::UnprovenDomain;
            return r;
        }
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::Rational;
        auto [conds, note] = common_domain_conditions(da, db, context);
        r.conditions = std::move(conds);
        r.domain_note = std::move(note);
        return r;
    }

    // Δ ≠ 0: NotEqual only at a verified point in the common domain.
    if (const auto w = rational::find_rational_value_witness(**ea, **eb, da, db, universe,
                                                             regions, *delta,
                                                             grid_symbols, budget)) {
        r.status = EqualityStatus::NotEqual;
        r.method = ProofMethod::Rational;
        r.counterexample = std::move(*w);
        r.domain_note = "values differ at witness";
        return r;
    }
    r.diagnostic = "distinct rational forms, but no context-admissible value "
                   "witness within the resource limits";
    // The shared candidate budget was fully consumed (by this search or an
    // earlier one) → a bounded reasoning effort, not a theory gap.
    r.reason = budget.candidates_count() >= budget.max_search_states
        ? UnknownReason::ResourceLimit
        : UnknownReason::InsufficientProofMethods;
    return r;
}

}  // namespace algebra::detail::equality
