// Equality tests — Phase 6D: replayable certificates.
// Every decisive result carries a small versioned certificate; the
// independent checker (verify_certificate / verify_result) re-derives its
// claims from the original query and distinguishes Verified, Rejected, and
// Unsupported. Tampered certificates must be rejected, never verified.
#include "equality_framework.hpp"

#include <iostream>
#include <memory>
#include <string>

namespace eq_tests {

namespace {
using namespace algebra;

// Owns the parsed query sides plus the result it produced.
struct Query {
    std::unique_ptr<Expr> a;
    std::unique_ptr<Expr> b;
    EqualityContext ctx;
    EqualityOptions opts;
    EqualityResult r;

    Query(const char* sa, const char* sb, EqualityContext c = {},
          EqualityOptions o = {})
        : a(parse(sa)), b(parse(sb)), ctx(std::move(c)), opts(o),
          r(check_equality(*a, *b, ctx, opts)) {}
};

auto verified(const Query& q) -> VerificationReport {
    return verify_result(q.r, *q.a, *q.b, q.ctx, q.opts);
}

auto verified(const Certificate& c, const Query& q) -> VerificationReport {
    return verify_certificate(c, *q.a, *q.b, q.ctx, q.opts);
}
}  // namespace

auto run_certificate() -> void {
    using namespace algebra;

    std::cout << "\nPhase 6D — replayable certificates:\n";

    // Certificates exist exactly for decisive results, except in Off mode.
    {
        Query q("x+1", "x+1");
        test::check("6D decisive result carries a certificate", q.r.certificate
                        && q.r.certificate->kind == CertStepKind::Structural);
        Query u("f(x)", "g(x)");
        test::check("6D Unknown carries no certificate", !u.r.certificate);
        EqualityOptions off_opts;
        off_opts.evidence_mode = EvidenceMode::Off;
        Query o("x+y", "y+x", {}, off_opts);
        test::check("6D Off mode carries no certificate", !o.r.certificate);
    }

    // Every checkable kind re-derives: Verified.
    {
        Query q("x+1", "x+1");
        test::check("6D structural certificate verifies", verified(q).status
                        == VerifyStatus::Verified, verified(q).detail);
        Query q2("x+y", "y+x");
        test::check("6D canonical certificate verifies", verified(q2).status
                        == VerifyStatus::Verified, verified(q2).detail);
        Query q3("(x+1)^2", "x^2+2*x+1");
        test::check("6D polynomial certificate verifies", verified(q3).status
                        == VerifyStatus::Verified, verified(q3).detail);
        EqualityContext ctx;
        ctx.assumptions.emplace_back(GuardKind::NonZero, parse("x-1"));
        Query q4("(x^2-1)/(x-1)", "x+1", ctx);
        test::check("6D rational certificate verifies", verified(q4).status
                        == VerifyStatus::Verified, verified(q4).detail);
        Query q5("x/x", "1");
        test::check("6D domain-witness certificate verifies", verified(q5).status
                        == VerifyStatus::Verified, verified(q5).detail);
        Query q6("x^2+1", "x^2+2");
        test::check("6D polynomial value-witness certificate verifies",
                    verified(q6).status == VerifyStatus::Verified,
                    verified(q6).detail);
        Query q7("1/x", "1/x+1");
        test::check("6D rational value-witness certificate verifies",
                    verified(q7).status == VerifyStatus::Verified,
                    verified(q7).detail);
        Query q8("exp(x)", "exp(x)+1");
        test::check("6D elementary value-witness certificate verifies",
                    verified(q8).status == VerifyStatus::Verified,
                    verified(q8).detail);
    }

    // Tampered evidence is Rejected — never Verified.
    {
        Query q1("x^2+1", "x^2+2");
        {
            auto c = std::move(*q1.r.certificate);
            c.witness->at("x") = Rational{5};   // the recorded witness is x=0
            test::check("6D tampered witness point → Rejected",
                        verified(c, q1).status == VerifyStatus::Rejected,
                        verified(c, q1).detail);
        }
        {
            Query q1b("x^2+1", "x^2+2");
            auto c = std::move(*q1b.r.certificate);
            c.left_value = Rational{42};
            test::check("6D tampered recorded value → Rejected",
                        verified(c, q1b).status == VerifyStatus::Rejected,
                        verified(c, q1b).detail);
        }
        Query q2("x/x", "1");
        {
            auto c = std::move(*q2.r.certificate);
            c.witness_side = 1;   // claims the RIGHT side undefined — false
            test::check("6D flipped witness side → Rejected",
                        verified(c, q2).status == VerifyStatus::Rejected,
                        verified(c, q2).detail);
        }
        Query q3("(x+1)^2", "x^2+2*x+1");
        {
            auto c = std::move(*q3.r.certificate);
            c.left_poly->clear();
            test::check("6D tampered coefficient map → Rejected",
                        verified(c, q3).status == VerifyStatus::Rejected,
                        verified(c, q3).detail);
        }
        EqualityContext ctx;
        ctx.assumptions.emplace_back(GuardKind::NonZero, parse("x-1"));
        Query q4("(x^2-1)/(x-1)", "x+1", ctx);
        {
            auto c = std::move(*q4.r.certificate);
            c.left_form->num.clear();
            test::check("6D tampered rational form → Rejected",
                        verified(c, q4).status == VerifyStatus::Rejected,
                        verified(c, q4).detail);
        }
        Query q5("x+y", "y+x");
        {
            auto c = std::move(*q5.r.certificate);
            c.left_canonical = parse("z+5");
            test::check("6D tampered canonical snapshot → Rejected",
                        verified(c, q5).status == VerifyStatus::Rejected,
                        verified(c, q5).detail);
        }
        Query q6("x+1", "x+1");
        {
            auto c = std::move(*q6.r.certificate);
            c.claimed_status = EqualityStatus::NotEqual;
            test::check("6D flipped claim → Rejected",
                        verified(c, q6).status == VerifyStatus::Rejected,
                        verified(c, q6).detail);
        }
        {
            // Cross-query: a certificate for x/x vs 1 checked against 1 vs 2.
            Query q7("x/x", "1");
            auto c = std::move(*q7.r.certificate);
            Query other("1", "2");
            test::check("6D certificate checked against the wrong query → Rejected",
                        verified(c, other).status == VerifyStatus::Rejected,
                        verified(c, other).detail);
        }
        {
            // RB-18: the context is part of the contract. The x/x witness
            // lives at x=0; a context assuming x != 0 rejects it.
            Query q8("x/x", "1");
            auto c = std::move(*q8.r.certificate);
            EqualityContext narrow;
            narrow.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
            Query narrowed("x/x", "1", std::move(narrow));
            test::check("6D certificate re-checked under a narrowing context "
                        "→ Rejected (RB-18)",
                        verified(c, narrowed).status == VerifyStatus::Rejected,
                        verified(c, narrowed).detail);
        }
    }

    // Unsupported: the checker cannot judge — never conflated with Rejected.
    {
        EqualityContext ctx;
        ctx.symbols["x"] = {Constraint::Positive};
        Query q("abs(x)", "x", ctx);
        test::check("6D elementary Equal certificate → Unsupported (honest)",
                    q.r.certificate
                        && q.r.certificate->kind == CertStepKind::ElementaryRewrite
                        && verified(q).status == VerifyStatus::Unsupported,
                    q.r.certificate ? verified(q).detail : std::string("no cert"));
        Query u("f(x)", "g(x)");
        test::check("6D verify_result on an Unknown result → Unsupported",
                    verified(u).status == VerifyStatus::Unsupported);
        {
            Query q2("x+y", "y+x");
            auto c = std::move(*q2.r.certificate);
            c.schema_version = 99;
            test::check("6D unknown schema version → Unsupported",
                        verified(c, q2).status == VerifyStatus::Unsupported,
                        verified(c, q2).detail);
            Query q2b("x+y", "y+x");
            auto c2 = std::move(*q2b.r.certificate);
            c2.math_semantics_version = "ieee-v9";
            test::check("6D unknown semantics version → Unsupported",
                        verified(c2, q2b).status == VerifyStatus::Unsupported,
                        verified(c2, q2b).detail);
        }
    }

    // RB-19: inexact (Real) results never claim certificates.
    {
        Query q1("1 + 3.14", "4.14");
        test::check("6D Real leaf → Unknown, no certificate",
                    q1.r.status == EqualityStatus::Unknown
                        && !q1.r.certificate, q1.r.diagnostic);
        Query q2("x*3.14", "3.14*x");
        test::check("6D Real leaf (commutativity) → Unknown, no certificate",
                    q2.r.status == EqualityStatus::Unknown
                        && !q2.r.certificate, q2.r.diagnostic);
        Query q3("1/2+x", "x+1/2");
        test::check("6D exact rationals → Equal and Verified",
                    q3.r.status == EqualityStatus::Equal
                        && verified(q3).status == VerifyStatus::Verified,
                    verified(q3).detail);
    }

    // Verification is deterministic: identical reports on repeated checks.
    {
        Query q("x^2+1", "x^2+2");
        auto r1 = verified(q);
        auto r2 = verified(q);
        test::check("6D verification is deterministic",
                    r1.status == r2.status && r1.detail == r2.detail);
    }
}

}  // namespace eq_tests
