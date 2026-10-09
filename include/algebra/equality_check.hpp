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

namespace algebra {
// ── 5. Entry point ────────────────────────────────────────────────────────────

[[nodiscard]] inline auto check_equality(const Expr& a, const Expr& b,
                                         const EqualityContext& context,
                                         EqualityOptions options = {})
    -> EqualityResult {
    EqualityResult r;
    r.used_options = options;
    r.context_id = context.id();

    // 1. Consistency before any reasoning (PL-04): an inconsistent context
    //    proves nothing — not even structural identity.
    if (auto diag = context.validate(); !diag.empty()) {
        r.diagnostic = "inconsistent context: " + diag;
        return r;
    }

    // 2. Structural fast path — sound under any arithmetic semantics
    //    (identical trees share meaning and domain under any interpretation).
    if (structurally_equal(a, b)) {
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::Structural;
        return r;
    }

    // 3. Domain analysis (original-domain guards of both sides).
    const auto da = detail::domain::analyze_domain(a, context.functions);
    const auto db = detail::domain::analyze_domain(b, context.functions);
    const auto universe = detail::equality::make_universe_filter(context);

    // SameDomain: a verified domain witness proves NotEqual at ANY tier —
    // exact rational valuation, one side undefined, the other defined.
    if (options.domain_policy == DomainPolicy::SameDomain) {
        if (auto w = detail::domain::find_domain_witness(da, db, universe)) {
            r.status = EqualityStatus::NotEqual;
            r.method = ProofMethod::DomainWitness;
            r.counterexample = std::move(*w);
            r.domain_note = "left undefined, right defined at witness";
            return r;
        }
        if (auto w = detail::domain::find_domain_witness(db, da, universe)) {
            r.status = EqualityStatus::NotEqual;
            r.method = ProofMethod::DomainWitness;
            r.counterexample = std::move(*w);
            r.domain_note = "right undefined, left defined at witness";
            return r;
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
            return r;
        }
        if (detail::domain::has_real_leaf(a) || detail::domain::has_real_leaf(b)) {
            r.diagnostic = "exact-arithmetic tiers require exact "
                           "(Int/Rational) constants; a Real leaf gates them "
                           "off (IEEE-754)";
            return r;
        }
        auto ca = canonicalize(a.clone());
        auto cb = canonicalize(b.clone());
        if (structurally_equal(*ca, *cb)) {
            if (da.empty_domain || db.empty_domain) {
                r.diagnostic = "degenerate: empty domain";
                return r;
            }
            if (options.domain_policy == DomainPolicy::CommonDomain) {
                if (da.unresolved || db.unresolved) {
                    r.diagnostic = "domain unresolved: "
                        + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
                    return r;
                }
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Canonical;
                auto [conds, note] = detail::equality::common_domain_conditions(da, db, context);
                r.conditions = std::move(conds);
                r.domain_note = std::move(note);
                return r;
            }
            // SameDomain: Equal requires proven domain equivalence.
            if (da.unresolved || db.unresolved) {
                r.diagnostic = "canonical forms match but domain equivalence "
                               "unresolved: "
                    + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
                return r;
            }
            if (detail::equality::same_domain_equivalence(da, db, context)) {
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Canonical;
                return r;
            }
            r.diagnostic = "canonical forms match but domain equivalence unresolved";
            return r;
        }
        // Canonical forms differ — never a disproof (incomplete theory).
        // Try the polynomial tier (Phase 3); it falls through to the
        // rational tier (Phase 4) when a side is non-polynomial.
        if (tier_at_least(options.max_tier, ProofTier::Polynomial))
            return detail::equality::try_polynomial_tier(r, a, b, universe, context, options);

        if (options.domain_policy == DomainPolicy::CommonDomain) {
            r.diagnostic = (da.unresolved || db.unresolved)
                ? "value equality unproved; domain unresolved"
                : "value equality unproved (polynomial and above tiers "
                  "disabled by max_tier)";
            return r;
        }
        r.diagnostic = "canonical forms differ (mismatch is not a disproof)";
        return r;
    }

    // StructuralOnly tier exhausted (domain witness already handled above).
    r.diagnostic = "not structurally equal";
    return r;
}

// Convenience wrapper: conservative default context (Exact, Reals, no
// assumptions, builtin function registry, full-tier effort).
[[nodiscard]] inline auto equals(const Expr& a, const Expr& b,
                                 EqualityOptions options = {})
    -> EqualityResult {
    return check_equality(a, b, EqualityContext{}, options);
}

}  // namespace algebra
