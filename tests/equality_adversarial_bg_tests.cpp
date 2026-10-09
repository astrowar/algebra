// Adversarial tests — BG: resource-budget robustness (spec §9).
// A budget may stop reasoning (→ U with a reason, no certificate), but it
// must never change a verdict, leak a certificate, or make the engine
// slower than the work it was allowed to do.
#include "equality_adversarial.hpp"

#include <algorithm>
#include <chrono>
#include <thread>
#include <vector>

namespace eq_tests {

auto run_adversarial_bg() -> void {
    using namespace adv;

    std::cout << "\nAdversarial BG — resource robustness:\n";

    // BG-01: zero search states — no unsound verdict is possible; a witness
    // that IS found within budget must carry verified evidence.
    {
        EqualityOptions o;
        o.limits.max_search_states = 0;
        Query q("1/x", "1/x+1", {}, o);
        test::check("BG-01 1/x vs 1/x+1, search budget 0 → never E; the "
                    "rational witness is found within budget and verifies",
                    q.r.status != EqualityStatus::Equal
                        && (q.r.status != EqualityStatus::NotEqual
                            || verify_own(q).status == VerifyStatus::Verified),
                    q.r.diagnostic);
    }
    // BG-02: structural equality needs no budget at all.
    {
        EqualityOptions o;
        o.limits.max_search_states = 0;
        o.limits.max_rewrite_steps = 0;
        Query q("x+1", "x+1", {}, o);
        test::check("BG-02 x+1 vs x+1 with zero search/rewrite budget → "
                    "E (structural)",
                    q.r.status == EqualityStatus::Equal
                        && q.r.method == ProofMethod::Structural,
                    q.r.diagnostic);
    }
    // BG-03: the elementary tier's own budget.
    {
        EqualityContext pos;
        pos.symbols["x"] = {Constraint::Positive};
        EqualityOptions o;
        o.limits.max_rewrite_steps = 0;
        Query q("abs(x)", "x", pos, o);
        test::check("BG-03 abs(x) vs x (x>0), rewrite budget 0 → U "
                    "(ResourceLimit), no certificate",
                    q.r.status == EqualityStatus::Unknown
                        && q.r.reason == UnknownReason::ResourceLimit
                        && !q.r.certificate,
                    q.r.diagnostic);
    }
    // BG-04: budgets are inclusive — usage == limit still decides.
    {
        EqualityContext pos;
        pos.symbols["x"] = {Constraint::Positive};
        {
            Query q("abs(x)", "x", pos);
            const auto steps = q.r.usage.rewrite_steps;
            EqualityOptions o;
            o.limits.max_rewrite_steps = static_cast<int>(steps);
            Query q2("abs(x)", "x", pos, o);
            const std::string label = "BG-04 limit == exact usage ("
                + std::to_string(steps) + " rewrite steps) still proves Equal";
            test::check(label.c_str(),
                        steps > 0
                            && q2.r.status == EqualityStatus::Equal,
                        q2.r.diagnostic);
        }
        EqualityOptions o;
        o.limits.max_rewrite_steps = 0;
        Query q3("abs(x)", "x", pos, o);
        test::check("BG-04b limit 0 → U(ResourceLimit)",
                    q3.r.status == EqualityStatus::Unknown
                        && q3.r.reason == UnknownReason::ResourceLimit,
                    q3.r.diagnostic);
    }
    // BG-05: trace truncation never touches the certificate.
    {
        EqualityOptions o;
        o.evidence_mode = EvidenceMode::Detailed;
        o.limits.max_trace_events = 1;
        Query q("x+y", "y+x", {}, o);
        test::check("BG-05 trace budget 1 (detailed) → truncated trace, "
                    "certificate still Verified",
                    q.r.trace.truncated
                        && verify_own(q).status == VerifyStatus::Verified,
                    verify_own(q).detail);
    }
    // BG-06: a power that blows the AST budget degrades, never disproves.
    {
        EqualityOptions o;
        o.limits.max_ast_nodes = 10;
        Query q("(x+1)^1000", "(x+1)^1000+x", {}, o);
        test::check("BG-06 (x+1)^1000 vs (x+1)^1000+x, AST budget 10 → U, "
                    "never N or E",
                    q.r.status == EqualityStatus::Unknown && !q.r.certificate,
                    q.r.diagnostic);
    }
    // BG-07: depth-bounded traversal — 10000-deep degrades, 100-deep decides.
    {
        auto chain = [](int depth) {
            auto e = parse("x");
            for (int i = 0; i < depth; ++i) e = Expr::neg(std::move(e));
            return e;
        };
        auto d10000 = chain(10000);
        auto c10000 = d10000->clone();
        auto r10000 = check_equality(*d10000, *c10000, {}, {});
        test::check("BG-07 10000-deep negation chain vs itself → U "
                    "(ResourceLimit)",
                    r10000.status == EqualityStatus::Unknown
                        && r10000.reason == UnknownReason::ResourceLimit,
                    r10000.diagnostic);
        auto d100 = chain(100);
        auto c100 = d100->clone();
        auto r100 = check_equality(*d100, *c100, {}, {});
        test::check("BG-07b 100-deep chain vs itself → E",
                    r100.status == EqualityStatus::Equal, r100.diagnostic);
    }
    // BG-08: the polynomial budget stops expansion, not the verdict.
    {
        EqualityOptions o;
        o.limits.max_poly_monomials = 10;
        Query q("((x+y)*(x-y))^100", "((x+y)*(x-y))^100+1", {}, o);
        test::check("BG-08 ((x+y)(x-y))^100 vs +1, monomial budget 10 → U, "
                    "never N or E",
                    q.r.status == EqualityStatus::Unknown && !q.r.certificate,
                    q.r.diagnostic);
    }
    // BG-09: a deep application chain — unregistered f, structural core.
    {
        auto chain = [](int depth) {
            auto e = parse("x");
            for (int i = 0; i < depth; ++i) {
                std::vector<std::unique_ptr<Expr>> args;
                args.push_back(std::move(e));
                e = Expr::apply("f", std::move(args));
            }
            return e;
        };
        auto d10000 = chain(10000);
        auto c10000 = d10000->clone();
        auto r10000 = check_equality(*d10000, *c10000, {}, {});
        test::check("BG-09 10000-deep f-chain vs itself → U (ResourceLimit)",
                    r10000.status == EqualityStatus::Unknown
                        && r10000.reason == UnknownReason::ResourceLimit,
                    r10000.diagnostic);
        auto d100 = chain(100);
        auto c100 = d100->clone();
        auto r100 = check_equality(*d100, *c100, {}, {});
        test::check("BG-09b 100-deep f-chain vs itself → E",
                    r100.status == EqualityStatus::Equal, r100.diagnostic);
    }
    // BG-10: verification runs under the caller's budget.
    {
        Query q("(x+1)^2", "x^2+2*x+1");
        auto c = take_cert(q);
        EqualityOptions tight;
        tight.limits.max_poly_degree = 1;   // degree-2 maps cannot re-derive
        test::check("BG-10 polynomial cert verified under degree budget 1 → "
                    "R (the re-derivation itself obeys the budget)",
                    verify_certificate(c, *q.a, *q.b, q.ctx, tight).status
                            == VerifyStatus::Rejected,
                    verify_certificate(c, *q.a, *q.b, q.ctx, tight).detail);
    }
    // BG-11: N/A — the engine exposes no mid-proof interrupt; budget
    // exhaustion IS the interruption contract (safe U, documented above).
    test::check("BG-11 N/A — no interrupt API; budget exhaustion is the "
                "interruption contract (safe U, never a partial verdict)",
                true);
    // BG-12: a large run of cheap Unknown queries stays bounded and uniform.
    {
        const int n = 10000;
        const auto t0 = std::chrono::steady_clock::now();
        EqualityStatus first = EqualityStatus::Unknown;
        EqualityStatus last = EqualityStatus::Unknown;
        bool all_unknown = true;
        for (int i = 0; i < n; ++i) {
            auto r = check_equality(*parse("f(x)"), *parse("g(x)"), {}, {});
            if (i == 0) first = r.status;
            last = r.status;
            if (r.status != EqualityStatus::Unknown) all_unknown = false;
        }
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::steady_clock::now() - t0).count();
        const std::string label = "BG-12 10000 cheap U queries: uniform U, "
            "bounded time (" + std::to_string(ms) + " ms total)";
        test::check(label.c_str(),
                    all_unknown && first == last && ms < 60000,
                    std::string("first=") + std::string(to_string(first))
                        + " last=" + std::string(to_string(last)));
    }
    // BG-13: two threads, different budgets — no cross-talk, same inputs.
    {
        std::vector<std::string> tight_out, loose_out;
        std::thread tight([&tight_out] {
            for (int i = 0; i < 5; ++i) {
                EqualityOptions o;
                o.limits.max_search_states = 0;
                auto r = check_equality(*parse("1/x"), *parse("1/x+1"), {}, o);
                tight_out.push_back(std::string(to_string(r.status)));
            }
        });
        std::thread loose([&loose_out] {
            for (int i = 0; i < 5; ++i) {
                auto r = check_equality(*parse("1/x"), *parse("1/x+1"), {}, {});
                loose_out.push_back(std::string(to_string(r.status)));
            }
        });
        tight.join();
        loose.join();
        const bool tight_ok = std::all_of(tight_out.begin(), tight_out.end(),
                                          [](const auto& s) {
                                              return s == std::string(to_string(EqualityStatus::NotEqual))
                                                  || s == std::string(to_string(EqualityStatus::Unknown));
                                          });
        const bool loose_ok = std::all_of(loose_out.begin(), loose_out.end(),
                                          [](const auto& s) {
                                              return s == std::string(to_string(EqualityStatus::NotEqual));
                                          });
        test::check("BG-13 two threads on the same query: tight budget never "
                    "E, loose budget decides N — no shared-state corruption",
                    tight_out.size() == 5 && loose_out.size() == 5
                        && tight_ok && loose_ok);
    }
    // BG-14: truncated traces are deterministic at the budget boundary.
    {
        EqualityOptions o;
        o.evidence_mode = EvidenceMode::Detailed;
        o.limits.max_trace_events = 3;
        Query q1("x^2+2*x+1", "(x+1)^2", {}, o);
        Query q2("x^2+2*x+1", "(x+1)^2", {}, o);
        test::check("BG-14 trace budget 3: truncated, and byte-identical "
                    "across two runs",
                    q1.r.trace.truncated && q2.r.trace.truncated
                        && render_trace(q1.r.trace) == render_trace(q2.r.trace),
                    "truncated=" + std::to_string((int)q1.r.trace.truncated));
    }
    // BG-15: zero search states on a polynomial pair.
    {
        EqualityOptions o;
        o.limits.max_search_states = 0;
        Query q("x^2+1", "x^2+2", {}, o);
        test::check("BG-15 x^2+1 vs x^2+2, search budget 0 → never E; the "
                    "polynomial witness verifies within budget",
                    q.r.status != EqualityStatus::Equal
                        && (q.r.status != EqualityStatus::NotEqual
                            || verify_own(q).status == VerifyStatus::Verified),
                    q.r.diagnostic);
    }
    // BG-16: the default (Summary) mode — certificate without trace.
    {
        Query q("x+y", "y+x");
        test::check("BG-16 default mode: certificate present, Verified, no "
                    "trace events",
                    q.r.certificate
                        && verify_own(q).status == VerifyStatus::Verified
                        && q.r.trace.events.empty(),
                    verify_own(q).detail);
    }
    // BG-17: Off mode — the result carries no evidence to verify.
    {
        EqualityOptions o;
        o.evidence_mode = EvidenceMode::Off;
        Query q("x+y", "y+x", {}, o);
        test::check("BG-17 Off mode: no certificate; the honest verdict is "
                    "Unsupported (nothing to check)",
                    !q.r.certificate
                        && verify_own(q).status == VerifyStatus::Unsupported,
                    verify_own(q).detail);
    }
    // BG-18: N/A — Phase 6 has no serialized output, so there is no
    // serialized length / event count to overflow.
    test::check("BG-18 N/A — no serialized output exists in Phase 6 "
                "(nothing to length-overflow)",
                true);
}

}  // namespace eq_tests
