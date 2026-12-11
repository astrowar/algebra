// Equality tests — Polynomial tier section (Phase 3): exact coefficient
// maps, verified value witnesses, tier bounding, graceful degradation.
#include "equality_framework.hpp"

#include <iostream>

namespace eq_tests {

auto run_polynomial() -> void {
    using namespace algebra;
    using ProofTier = algebra::ProofTier;

    test::section("Polynomial tier (Phase 3)");

    // Equal: distinct syntactic forms, identical exact coefficient maps.
    test::expect_method("EQ-05 x*x vs x^2", ProofMethod::Polynomial, "x*x", "x^2");
    test::expect_method("EQ-06 (x+1)^2 vs x^2+2*x+1", ProofMethod::Polynomial,
                             "(x+1)^2", "x^2+2*x+1");
    test::expect_method("EQ-07 (x+y)*(x-y) vs x^2-y^2", ProofMethod::Polynomial,
                             "(x+y)*(x-y)", "x^2-y^2");
    test::expect_method("EQ-08 2*x+3*x vs 5*x", ProofMethod::Polynomial,
                             "2*x+3*x", "5*x");
    test::expect_method("EQ-27 x*(y+z) vs x*y+x*z", ProofMethod::Polynomial,
                             "x*(y+z)", "x*y+x*z");
    test::expect_method("EQ-28 x^0 vs 1 (0^0 := 1 convention)", ProofMethod::Polynomial,
                             "x^0", "1");
    test::expect_method("like terms: x+x vs 2*x", ProofMethod::Polynomial,
                             "x+x", "2*x");
    test::expect_method("Div by constant: 1/2*x vs x*1/2",
                                  ProofMethod::Polynomial, "1/2*x", "x*1/2");
    test::expect_method("PL-11 1/3+1/6 vs 1/2 (exact rational values)",
                                  ProofMethod::Polynomial, "1/3+1/6", "1/2");
    // Real leaves gate the exact tiers (IEEE-754 policy): 2.5*x vs 5/2*x
    // is Unknown — a Real constant is a machine value, not 5/2.
    {
        auto r = test::run("2.5*x", "5/2*x");
        test::check("Real gate: 2.5*x vs 5/2*x → Unknown (Real leaf)",
                    r.status == EqualityStatus::Unknown && !r.diagnostic.empty(),
                    r.diagnostic);
    }

    // NotEqual: distinct maps, certified by a verified value witness.
    {
        auto r = test::run("x^2+1", "x^2+2");
        test::check("EQ-09 x^2+1 vs x^2+2 → NotEqual (Polynomial)",
                    r.status == EqualityStatus::NotEqual && r.method == ProofMethod::Polynomial,
                    test::print_witness(&r.counterexample));
        test::check("EQ-09 carries a witness valuation", r.counterexample.has_value(),
                    test::print_witness(&r.counterexample));
    }
    {
        auto r = test::run("x^2", "x");
        test::check("EQ-10 x^2 vs x → NotEqual (Polynomial)",
                    r.status == EqualityStatus::NotEqual && r.method == ProofMethod::Polynomial,
                    test::print_witness(&r.counterexample));
        test::check("EQ-10 witness is not a root of the difference (x^2 - x)",
                    r.counterexample
                        && r.counterexample->at(intern_name("x")) != Rational{0}
                        && r.counterexample->at(intern_name("x")) != Rational{1},
                    test::print_witness(&r.counterexample));
    }
    test::expect("distinct free variables: x+y vs x+z → NotEqual",
                      EqualityStatus::NotEqual, "x+y", "x+z");
    test::expect("multivariate: x^2*y vs x*y^2 → NotEqual",
                      EqualityStatus::NotEqual, "x^2*y", "x*y^2");
    {
        EqualityContext ctx{};
        ctx.symbols.set("x", {Constraint::Positive});
        auto r = test::run("x^2", "x", ctx);
        test::check("EQ-10 under x>0: witness respects the context (x > 0)",
                    r.status == EqualityStatus::NotEqual && r.counterexample
                        && r.counterexample->at(intern_name("x")) > Rational{0},
                    test::print_witness(&r.counterexample));
    }

    // Tier is an upper bound (PL-02): disabling it turns proofs into Unknown,
    // never into an incorrect result.
    {
        EqualityOptions canonical_only{.max_tier = ProofTier::Canonical};
        test::expect("PL-02 EQ-09 at Canonical tier → Unknown",
                          EqualityStatus::Unknown, "x^2+1", "x^2+2", {}, canonical_only);
        test::expect("PL-02 EQ-10 at Canonical tier → Unknown",
                          EqualityStatus::Unknown, "x^2", "x", {}, canonical_only);
        test::expect("PL-02 EQ-05 at Canonical tier → Unknown",
                          EqualityStatus::Unknown, "x*x", "x^2", {}, canonical_only);
    }

    // Graceful degradation: out-of-range exact arithmetic → Unknown, never a
    // false disproof.
    test::expect("huge degree: x^100000 vs x^99999 → Unknown",
                      EqualityStatus::Unknown, "x^100000", "x^99999");
    test::expect("coefficient overflow: x^2*10^18*10^18 vs 0 → Unknown",
                          EqualityStatus::Unknown,
                          "x^2*1000000000000000000*1000000000000000000", "0");
}

}  // namespace eq_tests
