// Adversarial tests — PS: core proof soundness (spec §4).
// Every E/N must carry independently accepted evidence; every case the
// engine cannot decide must degrade to U, never a fabricated verdict.
#include "equality_adversarial.hpp"

namespace eq_tests {

auto run_adversarial_ps() -> void {
    using namespace adv;

    test::section("Adversarial PS — core proof soundness");

    // PS-01..06: decisive Equals with independently verified certificates.
    {
        Query q("x+y", "y+x");
        test::check("PS-01 x+y vs y+x → E/A",
                    q.r.status == EqualityStatus::Equal && verify_own(q).status
                            == VerifyStatus::Verified,
                    verify_own(q).detail);
        Query q2("(x+y)+z", "z+(y+x)");
        test::check("PS-02 (x+y)+z vs z+(y+x) → E/A",
                    q2.r.status == EqualityStatus::Equal
                        && verify_own(q2).status == VerifyStatus::Verified,
                    verify_own(q2).detail);
        Query q3("(x+1)^2", "x^2+2*x+1");
        test::check("PS-03 (x+1)^2 vs x^2+2x+1 → E/A (polynomial)",
                    q3.r.status == EqualityStatus::Equal
                        && q3.r.method == ProofMethod::Polynomial
                        && verify_own(q3).status == VerifyStatus::Verified,
                    verify_own(q3).detail);
        Query q4("(x+y)*(x-y)", "x^2-y^2");
        test::check("PS-04 (x+y)(x-y) vs x^2-y^2 → E/A",
                    q4.r.status == EqualityStatus::Equal
                        && verify_own(q4).status == VerifyStatus::Verified,
                    verify_own(q4).detail);
        Query q5("x*(y+z)", "x*y+x*z");
        test::check("PS-05 x(y+z) vs xy+xz → E/A",
                    q5.r.status == EqualityStatus::Equal
                        && verify_own(q5).status == VerifyStatus::Verified,
                    verify_own(q5).detail);
        Query q6("1/3+1/6", "1/2");
        test::check("PS-06 1/3+1/6 vs 1/2 → E/A (rational exactness)",
                    q6.r.status == EqualityStatus::Equal
                        && verify_own(q6).status == VerifyStatus::Verified,
                    verify_own(q6).detail);
    }

    // PS-07..09: NotEquals whose witnesses are independently re-evaluated.
    {
        Query q("x^2+1", "x^2+2");
        test::check("PS-07 x^2+1 vs x^2+2 → N/A",
                    q.r.status == EqualityStatus::NotEqual
                        && q.r.counterexample
                        && verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        Query q2("x^2", "x", pos);
        const bool witness_ok = q2.r.counterexample
            && q2.r.counterexample->at(intern_name("x")) > Rational{0}
            && q2.r.counterexample->at(intern_name("x")) != Rational{1};
        test::check("PS-08 x^2 vs x (x>0) → N/A, witness satisfies x>0 and "
                    "avoids x=1",
                    q2.r.status == EqualityStatus::NotEqual && witness_ok
                        && verify_own(q2).status == VerifyStatus::Verified,
                    test::print_witness(&q2.r.counterexample));
        Query q3("x+y", "x+z");
        const auto& w = *q3.r.counterexample;
        test::check("PS-09 x+y vs x+z → N/A, every free variable assigned",
                    q3.r.status == EqualityStatus::NotEqual
                        && w.count(intern_name("x")) && w.count(intern_name("y")) && w.count(intern_name("z"))
                        && verify_own(q3).status == VerifyStatus::Verified,
                    test::print_witness(&q3.r.counterexample));
    }

    // PS-10..13: conservative behavior — U is acceptable, false proofs are not.
    {
        Query q("f(x)", "g(x)");
        test::check("PS-10 f(x) vs g(x) (unregistered) → U",
                    q.r.status == EqualityStatus::Unknown, q.r.diagnostic);
        EqualityOptions tiny;
        tiny.limits.max_ast_nodes = 10;
        tiny.limits.max_rewrite_steps = 1;
        tiny.limits.max_search_states = 1;
        Query q2("x^100000", "x^99999", {}, tiny);
        test::check("PS-11 x^100000 vs x^99999, tiny budget → U, no unsound "
                    "answer",
                    q2.r.status == EqualityStatus::Unknown && !q2.r.certificate,
                    q2.r.diagnostic);
        Query q3("0*(1/x)", "0");
        test::check("PS-12 0*(1/x) vs 0, SameDomain → N (domain hole at x=0)",
                    q3.r.status == EqualityStatus::NotEqual
                        && q3.r.method == ProofMethod::DomainWitness
                        && verify_own(q3).status == VerifyStatus::Verified,
                    q3.r.diagnostic);
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        Query q4("0*(1/x)", "0", {}, cd);
        test::check("PS-13 0*(1/x) vs 0, CommonDomain → E/C or U, never N",
                    q4.r.status != EqualityStatus::NotEqual, q4.r.diagnostic);
    }

    // PS-14..18: original domains survive every policy.
    {
        Query q("x/x", "1");
        test::check("PS-14 x/x vs 1, SameDomain → N/A (x=0)",
                    q.r.status == EqualityStatus::NotEqual
                        && q.r.counterexample && q.r.counterexample->at(intern_name("x")) == Rational{0}
                        && verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        Query q2("x/x", "1", {}, cd);
        test::check("PS-15 x/x vs 1, CommonDomain → E/C (x != 0)",
                    q2.r.status == EqualityStatus::Equal
                        && !q2.r.conditions.empty()
                        && verify_own(q2).status == VerifyStatus::Verified,
                    verify_own(q2).detail);
        Query q3("(x^2-1)/(x-1)", "x+1");
        test::check("PS-16 (x^2-1)/(x-1) vs x+1, SameDomain → N/A (x=1)",
                    q3.r.status == EqualityStatus::NotEqual
                        && q3.r.method == ProofMethod::DomainWitness
                        && q3.r.counterexample && q3.r.counterexample->at(intern_name("x")) == Rational{1}
                        && verify_own(q3).status == VerifyStatus::Verified,
                    verify_own(q3).detail);
        Query q4("(x^2-1)/(x-1)", "x+1", {}, cd);
        test::check("PS-17 same query, CommonDomain → E/C (x != 1)",
                    q4.r.status == EqualityStatus::Equal
                        && !q4.r.conditions.empty()
                        && verify_own(q4).status == VerifyStatus::Verified,
                    verify_own(q4).detail);
        EqualityContext xm1;
        xm1.assumptions.emplace_back(GuardKind::NonZero, parse("x-1"));
        Query q5("(x^2-1)/(x-1)", "x+1", xm1);
        test::check("PS-18 same query, context x != 1, SameDomain → E/A",
                    q5.r.status == EqualityStatus::Equal
                        && q5.r.conditions.empty()
                        && verify_own(q5).status == VerifyStatus::Verified,
                    verify_own(q5).detail);
    }

    // PS-19..22: conditional identities — the engine must not universalize.
    {
        Query q("1/x^2", "x^-2");
        test::check("PS-19 1/x^2 vs x^-2, SameDomain → E (proved) or U, never N",
                    q.r.status != EqualityStatus::NotEqual, q.r.diagnostic);
        Query q2("sqrt(x^2)", "abs(x)");
        test::check("PS-20 sqrt(x^2) vs abs(x) → E (identity established); "
                    "checker stays honest (Unsupported, never Verified)",
                    q2.r.status == EqualityStatus::Equal
                        && verify_own(q2).status == VerifyStatus::Unsupported,
                    verify_own(q2).detail);
        Query q3("sqrt(x^2)", "x");
        test::check("PS-21 sqrt(x^2) vs x, unrestricted → N with verified "
                    "negative witness",
                    q3.r.status == EqualityStatus::NotEqual
                        && q3.r.counterexample
                        && q3.r.counterexample->at(intern_name("x")) < Rational{0}
                        && verify_own(q3).status == VerifyStatus::Verified,
                    verify_own(q3).detail);
        EqualityContext nneg;
        nneg.symbols.set("x", {Constraint::NonNegative});
        Query q4("abs(x)", "x", nneg);
        test::check("PS-22 abs(x) vs x (x>=0) → E with validated sign "
                    "derivation; checker honest (Unsupported)",
                    q4.r.status == EqualityStatus::Equal
                        && q4.r.method == ProofMethod::ElementaryIdentity
                        && verify_own(q4).status == VerifyStatus::Unsupported,
                    verify_own(q4).detail);
    }

    // PS-23..26: rule support boundaries — U where the rule/guard is not
    // established, a witnessed N where the identity is false.
    {
        EqualityContext xy;
        xy.symbols.set("x", {Constraint::Positive});
        xy.symbols.set("y", {Constraint::Positive});
        Query q("log(x*y)", "log(x)+log(y)", xy);
        test::check("PS-23 log(x*y) vs log(x)+log(y) (x>0,y>0) → E or U, "
                    "never N",
                    q.r.status != EqualityStatus::NotEqual, q.r.diagnostic);
        Query q2("log(x*y)", "log(x)+log(y)");
        test::check("PS-24 unrestricted, SameDomain → N (log(x*y) defined where "
                    "each log is not)",
                    q2.r.status == EqualityStatus::NotEqual
                        && q2.r.method == ProofMethod::DomainWitness
                        && verify_own(q2).status == VerifyStatus::Verified,
                    q2.r.diagnostic);
        Query q3("sin(x)^2", "1-cos(x)^2");
        test::check("PS-25 sin(x)^2 vs 1-cos(x)^2 → E (elementary Pythagorean "
                    "identity; read U before the fraction-simplify wave of 2026-10-20 "
                    "closed it in the normalization loop; never a false N",
                    q3.r.status == EqualityStatus::Equal
                        && q3.r.method == ProofMethod::ElementaryIdentity,
                    q3.r.diagnostic);
        Query q4("sin(2*x)*cos(2*x)", "sin(x)/2");
        test::check("PS-26 sin(2x)cos(2x) vs sin(x)/2 → U (no rational "
                    "counterexample), never a false N",
                    q4.r.status == EqualityStatus::Unknown, q4.r.diagnostic);
    }

    // PS-27..28: trig identity closure — the elementary tier's trig rule
    // family (Pythagorean, reciprocal division, double angle, cancellation).
    {
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        Query q("2*tan(x)/(1+tan(x)^2)", "sin(2*x)", {}, cd);
        test::check("PS-27 2*tan(x)/(1+tan(x)^2) vs sin(2x), CommonDomain → E "
                    "(trig identities); conditions carry cos(x) != 0; checker "
                    "stays honest (Unsupported, never Verified)",
                    q.r.status == EqualityStatus::Equal
                        && q.r.method == ProofMethod::ElementaryIdentity
                        && !q.r.conditions.empty()
                        && verify_own(q).status == VerifyStatus::Unsupported,
                    verify_own(q).detail);
        Query q2("2*tan(x)/(1+tan(x)^2)", "sin(2*x)");
        test::check("PS-28 same query, SameDomain → U (domains differ: "
                    "cos(x) holes only on the left), never a false E or N",
                    q2.r.status == EqualityStatus::Unknown
                        && q2.r.reason == UnknownReason::UnprovenDomain,
                    q2.r.diagnostic);
    }
}

}  // namespace eq_tests
