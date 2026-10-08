// Equality tests — Rational tier section (Phase 4): exact (num, den)
// extraction, cross-product identity proofs, verified value witnesses,
// domain obligations, and resource limits.
#include "equality_framework.hpp"

#include <iostream>

namespace eq_tests {

auto run_rational() -> void {
    using namespace algebra;

    std::cout << "\nRational tier (Phase 4):\n";

    // RF-01 (status also checked as CT-10): value identity + verified
    // nonempty common domain; conditions carry the ORIGINAL guard x-1 != 0 —
    // the cancellation hole survives extraction (§3.3).
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        auto r = test::run<int>("(x^2-1)/(x-1)", "x+1", {}, common);
        test::check("RF-01 (x^2-1)/(x-1) vs x+1, CommonDomain → Equal (Rational)",
                    r.status == EqualityStatus::Equal && r.method == ProofMethod::Rational,
                    r.diagnostic);
        test::check("RF-01 conditions carry the original guard x-1 != 0",
                    r.conditions.size() == 1
                        && r.conditions[0].arg->print() == "x - 1"
                        && r.conditions[0].kind == GuardKind::NonZero,
                    "conditions: " + std::to_string(r.conditions.size()));
    }

    // RF-02 (status also checked as PL-08): conditions carry x != 0.
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        auto r = test::run<int>("x/x", "1", {}, common);
        test::check("RF-02 x/x vs 1, CommonDomain → Equal (Rational)",
                    r.status == EqualityStatus::Equal && r.method == ProofMethod::Rational,
                    r.diagnostic);
        test::check("RF-02 conditions carry x != 0",
                    r.conditions.size() == 1
                        && r.conditions[0].arg->print() == "x"
                        && r.conditions[0].kind == GuardKind::NonZero,
                    "conditions: " + std::to_string(r.conditions.size()));
    }

    // RF-03 (status also checked as CT-13): the guard is implied by the
    // context constraint, so SameDomain equivalence is discharged.
    {
        EqualityContext ctx{};
        ctx.symbols["x"] = {Constraint::NonZero};
        test::expect_method<int>("RF-03 x/x vs 1, x!=0 → Equal (Rational)",
                                 ProofMethod::Rational, "x/x", "1", ctx);
    }

    // RF-04 — LABELED DEPENDENCY: the values agree (cross product is zero),
    // but the guard sets {x!=0, y!=0} and {x*y!=0} are not provably
    // equivalent by the current guard-implication machinery (post-Phase 4
    // domain reasoning, spec §13). Soundness keeps Unknown (RP-08).
    {
        auto r = test::run<int>("1/x+1/y", "(x+y)/(x*y)");
        test::check("RF-04 1/x+1/y vs (x+y)/(x*y) → Unknown (domain equivalence unproven)",
                    r.status == EqualityStatus::Unknown, r.diagnostic);
        test::check("RF-04 diagnostic explains the unresolved domain obligation (RP-08)",
                    r.diagnostic.find("domain") != std::string::npos, r.diagnostic);
    }

    // RF-05: identical guard sets (both x != 0) → SameDomain Equal.
    test::expect_method<int>("RF-05 (x+1)/x vs 1+1/x → Equal (Rational)",
                             ProofMethod::Rational, "(x+1)/x", "1+1/x");

    // RF-06: the nested fraction flattens to x/1 — value identity with the
    // original guards (x != 0 and 1/x != 0) as conditions.
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect_method<int>("RF-06 1/(1/x) vs x, CommonDomain → Equal (Rational)",
                                 ProofMethod::Rational, "1/(1/x)", "x", {}, common);
    }

    // RF-07 (status also checked as CT-11): the assumption removes the hole.
    {
        EqualityContext ctx{};
        ctx.assumptions.emplace_back(GuardKind::NonZero, parse<Rational>("x-1"));
        test::expect_method<int>("RF-07 (x^2-1)/(x-1) vs x+1, x!=1 → Equal (Rational)",
                                 ProofMethod::Rational, "(x^2-1)/(x-1)", "x+1", ctx);
    }

    // RF-08/09/12: SameDomain domain witnesses (already checked as
    // CT-09/CT-12 and the 1/x vs 1/y test above) — the disproofs keep the
    // DomainWitness method and are NOT relabeled Rational (RP-05).

    // RF-10: (x/x)*0 carries the x != 0 exclusion even though its value is
    // zero wherever defined — SameDomain NotEqual at x=0.
    {
        auto r = test::run<int>("(x/x)*0", "0");
        test::check("RF-10 (x/x)*0 vs 0 → NotEqual (DomainWitness, x=0)",
                    r.status == EqualityStatus::NotEqual
                        && r.method == ProofMethod::DomainWitness
                        && r.counterexample && r.counterexample->at("x") == Rational{0},
                    test::print_witness(&r.counterexample));
    }

    // RF-11: 1/(1/x) is undefined at x=0 (both original guards fail there).
    {
        auto r = test::run<int>("1/(1/x)", "x");
        test::check("RF-11 1/(1/x) vs x → NotEqual (DomainWitness, x=0)",
                    r.status == EqualityStatus::NotEqual
                        && r.method == ProofMethod::DomainWitness
                        && r.counterexample && r.counterexample->at("x") == Rational{0},
                    test::print_witness(&r.counterexample));
    }

    // RF-13: distinct rational forms, value witness in the common domain.
    {
        auto r = test::run<int>("1/x", "2/x");
        test::check("RF-13 1/x vs 2/x → NotEqual (Rational value witness)",
                    r.status == EqualityStatus::NotEqual
                        && r.method == ProofMethod::Rational,
                    test::print_witness(&r.counterexample));
        test::check("RF-13 witness is in the common domain (x != 0)",
                    r.counterexample && r.counterexample->at("x") != Rational{0},
                    test::print_witness(&r.counterexample));
    }

    // RF-14: CommonDomain skips the (nonexistent) domain witness; Δ = x² ≠ 0
    // is disproved only at a verified point.
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        auto r = test::run<int>("(x+1)/x", "1/x", {}, common);
        test::check("RF-14 (x+1)/x vs 1/x, CommonDomain → NotEqual (Rational)",
                    r.status == EqualityStatus::NotEqual
                        && r.method == ProofMethod::Rational,
                    test::print_witness(&r.counterexample));
        test::check("RF-14 witness is in the common domain (x != 0)",
                    r.counterexample && r.counterexample->at("x") != Rational{0},
                    test::print_witness(&r.counterexample));
    }

    // RF-15: x > 0 implies the x != 0 guard → SameDomain Equal.
    {
        EqualityContext ctx{};
        ctx.symbols["x"] = {Constraint::Positive};
        test::expect_method<int>("RF-15 x/x vs 1, x>0 → Equal (Rational)",
                                 ProofMethod::Rational, "x/x", "1", ctx);
    }

    // RF-16 — LABELED DEPENDENCY: the assumption x = 1 is inexpressible in
    // the closed constraint set (no equality constraint; guards are
    // !=0 / >=0 / >0 only). With the default context the query is decisive
    // (domain witness at x=0); under an expressible x=1 it would be Equal.
    test::expect<int>("RF-16 1/x vs 1 (default ctx; x=1 inexpressible) → NotEqual",
                      EqualityStatus::NotEqual, "1/x", "1");

    // RF-18: unregistered f is outside the rational grammar → Unknown.
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect<int>("RF-18 f(x)/f(x) vs 1, f unregistered → Unknown",
                          EqualityStatus::Unknown, "f(x)/f(x)", "1", {}, common);
    }

    // RF-19: Phase 4 gap, closed in Phase 5 — sqrt(x)/sqrt(x) simplifies to 1
    // on the common domain (guard x ≥ 0), so the elementary tier proves Equal.
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect_method<int>("RF-19 sqrt(x)/sqrt(x) vs 1 → Equal (ElementaryIdentity, Phase 5)",
                                 ProofMethod::ElementaryIdentity, "sqrt(x)/sqrt(x)", "1", {}, common);
    }

    // RF-20: the degree bound stops extraction before unbounded work.
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect<int>("RF-20 x^100000/x vs x^99999 → Unknown (degree bound)",
                          EqualityStatus::Unknown, "x^100000/x", "x^99999", {}, common);
    }
}

}  // namespace eq_tests
