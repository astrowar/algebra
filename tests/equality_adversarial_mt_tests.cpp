// Adversarial tests — MT: mutation invariants (spec §10).
// The verdict must be a function of the MATHEMATICAL content, not of the
// surface syntax: reassociation, renaming, coefficient perturbation, and
// budget changes all have pinned, invariant consequences.
#include "equality_adversarial.hpp"

#include <cstdint>
#include <vector>

namespace eq_tests {

auto run_adversarial_mt() -> void {
    using namespace adv;

    test::section("Adversarial MT — mutation invariants");

    // Deterministic xorshift32, fixed seed — every iteration is reproducible.
    std::uint32_t rng = 0x2545F491u;
    const auto next = [&rng]() {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        return rng;
    };
    const auto pick = [&](int n) -> int {
        return static_cast<int>(next() % static_cast<std::uint32_t>(n));
    };
    // One monomial term with its sign baked in.
    const auto term = [](int c, int a, int b) {
        std::string t;
        const int m = c < 0 ? -c : c;
        if (m != 1 || (a == 0 && b == 0)) {
            t += std::to_string(m);
            if (a || b) t += "*";
        }
        if (a) t += "x" + (a > 1 ? std::string("^") + std::to_string(a) : "");
        if (b) {
            if (a) t += "*";
            t += "y" + (b > 1 ? std::string("^") + std::to_string(b) : "");
        }
        if (c < 0) t = "-" + t;
        return t;
    };
    // Random polynomial (deg <= 2) as a list of terms.
    const auto random_terms = [&]() {
        std::vector<std::string> ts;
        const int n = 1 + pick(6);
        for (int i = 0; i < n; ++i) {
            int c = pick(7) - 3;
            if (c == 0) c = 1;
            ts.push_back(term(c, pick(3), pick(3)));
        }
        return ts;
    };
    const auto join = [](const std::vector<std::string>& ts) {
        std::string s;
        for (const auto& t : ts) {
            if (s.empty())
                s += t;
            else if (t[0] == '-')
                s += " - " + t.substr(1);
            else
                s += " + " + t;
        }
        return s.empty() ? "0" : s;
    };
    auto reversed = [](std::vector<std::string> ts) {
        std::vector<std::string> r(ts.rbegin(), ts.rend());
        return r;
    };

    // MT-01: reordering/parenthesizing the same polynomial.
    {
        int bad = 0;
        for (int i = 0; i < 100; ++i) {
            auto ts = random_terms();
            auto r = check_equality(*parse(join(ts)), *parse("(" + join(reversed(ts)) + ")"), {}, {});
            if (r.status != EqualityStatus::Equal) bad++;
        }
        test::check("MT-01 P vs reversed/parenthesized P → E (100/100)", bad == 0,
                    std::to_string(bad) + " non-E");
    }
    // MT-02: commutativity of the top-level sum.
    {
        int bad = 0;
        for (int i = 0; i < 100; ++i) {
            auto p = join(random_terms());
            auto q = join(random_terms());
            auto r = check_equality(*parse("(" + p + ") + (" + q + ")"),
                                    *parse("(" + q + ") + (" + p + ")"), {}, {});
            if (r.status != EqualityStatus::Equal) bad++;
        }
        test::check("MT-02 (P)+(Q) vs (Q)+(P) → E (100/100)", bad == 0,
                    std::to_string(bad) + " non-E");
    }
    // MT-03: distributivity across a random split.
    {
        int bad = 0;
        for (int i = 0; i < 100; ++i) {
            auto p = join(random_terms());
            auto q = join({term(1 + pick(2), pick(2), 0)});
            auto r_ = join({term(1 + pick(2), 0, pick(2))});
            auto lhs = "((" + p + ") * ((" + q + ") + (" + r_ + ")))";
            auto rhs = "((" + p + ") * (" + q + ")) + ((" + p + ") * (" + r_ + "))";
            auto res = check_equality(*parse(lhs), *parse(rhs), {}, {});
            if (res.status != EqualityStatus::Equal) bad++;
        }
        test::check("MT-03 P(Q+R) vs PQ + PR → E (100/100)", bad == 0,
                    std::to_string(bad) + " non-E");
    }
    // MT-04: identity perturbations.
    {
        int bad = 0;
        for (int i = 0; i < 100; ++i) {
            auto p = "(" + join(random_terms()) + ")";
            auto s1 = p + "+0";
            auto s2 = "1 * " + p;
            auto s3 = "-(-" + p + ")";
            for (const auto& s : {s1, s2, s3}) {
                auto r = check_equality(*parse(p), *parse(s), {}, {});
                if (r.status != EqualityStatus::Equal) bad++;
            }
        }
        test::check("MT-04 P vs P+0, 1*P, -(-P) → E (300/300)", bad == 0,
                    std::to_string(bad) + " non-E");
    }
    // MT-05: canceling a factor — a domain statement, never a disproof.
    {
        int bad = 0;
        const char* qs[3] = {"x", "y", "x+1"};
        for (int i = 0; i < 50; ++i) {
            auto p = "(" + join(random_terms()) + ")";
            for (const auto* q : qs) {
                auto lhs = "((" + p + ") * (" + q + ")) / (" + q + ")";
                EqualityOptions cd;
                cd.domain_policy = DomainPolicy::CommonDomain;
                auto rc = check_equality(*parse(lhs), *parse(p), {}, cd);
                if (rc.status == EqualityStatus::NotEqual) bad++;
                EqualityContext nz;
                nz.assumptions.emplace_back(GuardKind::NonZero, parse(q));
                auto rs = check_equality(*parse(lhs), *parse(p), nz, {});
                if (rs.status == EqualityStatus::NotEqual) bad++;
            }
        }
        test::check("MT-05 (P*Q)/Q vs P → never N (CommonDomain, or with "
                    "Q != 0 in the context) (300/300)",
                    bad == 0, std::to_string(bad) + " N verdicts");
    }
    // MT-06: scaling numerator and denominator by the same factor.
    {
        int bad = 0;
        const std::string cs[4] = {"2", "-2", "(1/2)", "3"};
        for (int i = 0; i < 50; ++i) {
            auto p = "(" + join(random_terms()) + ")";
            for (const auto& c : cs) {
                auto lhs = "(" + p + ") / x";
                auto rhs = "(" + c + " * " + p + ") / (" + c + " * x)";
                auto r = check_equality(*parse(lhs), *parse(rhs), {}, {});
                if (r.status == EqualityStatus::NotEqual) bad++;
            }
        }
        test::check("MT-06 P/x vs cP/cx → never N (200/200)", bad == 0,
                    std::to_string(bad) + " N verdicts");
    }
    // MT-07: a single coefficient off by one changes the math. P+1
    // perturbs exactly one coefficient (the constant term).
    {
        int bad = 0;
        for (int i = 0; i < 50; ++i) {
            auto base = join(random_terms());
            auto same = check_equality(*parse(base), *parse(base), {}, {});
            if (same.status != EqualityStatus::Equal) bad++;
            auto r = check_equality(*parse(base), *parse("(" + base + ") + 1"), {}, {});
            if (r.status == EqualityStatus::Equal)
                bad++;
            else if (r.status == EqualityStatus::NotEqual
                     && verify_certificate(*r.certificate, *parse(base),
                                           *parse("(" + base + ") + 1"), {}, {})
                            .status != VerifyStatus::Verified)
                bad++;
        }
        test::check("MT-07 P vs P → E; P vs P+1 → never E, and any N is "
                    "certificate-verified (50/50)",
                    bad == 0, std::to_string(bad) + " violations");
    }
    // MT-08: elementary normalization is visible in the detailed trace.
    // (2026-10-21 re-pin: the sqrt(x)^2 → x fold now fires in the
    // context-free pass of the normalization loop, ahead of the context
    // rule-log, so the named rewrite no longer appears in the trace; the
    // loop still closes to a complete fixed point and the independent
    // checker stays honest (Unsupported).)
    {
        EqualityContext pos;
        pos.symbols.set("x", {Constraint::Positive});
        EqualityOptions det;
        det.evidence_mode = EvidenceMode::Detailed;
        Query q("sqrt(x)^2", "x", pos, det);
        const auto rep = render_trace(q.r.trace);
        test::check("MT-08a sqrt(x)^2 vs x (x>0) → E (the fold closes in "
                    "the normalization loop); the trace is complete and the "
                    "checker stays honest (Unsupported)",
                    q.r.status == EqualityStatus::Equal
                        && rep.find("complete") != std::string::npos
                        && verify_own(q).status == VerifyStatus::Unsupported,
                    rep + " | " + verify_own(q).detail);
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        Query q2("sqrt(x^2+1)^2", "x^2+1", {}, cd);
        test::check("MT-08b sqrt(x^2+1)^2 vs x^2+1, CommonDomain → E "
                    "(no sign needed: the argument is unconditionally "
                    "nonnegative)",
                    q2.r.status == EqualityStatus::Equal, q2.r.diagnostic);
    }
    // MT-09: an application's ARGUMENTS are not permutable.
    {
        Query q("f(x,y)", "f(y,x)");
        test::check("MT-09 f(x,y) vs f(y,x) → never E (arguments are "
                    "ordered)",
                    q.r.status != EqualityStatus::Equal, q.r.diagnostic);
        Query q2("sin(x)+y", "y+sin(x)");
        test::check("MT-09b control (registered fn): sin(x)+y vs y+sin(x) "
                    "→ E (the top-level sum commutes)",
                    q2.r.status == EqualityStatus::Equal, q2.r.diagnostic);
    }
    // MT-10: equality queries are symmetric in their arguments.
    {
        const char* pairs[][2] = {
            {"x^2+1", "x^2+2"},
            {"x/x", "1"},
            {"(x^2-1)/(x-1)", "x+1"},
            {"1/x", "1/x+1"},
            {"sqrt(x^2)", "x"},
        };
        int bad = 0;
        for (const auto& p : pairs) {
            auto r1 = check_equality(*parse(p[0]), *parse(p[1]), {}, {});
            auto r2 = check_equality(*parse(p[1]), *parse(p[0]), {}, {});
            if (r1.status != r2.status || r1.method != r2.method) bad++;
        }
        test::check("MT-10 r(a,b) == r(b,a) in status and method (5 pairs)",
                    bad == 0, std::to_string(bad) + " asymmetric pairs");
    }
    // MT-11: equality is transitive where the engine is complete.
    {
        Query ab("(x+1)^2", "x^2+2*x+1");
        Query bc("x^2+2*x+1", "(x^2+2*x+1)");
        Query ac("(x+1)^2", "(x^2+2*x+1)");
        test::check("MT-11 A=B and B=C are E; A=C is never N",
                    ab.r.status == EqualityStatus::Equal
                        && bc.r.status == EqualityStatus::Equal
                        && ac.r.status != EqualityStatus::NotEqual,
                    std::string(to_string(ab.r.status)) + "/"
                        + std::string(to_string(bc.r.status)) + "/"
                        + std::string(to_string(ac.r.status)));
    }
    // MT-12: determinism — the same query, the same verdict, the same trace.
    {
        EqualityOptions det;
        det.evidence_mode = EvidenceMode::Detailed;
        std::string status, method, trace1, trace2;
        int bad = 0;
        for (int i = 0; i < 100; ++i) {
            auto r = check_equality(*parse("x^2+2*x+1"), *parse("(x+1)^2"), {}, det);
            auto s = std::string(to_string(r.status));
            auto m = r.method ? std::string(to_string(*r.method)) : std::string("-");
            if (i == 0) {
                status = s;
                method = m;
            } else if (s != status || m != method) {
                bad++;
            }
            if (i == 1) trace1 = render_trace(r.trace);
            if (i == 2) trace2 = render_trace(r.trace);
        }
        test::check("MT-12 100 runs of the same query → identical status, "
                    "method, and (for the first two) identical trace",
                    bad == 0 && trace1 == trace2,
                    std::to_string(bad) + " divergences");
    }
    // MT-13/14: N/A — Phase 6 has no serialization layer; there is no
    // round-trip or byte-identity property to test.
    test::check("MT-13/14 N/A — no certificate serialization exists in "
                "Phase 6 (in-memory only)",
                true);
    // MT-15: every NotEqual in the standard sample set carries a witness
    // the independent checker accepts.
    {
        const char* pairs[][2] = {
            {"x^2+1", "x^2+2"},
            {"1/x", "1/x+1"},
            {"(x^2-1)/(x-1)", "x+1"},
            {"0*(1/x)", "0"},
            {"sqrt(x^2)", "x"},
            {"x/x", "1"},
        };
        int bad = 0;
        std::string which;
        for (const auto& p : pairs) {
            auto a = parse(p[0]);
            auto b = parse(p[1]);
            auto r = check_equality(*a, *b, {}, {});
            auto rep = verify_certificate(*r.certificate, *a, *b, {}, {});
            if (r.status != EqualityStatus::NotEqual
                || rep.status != VerifyStatus::Verified) {
                bad++;
                which += std::string(p[0]) + " vs " + p[1] + " ("
                         + std::string(to_string(r.status)) + "/"
                         + std::string(to_string(rep.status)) + "); ";
            }
        }
        test::check("MT-15 all 6 standard N samples verify under the "
                    "independent checker",
                    bad == 0, which);
    }
    // MT-16: every Equal method that HAS a checker must self-verify; the
    // elementary one must be honestly Unsupported.
    {
        Query s("x+1", "x+1");                       // structural
        Query c("2*x+x", "3*x");                     // canonical
        Query p("(x+1)^2", "x^2+2*x+1");             // polynomial
        EqualityContext nz;
        nz.assumptions.emplace_back(GuardKind::NonZero, parse("x"));
        Query r("x/x", "1", nz);                     // rational
        Query e("sqrt(x^2)", "abs(x)");              // elementary
        test::check("MT-16a structural E cert → Verified",
                    s.r.status == EqualityStatus::Equal
                        && verify_own(s).status == VerifyStatus::Verified,
                    verify_own(s).detail);
        test::check("MT-16b normalization E cert (canonical/polynomial) → "
                    "Verified",
                    c.r.status == EqualityStatus::Equal
                        && verify_own(c).status == VerifyStatus::Verified,
                    c.r.diagnostic + " | " + verify_own(c).detail);
        test::check("MT-16c polynomial E cert → Verified",
                    p.r.status == EqualityStatus::Equal
                        && verify_own(p).status == VerifyStatus::Verified,
                    verify_own(p).detail);
        test::check("MT-16d rational E cert → Verified",
                    r.r.status == EqualityStatus::Equal
                        && verify_own(r).status == VerifyStatus::Verified,
                    verify_own(r).detail);
        test::check("MT-16e elementary E → E, checker honestly Unsupported",
                    e.r.status == EqualityStatus::Equal
                        && verify_own(e).status == VerifyStatus::Unsupported,
                    verify_own(e).detail);
    }
    // MT-17: the search budget ladder never flips a verdict.
    {
        int bad = 0;
        for (int limit : {1000, 100, 10, 1, 0}) {
            EqualityOptions o;
            o.limits.max_search_states = limit;
            auto r1 = check_equality(*parse("1/x"), *parse("1/x+1"), {}, o);
            if (r1.status == EqualityStatus::Equal) bad++;
            auto r2 = check_equality(*parse("(x+1)^2"), *parse("x^2+2*x+1"), {}, o);
            if (r2.status != EqualityStatus::Equal) bad++;
        }
        test::check("MT-17 budget ladder {1000,100,10,1,0}: 1/x vs 1/x+1 "
                    "never E; (x+1)^2 vs x^2+2x+1 always E",
                    bad == 0, std::to_string(bad) + " flips");
    }
    // MT-18: the same rational identity under the two policies.
    {
        Query q("(x/(x+1)) * ((x+1)/x)", "1");
        test::check("MT-18a SameDomain: the domain hole at x=-1 (and x=0) "
                    "is a disproof, never E",
                    q.r.status != EqualityStatus::Equal, q.r.diagnostic);
        EqualityOptions cd;
        cd.domain_policy = DomainPolicy::CommonDomain;
        Query q2("(x/(x+1)) * ((x+1)/x)", "1", {}, cd);
        test::check("MT-18b CommonDomain: E with the side conditions, never "
                    "N",
                    q2.r.status != EqualityStatus::NotEqual
                        && q2.r.status == EqualityStatus::Equal
                        && !q2.r.conditions.empty(),
                    q2.r.diagnostic);
    }
    // MT-19: a bijective rename of all free variables preserves the verdict.
    {
        // Original: x*y vs x+y (N). Renamed x→z, y→w: z*w vs z+w (N).
        auto r1 = check_equality(*parse("x*y"), *parse("x+y"), {}, {});
        auto r2 = check_equality(*parse("z*w"), *parse("z+w"), {}, {});
        // Original E: x*y+x vs x*(y+1). Renamed: z*w+z vs z*(w+1).
        auto r3 = check_equality(*parse("x*y+x"), *parse("x*(y+1)"), {}, {});
        auto r4 = check_equality(*parse("z*w+z"), *parse("z*(w+1)"), {}, {});
        test::check("MT-19 bijective rename (x→z, y→w) preserves status "
                    "(N pair and E pair)",
                    r1.status == r2.status && r3.status == r4.status
                        && r1.status == EqualityStatus::NotEqual
                        && r3.status == EqualityStatus::Equal,
                    std::string(to_string(r1.status)) + " vs "
                        + std::string(to_string(r2.status)) + "; "
                        + std::string(to_string(r3.status)) + " vs "
                        + std::string(to_string(r4.status)));
    }
    // MT-20: the evidence mode never changes the verdict.
    {
        const char* pairs[][2] = {
            {"x+y", "y+x"},
            {"1/x", "1/x+1"},
            {"f(x)", "g(x)"},
        };
        int bad = 0;
        for (const auto& p : pairs) {
            EqualityOptions off;
            off.evidence_mode = EvidenceMode::Off;
            auto a = parse(p[0]);
            auto b = parse(p[1]);
            auto ro = check_equality(*a, *b, {}, off);
            auto rs = check_equality(*a, *b, {}, {});   // Summary default
            if (ro.status != rs.status) bad++;
        }
        test::check("MT-20 Off vs Summary: identical status (3 queries)",
                    bad == 0, std::to_string(bad) + " divergences");
    }
}

}  // namespace eq_tests
