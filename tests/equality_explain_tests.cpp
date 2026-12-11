// Equality tests — Phase 6B: minimal method-specific explanations
// (acceptance tests PT-01..PT-12 + the explain() renderer).
#include "equality_framework.hpp"

#include <iostream>
#include <string>

namespace eq_tests {

namespace {
[[nodiscard]] auto contains(const std::string& hay, const std::string& needle)
    -> bool {
    return hay.find(needle) != std::string::npos;
}
}  // namespace

auto run_explain() -> void {
    using namespace algebra;

    test::section("Phase 6B — explanations (PT-01..PT-12)");

    // PT-01: structural identity is explained as structural identity.
    {
        auto r = test::run("x+1", "x+1");
        test::check("PT-01 x+1 vs x+1 → Equal(Structural), structural explanation",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Structural
                        && contains(r.explanation.summary, "structurally")
                        && r.explanation.left_domain == "total"
                        && r.explanation.right_domain == "total"
                        && !r.counterexample
                        && !r.explanation.left_at_witness
                        && !r.explanation.right_at_witness,
                    explain(r));
    }

    // PT-02/PT-03: AC decisions are explained as canonical, not polynomial.
    {
        auto r = test::run("x+y", "y+x");
        test::check("PT-02 x+y vs y+x → Equal(Canonical), canonical explanation",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Canonical
                        && contains(r.explanation.summary, "canonical"),
                    explain(r));
    }
    {
        auto r = test::run("(x+y)+z", "z+x+y");
        test::check("PT-03 (x+y)+z vs z+x+y → Equal(Canonical), no polynomial claim",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Canonical
                        && !contains(r.explanation.summary, "polynomial"),
                    explain(r));
    }

    // PT-04/PT-05: polynomial decisions report the coefficient identity.
    {
        auto r = test::run("(x+1)^2", "x^2+2*x+1");
        test::check("PT-04 (x+1)^2 vs x^2+2x+1 → Equal(Polynomial), polynomial identity",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Polynomial
                        && contains(r.explanation.summary, "polynomial")
                        && r.explanation.left_domain == "total"
                        && r.explanation.right_domain == "total",
                    explain(r));
    }
    {
        auto r = test::run("(x+y)*(x-y)", "x^2-y^2");
        test::check("PT-05 (x+y)(x-y) vs x^2-y^2 → Equal(Polynomial), multivariate identity",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Polynomial
                        && contains(r.explanation.summary, "polynomial"),
                    explain(r));
    }

    // PT-06/PT-07: NotEqual keeps the exact witness evaluations.
    {
        auto r = test::run("x^2+1", "x^2+2");
        test::check("PT-06 x^2+1 vs x^2+2 → NotEqual with exact witness values",
                    r.status == EqualityStatus::NotEqual
                        && r.method == ProofMethod::Polynomial
                        && r.counterexample
                        && r.explanation.left_at_witness
                        && r.explanation.right_at_witness
                        && *r.explanation.right_at_witness - *r.explanation.left_at_witness
                               == Rational{1},
                    explain(r));
    }
    {
        auto r = test::run("x^2", "x");
        const auto ok = [&] {
            if (!r.counterexample || !r.explanation.left_at_witness
                || !r.explanation.right_at_witness)
                return false;
            const auto w = r.counterexample->at(intern_name("x"));
            return w != Rational{0} && w != Rational{1}
                && *r.explanation.left_at_witness == w * w
                && *r.explanation.right_at_witness == w;
        };
        test::check("PT-07 x^2 vs x → NotEqual, witness not 0 or 1, values x^2 vs x",
                    r.status == EqualityStatus::NotEqual
                        && r.method == ProofMethod::Polynomial
                        && ok(),
                    explain(r));
    }

    // PT-08/PT-11: domain witnesses record undefined vs defined exactly.
    {
        auto r = test::run("(x^2-1)/(x-1)", "x+1");
        test::check("PT-08 (x^2-1)/(x-1) vs x+1, SameDomain → NotEqual, "
                    "left undefined at x=1, right = 2",
                    r.status == EqualityStatus::NotEqual
                        && r.method == ProofMethod::DomainWitness
                        && r.counterexample && r.counterexample->at(intern_name("x")) == Rational{1}
                        && !r.explanation.left_at_witness
                        && r.explanation.right_at_witness
                        && *r.explanation.right_at_witness == Rational{2}
                        && contains(r.explanation.left_domain, "x - 1 !=0")
                        && r.explanation.right_domain == "total",
                    explain(r));
    }
    {
        auto r = test::run("x/x", "1");
        test::check("PT-11 x/x vs 1, SameDomain → NotEqual, left undefined at x=0",
                    r.status == EqualityStatus::NotEqual
                        && r.method == ProofMethod::DomainWitness
                        && r.counterexample && r.counterexample->at(intern_name("x")) == Rational{0}
                        && !r.explanation.left_at_witness
                        && r.explanation.right_at_witness
                        && *r.explanation.right_at_witness == Rational{1}
                        && contains(r.explanation.left_domain, "x !=0"),
                    explain(r));
    }

    // PT-09/PT-10/PT-12: Equal under the rational tier carries the
    // cross-product summary and the policy-specific domain facts.
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        auto r = test::run("(x^2-1)/(x-1)", "x+1", {}, common);
        test::check("PT-09 (x^2-1)/(x-1) vs x+1, CommonDomain → Equal(Rational), "
                    "condition x-1 != 0",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Rational
                        && contains(r.explanation.summary, "cross product")
                        && r.conditions.size() == 1,
                    explain(r));
    }
    {
        EqualityContext ctx{};
        ctx.assumptions.push_back(
            DomainGuard{GuardKind::NonZero, algebra::parse("x-1")});
        auto r = test::run("(x^2-1)/(x-1)", "x+1", ctx);
        test::check("PT-10 (x^2-1)/(x-1) vs x+1, x!=1 assumed → Equal(Rational), "
                    "guard discharged by the context",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Rational
                        && r.conditions.empty()
                        && contains(r.explanation.summary, "domains are equivalent"),
                    explain(r));
    }
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        auto r = test::run("x/x", "1", {}, common);
        test::check("PT-12 x/x vs 1, CommonDomain → Equal(Rational), identity on x!=0",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Rational
                        && contains(r.explanation.summary, "cross product")
                        && r.conditions.size() == 1,
                    explain(r));
    }

    // The renderer: verdict, policy, domains, exact witness values, conditions.
    {
        auto r = test::run("x/x", "1");
        const auto s = explain(r);
        test::check("6B explain() renders verdict, method, and policy",
                    contains(s, "NotEqual (DomainWitness)")
                        && contains(s, "policy: SameDomain"),
                    s);
        test::check("6B explain() renders domains and exact witness values",
                    contains(s, "left domain:") && contains(s, "right domain:")
                        && contains(s, "at x=0")
                        && contains(s, "left undefined")
                        && contains(s, "right 1"),
                    s);
    }
    {
        auto r = test::run("(x+1)^2", "x^2+2*x+1");
        const auto s = explain(r);
        test::check("6B explain() renders the polynomial verdict",
                    contains(s, "Equal (Polynomial)")
                        && contains(s, "total degree 2"),
                    s);
    }
    {
        // Unknown results explain themselves by their final diagnostic; the
        // renderer is pure (second call is identical).
        auto r = test::run("f(x)", "g(x)");
        const auto s1 = explain(r);
        const auto s2 = explain(r);
        test::check("6B explain() on Unknown carries the reason and is deterministic",
                    contains(s1, "Unknown (UnprovenDomain)") && s1 == s2
                        && r.explanation.summary == r.diagnostic,
                    s1);
    }
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        auto r = test::run("(x^2-1)/(x-1)", "x+1", {}, common);
        const auto s = explain(r);
        test::check("6B explain() renders the carried conditions",
                    r.status == EqualityStatus::Equal
                        && contains(s, "conditions: x - 1 !=0"),
                    s);
    }
}

}  // namespace eq_tests
