// Expression tests — Rewrite engine (Phase F).
// Tests the general term-rewriting infrastructure: RewriteRule, RuleSet,
// RewriteContext, apply_rules, with basic algebraic identities, conditional
// rules, cascading rewrites, and budget-enforced termination.
#include "expression_framework.hpp"

#include <algebra/rewrite/rewrite.hpp>

#include <iostream>
#include <set>
#include <string>

namespace expr_tests {

auto run_rewrite() -> void {
    using namespace algebra;

    // ═════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Rewrite engine: basic identities ==\n";
    // ═════════════════════════════════════════════════════════════════════════

    // A minimal algebraic rule set: identities + like-term combination.
    RuleSet rs;
    rs.name = "algebraic identities";
    rs.description = "Basic algebraic rewrite rules (x+0→x, x*1→x, a+a→2a, ...)";

    // x + 0 → x   (0 is a literal, x is a metavariable)
    rs.rules.push_back(RewriteRule{
        "zero_add",
        Expr::add(Expr::variable("x"), Expr::number_int(0)),
        Expr::variable("x"),
        {"x"}
    });

    // 0 + x → x
    rs.rules.push_back(RewriteRule{
        "add_zero",
        Expr::add(Expr::number_int(0), Expr::variable("x")),
        Expr::variable("x"),
        {"x"}
    });

    // x * 1 → x
    rs.rules.push_back(RewriteRule{
        "one_mul",
        Expr::mul(Expr::variable("x"), Expr::number_int(1)),
        Expr::variable("x"),
        {"x"}
    });

    // 1 * x → x
    rs.rules.push_back(RewriteRule{
        "mul_one",
        Expr::mul(Expr::number_int(1), Expr::variable("x")),
        Expr::variable("x"),
        {"x"}
    });

    // x * 0 → 0
    rs.rules.push_back(RewriteRule{
        "zero_mul",
        Expr::mul(Expr::variable("x"), Expr::number_int(0)),
        Expr::number_int(0),
        {"x"}
    });

    // 0 * x → 0
    rs.rules.push_back(RewriteRule{
        "mul_zero",
        Expr::mul(Expr::number_int(0), Expr::variable("x")),
        Expr::number_int(0),
        {"x"}
    });

    // -(-x) → x
    rs.rules.push_back(RewriteRule{
        "neg_neg",
        Expr::neg(Expr::neg(Expr::variable("x"))),
        Expr::variable("x"),
        {"x"}
    });

    // x - x → 0
    rs.rules.push_back(RewriteRule{
        "sub_self",
        Expr::sub(Expr::variable("x"), Expr::variable("x")),
        Expr::number_int(0),
        {"x"}
    });

    // x / 1 → x
    rs.rules.push_back(RewriteRule{
        "div_one",
        Expr::div(Expr::variable("x"), Expr::number_int(1)),
        Expr::variable("x"),
        {"x"}
    });

    // x^1 → x
    rs.rules.push_back(RewriteRule{
        "pow_one",
        Expr::pow(Expr::variable("x"), Expr::number_int(1)),
        Expr::variable("x"),
        {"x"}
    });

    // x^0 → 1
    rs.rules.push_back(RewriteRule{
        "pow_zero",
        Expr::pow(Expr::variable("x"), Expr::number_int(0)),
        Expr::number_int(1),
        {"x"}
    });

    // a + a → 2*a  (metavariable used twice — must bind to same tree)
    rs.rules.push_back(RewriteRule{
        "combine_like",
        Expr::add(Expr::variable("a"), Expr::variable("a")),
        Expr::mul(Expr::number_int(2), Expr::variable("a")),
        {"a"}
    });

    // a * a → a^2
    rs.rules.push_back(RewriteRule{
        "square",
        Expr::mul(Expr::variable("a"), Expr::variable("a")),
        Expr::pow(Expr::variable("a"), Expr::number_int(2)),
        {"a"}
    });

    RewriteContext ctx;
    ctx.name = "algebraic identities";
    ctx.max_steps = 50;
    ctx.max_rule_firings = 1000;

    // x + 0 → x
    {
        auto e = parse("x + 0");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "x");
        test::check("rewrite: x+0 → x", ok, s);
    }

    // 0 + x → x
    {
        auto e = parse("0 + x");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "x");
        test::check("rewrite: 0+x → x", ok, s);
    }

    // x * 1 → x
    {
        auto e = parse("x * 1");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "x");
        test::check("rewrite: x*1 → x", ok, s);
    }

    // 1 * x → x
    {
        auto e = parse("1 * x");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "x");
        test::check("rewrite: 1*x → x", ok, s);
    }

    // x * 0 → 0
    {
        auto e = parse("x * 0");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "0");
        test::check("rewrite: x*0 → 0", ok, s);
    }

    // 0 * x → 0
    {
        auto e = parse("0 * x");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "0");
        test::check("rewrite: 0*x → 0", ok, s);
    }

    // -(-x) → x
    {
        auto e = parse("-(-x)");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "x");
        test::check("rewrite: -(-x) → x", ok, s);
    }

    // x - x → 0
    {
        auto e = parse("x - x");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "0");
        test::check("rewrite: x-x → 0", ok, s);
    }

    // x / 1 → x
    {
        auto e = parse("x / 1");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "x");
        test::check("rewrite: x/1 → x", ok, s);
    }

    // x^1 → x
    {
        auto e = parse("x^1");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "x");
        test::check("rewrite: x^1 → x", ok, s);
    }

    // x^0 → 1
    {
        auto e = parse("x^0");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "1");
        test::check("rewrite: x^0 → 1", ok, s);
    }

    // x + x → 2x (metavariable used twice — implicit multiplication, no space)
    {
        auto e = parse("x + x");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "2x");
        test::check("rewrite: x+x → 2x (metavariable twice)", ok, s);
    }

    // x * x → x^2 (metavariable used twice)
    {
        auto e = parse("x * x");
        auto [r, firings] = apply_rules(std::move(e), rs, ctx);
        auto s = r->print();
        bool ok = (s == "x^2");
        test::check("rewrite: x*x → x^2 (metavariable twice)", ok, s);
    }

    // ═════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Rewrite engine: conditions ==\n";
    // ═════════════════════════════════════════════════════════════════════════

    // A rule with a condition: x / x → 1 only when x is a non-zero number.
    // The condition checks that the bound variable is a numeric literal != 0.
    RuleSet rs2;
    rs2.name = "conditional rules";
    rs2.description = "Rules guarded by conditions on the bindings";

    rs2.rules.push_back(RewriteRule{
        "div_self_nonzero",
        Expr::div(Expr::variable("x"), Expr::variable("x")),
        Expr::number_int(1),
        {"x"},
        [](const Expr& /*expr*/, const MatchResult& bindings) -> bool {
            // The bound x must be a non-zero number.
            auto it = bindings.bindings.find("x");
            if (it == bindings.bindings.end()) return false;
            const auto& bound = *it->second;
            if (bound.op != Expr::Op::Number) return false;
            return bound.num() != NumValue{std::int64_t{0}};
        }
    });

    RewriteContext ctx2;
    ctx2.name = "conditional rules";
    ctx2.max_steps = 50;
    ctx2.max_rule_firings = 1000;

    // 5 / 5 → 1 (x is a non-zero number)
    {
        auto e = parse("5 / 5");
        auto [r, firings] = apply_rules(std::move(e), rs2, ctx2);
        auto s = r->print();
        bool ok = (s == "1");
        test::check("rewrite cond: 5/5 → 1 (x=5 nonzero)", ok, s);
    }

    // x / x does NOT fire (x is a variable, not a number)
    {
        auto e = parse("x / x");
        auto [r, firings] = apply_rules(std::move(e), rs2, ctx2);
        auto s = r->print();
        bool ok = (s == "x / x");
        test::check("rewrite cond: x/x stays (x is variable)", ok, s);
    }

    // 0 / 0 does NOT fire (x is zero)
    {
        auto e = parse("0 / 0");
        auto [r, firings] = apply_rules(std::move(e), rs2, ctx2);
        auto s = r->print();
        bool ok = (s == "0 / 0");
        test::check("rewrite cond: 0/0 stays (x=0)", ok, s);
    }

    // ═════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Rewrite engine: cascading ==\n";
    // ═════════════════════════════════════════════════════════════════════════

    // Rules that cascade: x + 0 → x, then x * 1 → x.
    // Expression: (x + 0) * 1 → x * 1 → x
    RuleSet rs3;
    rs3.name = "cascading rules";
    rs3.description = "Rules that cascade: the output of one rule matches another";

    rs3.rules.push_back(RewriteRule{
        "zero_add",
        Expr::add(Expr::variable("x"), Expr::number_int(0)),
        Expr::variable("x"),
        {"x"}
    });
    rs3.rules.push_back(RewriteRule{
        "one_mul",
        Expr::mul(Expr::variable("x"), Expr::number_int(1)),
        Expr::variable("x"),
        {"x"}
    });

    RewriteContext ctx3;
    ctx3.name = "cascading rules";
    ctx3.max_steps = 50;
    ctx3.max_rule_firings = 1000;

    // (x + 0) * 1 → x
    {
        auto e = parse("(x + 0) * 1");
        auto [r, firings] = apply_rules(std::move(e), rs3, ctx3);
        auto s = r->print();
        bool ok = (s == "x");
        test::check("rewrite cascade: (x+0)*1 → x", ok, s);
    }

    // ═════════════════════════════════════════════════════════════════════════
    std::cout << "\n== Rewrite engine: budgets and termination ==\n";
    // ═════════════════════════════════════════════════════════════════════════

    // A rule that cycles: x → y, y → x. With a budget, this terminates.
    RuleSet rs_cycle;
    rs_cycle.name = "cycling rules (bounded)";
    rs_cycle.description = "Rules that would cycle without a budget";

    rs_cycle.rules.push_back(RewriteRule{
        "x_to_y",
        Expr::variable("x"),
        Expr::variable("y"),
        {"x"}
    });
    rs_cycle.rules.push_back(RewriteRule{
        "y_to_x",
        Expr::variable("y"),
        Expr::variable("x"),
        {"y"}
    });

    RewriteContext ctx_cycle;
    ctx_cycle.name = "cycling rules";
    ctx_cycle.max_steps = 5;
    ctx_cycle.max_rule_firings = 10;

    // Cycling rules terminate (budget stops them) — just check no crash.
    {
        auto e = parse("x");
        auto [r, firings] = apply_rules(std::move(e), rs_cycle, ctx_cycle);
        auto s = r->print();
        test::check_structure("rewrite: cycling rules terminate (budgeted)",
                              true, "budgeted cycling rules did not crash; result=" + s);
    }

    // Zero-rule set is a no-op
    {
        RuleSet empty;
        empty.name = "empty";
        empty.description = "no rules";

        RewriteContext ctx_empty;
        ctx_empty.name = "empty rules";
        ctx_empty.max_steps = 10;
        ctx_empty.max_rule_firings = 100;

        auto e = parse("x + 1");
        auto [r, firings] = apply_rules(std::move(e), empty, ctx_empty);
        auto s = r->print();
        bool ok = (s == "x + 1");
        test::check("rewrite: empty rule set is no-op", ok, s);
    }

    // Rule set with no matching rules is a no-op
    {
        RuleSet rs_no_match;
        rs_no_match.name = "no match";
        rs_no_match.description = "rules that never match";
        // Rule matches a * b, but the test expression is x + 1 (an Add).
        rs_no_match.rules.push_back(RewriteRule{
            "never_fires",
            Expr::mul(Expr::variable("a"), Expr::variable("b")),
            Expr::variable("a"),
            {"a", "b"}
        });

        RewriteContext ctx_nm;
        ctx_nm.name = "no match";
        ctx_nm.max_steps = 10;
        ctx_nm.max_rule_firings = 100;

        auto e = parse("x + 1");
        auto [r, firings] = apply_rules(std::move(e), rs_no_match, ctx_nm);
        auto s = r->print();
        bool ok = (s == "x + 1");
        test::check("rewrite: no matching rules is no-op", ok, s);
    }

    // First-match-wins: rules tried in order
    {
        RuleSet rs_order;
        rs_order.name = "rule order";
        rs_order.description = "first matching rule wins";

        // Rule 1: x + 0 → x (matches x+0 positionally)
        // Rule 2: a + b → a (matches any add, but rule 1 fires first when applicable)
        rs_order.rules.push_back(RewriteRule{
            "zero_add",
            Expr::add(Expr::variable("x"), Expr::number_int(0)),
            Expr::variable("x"),
            {"x"}
        });
        rs_order.rules.push_back(RewriteRule{
            "add_left",
            Expr::add(Expr::variable("a"), Expr::variable("b")),
            Expr::variable("a"),
            {"a", "b"}
        });

        RewriteContext ctx_ord;
        ctx_ord.name = "rule order";
        ctx_ord.max_steps = 10;
        ctx_ord.max_rule_firings = 100;

        // x + 0: rule 1 matches first (x+0 pattern), so x+0 → x.
        auto e = parse("x + 0");
        auto [r, firings] = apply_rules(std::move(e), rs_order, ctx_ord);
        auto s = r->print();
        bool ok = (s == "x");
        test::check("rewrite: first-match-wins (x+0 → x)", ok, s);

        // 0 + x: rule 1 (x+0) does NOT match (0+x ≠ x+0 positionally).
        // Rule 2 (a+b → a) matches with a=0, b=x, so 0+x → 0.
        auto e2 = parse("0 + x");
        auto [r2, firings2] = apply_rules(std::move(e2), rs_order, ctx_ord);
        auto s2 = r2->print();
        bool ok2 = (s2 == "0");
        test::check("rewrite: first-match-wins (0+x → 0 via rule 2)", ok2, s2);
    }

    std::cout << "\n  all rewrite engine tests complete\n";
}

}  // namespace expr_tests
