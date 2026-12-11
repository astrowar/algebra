// Equality tests — Phase 6C: detailed proof traces.
// ProofRecorder hooks in every tier; stable expression IDs; truncation marks
// the trace without ever changing the verdict (trace-mode independence).
#include "equality_framework.hpp"

#include <iostream>
#include <string>

namespace eq_tests {

namespace {
using namespace algebra;

auto detailed(EqualityOptions opts = {}) -> EqualityOptions {
    opts.evidence_mode = EvidenceMode::Detailed;
    return opts;
}

auto has_event(const Trace& t, TraceStepKind k, bool decisive = false) -> bool {
    for (const auto& e : t.events)
        if (e.kind == k && e.decisive == decisive) return true;
    return false;
}

auto count_events(const Trace& t, TraceStepKind k) -> int {
    int n = 0;
    for (const auto& e : t.events)
        if (e.kind == k) ++n;
    return n;
}

auto contains(const std::string& s, const std::string& sub) -> bool {
    return s.find(sub) != std::string::npos;
}
}  // namespace

auto run_trace() -> void {
    using namespace algebra;

    test::section("Phase 6C — detailed proof traces");

    // Evidence modes: Off/Summary carry no trace; Detailed does. Tracing
    // never changes the verdict (§20.1).
    {
        EqualityOptions off_opts;
        off_opts.evidence_mode = EvidenceMode::Off;
        auto off = test::run("x+y", "y+x", {}, off_opts);
        auto sum = test::run("x+y", "y+x");   // Summary is the default
        auto det = test::run("x+y", "y+x", {}, detailed());
        test::check("6C Off: no trace, no certificate",
                    off.trace.events.empty() && !off.certificate);
        test::check("6C Summary: certificate but no trace",
                    sum.certificate && sum.trace.events.empty());
        test::check("6C Detailed: nonempty trace",
                    !det.trace.events.empty() && det.trace.complete);
        test::check("6C trace-mode independence: same verdict across modes",
                    off.status == sum.status && sum.status == det.status
                        && off.method == sum.method && sum.method == det.method
                        && off.counterexample == sum.counterexample
                        && sum.counterexample == det.counterexample);
    }

    // Structural identity: the decisive step is the comparison itself; the
    // identical printed form is interned once (stable IDs).
    {
        auto r = test::run("x+1", "x+1", {}, detailed());
        test::check("6C x+1 vs x+1 → decisive StructuralComparison, complete",
                    r.status == EqualityStatus::Equal
                        && has_event(r.trace, TraceStepKind::StructuralComparison, true)
                        && r.trace.complete && !r.trace.truncated,
                    render_trace(r.trace));
        test::check("6C identical form interned exactly once",
                    r.trace.expressions.size() == 1
                        && r.trace.expressions[0] == "x + 1",
                    "interned=" + std::to_string(r.trace.expressions.size()));
    }

    // Canonical tier: one transform per side, one decisive comparison.
    {
        auto r = test::run("x+y", "y+x", {}, detailed());
        test::check("6C x+y vs y+x → 2×CanonicalTransform + decisive comparison",
                    r.status == EqualityStatus::Equal
                        && count_events(r.trace, TraceStepKind::CanonicalTransform) == 2
                        && has_event(r.trace, TraceStepKind::CanonicalComparison, true)
                        && r.trace.complete,
                    render_trace(r.trace));
        test::check("6C render labels decisive steps",
                    contains(render_trace(r.trace), "[decisive]"));
    }

    // Polynomial tier: both extractions plus the decisive identity.
    {
        auto r = test::run("(x+1)^2", "x^2+2*x+1", {}, detailed());
        test::check("6C (x+1)^2 vs x^2+2x+1 → extracts + decisive PolynomialIdentity",
                    r.status == EqualityStatus::Equal
                        && count_events(r.trace, TraceStepKind::PolynomialExtract) == 2
                        && has_event(r.trace, TraceStepKind::PolynomialIdentity, true)
                        && r.trace.complete,
                    render_trace(r.trace));
    }

    // Polynomial NotEqual: the value witness is the decisive step.
    {
        auto r = test::run("x^2+1", "x^2+2", {}, detailed());
        test::check("6C x^2+1 vs x^2+2 → decisive ValueWitness, complete",
                    r.status == EqualityStatus::NotEqual
                        && has_event(r.trace, TraceStepKind::ValueWitness, true)
                        && r.trace.complete,
                    render_trace(r.trace));
    }

    // Rational tier: cross product is the decisive step.
    {
        EqualityContext ctx;
        ctx.assumptions.emplace_back(GuardKind::NonZero, parse("x-1"));
        auto r = test::run("(x^2-1)/(x-1)", "x+1", ctx, detailed());
        test::check("6C (x^2-1)/(x-1) vs x+1 (x!=1) → extracts + decisive CrossMultiply",
                    r.status == EqualityStatus::Equal
                        && count_events(r.trace, TraceStepKind::RationalExtract) == 2
                        && has_event(r.trace, TraceStepKind::CrossMultiply, true)
                        && r.trace.complete,
                    render_trace(r.trace));
    }

    // Domain witness: one side undefined at the point.
    {
        auto r = test::run("x/x", "1", {}, detailed());
        test::check("6C x/x vs 1 → decisive DomainWitness, complete",
                    r.status == EqualityStatus::NotEqual
                        && has_event(r.trace, TraceStepKind::DomainWitness, true)
                        && r.trace.complete,
                    render_trace(r.trace));
    }

    // Blocked elementary rewrite: the budget stop is a decisive diagnostic
    // for the Unknown outcome.
    {
        EqualityContext ctx;
        ctx.symbols.set("x", {Constraint::Positive});
        EqualityOptions opts = detailed();
        opts.limits.max_rewrite_steps = 0;
        opts.limits.max_search_states = 0;
        auto r = test::run("abs(x)", "x", ctx, opts);
        test::check("6C abs(x) vs x with zero budgets → Unknown(ResourceLimit) "
                    "+ decisive ResourceStop",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::ResourceLimit
                        && has_event(r.trace, TraceStepKind::ResourceStop, true),
                    r.diagnostic);
    }

    // Tier boundary diagnostics: the reason the tier declined is recorded.
    {
        EqualityOptions opts = detailed();
        opts.max_tier = ProofTier::Polynomial;
        auto r = test::run("1/x+1", "1/x+2", {}, opts);
        test::check("6C 1/x+1 vs 1/x+2 at max_tier=Polynomial → "
                    "Unknown(UnsupportedExpression), diagnostic in render",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::UnsupportedExpression
                        && contains(render_trace(r.trace), "not a polynomial"),
                    render_trace(r.trace));
    }

    // Truncation (RB-12): the event budget cuts the trace, never the verdict.
    {
        EqualityOptions opts = detailed();
        opts.limits.max_trace_events = 1;
        auto r = test::run("x+y", "y+x", {}, opts);
        test::check("6C max_trace_events=1 → verdict intact, trace truncated",
                    r.status == EqualityStatus::Equal && r.trace.truncated
                        && !r.trace.complete
                        && r.trace.events.size() == 1,
                    render_trace(r.trace));
        test::check("6C truncated render says so",
                    contains(render_trace(r.trace), "truncated"));
    }

    // Elementary tier: named rules with their side conditions, decisive.
    {
        EqualityContext ctx;
        ctx.symbols.set("x", {Constraint::Positive});
        auto r = test::run("abs(x)", "x", ctx, detailed());
        test::check("6C abs(x) vs x (x>0) → ElementaryIdentity with decisive "
                    "ElementaryRewrite",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::ElementaryIdentity
                        && has_event(r.trace, TraceStepKind::ElementaryRewrite, true)
                        && has_event(r.trace, TraceStepKind::NormalizationResult, true)
                        && r.trace.complete,
                    render_trace(r.trace));
        test::check("6C rule log carries the named rule + side condition",
                    contains(render_trace(r.trace), "abs(x) -> x"),
                    render_trace(r.trace));
    }

    // Unknown from a theory gap: a decisive diagnostic, an incomplete trace.
    {
        auto r = test::run("f(x)", "g(x)", {}, detailed());
        test::check("6C f(x) vs g(x) → Unknown, decisive diagnostic, "
                    "incomplete and untruncated",
                    r.status == EqualityStatus::Unknown
                        && has_event(r.trace, TraceStepKind::Diagnostic, true)
                        && !r.trace.complete && !r.trace.truncated,
                    render_trace(r.trace));
    }
}

}  // namespace eq_tests
