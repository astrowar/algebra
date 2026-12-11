// Equality tests — Phase 6E: resource robustness.
// Large-degree/overflow boundaries, deep trees, cancellation, trace
// truncation, multithreading, deterministic metering, performance baselines,
// and the strict-certified rule: a budget failure must never yield a false
// (silent or certified) conclusion.
#include "equality_framework.hpp"

#include <algebra/equality/equality.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/parser/parser.hpp>

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace eq_tests {

namespace {
using namespace algebra;

auto detailed_opts() -> EqualityOptions {
    EqualityOptions o;
    o.evidence_mode = EvidenceMode::Detailed;
    return o;
}
}  // namespace

auto run_robustness() -> void {
    using namespace algebra;

    test::section("Phase 6E — resource robustness");

    // RB-03: bounded polynomial expansion. A large expansion that would blow
    // the monomial/degree bounds stops (Unknown), never a NotEqual from an
    // aborted expansion; the same pair decides under a full budget.
    {
        EqualityOptions tight;
        tight.limits.max_poly_monomials = 10;
        tight.limits.max_poly_degree = 10;
        auto r1 = test::run("(x+1)^20", "(x+1)^20+x", {}, tight);
        test::check("6E (x+1)^20 vs (x+1)^20+x, tight bounds → Unknown, "
                    "never NotEqual (RB-03)",
                    r1.status == EqualityStatus::Unknown, r1.diagnostic);

        auto r2 = test::run("(x+1)^20", "(x+1)^20+x");
        test::check("6E same pair, full budget → NotEqual(Polynomial)",
                    r2.status == EqualityStatus::NotEqual
                        && r2.method == ProofMethod::Polynomial,
                    r2.diagnostic);
    }

    // RB-04: overflow in exact coefficient arithmetic is caught (safe_mul /
    // safe_add) — the query degrades, it never wraps.
    {
        auto r = test::run("x*x*549755813888*549755813888", "0");
        test::check("6E 2^78 coefficient overflow → Unknown, never a wrapped "
                    "verdict (RB-04)",
                    r.status == EqualityStatus::Unknown
                        && !r.certificate,
                    r.diagnostic);
    }

    // RB-20: the preflight depth gate refuses over-deep trees before any
    // recursive pass; a deep-but-legal tree still decides.
    {
        auto deep = Expr::variable("x");
        for (int i = 0; i < 1000; ++i)
            deep = Expr::add(std::move(deep), Expr::number(NumValue{std::int64_t{1}}));
        auto r1 = check_equality(*deep, *deep->clone(), EqualityContext{});
        test::check("6E 1000-deep tree → Unknown(ResourceLimit) at preflight "
                    "(RB-20)",
                    r1.status == EqualityStatus::Unknown
                        && r1.reason == UnknownReason::ResourceLimit,
                    r1.diagnostic);

        auto mid = Expr::variable("x");
        for (int i = 0; i < 100; ++i)
            mid = Expr::add(std::move(mid), Expr::number(NumValue{std::int64_t{1}}));
        auto r2 = check_equality(*mid, *mid->clone(), EqualityContext{});
        test::check("6E 100-deep identical trees → Equal(Structural)",
                    r2.status == EqualityStatus::Equal
                        && r2.method == ProofMethod::Structural,
                    r2.diagnostic);
    }

    // Cancellation at high degree stays inside the default bounds.
    {
        auto r = test::run("(x^400 - x^400)*(x+1)", "0");
        test::check("6E (x^400 - x^400)*(x+1) vs 0 → Equal(Polynomial)",
                    r.status == EqualityStatus::Equal
                        && r.method == ProofMethod::Polynomial,
                    r.diagnostic);
    }

    // RB-01: metering and traces are deterministic across runs.
    {
        auto a = parse("x+y+z");
        auto b = parse("y+x+z");
        auto r1 = check_equality(*a, *b, EqualityContext{}, detailed_opts());
        auto r2 = check_equality(*a, *b, EqualityContext{}, detailed_opts());
        test::check("6E two Detailed runs → identical traces (RB-01)",
                    render_trace(r1.trace) == render_trace(r2.trace));
        test::check("6E two runs → identical usage",
                    r1.usage.witness_candidates == r2.usage.witness_candidates
                        && r1.usage.rewrite_steps == r2.usage.rewrite_steps
                        && r1.usage.ast_nodes_peak == r2.usage.ast_nodes_peak);
    }

    // RB-21: threads do not share budgets; per-thread limits hold.
    {
        struct Outcome {
            EqualityStatus status = EqualityStatus::Unknown;
            UnknownReason reason = UnknownReason::None;
            std::int64_t witness_candidates = -1;
        };
        auto worker = [](bool tight) -> Outcome {
            EqualityOptions opts;
            if (tight) opts.limits.max_search_states = 0;
            auto a = parse("x/x");
            auto b = parse("1");
            auto r = check_equality(*a, *b, EqualityContext{}, opts);
            return {r.status, r.reason, r.usage.witness_candidates};
        };
        std::vector<std::thread> ts;
        std::vector<Outcome> tight_out(2), loose_out(2);
        for (int t = 0; t < 2; ++t) {
            ts.emplace_back([&tight_out, &loose_out, &worker, t]() {
                auto a = worker(true);
                auto b = worker(false);
                for (int i = 1; i < 5; ++i) {
                    worker(true);
                    worker(false);
                }
                tight_out[t] = a;
                loose_out[t] = b;
            });
        }
        for (auto& t : ts) t.join();
        bool tight_ok = true, loose_ok = true;
        for (auto& o : tight_out)
            tight_ok = tight_ok
                && (o.status == EqualityStatus::Unknown
                    || o.status == EqualityStatus::NotEqual);
        for (auto& o : loose_out)
            loose_ok = loose_ok && o.status == EqualityStatus::NotEqual;
        test::check("6E multithreaded queries decide per-thread (RB-21)",
                    tight_ok && loose_ok);
        test::check("6E tight thread: zero search states ⇒ no witness charged "
                    "(metering isolation)",
                    tight_out[0].witness_candidates == 0
                        && tight_out[1].witness_candidates == 0,
                    "t0=" + std::to_string(tight_out[0].witness_candidates)
                        + " t1=" + std::to_string(tight_out[1].witness_candidates));
    }

    // RB-24: a StructuralOnly result is Unknown with no certificate — a
    // strict-certified consumer sees an explicit gap, never a silent Equal.
    {
        EqualityOptions opts;
        opts.max_tier = ProofTier::StructuralOnly;
        auto r = test::run("x+y", "y+x", {}, opts);
        test::check("6E StructuralOnly x+y vs y+x → Unknown, no certificate "
                    "(RB-24)",
                    r.status == EqualityStatus::Unknown
                        && r.reason == UnknownReason::InsufficientProofMethods
                        && !r.certificate,
                    r.diagnostic);
    }

    // Strict-certified: an Equal whose evidence has no independent checker
    // stays explicit (Unsupported), never silently Verified.
    {
        EqualityContext ctx;
        ctx.symbols.set("x", {Constraint::Positive});
        auto a = parse("abs(x)");
        auto b = parse("x");
        auto r = check_equality(*a, *b, ctx);
        auto rep = verify_result(r, *a, *b, ctx);
        test::check("6E strict-certified: ElementaryIdentity Equal → "
                    "Unsupported, never Verified",
                    r.status == EqualityStatus::Equal
                        && rep.status == VerifyStatus::Unsupported,
                    rep.detail);
    }

    // Performance baseline: a medium-sized expansion decides in bounded time.
    {
        auto a = parse("(x+y+z)^30");
        auto b = parse("(x+y+z)^30+1");
        auto t0 = std::chrono::steady_clock::now();
        auto r = check_equality(*a, *b, EqualityContext{});
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::steady_clock::now() - t0)
                      .count();
        test::check("6E (x+y+z)^30 vs +1 → NotEqual in < 5 s (baseline)",
                    r.status == EqualityStatus::NotEqual && ms < 5000,
                    "ms=" + std::to_string(ms));
        std::cout << "  (baseline: (x+y+z)^30 decided in " << ms << " ms)\n";
    }

    // Nested power-of-a-power: structural identity survives deep nesting.
    {
        auto r = test::run("((x+1)*(x+1))*((x+1)*(x+1))", "(x+1)^4");
        test::check("6E ((x+1)(x+1))((x+1)(x+1)) vs (x+1)^4 → "
                    "Equal + Verified",
                    r.status == EqualityStatus::Equal
                        && verify_result(r, *parse("((x+1)*(x+1))*((x+1)*(x+1))"),
                                         *parse("(x+1)^4")).status
                               == VerifyStatus::Verified,
                    r.diagnostic);
    }
}

}  // namespace eq_tests
