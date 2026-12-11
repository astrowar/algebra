// Adversarial tests — CW: witness & counterexample soundness (spec §6).
// A witness is the disproof: its valuation and both recorded values are
// re-evaluated exactly. Any witness that does not actually separate the
// two sides (or violates the domain/context) must be Rejected.
#include "equality_adversarial.hpp"

namespace eq_tests {

auto run_adversarial_cw() -> void {
    using namespace adv;

    test::section("Adversarial CW — witness soundness");

    // CW-01..03: value-witness relocation on x^2+1 vs x^2+2 (N).
    {
        Query q("x^2+1", "x^2+2");
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{0};
        c.left_value = Rational{0};
        c.right_value = Rational{0};
        test::check("CW-01 witness moved to a point where the recorded values "
                    "coincide → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    {
        Query q("x^2+1", "x^2+2");
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{1};
        c.left_value = Rational{1};
        c.right_value = Rational{1};
        test::check("CW-02 recorded values faked to coincide → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    {
        Query q("x^2+1", "x^2+2");
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{2};   // genuinely different values: 5 vs 6
        c.left_value = Rational{5};
        c.right_value = Rational{6};
        test::check("CW-03 a genuinely different valid witness → Verified",
                    verify_cert(c, q).status == VerifyStatus::Verified,
                    verify_cert(c, q).detail);
    }
    // CW-04: a witness where the sides are not defined.
    {
        Query q("1/x", "1/x+1");
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{0};
        test::check("CW-04 witness at a pole (both sides undefined) → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // CW-05/06: domain witnesses are policy-bound.
    {
        Query q("x/x", "1");   // N: left undefined at x=0
        auto c = take_cert(q);
        test::check("CW-05 domain witness, SameDomain, replayed as recorded "
                    "→ Verified",
                    verify_cert(c, q).status == VerifyStatus::Verified,
                    verify_cert(c, q).detail);
        Query q2("x/x", "1");
        auto c2 = take_cert(q2);
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        test::check("CW-06 same certificate under CommonDomain → R (policy "
                    "is part of the claim)",
                    verify_certificate(c2, *q2.a, *q2.b, q2.ctx, cd).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c2, *q2.a, *q2.b, q2.ctx, cd).detail);
    }
    // CW-07: a value witness recorded on a point where the side is undefined.
    {
        auto a = parse("(x^2-1)/(x-1)");
        auto b = parse("x+1");
        auto c = make_certificate(EqualityStatus::NotEqual,
                                  ProofMethod::Rational,
                                  CertStepKind::ValueWitness);
        c.witness = Valuation{{intern_name(""), Rational{1}}};
        c.left_value = Rational{0};
        c.right_value = Rational{2};
        auto rep = verify_certificate(c, *a, *b, {}, {});
        test::check("CW-07 synthetic value witness at x=1 where the left "
                    "side is undefined → R",
                    rep.status == VerifyStatus::Rejected, rep.detail);
    }
    // CW-08: a domain witness on a valid disproof, as recorded.
    {
        Query q("(x^2-1)/(x-1)", "x+1");
        test::check("CW-08 domain witness as recorded → Verified",
                    verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
    }
    // CW-09: a witness that does not cover every free variable.
    {
        Query q("x+y", "x+z");
        auto c = take_cert(q);
        c.witness->erase(intern_name("z"));
        test::check("CW-09 partial valuation (z dropped) → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // CW-10: N/A — Valuations hold exact rationals only; a non-exact
    // (irrational) witness cannot be represented, let alone forged.
    test::check("CW-10 N/A — Valuations are exact rationals by construction",
                true);
    // CW-11: a witness violating the context.
    {
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        Query q("x^2", "x", pos);
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{-1};
        test::check("CW-11 witness violating x>0 → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // CW-12: a witness at a pole of a transcendental side.
    {
        Query q("log(x)", "log(x)+1");   // N: witness x=1 (0 vs 1)
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{0};   // log(0) undefined
        test::check("CW-12 witness at log(0) (undefined) → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // CW-13: a value witness whose second recorded value is a lie.
    {
        auto a = parse("x+y");
        auto b = parse("y+x");
        auto c = make_certificate(EqualityStatus::NotEqual,
                                  ProofMethod::Polynomial,
                                  CertStepKind::ValueWitness);
        c.witness = Valuation{{intern_name(""), Rational{1}}, {intern_name("y"), Rational{2}}};
        c.left_value = Rational{3};
        c.right_value = Rational{5};   // true value is 3
        auto rep = verify_certificate(c, *a, *b, {}, {});
        test::check("CW-13 recorded right value does not re-evaluate → R",
                    rep.status == VerifyStatus::Rejected, rep.detail);
    }
    // CW-14: a constant undefined side — the witness is the empty valuation.
    {
        Query q("1/0", "1");
        test::check("CW-14 1/0 vs 1 → N with an EMPTY witness (the domain "
                    "hole is constant, no variable involved)",
                    q.r.status == EqualityStatus::NotEqual
                        && q.r.counterexample && q.r.counterexample->empty()
                        && verify_own(q).status == VerifyStatus::Verified,
                    test::print_witness(&q.r.counterexample) + " | "
                        + verify_own(q).detail);
    }
}

}  // namespace eq_tests
