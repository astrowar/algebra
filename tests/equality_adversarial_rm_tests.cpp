// Adversarial tests — RM: per-method regression matrix (spec §11).
// For every proof method: a valid seed re-checks; corrupted evidence is
// Rejected (or honestly Unsupported when the method has no checker); a
// changed context/policy changes the outcome exactly as the claim's
// meaning changes; verification obeys the caller's budget; and replay is
// deterministic.
#include "equality_adversarial.hpp"

namespace eq_tests {

auto run_adversarial_rm() -> void {
    using namespace adv;

    test::section("Adversarial RM — regression matrix per method");

    // ── Structural ─────────────────────────────────────────────────────────
    {
        Query q("x+1", "x+1");
        test::check("RM Structural: seed E/Structural re-verifies",
                    q.r.status == EqualityStatus::Equal
                        && q.r.method == ProofMethod::Structural
                        && verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
        Query q2("x+1", "x+1");
        auto c = take_cert(q2);
        c.claimed_status = EqualityStatus::NotEqual;   // corrupt the claim
        test::check("RM Structural: flipped claim → R",
                    verify_cert(c, q2).status == VerifyStatus::Rejected,
                    verify_cert(c, q2).detail);
        Query q3("x+1", "x+1");
        auto c3 = take_cert(q3);
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        test::check("RM Structural: narrower context x>0 still validates "
                    "(domains remain equivalent) → re-Verified",
                    verify_certificate(c3, *q3.a, *q3.b, pos, q3.opts).status
                            == VerifyStatus::Verified,
                    verify_certificate(c3, *q3.a, *q3.b, pos, q3.opts).detail);
    }
    // ── Canonical ──────────────────────────────────────────────────────────
    {
        Query q("x*1", "x");
        test::check("RM Canonical: seed E/Canonical re-verifies",
                    q.r.status == EqualityStatus::Equal
                        && q.r.method == ProofMethod::Canonical
                        && verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
        Query q2("x*1", "x");
        auto c = take_cert(q2);
        c.left_canonical = parse("z+5");   // corrupt the recorded form
        test::check("RM Canonical: recorded form replaced → R",
                    verify_cert(c, q2).status == VerifyStatus::Rejected,
                    verify_cert(c, q2).detail);
        Query q3("x*1", "x");
        auto c3 = take_cert(q3);
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        test::check("RM Canonical: narrower context still validates → "
                    "re-Verified",
                    verify_certificate(c3, *q3.a, *q3.b, pos, q3.opts).status
                            == VerifyStatus::Verified,
                    verify_certificate(c3, *q3.a, *q3.b, pos, q3.opts).detail);
    }
    // ── Polynomial ─────────────────────────────────────────────────────────
    {
        Query q("(x+1)^2", "x^2+2*x+1");
        test::check("RM Polynomial: seed E/Polynomial re-verifies",
                    q.r.status == EqualityStatus::Equal
                        && q.r.method == ProofMethod::Polynomial
                        && verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
        Query q2("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q2);
        c.left_poly->at(Monomial{{make_var("x").id(), 2}}) = Rational{2};  // corrupt a coeff
        test::check("RM Polynomial: coefficient 1 → 2 → R",
                    verify_cert(c, q2).status == VerifyStatus::Rejected,
                    verify_cert(c, q2).detail);
        Query q3("(x+1)^2", "x^2+2*x+1");
        auto c3 = take_cert(q3);
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        test::check("RM Polynomial: narrower context still validates → "
                    "re-Verified",
                    verify_certificate(c3, *q3.a, *q3.b, pos, q3.opts).status
                            == VerifyStatus::Verified,
                    verify_certificate(c3, *q3.a, *q3.b, pos, q3.opts).detail);
        Query q4("(x+1)^2", "x^2+2*x+1");
        auto c4 = take_cert(q4);
        EqualityOptions tight;
        tight.limits.max_poly_degree = 1;
        test::check("RM Polynomial: verification under degree budget 1 → R "
                    "(the re-derivation obeys the budget)",
                    verify_certificate(c4, *q4.a, *q4.b, q4.ctx, tight).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c4, *q4.a, *q4.b, q4.ctx, tight).detail);
    }
    // ── Rational ───────────────────────────────────────────────────────────
    {
        EqualityContext nz;
        nz.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
        Query q("x/x", "1", nz);
        test::check("RM Rational: seed E/Rational re-verifies",
                    q.r.status == EqualityStatus::Equal
                        && q.r.method == ProofMethod::Rational
                        && verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
        Query q2("x/x", "1", nz);
        auto c = take_cert(q2);
        c.left_form->num.at(Monomial{{make_var("x").id(), 1}}) = Rational{-1};  // sign flip
        test::check("RM Rational: numerator sign flip → R",
                    verify_cert(c, q2).status == VerifyStatus::Rejected,
                    verify_cert(c, q2).detail);
        Query q3("x/x", "1", nz);
        auto c3 = take_cert(q3);
        EqualityContext nz2;
        nz2.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
        test::check("RM Rational: same binding re-stated (fresh context "
                    "object) → re-Verified",
                    verify_certificate(c3, *q3.a, *q3.b, nz2, q3.opts).status
                            == VerifyStatus::Verified,
                    verify_certificate(c3, *q3.a, *q3.b, nz2, q3.opts).detail);
        Query q4("x/x", "1", nz);
        auto c4 = take_cert(q4);
        EqualityOptions tight;
        tight.limits.max_poly_degree = 0;   // degree-1 forms cannot re-derive
        test::check("RM Rational: verification under degree budget 0 → R",
                    verify_certificate(c4, *q4.a, *q4.b, q4.ctx, tight).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c4, *q4.a, *q4.b, q4.ctx, tight).detail);
    }
    // ── ElementaryIdentity (no independent checker: honest Unsupported) ────
    {
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        Query q("abs(x)", "x", pos);
        test::check("RM Elementary: seed E/ElementaryIdentity, checker "
                    "honestly Unsupported (never Verified)",
                    q.r.status == EqualityStatus::Equal
                        && q.r.method == ProofMethod::ElementaryIdentity
                        && verify_own(q).status == VerifyStatus::Unsupported,
                    verify_own(q).detail);
        Query q2("abs(x)", "x", pos);
        auto c = take_cert(q2);
        c.rewrite_log.push_back("e -> e [forged identity step]");
        test::check("RM Elementary: tampered rewrite log → still "
                    "Unsupported (never Verified)",
                    verify_cert(c, q2).status == VerifyStatus::Unsupported,
                    verify_cert(c, q2).detail);
        Query q3("abs(x)", "x", pos);
        auto c3 = take_cert(q3);
        test::check("RM Elementary: context dropped → Unsupported (the "
                    "side is no longer provable; the checker cannot judge)",
                    verify_certificate(c3, *q3.a, *q3.b, {}, q3.opts).status
                            == VerifyStatus::Unsupported,
                    verify_certificate(c3, *q3.a, *q3.b, {}, q3.opts).detail);
    }
    // ── DomainWitness ──────────────────────────────────────────────────────
    {
        Query q("(x^2-1)/(x-1)", "x+1");
        test::check("RM DomainWitness: seed N/DomainWitness re-verifies",
                    q.r.status == EqualityStatus::NotEqual
                        && q.r.method == ProofMethod::DomainWitness
                        && verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
        Query q2("(x^2-1)/(x-1)", "x+1");
        auto c = take_cert(q2);
        c.witness_side = 1 - c.witness_side;   // corrupt: the other side
        test::check("RM DomainWitness: flipped witness side → R (that side "
                    "is the DEFINED one)",
                    verify_cert(c, q2).status == VerifyStatus::Rejected,
                    verify_cert(c, q2).detail);
        Query q3("(x^2-1)/(x-1)", "x+1");
        auto c3 = take_cert(q3);
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        test::check("RM DomainWitness: CommonDomain policy → R (a domain "
                    "mismatch is not a disproof there)",
                    verify_certificate(c3, *q3.a, *q3.b, q3.ctx, cd).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c3, *q3.a, *q3.b, q3.ctx, cd).detail);
    }
    // ── Deterministic replay: two verification passes, byte-identical ──────
    {
        const auto replay = [](const Query& q) {
            auto r1 = verify_own(q);
            auto r2 = verify_own(q);
            return r1.status == r2.status && r1.detail == r2.detail;
        };
        Query ps("(x+1)^2", "x^2+2*x+1");       // polynomial
        EqualityContext nz;
        nz.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
        Query rs("x/x", "1", nz);               // rational
        Query ds("(x^2-1)/(x-1)", "x+1");       // domain witness
        test::check("RM Replay: two verification passes give identical "
                    "status and detail (polynomial / rational / domain)",
                    replay(ps) && replay(rs) && replay(ds));
    }
}

}  // namespace eq_tests
