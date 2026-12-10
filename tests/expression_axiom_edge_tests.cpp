// Expression tests — Batch B edge suites (AXM-14…21): negative paths (overflow,
// NoAxiom, depth cap, unverifiable domain, non-recurrence shapes), recurrences
// through the funclib table ("physical" functions), and the parser boundaries
// those flows depend on.
#include "expression_axiom_bundle.hpp"
#include "expression_framework.hpp"

#include <algebra/parser/parser_condition.hpp>
#include <algebra/rules/axiom_eval.hpp>

#include <cmath>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

auto run_axiom_edge() -> void {
    using namespace algebra;
    std::cout << "\n== Axiom evaluation edges (AXM, Batch B) ==\n";

    // ── Negative paths ────────────────────────────────────────────────────────

    // AXM-14: overflow is its own honest verdict — 30! leaves int64 range and
    // poisons the fold; the module reports Overflow, never a wrapped number.
    {
        auto fa = mk_axiom_factorial();
        auto r  = fa ? eval_recurrence(*fa, *parse("30")) : AxiomEvalResult{};
        bool ok = fa && r.status == AxiomEvalStatus::Overflow && !r.value
               && !r.reason.empty();
        test::check("AXM-14 f(30) overflows int64 -> Overflow, no wrap-around",
                    ok, fa ? r.reason : "bundle refused");
    }

    // AXM-15: nothing structurally matches the queried knot → NoAxiom (not a
    // silent Value, not an OutOfDomain claim).
    {
        std::vector<Axiom> set;
        if (auto a = make_axiom_from_text("K1", "h(0)", "5", "True"))
            set.push_back(std::move(*a));
        auto fa = declare_axioms("h", std::move(set));
        bool ok = false;
        std::string detail = "bundle refused";
        if (fa) {
            auto r = eval_recurrence(*fa, *parse("3"));
            ok = r.status == AxiomEvalStatus::NoAxiom && !r.value
              && r.reason.find("no axiom") != std::string::npos;
            detail = r.reason;
        }
        test::check("AXM-15 knot-only bundle: unmatched knot reports NoAxiom", ok, detail);
    }

    // AXM-16: the DEPTH cap fires before the firing budget — a deep descent is
    // refused with its own reason (budget policy: exceedance is never a claim).
    {
        auto fa = mk_axiom_factorial();
        if (!fa) { test::check("AXM-16 depth cap (bundle)", false, "refused"); return; }
        auto r = eval_recurrence(*fa, *parse("50"), AxiomEvalBudget{100000, 5});
        bool ok = r.status == AxiomEvalStatus::ResourceLimit && !r.value
               && r.reason.find("depth") != std::string::npos;
        test::check("AXM-16 depth cap exhausted -> ResourceLimit (depth reason)",
                    ok, r.reason);
    }

    // AXM-17: an UNVERIFIABLE domain never fires (y appears in the domain but
    // not in the lhs — nothing binds it): Unknown refuses like False does.
    {
        std::vector<Axiom> set;
        if (auto a = make_axiom_from_text("U1", "f(x)", "x + 1", "y >= 0"))
            set.push_back(std::move(*a));
        auto fa = declare_axioms("f", std::move(set));
        bool ok = fa && eval_recurrence(*fa, *parse("4")).status
                  == AxiomEvalStatus::OutOfDomain;
        test::check("AXM-17 unverifiable domain refuses to fire", ok);
    }

    // AXM-18: expand on a knot-only bundle changes nothing (closed lhs never
    // matches a symbolic argument), and derive_shift_quotient refuses shapes
    // that are not recurrences carrying f(t) as a factor.
    {
        std::vector<Axiom> kset;
        if (auto a = make_axiom_from_text("K1", "k(0)", "1", "True"))
            kset.push_back(std::move(*a));
        auto knot_only = declare_axioms("k", std::move(kset));
        std::vector<Axiom> qset;
        if (auto a = make_axiom_from_text("Q1", "p(x)", "x*x", "x > 0"))
            qset.push_back(std::move(*a));
        auto no_factor = declare_axioms("p", std::move(qset));
        bool ok = knot_only && no_factor;
        if (ok) {
            auto kept = expand_recurrence(*knot_only, *parse("k(x)"), 3);
            ok = kept && kept->print() == "k(x)" && !derive_shift_quotient(*knot_only)
              && !derive_shift_quotient(*no_factor);
        }
        test::check("AXM-18 knot-only expansion unchanged; non-recurrence quotient refused",
                    ok);
    }

    // ── Physical functions: user axioms interacting with the funclib table ────

    // AXM-19: a recurrence whose rhs calls the built-in factorial folds exactly
    // — the axiom layer derives VALUES through the existing numeric machinery,
    // never a parallel evaluator (same vocabulary as native functions). Name "F"
    // (not a default variable): the parser reads <var>(expr) as implicit product.
    {
        std::vector<Axiom> set;
        if (auto a = make_axiom_from_text("P1", "F(x)", "fact(x)*F(x - 1)", "x > 0"))
            set.push_back(std::move(*a));
        if (auto a = make_axiom_from_text("P2", "F(0)", "1", "True"))
            set.push_back(std::move(*a));
        auto fa = declare_axioms("F", std::move(set));
        bool ok = false;
        std::string detail = "bundle refused";
        if (fa) {
            auto r = eval_recurrence(*fa, *parse("5"));
            // F(5) = 5!·4!·3!·2!·1!·F(0) = 120·24·6·2·1·1 = 34560 (the product
            // of factorials — each knot folded by the EXISTING numeric machinery).
            ok = r.status == AxiomEvalStatus::Value && r.value
              && r.value->print() == "34560";
            detail = r.reason.empty() ? (r.value ? r.value->print() : "null")
                                      : r.reason;
        }
        test::check("AXM-19 recurrence through built-in fact evaluates exactly", ok, detail);
    }

    // AXM-20: irrational intermediate promotes to Real honestly (never a fake
    // exact closed form): r(x)=sqrt(x)·r(x−1) at x=4 folds to a Real ≈ value.
    {
        std::vector<Axiom> set;
        if (auto a = make_axiom_from_text("S1", "r(x)", "sqrt(x)*r(x - 1)", "x > 0"))
            set.push_back(std::move(*a));
        if (auto a = make_axiom_from_text("S2", "r(0)", "1", "True"))
            set.push_back(std::move(*a));
        auto fa = declare_axioms("r", std::move(set));
        bool ok = false;
        std::string detail = "bundle refused";
        if (fa) {
            auto rv = eval_recurrence(*fa, *parse("4"));
            // sqrt(24) = 2·sqrt(6) ≈ 4.898...
            const double want = 4.898979485566356;
            ok = rv.status == AxiomEvalStatus::Value && rv.value
              && rv.value->num().is_real()
              && std::abs(rv.value->num().d - want) < 1e-9;
            detail = rv.reason.empty()
                   ? (rv.value ? rv.value->print() : "null") : rv.reason;
        }
        test::check("AXM-20 sqrt recurrence promotes to Real (honest approximation)",
                    ok, detail);
    }

    // ── Parser boundaries these flows depend on ───────────────────────────────

    // AXM-21: the construction boundary vets malformed sides and keeps working
    // conditions intact — bad rhs refused with err, ranged condition parses,
    // and the parser's real conventions are pinned: fact(5) reads as 5!
    // (postfix factorial), while <var>(expr) with a DEFAULT variable is an
    // implicit product (w(x) = w·x) — axiom names must stay outside that set.
    {
        std::string err;
        auto bad_rhs = make_axiom_from_text("A1", "f(x)", "x*", "x > 0", &err);
        auto dom     = parse_condition("n >= 0 && n <= 10", default_variable_names(),
                                       kMaxParseDepth, &err);
        auto fact    = parse("fact(5)");
        auto impl    = parse("w(x)");
        bool ok = !bad_rhs && !err.empty()
               && dom && dom->op == Condition::Op::And && dom->children.size() == 2
               && fact && fact->print() == "5!"
               && impl && impl->print() == "w * x";
        test::check("AXM-21 parser: bad side refused with err; domain/factorial/implicit-product pinned",
                    ok, err);
    }
}

} // namespace expr_tests