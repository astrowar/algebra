// Expression tests — Batch B derivations of the axiom registry (AXM-08…13):
// literal recurrence evaluation under budget, honest refusals outside scope,
// domain-gated firing, bounded symbolic expansion, derived unit quotient.
// Negative/edge suites live in expression_axiom_edge_tests.cpp.
#include "expression_axiom_bundle.hpp"
#include "expression_framework.hpp"

#include <algebra/equality/equality_check.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/rules/axiom_eval.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace expr_tests {

auto run_axiom_eval() -> void {
    using namespace algebra;
    std::cout << "\n== Axiom evaluation (AXM, Batch B) ==\n";

    // AXM-08: f(5) unfolds through the recurrence to its exact knot-closed value.
    {
        auto fa = mk_axiom_factorial();
        bool ok = false;
        std::string detail = "bundle refused";
        if (fa) {
            auto res = eval_recurrence(*fa, *parse("5"));
            ok = res.status == AxiomEvalStatus::Value && res.value
              && res.value->print() == "120" && res.fires == 6;   // 5 firings + knot
            detail = res.reason.empty() ? (res.value ? res.value->print() : "null")
                                        : res.reason;
        }
        test::check("AXM-08 f(5) evaluates exactly to 120 under budget", ok, detail);
    }

    // AXM-09: outside the literal scope the tree stays untouched — honest refusal
    // with reason, never a fabricated value (the blueprint's UNKNOWN column).
    {
        auto fa = mk_axiom_factorial();
        if (!fa) { test::check("AXM-09 refusals (bundle)", false, "bundle refused"); return; }
        auto neg  = eval_recurrence(*fa, *parse("-1"));
        auto half = eval_recurrence(*fa, *parse("0.5"));
        auto sym  = eval_recurrence(*fa, *parse("y"));
        bool ok = neg.status == AxiomEvalStatus::OutOfDomain && !neg.value
               && !neg.reason.empty()
              && half.status == AxiomEvalStatus::OutOfDomain && !half.value
              && sym.status == AxiomEvalStatus::OutOfDomain && !sym.value
              && !sym.reason.empty();
        test::check("AXM-09 f(-1)/f(0.5)/f(y) refuse honestly, tree untouched",
                    ok, neg.reason + " | " + sym.reason);
    }

    // AXM-10: domains gate every firing — an axiom scoped to x > 2 evaluates
    // inside its domain and refuses below it (Batch D will widen membership).
    {
        std::vector<Axiom> set;
        if (auto a = make_axiom_from_text("A1", "f(x)", "x + 1", "x > 2"))
            set.push_back(std::move(*a));
        auto fa = declare_axioms("f", std::move(set));
        bool ok = false;
        std::string detail = "bundle refused";
        if (fa) {
            auto inside = eval_recurrence(*fa, *parse("4"));
            auto below  = eval_recurrence(*fa, *parse("1"));
            ok = inside.status == AxiomEvalStatus::Value
              && inside.value && inside.value->print() == "5"
              && below.status == AxiomEvalStatus::OutOfDomain && !below.value
              && !below.reason.empty();
            detail = below.reason;
        }
        test::check("AXM-10 domain gates firing (fires above, refuses below)", ok, detail);
    }

    // AXM-11: f(100) resolves within budget (increment recurrence g(n)=g(n−1)+1,
    // knot g(0)=0 ⇒ 100 firings); a forced small budget reports ResourceLimit
    // instead of silently claiming a value.
    {
        std::vector<Axiom> set;
        if (auto a = make_axiom_from_text("B1", "g(x)", "g(x - 1) + 1", "x > 0"))
            set.push_back(std::move(*a));
        if (auto a = make_axiom_from_text("B2", "g(0)", "0", "True"))
            set.push_back(std::move(*a));
        auto fa = declare_axioms("g", std::move(set));
        bool ok = false;
        std::string detail = "bundle refused";
        if (fa) {
            auto full  = eval_recurrence(*fa, *parse("100"));
            auto tight = eval_recurrence(*fa, *parse("100"),
                                         AxiomEvalBudget{10, 200});
            ok = full.status == AxiomEvalStatus::Value && full.value
              && full.value->print() == "100" && full.fires == 101
              && tight.status == AxiomEvalStatus::ResourceLimit && !tight.value
              && !tight.reason.empty();
            detail = full.reason + " | " + tight.reason;
        }
        test::check("AXM-11 f(100) within budget; forced limit reports ResourceLimit",
                    ok, detail);
    }

    // AXM-12: bounded directed expansion — expand(f(x), 2) reaches
    // x·(x−1)·f(x−2): the expanded form is pinned AND f persists (symbol never
    // disappears; depth 1 leaves exactly one peel). Pinned by printed form:
    // equals() answers Unknown for uninterpreted f until Batch C carries the
    // axioms as premisses.
    {
        auto fa = mk_axiom_factorial();
        if (!fa) { test::check("AXM-12 expansion (bundle)", false, "bundle refused"); return; }
        auto two = expand_recurrence(*fa, *parse("f(x)"), 2);
        auto one = expand_recurrence(*fa, *parse("f(x)"), 1);
        bool ok = two && one
               && two->print() == "x * ((x - 1) * f(x - 2))"
               && one->print() == "x * f(x - 1)";
        test::check("AXM-12 expand(f(x),2)=x*(x-1)*f(x-2), f persists", ok,
                    two ? two->print() : "null");
    }

    // AXM-13: the derived unit quotient — from f(x)=x·f(x−1) the rule
    // f(t+1)/f(t) → t+1 comes WITH its derived NonZero guard (reported premise,
    // never silently assumed). Premiss-aware check_equality integration is Batch C.
    {
        auto fa = mk_axiom_factorial();
        if (!fa) { test::check("AXM-13 quotient (bundle)", false, "bundle refused"); return; }
        auto sq = derive_shift_quotient(*fa);
        bool ok = sq.has_value();
        std::string detail = ok ? "" : "derivation refused";
        if (ok) {
            auto expr = parse("f(x + 1)/f(x)");
            auto m = match(*expr, sq->rule.pattern.compiled_tree(),
                           sq->rule.pattern.pattern_var_ids());
            auto applied = m.matched ? sq->rule.replacement.instantiate(m) : nullptr;
            auto want = parse("x + 1");
            ok = m.matched && applied && want
              && equals(*applied, *want).status == EqualityStatus::Equal
              && sq->guard.kind == GuardKind::NonZero
              && sq->guard.arg && sq->guard.arg->print() == "f(x)"
              && sq->axiom_id == "A1";
            detail = applied ? applied->print() : "no match";
        }
        test::check("AXM-13 f(x+1)/f(x) -> x+1 with derived NonZero(f(x)) guard",
                    ok, detail);
    }
}

} // namespace expr_tests