// Expression tests — Integer (Diophantine) systems section (Phase 7).
#include "expression_framework.hpp"
#include "framework.hpp"

#include <algebra/condition/condition.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/systems/systems.hpp>

#include <iostream>
#include <map>
#include <vector>

namespace expr_tests {

auto run_systems() -> void {
    std::cout << "\n== Integer Systems (Phase 7) ==\n";
    using namespace algebra;

    // ── Parser: condition grammar ──────────────────────────────────────────

    auto expect_struct = [](const char* label, const char* input,
                            Condition::Op top, Condition::Op c0 = {},
                            Condition::Op c1 = {}) -> void {
        auto c = parse_condition(input);
        bool ok = (c->op == top);
        if (ok && c0 != Condition::Op::True) {
            if (c->children.size() < 1) ok = false;
            else if (c->children[0]->op != c0) ok = false;
        }
        if (ok && c1 != Condition::Op::True) {
            if (c->children.size() < 2) ok = false;
            else if (c->children[1]->op != c1) ok = false;
        }
        std::string lbl = std::string{label} + ": " + std::string{input};
        test::check(lbl.c_str(), ok,
                   ok ? c->print() : "wrong shape: " + c->print());
    };

    // S-01: single comparison
    expect_struct("S-01", "x == 3", Condition::Op::Eq);
    // S-02: comparisons bind tighter than &&
    expect_struct("S-02", "a < b && c > d", Condition::Op::And,
                  Condition::Op::Lt, Condition::Op::Gt);
    // S-03: ! is looser than comparison: !a == b → Not(Eq(a, b))
    {
        auto c = parse_condition("!a == b");
        test::check("S-03: !a == b", c->op == Condition::Op::Not
                       && c->sub->op == Condition::Op::Eq,
                   c->print());
    }
    // S-04: && binds tighter than ||:
    //   a > 0 || b > 0 && c > 0  →  Or(Gt, And(Gt, Gt))
    {
        auto c = parse_condition("a > 0 || b > 0 && c > 0");
        test::check("S-04: && binds tighter than ||",
                   c->op == Condition::Op::Or && c->children.size() == 2
                       && c->children[0]->op == Condition::Op::Gt
                       && c->children[1]->op == Condition::Op::And
                       && c->children[1]->children.size() == 2,
                   c->print());
    }
    // S-05: disjunction of atoms
    expect_struct("S-05", "x > 1 || x < -1", Condition::Op::Or,
                  Condition::Op::Gt, Condition::Op::Lt);
    // S-06: boolean keywords
    {
        auto t = parse_condition("True");
        auto f = parse_condition("False");
        test::check("S-06: True / False",
                   t->op == Condition::Op::True && f->op == Condition::Op::False,
                   t->print() + " / " + f->print());
    }
    // S-07: the worked example parses (atom + two inequalities)
    {
        auto c = parse_condition("x^2 + 2 y^3 == 3681 && x > 0 && y > 0");
        test::check("S-07: parse the worked example",
                   c->op == Condition::Op::And && c->children.size() == 3
                       && c->children[0]->op == Condition::Op::Eq,
                   c->print());
    }
    // S-08: arithmetic is unchanged — parse() still rejects conditions
    {
        bool threw = false;
        try { (void)parse("x == 3"); } catch (const std::exception&) { threw = true; }
        test::check("S-08: parse() rejects conditions", threw);
    }

    // ── Solver: the worked example ─────────────────────────────────────────

    // S-09: x^2 + 2 y^3 == 3681, x > 0, y > 0 — complete solve
    auto example = parse_condition("x^2 + 2 y^3 == 3681 && x > 0 && y > 0");
    auto r9 = solve_systems(example->clone(), {"x", "y"});
    {
        bool ok = r9.status == SystemStatus::Solved && r9.solutions.size() == 3;
        if (ok) {
            auto& a = r9.solutions[0];
            auto& b = r9.solutions[1];
            auto& d = r9.solutions[2];
            ok = (a.at("x") == 15 && a.at("y") == 12
                  && b.at("x") == 41 && b.at("y") == 10
                  && d.at("x") == 57 && d.at("y") == 6);
        }
        test::check("S-09: worked example complete", ok,
                   ok ? "x = 15, y = 12 ; x = 41, y = 10 ; x = 57, y = 6"
                     : r9.print_summary());
    }
    // S-10: derived boxes — the even-power annulus rule (x^2 = t) derives only
    // an UPPER bound on x; the annulus lower bound is a documented skipped
    // limitation, so x keeps the lower bound the inequalities give (1) while
    // y converges fully: x ∈ [1, 57], y ∈ [6, 12].
    {
        auto& bx = r9.boxes.at("x");
        auto& by = r9.boxes.at("y");
        bool ok = bx.lo == 1 && bx.hi == 57 && by.lo == 6 && by.hi == 12;
        test::check("S-10: fixpoint boxes", ok,
                     "x " + bx.print() + ", y " + by.print());
    }
    // S-11: independent re-verification of every solution against the
    // ORIGINAL condition (the test's own substitution, not the solver's).
    {
        bool ok = true;
        for (auto& a : r9.solutions) {
            std::map<std::string, std::int64_t> val;
            for (auto& [v, c] : a) val[v] = c;
            if (auto h = evaluate_condition(*example, val)) ok = *h;
            else ok = false;
        }
        test::check("S-11: solutions re-verify against the original", ok);
    }
    // S-12: determinism — a second run gives the identical result
    {
        auto r2 = solve_systems(example->clone(), {"x", "y"});
        test::check("S-12: deterministic rerun",
                   r2.solutions == r9.solutions && r2.search_states == r9.search_states);
    }

    // ── Solver: small classical systems ────────────────────────────────────

    auto expect_solved = [](const char* label, const char* input,
                             const std::vector<std::string>& vars,
                             std::vector<std::map<std::string, std::int64_t>> expected)
        -> SystemResult {
        auto r = solve_systems(parse_condition(input), vars);
        bool ok = r.status == SystemStatus::Solved && r.solutions.size() == expected.size();
        if (ok) {
            for (std::size_t i = 0; i < expected.size(); ++i)
                if (r.solutions[i] != expected[i]) { ok = false; break; }
        }
        if (!ok) {
            std::cerr << "FAIL " << label << ": " << input << " →\n"
                      << r.print_summary() << "  (expected " << expected.size()
                      << " solutions)\n";
            ++test::g_failures;
        } else {
            std::cout << "  " << label << ": " << input << " → "
                      << r.solutions.size() << " solution(s)\n";
        }
        return r;
    };

    // S-13: univariate quadratic (integer roots)
    expect_solved("S-13", "x*x - 5*x + 6 == 0", {"x"},
                  { {{"x", 2}}, {{"x", 3}} });
    // S-14: two linear equations
    expect_solved("S-14", "x + y == 5 && x - y == 1", {"x", "y"},
                  { {{"x", 3}, {"y", 2}} });
    // S-15: exact division by a constant is supported (x/2 == 3 → x = 6)
    expect_solved("S-15", "x/2 == 3", {"x"}, { {{"x", 6}} });
    // S-16: disjunction of atoms
    expect_solved("S-16", "(x == 1 || x == 2) && y == 0", {"x", "y"},
                  { {{"x", 1}, {"y", 0}}, {{"x", 2}, {"y", 0}} });
    // S-17: Ne excludes one branch (x^2 == 9, x != 3 → x = -3)
    expect_solved("S-17", "x*x == 9 && x != 3", {"x"}, { {{"x", -3}} });
    // S-18: linear inequality bound (x + 5 <= 0, x >= -7 → x ∈ {-7,-6,-5})
    expect_solved("S-18", "x + 5 <= 0 && x >= -7", {"x"},
                  { {{"x", -7}}, {{"x", -6}}, {{"x", -5}} });
    // S-19: parity — x^2 == 2 has no integer solution
    {
        auto r = solve_systems(parse_condition("x*x == 2"), {"x"});
        test::check("S-19: x^2 == 2 → NoSolutions",
                   r.status == SystemStatus::NoSolutions, r.print_summary());
    }
    // S-20: derived contradiction (x^2 + y^2 == -1)
    {
        auto r = solve_systems(parse_condition("x*x + y*y == -1"), {"x", "y"});
        test::check("S-20: x^2 + y^2 == -1 → NoSolutions",
                   r.status == SystemStatus::NoSolutions, r.print_summary());
    }
    // S-21: contradictory inequalities (x > 2 && x < 1)
    {
        auto r = solve_systems(parse_condition("x > 2 && x < 1"), {"x"});
        test::check("S-21: x > 2 && x < 1 → NoSolutions",
                   r.status == SystemStatus::NoSolutions, r.print_summary());
    }
    // S-22: unbounded variable → honest Indeterminate, never a false Solved
    {
        auto r = solve_systems(parse_condition("x + y == 1"), {"x", "y"});
        test::check("S-22: x + y == 1 → Indeterminate(UnboundedVariable)",
                   r.status == SystemStatus::Indeterminate
                       && r.reason == SystemReason::UnboundedVariable,
                   r.print_summary());
    }
    // S-23: function call → unsupported expression (grammar gate)
    {
        auto r = solve_systems(parse_condition("sin(x) == 0 && x > -4 && x < 4"),
                                {"x"});
        test::check("S-23: sin(x) == 0 → Indeterminate(UnsupportedExpression)",
                   r.status == SystemStatus::Indeterminate
                       && r.reason == SystemReason::UnsupportedExpression
                       && !r.blocked_detail.empty(),
                   r.print_summary());
    }
    // S-24: Real leaf → unsupported (IEEE-754 gate, equality-engine pattern)
    {
        auto r = solve_systems(parse_condition("x == 2.5"), {"x"});
        test::check("S-24: x == 2.5 → Indeterminate(UnsupportedExpression)",
                   r.status == SystemStatus::Indeterminate
                       && r.reason == SystemReason::UnsupportedExpression,
                   r.print_summary());
    }
    // S-25: free variable outside the query list is a programming error
    {
        bool threw = false;
        try { (void)solve_systems(parse_condition("z > 0"), {"x", "y"}); }
        catch (const std::exception&) { threw = true; }
        test::check("S-25: unlisted free variable throws", threw);
    }
    // S-26: division by a variable → unsupported (rational function)
    {
        auto r = solve_systems(parse_condition("x/y == 2"), {"x", "y"});
        test::check("S-26: x/y == 2 → Indeterminate(UnsupportedExpression)",
                   r.status == SystemStatus::Indeterminate
                       && r.reason == SystemReason::UnsupportedExpression,
                   r.print_summary());
    }
    // S-27: budget stop is honest (Indeterminate + partial solutions kept).
    // Both variables are bounded (x ∈ [-19,19], y ∈ [-19,19]) with 39·39
    // states — a 5-state budget cuts the search mid-sweep.
    {
        SearchLimits lim;
        lim.max_search_states = 5;
        auto r = solve_systems(
            parse_condition("x > -20 && x < 20 && y > -20 && y < 20 && x + y == 0"),
            {"x", "y"}, NumberDomain::Integers, lim);
        test::check("S-27: tiny budget → Indeterminate(ResourceLimit)",
                   r.status == SystemStatus::Indeterminate
                       && r.reason == SystemReason::ResourceLimit
                       && r.budget_stop,
                   r.print_summary());
    }
    // S-28: solution cap (x*y == 0 over a small box, cap 2 of 3 solutions)
    {
        SearchLimits lim;
        lim.max_solutions = 2;
        auto r = solve_systems(
            parse_condition("x*y == 0 && x > 0 && x < 4 && y > -1 && y < 2"),
            {"x", "y"}, NumberDomain::Integers, lim);
        test::check("S-28: max_solutions=2 → Indeterminate(ResourceLimit), partial",
                   r.status == SystemStatus::Indeterminate
                       && r.reason == SystemReason::ResourceLimit
                       && r.solutions.size() == 2,
                   r.print_summary());
    }
    // S-29: Not normalization — !x == 3 is solved as x != 3 (with a box)
    expect_solved("S-29", "!x == 3 && x > 0 && x < 5", {"x"},
                  { {{"x", 1}}, {{"x", 2}}, {{"x", 4}} });

    std::cout << "  systems section done\n";
}

}  // namespace expr_tests
