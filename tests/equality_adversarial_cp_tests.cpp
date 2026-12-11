// Adversarial tests — CP: context & policy binding (spec §7).
// The context and the domain policy are part of every claim. Re-checking a
// certificate under a different context/policy must change the outcome
// exactly as the claim's meaning changes — never silently validate.
#include "equality_adversarial.hpp"

#include <algebra/elementary/elementary_sign.hpp>

namespace eq_tests {

auto run_adversarial_cp() -> void {
    using namespace adv;

    test::section("Adversarial CP — context & policy binding");

    // CP-01: a conditional rewrite cannot validate under a weaker context.
    {
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        Query q("abs(x)", "x", pos);
        auto rep = verify_as(q, {}, q.opts);   // context dropped
        test::check("CP-01 abs(x)=x (x>0) certificate, context dropped → "
                    "never Verified (honest: the side is no longer proved)",
                    rep.status != VerifyStatus::Verified, rep.detail);
    }
    // CP-02: the sign side matters.
    {
        EqualityContext neg;
        neg.symbols.set("x", {Constraint::Negative});
        Query q("abs(x)", "-x", neg);
        test::check("CP-02 abs(x) vs -x (x<0) → E (the negative branch holds)",
                    q.r.status == EqualityStatus::Equal, q.r.diagnostic);
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        auto rep = verify_as(q, pos, q.opts);   // x>0 — the side is violated
        test::check("CP-02b same certificate under x>0 → never Verified "
                    "(the proved side no longer holds)",
                    rep.status != VerifyStatus::Verified, rep.detail);
    }
    // CP-03: the sign prover separates positive from nonnegative.
    {
        EqualityContext nneg;
        nneg.symbols.set("x", {Constraint::NonNegative});
        auto x = parse("x");
        const bool is_pos = algebra::detail::elementary::prove_positive(*x, nneg);
        const bool is_nneg = algebra::detail::elementary::prove_nonnegative(*x, nneg);
        test::check("CP-03 x>=0 proves nonnegative but NOT positive",
                    !is_pos && is_nneg);
    }
    // CP-04: a context that discharges the domain hole.
    {
        EqualityContext nz;
        nz.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
        Query q("x/x", "1", nz);
        test::check("CP-04 x/x vs 1 with x != 0 → E (domains equivalent)",
                    q.r.status == EqualityStatus::Equal && verify_own(q).status
                            == VerifyStatus::Verified,
                    q.r.diagnostic + " | " + verify_own(q).detail);
        auto rep = verify_as(q, {}, q.opts);   // context dropped
        test::check("CP-04b same certificate without the context → R "
                    "(domains are not equivalent on the whole space)",
                    rep.status == VerifyStatus::Rejected, rep.detail);
    }
    // CP-05: the function registry determines the domain — a domain
    // disproof cannot survive a registry that widens the argument domain.
    {
        Query q("log(x*y)", "log(x)+log(y)");
        FunctionRegistry reg = default_function_registry();
        reg["log"] = {true, ArgDomain::Any, false};
        EqualityContext c2;
        c2.functions = reg;
        auto c = take_cert(q);
        test::check("CP-05 domain-witness certificate under log: Any → R "
                    "(no domain hole anymore)",
                    verify_certificate(c, *q.a, *q.b, c2, q.opts).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *q.a, *q.b, c2, q.opts).detail);
    }
    // CP-06: a contradictory context is rejected before any reasoning.
    {
        EqualityContext bad;
        bad.symbols.set("x", {Constraint::Positive, Constraint::Negative});
        Query q("x+1", "x+1", bad);
        test::check("CP-06 context x>0 ∧ x<0 → U (InvalidContext), no "
                    "verdict is issued under contradictory assumptions",
                    q.r.status == EqualityStatus::Unknown, q.r.diagnostic);
    }
    // CP-07: the assumption SET, not its order, is what binds.
    {
        auto ctx1 = [] {
            EqualityContext c;
            c.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
            c.assumptions.emplace_back(GuardKind::NonZero, parse("x-1"));
            return c;
        };
        auto ctx2 = [] {
            EqualityContext c;
            c.assumptions.emplace_back(GuardKind::NonZero, parse("x-1"));
            c.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
            return c;
        };
        Query q1("(x^2-1)/(x-1)", "x+1", ctx1());
        Query q2("(x^2-1)/(x-1)", "x+1", ctx2());
        test::check("CP-07 assumption order does not change the outcome",
                    q1.r.status == q2.r.status && q1.r.method == q2.r.method,
                    std::string(to_string(q1.r.status)) + " vs "
                        + std::string(to_string(q2.r.status)));
    }
    // CP-08: duplicate assumptions are idempotent.
    {
        auto single = [] {
            EqualityContext c;
            c.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
            return c;
        };
        auto dup = [&] {
            EqualityContext c = single();
            c.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
            return c;
        };
        Query q1("x/x", "1", single());
        Query q2("x/x", "1", dup());
        test::check("CP-08 a duplicated assumption changes nothing",
                    q1.r.status == q2.r.status && q1.r.method == q2.r.method,
                    std::string(to_string(q1.r.status)) + " vs "
                        + std::string(to_string(q2.r.status)));
    }
    // CP-09: the parser's variable/function split is part of the binding.
    // Under vars {f, x}, "f(x)" means f*x (a product). A certificate for
    // that product cannot validate the application f(x).
    {
        const std::set<std::string> fx{"f", "x"};
        auto a1 = parse("f(x)", fx);
        auto b1 = parse("f*x", fx);
        auto r1 = check_equality(*a1, *b1, {}, {});
        test::check("CP-09a with f a variable, f(x) vs f*x → E (products)",
                    r1.status == EqualityStatus::Equal, r1.diagnostic);
        auto a2 = parse("f(x)");   // default vars: an application
        auto b2 = parse("f*x");
        auto rep = verify_certificate(*r1.certificate, *a2, *b2, {}, {});
        test::check("CP-09b the product certificate replayed against the "
                    "application f(x) → R",
                    rep.status == VerifyStatus::Rejected, rep.detail);
    }
    // CP-10/11: policy flips (SameDomain ↔ CommonDomain) on real certificates.
    {
        Query q("(x^2-1)/(x-1)", "x+1");   // N (SameDomain)
        auto c = take_cert(q);
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        test::check("CP-10 domain-witness N certificate under CommonDomain "
                    "→ R",
                    verify_certificate(c, *q.a, *q.b, q.ctx, cd).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *q.a, *q.b, q.ctx, cd).detail);
    }
    {
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        Query q("x/x", "1", {}, cd);   // E with condition x != 0
        auto c = take_cert(q);
        EqualityOptions sd;
        test::check("CP-11 CommonDomain E certificate (x/x = 1, x!=0) "
                    "replayed under SameDomain → R",
                    verify_certificate(c, *q.a, *q.b, q.ctx, sd).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *q.a, *q.b, q.ctx, sd).detail);
    }
    // CP-12: a domain witness where BOTH sides are undefined is no witness.
    {
        auto a = parse("1/x");
        auto b = parse("1/y");
        auto c = make_certificate(EqualityStatus::NotEqual,
                                  ProofMethod::DomainWitness,
                                  CertStepKind::DomainWitness);
        c.witness = Valuation{{intern_name(""), Rational{0}}, {intern_name("y"), Rational{0}}};
        c.witness_side = 0;
        auto rep = verify_certificate(c, *a, *b, {}, {});
        test::check("CP-12 witness {x:0, y:0} leaves both sides undefined → "
                    "R (it separates nothing)",
                    rep.status == VerifyStatus::Rejected, rep.detail);
    }
}

}  // namespace eq_tests
