// Equality tests — policy sections: tier boundary (honest Unknowns),
// Phase 4 policy checks (RP), context consistency (PL-04), other numeric
// types, and the equals() convenience wrapper.
#include "equality_framework.hpp"

#include <iostream>

namespace eq_tests {

// Tier boundary: where a query legitimately stops short of a decision.
auto run_tier_boundary() -> void {
    using namespace algebra;

    test::section("Tier boundary (honest Unknown)");
    test::expect("EQ-24 f(x) vs g(x) — uninterpreted, distinct",
                      EqualityStatus::Unknown, "f(x)", "g(x)");
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        // CommonDomain skips the domain witness (x=0), so the query reaches
        // the rational tier: Δ = 1 − x ≠ 0, and the stage-1 point x=0 is
        // rejected by the denominator exclusion — the grid retry certifies
        // the value witness (RF-13 pattern).
        auto r = test::run("1/x", "1", {}, common);
        test::check("1/x vs 1, CommonDomain → NotEqual (Rational value witness)",
                    r.status == EqualityStatus::NotEqual && r.method == ProofMethod::Rational,
                    test::print_witness(&r.counterexample));
        test::check("1/x vs 1 witness respects the denominator exclusion (x != 0)",
                    r.counterexample && r.counterexample->at(intern_name("x")) != Rational{0},
                    test::print_witness(&r.counterexample));
    }
    test::expect("functions: x*sqrt(x) vs x^(3/2) → Unknown (Phase 5 — function semantics)",
                      EqualityStatus::Unknown, "x*sqrt(x)", "x^(3/2)");

    // Domain policies: Phase 2 decides SameDomain via domain witness (CT-09
    // = RF-08: the disproof stays a DomainWitness, never relabeled Rational);
    // CommonDomain is decided by the rational value tier (Phase 4 = RF-01).
    {
        EqualityOptions same{};                          // SameDomain (default)
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect("(x^2-1)/(x-1) vs x+1 — SameDomain → NotEqual (CT-09 / RF-08)",
                          EqualityStatus::NotEqual, "(x^2-1)/(x-1)", "x+1", {}, same);
        test::expect_method("(x^2-1)/(x-1) vs x+1 — CommonDomain → Equal (RF-01)",
                                 ProofMethod::Rational, "(x^2-1)/(x-1)", "x+1", {}, common);
    }

    // StructuralOnly tier: canonical reordering refused.
    {
        EqualityOptions structural_only{.max_tier = ProofTier::StructuralOnly};
        test::expect("StructuralOnly: x+y vs y+x → Unknown",
                          EqualityStatus::Unknown, "x+y", "y+x", {}, structural_only);
    }
}

// Phase 4 policy checks (RP-01..08).
auto run_policy_rp() -> void {
    using namespace algebra;

    test::section("Phase 4 policy checks (RP)");

    // RP-01 / RP-02: max_tier stays an upper bound — the value identity of
    // RF-01 requires the Rational tier; stopping at Polynomial is Unknown.
    {
        EqualityOptions poly_only{.domain_policy = DomainPolicy::CommonDomain,
                                  .max_tier = ProofTier::Polynomial};
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect("RP-01 RF-01 at Polynomial tier → Unknown",
                          EqualityStatus::Unknown, "(x^2-1)/(x-1)", "x+1", {}, poly_only);
        test::expect_method("RP-02 RF-01 at Rational tier → Equal (Rational)",
                                 ProofMethod::Rational, "(x^2-1)/(x-1)", "x+1", {}, common);
    }

    // RP-03: the exact-arithmetic gate covers the rational tier.
    {
        EqualityContext ieee;
        ieee.arithmetic = ArithmeticSemantics::IEEE754;
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect("RP-03 RF-01 under IEEE754 → Unknown",
                          EqualityStatus::Unknown, "(x^2-1)/(x-1)", "x+1", ieee, common);
    }

    // RP-04: an inconsistent context is rejected before any proof.
    {
        EqualityContext pos_neg{};
        pos_neg.symbols.set("x", {Constraint::Positive, Constraint::Negative});
        test::expect("RP-04 RF-01 under contradictory context → Unknown",
                          EqualityStatus::Unknown, "(x^2-1)/(x-1)", "x+1", pos_neg);
    }

    // RP-05: the RF-08 domain witness identifies the undefined side
    // (checked in the CT-09 block: method DomainWitness, "left undefined").

    // RP-06: re-running RF-01 is deterministic (status, method, context id).
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        auto r1 = check_equality(*parse("(x^2-1)/(x-1)"),
                                 *parse("x+1"), EqualityContext{}, common);
        auto r2 = check_equality(*parse("(x^2-1)/(x-1)"),
                                 *parse("x+1"), EqualityContext{}, common);
        test::check("RP-06 re-run gives same status+method+context id",
                    r1.status == r2.status && r1.method == r2.method
                        && r1.context_id == r2.context_id);
    }

    // RP-07: coefficient overflow degrades to Unknown, never a false proof.
    // (Rational: the 1e18 literals fit int64, so the overflow is in the
    // exact map arithmetic, not the parser. CommonDomain skips the domain
    // witness so the query reaches the tier.)
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        test::expect("RP-07 coefficient overflow in rational form → Unknown",
                               EqualityStatus::Unknown,
                               "x^2*1000000000000000000*1000000000000000000/x", "0", {}, common);
    }

    // RP-08: covered by the RF-04 diagnostic check above.
}

// Context consistency (PL-04) + validate() unit checks.
auto run_context_consistency() -> void {
    using namespace algebra;

    test::section("Context consistency (PL-04)");
    {
        EqualityContext pos_neg{};
        pos_neg.symbols.set("x", {Constraint::Positive, Constraint::Negative});
        test::expect("x: Positive∧Negative → rejected",
                          EqualityStatus::Unknown, "x+y", "y+x", pos_neg);

        EqualityContext nn_neg{};
        nn_neg.symbols.set("x", {Constraint::NonNegative, Constraint::Negative});
        test::expect("x: NonNegative∧Negative → rejected",
                          EqualityStatus::Unknown, "x+y", "y+x", nn_neg);

        EqualityContext nz_zero{};
        nz_zero.symbols.set("x", {Constraint::NonZero, Constraint::Zero});
        test::expect("x: NonZero∧Zero → rejected",
                          EqualityStatus::Unknown, "x+y", "y+x", nz_zero);

        // Inconsistency wins even over structural identity.
        test::expect("inconsistent ctx beats structural identity",
                          EqualityStatus::Unknown, "x+1", "x+1", pos_neg);

        // Redundant (implied) constraints are consistent, not contradictory.
        EqualityContext redundant{};
        redundant.symbols.set("x", {Constraint::Positive, Constraint::NonNegative,
                                  Constraint::NonZero});
        test::expect("Positive∧NonNegative∧NonZero is consistent",
                          EqualityStatus::Equal, "x+y", "y+x", redundant);
    }

    // validate() unit checks.
    {
        test::check("validate: empty context consistent", EqualityContext{}.validate().empty());

        EqualityContext bad{};
        bad.symbols.set("x", {Constraint::Positive, Constraint::Negative});
        auto msg = bad.validate();
        test::check("validate: names the offending symbol",
                    !msg.empty() && msg.find("x") != std::string::npos, msg);

        // context_id: deterministic and sensitive to assumptions.
        EqualityContext c1{};
        EqualityContext c2 = c1;
        test::check("context_id: deterministic", c1.id() == c2.id());
        c2.symbols.set("x", {Constraint::Positive});
        test::check("context_id: changes with assumptions", c1.id() != c2.id());
    }
}

// Other numeric kinds: Rational leaves stay exact; Real leaves gate the
// exact tiers (IEEE-754 policy).
auto run_other_numeric() -> void {
    using namespace algebra;

    test::section("Other numeric kinds");
    test::expect("Rational AC: (1/2)*x vs x*(1/2)", EqualityStatus::Equal,
                           "(1/2)*x", "x*(1/2)");
    test::expect("Real AC (Exact) → Unknown (Real leaves gated off)",
                           EqualityStatus::Unknown, "2.5*x", "x*2.5");
    {
        EqualityContext ieee;
        ieee.arithmetic = ArithmeticSemantics::IEEE754;
        test::expect("Real AC (IEEE754) → Unknown", EqualityStatus::Unknown,
                           "2.5*x", "x*2.5", ieee);
    }
}

// equals() convenience wrapper.
auto run_equals_wrapper() -> void {
    using namespace algebra;

    test::section("equals() wrapper");
    {
        auto ea = parse("x+y");
        auto eb = parse("y+x");
        auto r = equals(*ea, *eb);
        test::check("equals: default context gives Canonical Equal",
                    r.status == EqualityStatus::Equal && r.method == ProofMethod::Canonical);
    }
}

}  // namespace eq_tests
