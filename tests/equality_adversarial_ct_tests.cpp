// Adversarial tests — TAM: certificate tampering (spec §5).
// Every mutated certificate must be Rejected (or, for the evidence kinds
// without an independent checker, Unsupported — never Verified). The
// verifier checks the evidence and the caller-supplied binding, never a
// displayed string or the certificate's own claims.
#include "equality_adversarial.hpp"

namespace eq_tests {

auto run_adversarial_ct() -> void {
    using namespace adv;

    test::section("Adversarial TAM — certificate tampering");

    // Seed: PS-03 polynomial Equal.
    {
        Query q("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q);
        c.claimed_status = EqualityStatus::NotEqual;   // TAM-01: flip claim
        test::check("TAM-01 Equal claim → NotEqual, evidence unchanged → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // Seed: PS-07 value-witness NotEqual.
    {
        Query q("x^2+1", "x^2+2");
        auto c = take_cert(q);
        c.claimed_status = EqualityStatus::Equal;      // TAM-02: flip claim
        test::check("TAM-02 NotEqual claim → Equal → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // TAM-03/04: the query itself is the binding — a different root expression
    // is a different claim.
    {
        Query q("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q);
        auto a2 = parse("(x+1)^2+5");
        test::check("TAM-03 changed left root expression → R",
                    verify_certificate(c, *a2, *q.b, q.ctx, q.opts).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *a2, *q.b, q.ctx, q.opts).detail);
        Query q2("(x+1)^2", "x^2+2*x+1");
        auto c2 = take_cert(q2);
        auto b2 = parse("x^2+2*x+2");
        test::check("TAM-04 changed right root expression → R",
                    verify_certificate(c2, *q2.a, *b2, q2.ctx, q2.opts).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c2, *q2.a, *b2, q2.ctx, q2.opts).detail);
    }
    // TAM-05/06: policy is part of the contract.
    {
        Query q("(x^2-1)/(x-1)", "x+1");   // N via domain witness x=1
        auto c = take_cert(q);
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        test::check("TAM-05 domain-witness N under CommonDomain policy → R "
                    "(a domain mismatch is not a disproof there)",
                    verify_certificate(c, *q.a, *q.b, q.ctx, cd).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *q.a, *q.b, q.ctx, cd).detail);
        Query q2("(x^2-1)/(x-1)", "x+1");
        auto c2 = take_cert(q2);
        EqualityContext narrow;
        narrow.assumptions.emplace_back(GuardKind::NonZero, parse("x-1"));
        test::check("TAM-06 certificate re-checked under a narrowing context "
                    "→ R (witness violates the context)",
                    verify_certificate(c2, *q2.a, *q2.b, narrow, q2.opts).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c2, *q2.a, *q2.b, narrow, q2.opts).detail);
    }
    // TAM-07: context x>0 dropped — the conditional rule's certificate must
    // not validate unrestricted.
    {
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        Query q("abs(x)", "x", pos);
        auto c = take_cert(q);
        auto rep = verify_certificate(c, *q.a, *q.b, {}, q.opts);
        test::check("TAM-07 cert under x>0 replayed unrestricted → not "
                    "Verified (honest: Unsupported)",
                    rep.status != VerifyStatus::Verified, rep.detail);
    }
    // TAM-08: the function registry is part of the binding.
    {
        Query q("log(x*y)", "log(x)+log(y)");   // N via domain witness
        FunctionRegistry reg = default_function_registry();
        reg["log"] = {true, ArgDomain::Any, false};
        EqualityContext c2;
        c2.functions = reg;
        auto c = take_cert(q);
        test::check("TAM-08 registry log: Positive → Any → R (witness no "
                    "longer separates the domains)",
                    verify_certificate(c, *q.a, *q.b, c2, q.opts).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *q.a, *q.b, c2, q.opts).detail);
    }
    // TAM-09: exact arithmetic is part of the contract.
    {
        EqualityContext ieee;
        ieee.arithmetic = ArithmeticSemantics::IEEE754;
        Query q("x+y", "y+x", ieee);
        test::check("TAM-09a IEEE query produces no exact certificate",
                    q.r.status == EqualityStatus::Unknown
                        && !q.r.certificate,
                    q.r.diagnostic);
        Query q2("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q2);
        auto rep = verify_certificate(c, *q2.a, *q2.b, ieee, q2.opts);
        test::check("TAM-09b exact cert under IEEE context is fully "
                    "re-verified (evidence re-derived), never blindly accepted",
                    rep.status == VerifyStatus::Verified, rep.detail);
    }
    // TAM-10..12: polynomial coefficient map.
    {
        Query q("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q);
        c.left_poly->at(Monomial{{make_var("x").id(), 1}}) = Rational{3};   // TAM-10: 2 → 3
        test::check("TAM-10 coefficient 2 → 3 → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    {
        Query q("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q);
        c.left_poly->erase(Monomial{{make_var("x").id(), 1}});              // TAM-11: drop a monomial
        test::check("TAM-11 drop one monomial entry → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    {
        Query q("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q);
        c.left_poly->emplace(Monomial{{make_var("x").id(), 3}}, Rational{1});  // TAM-12: extra monomial
        test::check("TAM-12 insert an extra monomial → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // TAM-13..15: rational form. Seed: PS-15 x/x vs 1, CommonDomain (E).
    {
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        Query q("x/x", "1", {}, cd);
        auto c = take_cert(q);
        c.left_form->num.at(Monomial{{make_var("x").id(), 1}}) = Rational{-1};  // TAM-13: flip sign
        test::check("TAM-13 flip rational numerator sign → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    {
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        Query q("x/x", "1", {}, cd);
        auto c = take_cert(q);
        c.left_form->den.clear();                  // TAM-14: zero denominator
        test::check("TAM-14 rational denominator → 0 → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    {
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        Query q("(2*x)/x", "2", {}, cd);   // left form num=2x, den=x
        auto c = take_cert(q);
        std::swap(c.left_form->num, c.left_form->den);  // TAM-15: swap num/den
        test::check("TAM-15 swap numerator and denominator → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // TAM-16: deleting a domain guard from the original expression.
    {
        Query q("(x^2-1)/(x-1)", "x+1");   // N: left undefined at x=1
        auto c = take_cert(q);
        auto a2 = parse("x+1");   // same shape, no restriction at x=1
        test::check("TAM-16 guard deleted from the original → R",
                    verify_certificate(c, *a2, *q.b, q.ctx, q.opts).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *a2, *q.b, q.ctx, q.opts).detail);
    }
    // TAM-17: a domain witness where both originals are defined.
    {
        Query q("x/x", "1");   // witness x=0, left undefined
        auto c = take_cert(q);
        auto a2 = parse("x+1");
        auto b2 = parse("x+2");
        test::check("TAM-17 both sides defined at the witness → R",
                    verify_certificate(c, *a2, *b2, q.ctx, q.opts).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *a2, *b2, q.ctx, q.opts).detail);
    }
    // TAM-18: a value witness outside the common domain.
    {
        Query q("1/x", "1/x+1");   // valid witness x=1
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{0};   // both sides undefined at 0
        test::check("TAM-18 value witness outside the common domain → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // TAM-19: a valuation violating the context. Seed: PS-08 (x>0, witness x=2).
    {
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        Query q("x^2", "x", pos);
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{-1};
        test::check("TAM-19 witness violates x>0 → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // TAM-20: a witness where both sides evaluate equally.
    {
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        Query q("x^2", "x", pos);
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{1};
        c.left_value = Rational{1};
        c.right_value = Rational{1};
        test::check("TAM-20 both sides equal at the witness → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // TAM-21..27: rewrite-step mutations on an elementary certificate. The
    // engine has no independent checker for rewrite arguments, so the
    // honest state is Unsupported — a mutated log is NEVER Verified.
    {
        auto seed = [&]() {
            EqualityContext pos;
            pos.symbols.set("x", {Constraint::Positive});
            Query q("abs(x)", "x", pos);
            return take_cert(q);
        };
        {
            auto c = seed();
            c.rewrite_log[0] = "abs(x) -> -x [side: x <= 0 proved]";  // TAM-21
            EqualityContext pos;
            pos.symbols.set("x", {Constraint::Positive});
            test::check("TAM-21 corrupted rewrite step → not Verified",
                        verify_certificate(c, *parse("abs(x)"), *parse("x"),
                                           pos, EqualityOptions{})
                            .status != VerifyStatus::Verified);
        }
        {
            auto c = seed();
            c.rewrite_log.push_back("exp(x) -> x [invented rule]");   // TAM-22
            EqualityContext pos;
            pos.symbols.set("x", {Constraint::Positive});
            test::check("TAM-22 unrecognized rule identifier → not Verified",
                        verify_certificate(c, *parse("abs(x)"), *parse("x"), pos,
                                           EqualityOptions{})
                            .status != VerifyStatus::Verified);
        }
        {
            auto c = seed();
            c.rewrite_log[0] = "abs(y) -> y [side: y >= 0 proved]";   // TAM-23
            EqualityContext pos;
            pos.symbols.set("x", {Constraint::Positive});
            test::check("TAM-23 mismatched metavariable binding → not Verified",
                        verify_certificate(c, *parse("abs(x)"), *parse("x"), pos,
                                           EqualityOptions{})
                            .status != VerifyStatus::Verified);
        }
        {
            auto c = seed();
            c.rewrite_log[0] = "abs(x) -> x";   // TAM-24: guard justification omitted
            EqualityContext pos;
            pos.symbols.set("x", {Constraint::Positive});
            test::check("TAM-24 omitted guard justification → not Verified",
                        verify_certificate(c, *parse("abs(x)"), *parse("x"), pos,
                                           EqualityOptions{})
                            .status != VerifyStatus::Verified);
        }
        {
            auto c = seed();
            if (c.rewrite_log.size() > 1)
                std::swap(c.rewrite_log[0], c.rewrite_log[1]);        // TAM-25
            EqualityContext pos;
            pos.symbols.set("x", {Constraint::Positive});
            test::check("TAM-25 reordered steps → not Verified",
                        verify_certificate(c, *parse("abs(x)"), *parse("x"), pos,
                                           EqualityOptions{})
                            .status != VerifyStatus::Verified);
        }
        {
            auto c = seed();
            c.rewrite_log.clear();   // TAM-26: required step deleted
            EqualityContext pos;
            pos.symbols.set("x", {Constraint::Positive});
            test::check("TAM-26 deleted required step → not Verified",
                        verify_certificate(c, *parse("abs(x)"), *parse("x"), pos,
                                           EqualityOptions{})
                            .status != VerifyStatus::Verified);
        }
        {
            auto c = seed();
            c.rewrite_log.push_back("cos(x)^2+sin(x)^2 -> 1 [appended lie]");  // TAM-27
            EqualityContext pos;
            pos.symbols.set("x", {Constraint::Positive});
            test::check("TAM-27 false step appended after a correct proof → not "
                        "Verified",
                        verify_certificate(c, *parse("abs(x)"), *parse("x"), pos,
                                           EqualityOptions{})
                            .status != VerifyStatus::Verified);
        }
    }
    // TAM-28: the method tag must agree with the evidence kind.
    {
        Query q("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q);
        c.claimed_method = ProofMethod::Structural;
        test::check("TAM-28 method tag Polynomial → Structural → R",
                    verify_cert(c, q).status == VerifyStatus::Rejected,
                    verify_cert(c, q).detail);
    }
    // TAM-29/30: N/A — Phase 6 has no serialization layer; certificates are
    // in-memory and cannot be byte-truncated or key-duplicated.
    test::check("TAM-29/30 N/A — no certificate serialization exists in "
                "Phase 6 (in-memory only)",
                true);
    // TAM-31: unknown versions are UNJUDGEABLE — the design's honest state is
    // Unsupported (never Rejected-guessed, never Verified).
    {
        Query q("x+y", "y+x");
        auto c = take_cert(q);
        c.schema_version = 99;
        test::check("TAM-31 unsupported schema version → not Verified "
                    "(Unsupported: the checker cannot judge an unknown format)",
                    verify_cert(c, q).status == VerifyStatus::Unsupported,
                    verify_cert(c, q).detail);
    }
    // TAM-32: same printed shape, different content. A content-bound
    // (polynomial) certificate cannot validate a different expression that
    // merely looks the same. (A pure-structural certificate only attests
    // "these two presented trees are structurally equal", which the checker
    // re-verifies on whatever pair is presented — sound by construction.)
    {
        Query q("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q);
        auto a2 = parse("z^2+2*z+1");
        auto b2 = parse("z^2+2*z+1");
        test::check("TAM-32 poly cert replayed against a different same-shape "
                    "expression → R",
                    verify_certificate(c, *a2, *b2, q.ctx, q.opts).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *a2, *b2, q.ctx, q.opts).detail);
    }
}

}  // namespace eq_tests
