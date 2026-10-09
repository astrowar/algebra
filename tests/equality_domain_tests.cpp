// Equality tests — Domain analysis section (Phase 2): original-domain
// guards, verified domain witnesses, context implications, and the
// guard_implied_by_context helper.
#include "equality_framework.hpp"

#include <iostream>

namespace eq_tests {

auto run_domain() -> void {
    using namespace algebra;

    std::cout << "\nDomain analysis (Phase 2):\n";

    // CT-09: the cancellation hole at x=1 is a SameDomain disproof.
    {
        auto r = test::run("(x^2-1)/(x-1)", "x+1");
        test::check("CT-09 (x^2-1)/(x-1) vs x+1 → NotEqual (DomainWitness)",
                    r.status == EqualityStatus::NotEqual && r.method == ProofMethod::DomainWitness,
                    test::print_witness(&r.counterexample));
        test::check("CT-09 witness is x = 1",
                    r.counterexample && r.counterexample->at("x") == Rational{1},
                    test::print_witness(&r.counterexample));
        test::check("CT-09 notes which side is undefined",
                    !r.domain_note.empty() && r.domain_note.find("left undefined") != std::string::npos,
                    r.domain_note);
    }

    // CT-12: x/x vs 1 — the left is undefined at x=0.
    {
        auto r = test::run("x/x", "1");
        test::check("CT-12 x/x vs 1 → NotEqual, witness x = 0",
                    r.status == EqualityStatus::NotEqual && r.counterexample
                        && r.counterexample->at("x") == Rational{0},
                    test::print_witness(&r.counterexample));
    }

    // PL-08: the SameDomain witness x=0 is NOT a common-domain value
    // witness; with the rational tier the CommonDomain query is Equal
    // (RF-02 — conditions carry the original guard).
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect_method("PL-08 x/x vs 1, CommonDomain → Equal (Rational; RF-02)",
                                 ProofMethod::Rational, "x/x", "1", {}, common);
    }

    // CT-19 / log canary: log(x*y) is defined at x=y=-1, log(x)+log(y) is not.
    {
        EqualityContext ctx{};
        ctx.functions["log"] = FunctionSemantics{true, ArgDomain::Positive};
        auto r = test::run("log(x*y)", "log(x)+log(y)", ctx);
        test::check("CT-19 log(x*y) vs log(x)+log(y) → NotEqual",
                    r.status == EqualityStatus::NotEqual && r.method == ProofMethod::DomainWitness,
                    test::print_witness(&r.counterexample));
        // Any all-negative witness disproves it; assert the property, not the
        // specific grid point the search happens to find first.
        test::check("CT-19 witness has x < 0 and y < 0",
                    r.counterexample && r.counterexample->at("x") < Rational{0}
                        && r.counterexample->at("y") < Rational{0},
                    test::print_witness(&r.counterexample));
    }

    // CT-10: common-domain equality now has its value proof in the rational
    // tier — Equal (Rational), checked as RF-01 in the Phase 4 section.
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect_method("CT-10 (x^2-1)/(x-1) vs x+1, CommonDomain → Equal (RF-01)",
                                 ProofMethod::Rational, "(x^2-1)/(x-1)", "x+1", {}, common);
    }

    // CT-11: the context assumption x != 1 removes the hole; the rational
    // tier decides both queries (RF-07; the value witness must respect
    // the universe — x=1 is excluded).
    {
        EqualityContext ctx{};
        ctx.assumptions.emplace_back(GuardKind::NonZero, parse("x-1"));
        test::expect_method("CT-11 (x^2-1)/(x-1) vs x+1, x!=1 in context → Equal (RF-07)",
                                 ProofMethod::Rational, "(x^2-1)/(x-1)", "x+1", ctx);
        // 1/(x-1) vs 1: the witness must avoid x=1 (universe filter).
        auto r = test::run("1/(x-1)", "1", ctx);
        test::check("CT-11 1/(x-1) vs 1, x!=1 in context → NotEqual (Rational value witness)",
                    r.status == EqualityStatus::NotEqual && r.method == ProofMethod::Rational,
                    test::print_witness(&r.counterexample));
        test::check("CT-11 witness respects the assumption (x != 1)",
                    r.counterexample && r.counterexample->at("x") != Rational{1},
                    test::print_witness(&r.counterexample));
    }

    // CT-13: x nonzero in context; the rational tier now proves the value
    // identity (RF-03 — the guard is implied by the context constraint).
    {
        EqualityContext ctx{};
        ctx.symbols["x"] = {Constraint::NonZero};
        test::expect_method("CT-13 x/x vs 1, x!=0 in context → Equal (RF-03)",
                                 ProofMethod::Rational, "x/x", "1", ctx);
        // x=0 is excluded from the universe: no domain witness, no NotEqual.
        test::check("CT-13 never NotEqual under x!=0",
                    test::run("x/x", "1", ctx).status != EqualityStatus::NotEqual);
    }

    // CT-20: identical sqrt trees remain Equal (structural), sqrt registered.
    {
        EqualityContext ctx{};
        ctx.functions["sqrt"] = FunctionSemantics{true, ArgDomain::NonNegative};
        test::expect_method("CT-20 sqrt(x) vs sqrt(x) → Structural",
                                 ProofMethod::Structural, "sqrt(x)", "sqrt(x)", ctx);
    }

    // Identical guard sets ⇒ SameDomain Equal even with domain restrictions.
    {
        EqualityContext ctx{};
        ctx.functions["sqrt"] = FunctionSemantics{true, ArgDomain::NonNegative};
        test::expect("sqrt(x)+1 vs 1+sqrt(x) (identical guards) → Equal",
                          EqualityStatus::Equal, "sqrt(x)+1", "1+sqrt(x)", ctx);
    }

    // Different variables: 1/x vs 1/y really do differ as partial functions.
    {
        auto r = test::run("1/x", "1/y");
        test::check("1/x vs 1/y → NotEqual, witness x=0 with y != 0",
                    r.status == EqualityStatus::NotEqual && r.counterexample
                        && r.counterexample->at("x") == Rational{0}
                        && r.counterexample->at("y") != Rational{0},
                    test::print_witness(&r.counterexample));
    }

    // Incompleteness (RF-17): the rational tier now proves the VALUE identity
    // (cross product is zero), but NonZero(x^2) ⇔ NonZero(x) is not provable
    // by the guard-implication machinery — SameDomain Equal stays Unknown
    // (labeled dependency on post-Phase 4 domain reasoning).
    {
        auto r = test::run("1/x^2", "x^-2");
        test::check("1/x^2 vs x^-2 → Unknown (value proved; domain equivalence unproven; RF-17)",
                    r.status == EqualityStatus::Unknown, r.diagnostic);
        test::check("RF-17 diagnostic names the unresolved domain obligation",
                    r.diagnostic.find("domain") != std::string::npos, r.diagnostic);
    }

    // Degenerate: 1/0 is undefined everywhere.
    {
        auto r = test::run("1/0", "1");
        test::check("1/0 vs 1 → NotEqual (empty domain)",
                    r.status == EqualityStatus::NotEqual && r.method == ProofMethod::DomainWitness,
                    test::print_witness(&r.counterexample));
    }

    // Witnesses must respect the context universe — and the rational tier
    // finds the next admissible point: x=0 is excluded, x=1 certifies it.
    {
        EqualityContext ctx{};
        ctx.symbols["x"] = {Constraint::Positive};
        auto r = test::run("1/x", "x+1", ctx);
        test::check("1/x vs x+1, x>0 → NotEqual (Rational value witness in the universe)",
                    r.status == EqualityStatus::NotEqual && r.method == ProofMethod::Rational,
                    test::print_witness(&r.counterexample));
        test::check("witness respects the context (x > 0)",
                    r.counterexample && r.counterexample->at("x") > Rational{0},
                    test::print_witness(&r.counterexample));
    }

    // guard_implied_by_context unit checks.
    {
        EqualityContext ctx{};
        ctx.symbols["x"] = {Constraint::Positive};
        DomainGuard nz_x{GuardKind::NonZero, parse("x")};
        DomainGuard nn_x{GuardKind::NonNegative, parse("x")};
        DomainGuard p_x{GuardKind::Positive, parse("x")};
        DomainGuard nz_y{GuardKind::NonZero, parse("y")};
        DomainGuard nz_xm1{GuardKind::NonZero, parse("x-1")};

        test::check("implied: NonZero(x) by Positive(x)", algebra::detail::equality::guard_implied_by_context(nz_x, ctx));
        test::check("implied: NonNegative(x) by Positive(x)", algebra::detail::equality::guard_implied_by_context(nn_x, ctx));

        EqualityContext ctx_nn{};
        ctx_nn.symbols["x"] = {Constraint::NonNegative};
        test::check("not implied: Positive(x) by NonNegative(x)", !algebra::detail::equality::guard_implied_by_context(p_x, ctx_nn));
        test::check("not implied: NonZero(y) by Positive(x)", !algebra::detail::equality::guard_implied_by_context(nz_y, ctx));

        EqualityContext rich = ctx;
        rich.assumptions.push_back(nz_xm1);
        test::check("implied: NonZero(x-1) by matching rich assumption",
                    algebra::detail::equality::guard_implied_by_context(nz_xm1, rich));
    }
}

}  // namespace eq_tests
