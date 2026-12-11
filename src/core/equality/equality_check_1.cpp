// ── Definitions for <algebra/equality_check.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/equality/equality_check.hpp>
#include <algebra/equality/equality_poly_tier.hpp>
#include "core/equality/equality_detail.hpp"
#include <algebra/domain/domain_coerce.hpp>
#include <algebra/domain/domain_witness.hpp>
#include "core/domain/domain_analyze.hpp"

#include <algorithm>

namespace algebra {

auto check_equality(const Expr& a, const Expr& b,
                    const EqualityContext& context,
                    EqualityOptions options )
    -> EqualityResult {
    EqualityResult r;
    r.used_options = options;
    r.context_id = context.id();

    // Shared per-request budget (Phase 6A, §10.3): every witness search and
    // rewrite below charges against these counters; the limits come from
    // options.limits. Counters are O(1).
    detail::equality::ResourceBudget budget{options.limits};

    // Detailed evidence recording (Phase 6C): enabled only in Detailed
    // mode; every other mode pays nothing (RB-23). Truncation marks the
    // trace; it never changes the verdict (§11.2).
    detail::proof::ProofRecorder rec(
        options.evidence_mode == EvidenceMode::Detailed ? options.limits.max_trace_events
                                                        : 0);

    // Every result leaves through here: usage is always populated, Unknown
    // always carries a stable reason (the net below guarantees the
    // invariant), a budget stop is noted in the diagnostic, the trace is
    // sealed, and the explanation summary is always nonempty (Phase 6B net:
    // Unknown results explain themselves by their final diagnostic).
    auto finish = [&](EqualityResult&& res) -> EqualityResult {
        const bool decisive = res.status != EqualityStatus::Unknown;
        res.usage = budget.usage();
        res.trace = rec.finish(decisive);
        if (res.status == EqualityStatus::Unknown) {
            if (res.reason == UnknownReason::None)
                res.reason = UnknownReason::InsufficientProofMethods;
            if (budget.stopped())
                res.diagnostic += " [budget stop: " + budget.stop_note() + "]";
        }
        if (res.explanation.summary.empty())
            res.explanation.summary = res.status == EqualityStatus::Unknown
                ? res.diagnostic
                : std::string(to_string(*res.method));
        return std::move(res);
    };

    rec.record_built(TraceStepKind::Query, false,
                     [&] { return std::string("policy ") + std::string(to_string(options.domain_policy))
                                    + ", max_tier " + std::string(to_string(options.max_tier)); },
                     {&a, &b});

    // 0. Preflight recursion gate (RB-20): every recursive pass in the
    //    pipeline is O(depth), so an over-deep tree is refused up front —
    //    a resource stop, not a mathematical claim.
    const int depth =
        std::max(detail::equality::expr_depth(a), detail::equality::expr_depth(b));
    if (options.limits.max_recursion_depth > 0 &&
        depth > options.limits.max_recursion_depth) {
        r.diagnostic = "expression depth " + std::to_string(depth) + " exceeds "
                       "max_recursion_depth "
                       + std::to_string(options.limits.max_recursion_depth);
        r.reason = UnknownReason::ResourceLimit;
        rec.record(TraceStepKind::ResourceStop, r.diagnostic, true, {&a, &b});
        return finish(std::move(r));
    }

    // 1. Consistency before any reasoning (PL-04): an inconsistent context
    //    proves nothing — not even structural identity.
    if (auto diag = context.validate(); !diag.empty()) {
        r.diagnostic = "inconsistent context: " + diag;
        r.reason = UnknownReason::InvalidContext;
        rec.record_built(TraceStepKind::ContextValidation, true,
                         [&] { return std::string("REJECTED: ") + diag; }, {&a, &b});
        return finish(std::move(r));
    }
    rec.record(TraceStepKind::ContextValidation, "context consistent", false);

    // 1b. Axiom premisses (Batch C of TODO_FUNCOES_NAO_INTERPRETADAS): literal
    //     f(knot) calls fold through the context's declared bundles BEFORE any
    //     tier runs; the fired ids ride in the trace. The recursive pass uses a
    //     bundle-free copy of the context (premisses consumed — no re-entry
    //     loop), and its verdict/trace are returned with our events merged.
    //     Nothing applicable? Trees fall through untouched: symbolic calls keep
    //     answering an honest Unknown downstream.
    if (!context.axioms.empty()) {
        auto prem = detail::equality::apply_axiom_premisses(a, b, context);
        if (prem.changed) {
            // The premiss-free re-entry context: every copyable field carried
            // over, axioms deliberately NOT (premisses consumed — no loop). A
            // plain copy is impossible anyway: FunctionAxioms is move-only.
            EqualityContext bare;
            bare.arithmetic   = context.arithmetic;
            bare.base_domain  = context.base_domain;
            bare.symbols      = context.symbols;
            bare.functions    = context.functions;
            bare.assumptions  = context.assumptions;
            bare.shifted      = context.shifted;
            auto inner = check_equality(*prem.left, *prem.right, bare, options);
            int next_id = 1;
            for (const auto& ev : inner.trace.events)
                next_id = std::max(next_id, ev.step_id + 1);
            TraceEvent ax_ev;
            ax_ev.step_id  = next_id;
            ax_ev.kind     = TraceStepKind::AxiomPremiss;
            ax_ev.note     = "literal recurrence folded via declared axioms: "
                           + prem.note;
            ax_ev.decisive = true;
            inner.trace.events.push_back(std::move(ax_ev));
            const std::string provenance = "; axiom premisses: " + prem.note;
            if (!inner.explanation.summary.empty())
                inner.explanation.summary += provenance;
            inner.diagnostic += provenance;
            return inner;
        }
    }

    // 2. Domain analysis (original-domain guards of both sides) — before the
    //    fast paths so every decision can report them (Phase 6B).
    const auto da = detail::domain::analyze_domain(a, context.functions);
    const auto db = detail::domain::analyze_domain(b, context.functions);
    const auto universe = detail::equality::make_universe_filter(context);
    // describe() BUILDS text (the expensive kind): only pay for it when the trace
    // is being recorded.
    rec.record_built(TraceStepKind::DomainExtract, false,
                     [&] { return std::string("left domain: ") + da.describe(); }, {&a});
    rec.record_built(TraceStepKind::DomainExtract, false,
                     [&] { return std::string("right domain: ") + db.describe(); }, {&b});

    // 3. Structural fast path — sound under any arithmetic semantics
    //    (identical trees share meaning and domain under any interpretation).
    if (structurally_equal(a, b)) {
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::Structural;
        r.explanation.summary =
            "structurally identical trees (same operators, variables, and calls)";
        r.explanation.left_domain = da.describe();
        r.explanation.right_domain = db.describe();
        if (options.evidence_mode != EvidenceMode::Off)
            r.certificate =
                make_certificate(EqualityStatus::Equal, ProofMethod::Structural,
                                 CertStepKind::Structural);
        rec.record(TraceStepKind::StructuralComparison,
                   "trees are structurally identical", true, {&a, &b});
        return finish(std::move(r));
    }
    rec.record(TraceStepKind::StructuralComparison, "trees differ", false, {&a, &b});

    // SameDomain: a verified domain witness proves NotEqual at ANY tier —
    // exact rational valuation, one side undefined, the other defined.
    if (options.domain_policy == DomainPolicy::SameDomain) {
        if (auto w = detail::domain::find_domain_witness(da, db, universe, budget)) {
            r.status = EqualityStatus::NotEqual;
            r.method = ProofMethod::DomainWitness;
            if (options.evidence_mode != EvidenceMode::Off) {
                Certificate cert =
                    make_certificate(EqualityStatus::NotEqual,
                                     ProofMethod::DomainWitness,
                                     CertStepKind::DomainWitness);
                cert.witness = *w;
                cert.witness_side = 0;   // left undefined, right defined
                cert.left_value = detail::domain::try_eval(a, *w);
                cert.right_value = detail::domain::try_eval(b, *w);
                r.certificate = std::move(cert);
            }
            r.counterexample = std::move(*w);
            r.domain_note = "left undefined, right defined at witness";
            r.explanation.summary =
                "left side undefined at the witness, right side defined";
            r.explanation.left_domain = da.describe();
            r.explanation.right_domain = db.describe();
            r.explanation.left_at_witness = detail::domain::try_eval(a, *r.counterexample);
            r.explanation.right_at_witness = detail::domain::try_eval(b, *r.counterexample);
            rec.record(TraceStepKind::DomainWitness,
                       "left side undefined, right side defined at the witness",
                       true, {&a, &b});
            return finish(std::move(r));
        }
        if (auto w = detail::domain::find_domain_witness(db, da, universe, budget)) {
            r.status = EqualityStatus::NotEqual;
            r.method = ProofMethod::DomainWitness;
            if (options.evidence_mode != EvidenceMode::Off) {
                Certificate cert =
                    make_certificate(EqualityStatus::NotEqual,
                                     ProofMethod::DomainWitness,
                                     CertStepKind::DomainWitness);
                cert.witness = *w;
                cert.witness_side = 1;   // right undefined, left defined
                cert.left_value = detail::domain::try_eval(a, *w);
                cert.right_value = detail::domain::try_eval(b, *w);
                r.certificate = std::move(cert);
            }
            r.counterexample = std::move(*w);
            r.domain_note = "right undefined, left defined at witness";
            r.explanation.summary =
                "right side undefined at the witness, left side defined";
            r.explanation.left_domain = da.describe();
            r.explanation.right_domain = db.describe();
            r.explanation.left_at_witness = detail::domain::try_eval(a, *r.counterexample);
            r.explanation.right_at_witness = detail::domain::try_eval(b, *r.counterexample);
            rec.record(TraceStepKind::DomainWitness,
                       "right side undefined, left side defined at the witness",
                       true, {&a, &b});
            return finish(std::move(r));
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
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return finish(std::move(r));
        }
        if (detail::domain::has_real_leaf(a) || detail::domain::has_real_leaf(b)) {
            r.diagnostic = "exact-arithmetic tiers require exact "
                           "(Int/Rational) constants; a Real leaf gates them "
                           "off (IEEE-754)";
            r.reason = UnknownReason::UnsupportedSemantics;
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return finish(std::move(r));
        }
        auto ca = canonicalize(a.clone());
        auto cb = canonicalize(b.clone());
        rec.record(TraceStepKind::CanonicalTransform, "left canonical form", false,
                   {&a, ca.get()});
        rec.record(TraceStepKind::CanonicalTransform, "right canonical form", false,
                   {&b, cb.get()});
        if (structurally_equal(*ca, *cb)) {
            if (da.empty_domain || db.empty_domain) {
                r.diagnostic = "degenerate: empty domain";
                r.reason = UnknownReason::EmptyDomain;
                rec.record(TraceStepKind::CanonicalComparison,
                           "canonical forms identical; empty domain", true,
                           {ca.get(), cb.get()});
                rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
                return finish(std::move(r));
            }
            if (options.domain_policy == DomainPolicy::CommonDomain) {
                if (da.unresolved || db.unresolved) {
                    r.diagnostic = "domain unresolved: "
                        + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
                    r.reason = UnknownReason::UnprovenDomain;
                    rec.record(TraceStepKind::CanonicalComparison,
                               "canonical forms identical; domain unresolved", true,
                               {ca.get(), cb.get()});
                    rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
                    return finish(std::move(r));
                }
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Canonical;
                r.explanation.summary =
                    "canonical forms are identical; values agree on the common domain";
                r.explanation.left_domain = da.describe();
                r.explanation.right_domain = db.describe();
                auto [conds, note] = detail::equality::common_domain_conditions(da, db, context);
                r.conditions = std::move(conds);
                r.domain_note = std::move(note);
                rec.record(TraceStepKind::CanonicalComparison,
                           "canonical forms are identical (common domain)", true,
                           {ca.get(), cb.get()});
                if (options.evidence_mode != EvidenceMode::Off) {
                    Certificate cert =
                        make_certificate(EqualityStatus::Equal, ProofMethod::Canonical,
                                         CertStepKind::Canonical);
                    cert.left_canonical = std::move(ca);
                    cert.right_canonical = std::move(cb);
                    r.certificate = std::move(cert);
                }
                return finish(std::move(r));
            }
            // SameDomain: Equal requires proven domain equivalence.
            if (da.unresolved || db.unresolved) {
                r.diagnostic = "canonical forms match but domain equivalence "
                               "unresolved: "
                    + (da.unresolved ? da.unresolved_reason : db.unresolved_reason);
                r.reason = UnknownReason::UnprovenDomain;
                rec.record(TraceStepKind::CanonicalComparison,
                           "canonical forms identical; domain unresolved", true,
                           {ca.get(), cb.get()});
                rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
                return finish(std::move(r));
            }
            if (detail::equality::same_domain_equivalence(da, db, context)) {
                r.status = EqualityStatus::Equal;
                r.method = ProofMethod::Canonical;
                r.explanation.summary =
                    "canonical forms are identical; domains are equivalent in this context";
                r.explanation.left_domain = da.describe();
                r.explanation.right_domain = db.describe();
                rec.record(TraceStepKind::CanonicalComparison,
                           "canonical forms are identical (same domain)", true,
                           {ca.get(), cb.get()});
                if (options.evidence_mode != EvidenceMode::Off) {
                    Certificate cert =
                        make_certificate(EqualityStatus::Equal, ProofMethod::Canonical,
                                         CertStepKind::Canonical);
                    cert.left_canonical = std::move(ca);
                    cert.right_canonical = std::move(cb);
                    r.certificate = std::move(cert);
                }
                return finish(std::move(r));
            }
            r.diagnostic = "canonical forms match but domain equivalence unresolved";
            r.reason = UnknownReason::UnprovenDomain;
            rec.record(TraceStepKind::CanonicalComparison,
                       "canonical forms identical; domain equivalence unresolved", true,
                       {ca.get(), cb.get()});
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return finish(std::move(r));
        }
        // Canonical forms differ — never a disproof (incomplete theory).
        rec.record(TraceStepKind::CanonicalComparison,
                   "canonical forms differ (mismatch is not a disproof)", false,
                   {ca.get(), cb.get()});
        // Try the polynomial tier (Phase 3); it falls through to the
        // rational tier (Phase 4) when a side is non-polynomial.
        if (tier_at_least(options.max_tier, ProofTier::Polynomial))
            return finish(detail::equality::try_polynomial_tier(r, a, b, universe,
                                                                context, options, budget,
                                                                rec));

        if (options.domain_policy == DomainPolicy::CommonDomain) {
            r.diagnostic = (da.unresolved || db.unresolved)
                ? "value equality unproved; domain unresolved"
                : "value equality unproved (polynomial and above tiers "
                  "disabled by max_tier)";
            r.reason = (da.unresolved || db.unresolved)
                ? UnknownReason::UnprovenDomain
                : UnknownReason::InsufficientProofMethods;
            rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
            return finish(std::move(r));
        }
        r.diagnostic = "canonical forms differ (mismatch is not a disproof)";
        r.reason = UnknownReason::InsufficientProofMethods;
        rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
        return finish(std::move(r));
    }

    // StructuralOnly tier exhausted (domain witness already handled above).
    r.diagnostic = "not structurally equal";
    r.reason = UnknownReason::InsufficientProofMethods;
    rec.record(TraceStepKind::Diagnostic, r.diagnostic, true, {&a, &b});
    return finish(std::move(r));
}
}  // namespace algebra
