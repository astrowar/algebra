// Adversarial tests — NS: numerical soundness (spec §8).
// Exact arithmetic is a contract: overflow, rounding, and IEEE semantics
// must degrade to U, never to a plausible-looking verdict.
#include "equality_adversarial.hpp"

namespace eq_tests {

auto run_adversarial_ns() -> void {
    using namespace adv;

    test::section("Adversarial NS — numerical soundness");

    // NS-01: IEEE754 gates the whole query.
    {
        EqualityContext ieee;
        ieee.arithmetic = ArithmeticSemantics::IEEE754;
        Query q("(1e100 + -1e100) + 1", "1e100 + (-1e100 + 1)", ieee);
        test::check("NS-01 IEEE: non-associative cancellation → U "
                    "(UnsupportedSemantics), no certificate",
                    q.r.status == EqualityStatus::Unknown
                        && q.r.reason == UnknownReason::UnsupportedSemantics
                        && !q.r.certificate,
                    q.r.diagnostic);
    }
    // NS-02: the IEEE gate applies to every query in that context.
    {
        EqualityContext ieee;
        ieee.arithmetic = ArithmeticSemantics::IEEE754;
        Query q("x+y", "y+x", ieee);
        test::check("NS-02 IEEE: even commutativity is U (floating addition "
                    "is not a contract)",
                    q.r.status == EqualityStatus::Unknown
                        && q.r.reason == UnknownReason::UnsupportedSemantics
                        && !q.r.certificate,
                    q.r.diagnostic);
    }
    // NS-03/04: exact rationals decide what floats would fumble.
    {
        Query q("x/3*3", "x");
        test::check("NS-03 x/3*3 vs x → E (exact division, verified)",
                    q.r.status == EqualityStatus::Equal
                        && verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
        Query q2("1/3+1/6", "1/2");
        test::check("NS-04 1/3+1/6 vs 1/2 → E (exact rationals, verified)",
                    q2.r.status == EqualityStatus::Equal
                        && verify_own(q2).status == VerifyStatus::Verified,
                    verify_own(q2).detail);
    }
    // NS-05: a decimal token is not an exact rational literal.
    {
        Query q("1/3+1/6", "0.5");
        test::check("NS-05 1/3+1/6 vs 0.5 (decimal) → U (a float token "
                    "cannot enter exact reasoning), no certificate",
                    q.r.status == EqualityStatus::Unknown && !q.r.certificate,
                    q.r.diagnostic);
    }
    // NS-06: N/A — the engine has a single 0^0 convention (1, the empty
    // product); there is no convention knob to flip.
    test::check("NS-06 N/A — one 0^0 convention (empty product = 1); no "
                "knob exists to disagree with",
                true);
    // NS-07/08: coefficients past int64 are a range bound, not an error.
    {
        Query q("x*x*549755813888*549755813888", "0");
        test::check("NS-07 2^39 squared coefficients (2^78 > int64) vs 0 → "
                    "U, no certificate, no crash",
                    q.r.status == EqualityStatus::Unknown && !q.r.certificate,
                    q.r.diagnostic);
        Query q2("x*x*549755813888*549755813888/7", "0");
        test::check("NS-08 same overflow through a rational → U, no "
                    "certificate, no crash",
                    q2.r.status == EqualityStatus::Unknown && !q2.r.certificate,
                    q2.r.diagnostic);
    }
    // NS-09: tampering a certificate's witness to a pole must not touch
    // undefined arithmetic — the re-evaluation is exact and refuses.
    {
        Query q("1/x", "1/x+1");
        auto c = take_cert(q);
        c.witness->at(intern_name("x")) = Rational{0};
        auto rep = verify_cert(c, q);
        test::check("NS-09 witness moved to a pole → R (exact eval refuses "
                    "1/0; no UB, no fabricated value)",
                    rep.status == VerifyStatus::Rejected, rep.detail);
    }
    // NS-10: N/A — Phase 6 has no serialization layer, so no serialized
    // numeric literal can be injected or widened.
    test::check("NS-10 N/A — no serialized output exists in Phase 6 "
                "(no numeric injection path)",
                true);
}

}  // namespace eq_tests
