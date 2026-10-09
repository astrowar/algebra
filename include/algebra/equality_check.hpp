#pragma once
// ── Equality engine — query pipeline (§5 entry point) ────────────────────────
// check_equality: the layered proof pipeline (context validation → structural
// → domain witness → canonical → polynomial → rational → elementary) and the
// equals() convenience wrapper. Split out of equality.hpp.
#include <algebra/canonicalize.hpp>
#include <algebra/domain.hpp>
#include <algebra/domain_witness.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/equality_detail.hpp>
#include <algebra/elementary.hpp>
#include <algebra/matching.hpp>
#include <algebra/resource_budget.hpp>

namespace algebra {
// ── 5. Entry point ────────────────────────────────────────────────────────────

[[nodiscard]] inline auto check_equality(const Expr& a, const Expr& b,
                                         const EqualityContext& context,
                                         EqualityOptions options = {})
    -> EqualityResult {
    EqualityResult r;
    r.used_options = options;
    r.context_id = context.id();

    // Shared per-request budget (Phase 6A, §10.3): every witness search and
    // rewrite below charges against these counters; the limits come from
    // options.limits. Counters are O(1) — no trace storage (Phase 6C).
    detail::equality::ResourceBudget budget{options.limits};

    // Every result leaves through here: usage is always populated, Unknown
    // always carries a stable reason (the net below guarantees the
    // invariant), and a budget stop is noted in the diagnostic.
    auto finish = [&](EqualityResult res) -> EqualityResult {
        res.usage = budget.usage();
        if (res.status == EqualityStatus::Unknown) {
            if (res.reason == UnknownReason::None)
                res.reason = UnknownReason::InsufficientProofMethods;
            if (budget.stopped())
                res.diagnostic += " [budget stop: " + budget.stop_note() + "]";
        }
        return res;
    };

    // 1. Consistency before any reasoning (PL-04): an inconsistent context
    //    proves nothing — not even structural identity.
    if (auto diag = context.validate(); !diag.empty()) {
        r.diagnostic = "inconsistent context: " + diag;
        r.reason = UnknownReason::InvalidContext;
        return finish(r);
    }

    // 2. Structural fast path — sound under any arithmetic semantics
    //    (identical trees share meaning and domain under any interpretation).
    if (structurally_equal(a, b)) {
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::Structural;
        return finish(r);
    }

    // 3. Domain analysis (original-domain guards of both sides).
    const auto da = detail::domain::analyze_domain(a, context.functions);
    const auto db = detail::domain::analyze_domain(b, context.functions);
    const auto universe = detail::equality::make_universe_filter(context);

    // SameDomain: a verified domain witness proves NotEqual at ANY tier —
    // exact rational valuation, one side undefined, the other defined.
    if (options.domain_policy == DomainPolicy::SameDomain) {
        if (auto w = detail::domain::find_domain_witness(da, db, universe, budget)) {
            r.status = EqualityStatus::NotEqual;
            r.method = ProofMethod::DomainWitness;
            r.counterexample = std::move(*w);
            r.domain_note = "left undefined, right defined at witness";
            return finish(r);
        }
        if (auto w = detail::domain::find_domain_witness(db, da, universe, budget)) {
            r.status = EqualityStatus::NotEqual;
            r.method = ProofMethod::DomainWitness;
            r.counterexample = std::move(*w);
            r.domain_note = "right undefined, left defined at witness";
            return finish(r);
        }
    }

    // Canonical + polynomial + rational + elementary tiers — exact
    // arithmetic AND exact (Int/Rational) constants only (CT-03 gate):
    // a Real leaf is an IEEE-754 value, not an exact real.
    if (tier_at_least(options.max_tier, ProofTier::Canonical)) {
        if (context.arithmetic != ArithmeticSemantics::Exact) {
            r.diagnostic = "exact-arithmetic tiers (canonical, polynomial, "
                           "rational, elementary) require exact arithmetic; "
                           "reassociation is not semantics-preserving under IEEE 754";
            r.reason = UnknownReason::UnsupportedSemantics;
            return finish(r);
        }
        if (detail::domain::has_real_leaf(a) || detail::domain::has_real_leaf(b)) {
            r.diagnostic = "exact-arithmetic tiers require exact "
                           "(Int/Rational) constants; a Real leaf gates them "
                           "off (IEEE-754)";
            r.reason = UnknownReason::UnsupportedSemantics;
            return finish(r);
        }
        auto ca = canonicalize(a.clone());
        auto cb = canonicalize(b.clone());
        if (structurally_equal(*ca, *cb)) {
            if (da.empty_domain || db.empty_domain) {
                r.diagnostic = "degenerate: empty domain";
                r.reason = UnknownReason::EmptyDomain;
                return finish(r);
            }
            if (options.domain_policy == DomainPolicy::CommonDomain) {
                if (da.unresolved || db.unresolved) {
                    r.diagnostic = "domain unresolved: "
                        + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
                    r.reason = UnknownReason::UnprovenDomain;
                    return finish(r);
                }
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Canonical;
                auto [conds, note] = detail::equality::common_domain_conditions(da, db, context);
                r.conditions = std::move(conds);
                r.domain_note = std::move(note);
                return finish(r);
            }
            // SameDomain: Equal requires proven domain equivalence.
            if (da.unresolved || db.unresolved) {
                r.diagnostic = "canonical forms match but domain equivalence "
                               "unresolved: "
                    + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
                r.reason = UnknownReason::UnprovenDomain;
                return finish(r);
            }
            if (detail::equality::same_domain_equivalence(da, db, context)) {
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Canonical;
                return finish(r);
            }
            r.diagnostic = "canonical forms match but domain equivalence unresolved";
            r.reason = UnknownReason::UnprovenDomain;
            return finish(r);
        }
        // Canonical forms differ — never a disproof (incomplete theory).
        // Try the polynomial tier (Phase 3); it falls through to the
        // rational tier (Phase 4) when a side is non-polynomial.
        if (tier_at_least(options.max_tier, ProofTier::Polynomial))
            return finish(detail::equality::try_polynomial_tier(r, a, b, universe,
                                                                context, options, budget));

        if (options.domain_policy == DomainPolicy::CommonDomain) {
            r.diagnostic = (da.unresolved || db.unresolved)
                ? "value equality unproved; domain unresolved"
                : "value equality unproved (polynomial and above tiers "
                  "disabled by max_tier)";
            r.reason = (da.unresolved || db.unresolved)
                ? UnknownReason::UnprovenDomain
                : UnknownReason::InsufficientProofMethods;
            return finish(r);
        }
        r.diagnostic = "canonical forms differ (mismatch is not a disproof)";
        r.reason = UnknownReason::InsufficientProofMethods;
        return finish(r);
    }

    // StructuralOnly tier exhausted (domain witness already handled above).
    r.diagnostic = "not structurally equal";
    r.reason = UnknownReason::InsufficientProofMethods;
    return finish(r);
}

// Convenience wrapper: conservative default context (Exact, Reals, no
// assumptions, builtin function registry, full-tier effort).
[[nodiscard]] inline auto equals(const Expr& a, const Expr& b,
                                 EqualityOptions options = {})
    -> EqualityResult {
    return check_equality(a, b, EqualityContext{}, options);
}

}  // namespace algebra
