// Equality tests — Phase 6A: machine-readable Unknown reasons, the shared
// per-request resource budget, and the usage counters on EqualityResult.
#include "equality_framework.hpp"

#include <iostream>
#include <string>

namespace eq_tests {

auto run_budget() -> void {
    using namespace algebra;

    test::section("Phase 6A — reasons, budgets, usage");

    // Decisive results carry no reason; usage is always populated.
    {
        auto r = test::run("x^2+1", "x^2+2");
        test::check("6A x^2+1 vs x^2+2 → NotEqual with reason None",
                    r.status == EqualityStatus::NotEqual
                        && r.reason == UnknownReason::None,
                    test::print_witness(&r.counterexample));
        // The polynomial stage-1 sweep is deterministic: no grid candidate
        // is charged for it.
        test::check("6A deterministic stage-1 witness charges no grid candidates",
                    r.usage.witness_candidates == 0 && !r.usage.budget_stop,
                    "candidates=" + std::to_string(r.usage.witness_candidates));
    }
    {
        auto r = test::run("x+y", "y+x");
        test::check("6A x+y vs y+x → Equal(Canonical), reason None, clean diagnostic",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Canonical
                        && r.reason == UnknownReason::None && r.diagnostic.empty(),
                    r.diagnostic);
    }

    // Domain and value witness searches charge the shared budget.
    {
        auto r = test::run("x/x", "1");
        test::check("6A x/x vs 1 → NotEqual, only the domain search charged",
                    r.status == EqualityStatus::NotEqual
                        && r.usage.domain_witness_candidates >= 1
                        && r.usage.domain_witness_candidates <= 5
                        && r.usage.value_witness_candidates == 0
                        && r.usage.witness_candidates
                               == r.usage.domain_witness_candidates,
                    test::print_witness(&r.counterexample));
    }
    {
        // Both sides total-domain: the domain witness search charges
        // nothing, the value grid finds the witness.
        auto r = test::run("exp(x)", "exp(x)+1");
        test::check("6A exp(x) vs exp(x)+1 → NotEqual, only the value grid charged",
                    r.status == EqualityStatus::NotEqual
                        && r.usage.value_witness_candidates >= 1
                        && r.usage.value_witness_candidates <= 5
                        && r.usage.domain_witness_candidates == 0
                        && r.usage.witness_candidates
                               == r.usage.value_witness_candidates,
                    test::print_witness(&r.counterexample));
        test::check("6A ast peak tracked during normalization",
                    r.usage.ast_nodes_peak > 0,
                    "peak=" + std::to_string(r.usage.ast_nodes_peak));
    }

    // Stable reason codes for the existing Unknown families (§18).
    {
        EqualityContext ieee{};
        ieee.arithmetic = ArithmeticSemantics::IEEE754;
        auto r = test::run("x+y", "y+x", ieee);
        test::check("6A IEEE-754 x+y vs y+x → Unknown(UnsupportedSemantics)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::UnsupportedSemantics,
                    r.diagnostic);
    }
    {
        auto r = test::run("1 + 3.14", "4.14");
        test::check("6A Real leaf gates the exact tiers → Unknown(UnsupportedSemantics)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::UnsupportedSemantics,
                    r.diagnostic);
    }
    {
        EqualityContext ctx{};
        ctx.symbols.set("x", {Constraint::Positive, Constraint::Negative});
        auto r = test::run("x+1", "x+1", ctx);
        test::check("6A contradictory context precedes structural identity (PT-20)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::InvalidContext,
                    r.diagnostic);
    }
    {
        auto r = test::run("1/x^2", "x^-2");
        test::check("6A 1/x^2 vs x^-2 → Unknown(UnprovenDomain) (PT-17)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::UnprovenDomain,
                    r.diagnostic);
    }
    {
        auto r = test::run("f(x)", "g(x)");
        test::check("6A f(x) vs g(x) uninterpreted → Unknown(UnprovenDomain) (PT-16)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::UnprovenDomain,
                    r.diagnostic);
    }
    {
        EqualityOptions structural_only{.max_tier = ProofTier::StructuralOnly};
        auto r = test::run("x+y", "y+x", {}, structural_only);
        test::check("6A StructuralOnly x+y vs y+x → Unknown(InsufficientProofMethods)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::InsufficientProofMethods,
                    r.diagnostic);
    }
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        auto r = test::run("1/(x-x)", "2", {}, common);
        test::check("6A 1/(x-x) vs 2, CommonDomain → Unknown(EmptyDomain)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::EmptyDomain,
                    r.diagnostic);
    }

    // Deliberate budget exhaustion: Unknown with a useful, stable reason.
    {
        EqualityOptions o{};
        o.limits.max_search_states = 0;  // no witness candidate may be tested
        auto r = test::run("1/x", "1", {}, o);
        test::check("6A max_search_states=0 → Unknown(ResourceLimit), never NotEqual",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::ResourceLimit
                        && r.usage.budget_stop,
                    r.diagnostic);
        test::check("6A exhaustion diagnostic carries the stop note",
                    r.diagnostic.find("budget stop") != std::string::npos,
                    r.diagnostic);
    }
    {
        EqualityContext ctx{};
        ctx.symbols.set("x", {Constraint::Positive});
        // Full budget: the sign-justified rule proves the identity.
        auto full = test::run("abs(x)", "x", ctx);
        test::check("6A abs(x) vs x (x>0), full budget → Equal(ElementaryIdentity)",
                    full.status == EqualityStatus::Equal
                        && full.method == ProofMethod::ElementaryIdentity
                        && full.usage.rewrite_steps > 0,
                    full.diagnostic);
        // Zero-step budget: the identity is unreachable, and the tier says
        // so — no claim of a completed normalization (RB-05).
        EqualityOptions o{};
        o.limits.max_rewrite_steps = 0;
        o.limits.max_search_states = 0;
        auto r = test::run("abs(x)", "x", ctx, o);
        test::check("6A max_rewrite_steps=0: abs(x) vs x (x>0) → Unknown(ResourceLimit)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::ResourceLimit
                        && r.usage.budget_stop
                        && r.usage.rewrite_steps == 0,
                    r.diagnostic);
    }
    {
        EqualityOptions o{};
        o.limits.max_search_states = 0;
        auto r = test::run("sqrt(x)", "sqrt(x)+1", {}, o);
        test::check("6A max_search_states=0: sqrt grid refused → Unknown(ResourceLimit)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::ResourceLimit
                        && r.usage.budget_stop,
                    r.diagnostic);
    }

    // Determinism (RB-01) and request locality (RB-21 lite) of the counters.
    {
        // log(x) vs log(x)+1 with a one-candidate budget: the first grid
        // point (x=0) is outside the domain, so the single admission is
        // spent and no witness can be found — Unknown(ResourceLimit),
        // identical on every run.
        EqualityOptions o{};
        o.limits.max_search_states = 1;  // exactly one candidate per request
        auto r1 = test::run("log(x)", "log(x)+1", {}, o);
        auto r2 = test::run("log(x)", "log(x)+1", {}, o);
        test::check("6A tiny shared budget is deterministic (RB-01)",
                    r1.status == r2.status && r1.reason == r2.reason
                        && r1.usage.witness_candidates == r2.usage.witness_candidates
                        && r1.usage.witness_candidates <= 1,
                    "c1=" + std::to_string(r1.usage.witness_candidates)
                        + " c2=" + std::to_string(r2.usage.witness_candidates)
                        + " " + r1.diagnostic);
        test::check("6A tiny shared budget stays Unknown(ResourceLimit)",
                    r1.status == EqualityStatus::Unknown
                        && r1.reason == UnknownReason::ResourceLimit,
                    r1.diagnostic);
    }
    {
        auto r1 = test::run("x/x", "1");
        auto r2 = test::run("x/x", "1");
        test::check("6A usage is request-local (no counter leak, RB-21)",
                    r1.usage.witness_candidates == r2.usage.witness_candidates
                        && r1.usage.witness_candidates >= 1,
                    "c1=" + std::to_string(r1.usage.witness_candidates)
                        + " c2=" + std::to_string(r2.usage.witness_candidates));
    }

    // to_string covers every reason name.
    test::check("6A to_string(UnknownReason) names the codes",
                std::string(to_string(UnknownReason::ResourceLimit)) == "ResourceLimit"
                    && std::string(to_string(UnknownReason::EmptyDomain)) == "EmptyDomain"
                    && std::string(to_string(UnknownReason::ArithmeticLimit))
                           == "ArithmeticLimit"
                    && std::string(to_string(UnknownReason::None)) == "None");
}

}  // namespace eq_tests
