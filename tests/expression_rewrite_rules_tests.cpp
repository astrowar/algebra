// ── Rule contracts (spec Regras_Transformacao_Funcoes_e_Testes.md) ─────────────
// Steps 1–3 of the implementation order:
//   MT-01..MT-12  — matching & instantiation (Pattern identity, templates,
//                  simultaneous single-pass instantiation, rule creation)
//   TR-01..TR-14  — traversal, simultaneity and priority (Replace at the
//                  root; ReplaceAll top-down, first approved rule per
//                  position, no cascade, no parent re-test in the same pass).
//                  TR-05 and TR-10 are ReplaceRepeated (FixedPoint looping).
//   RR-01..RR-04  — ReplaceRepeated terminal conditions: FixedPoint,
//                  CycleDetected and ResourceLimit are distinct; a pass
//                  truncated by the shared budget is discarded.
//
// ASTs are built directly (no parser) so the tests exercise the rule
// machinery, not string parsing.
#include "framework.hpp"

#include <algebra/expr/expr.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/rewrite/replace.hpp>
#include <algebra/rewrite/rule.hpp>

#include <set>
#include <string>
#include <utility>
#include <vector>

namespace test {

using namespace algebra;

// ── AST builders ────────────────────────────────────────────────────────────
static auto V(std::string_view n) -> UExpr { return Expr::variable(n); }
static auto N(std::int64_t v) -> UExpr { return Expr::number_int(v); }
template <class... As>
static auto A(std::string_view name, As&&... a) -> UExpr {
    std::vector<UExpr> args;
    (args.push_back(std::move(a)), ...);
    return Expr::apply(name, std::move(args));
}
static auto ADD(UExpr l, UExpr r) -> UExpr {
    return Expr::add(std::move(l), std::move(r));
}

// Validated rule for the tests: compiles both sides; a rejection here is a
// harness bug, reported as a failure.
static auto mk_rule(std::string_view name, UExpr p, std::set<std::string> pm,
                   UExpr t, std::set<std::string> tm) -> Rule {
    auto r = make_rule(std::move(p), std::move(pm), std::move(t), std::move(tm),
                       std::string(name));
    if (!r)
        fail("rule '" + std::string(name) + "'", "rejected at creation");
    if (!r) return Rule{};
    return std::move(*r);
}

// Rule is move-only; push_back keeps vector<Rule> well-formed.
template <class... Rs>
static auto mk_rules(Rs&&... rs) -> std::vector<Rule> {
    std::vector<Rule> out;
    (out.push_back(std::move(rs)), ...);
    return out;
}

enum class Op { Root, All };

// Common expectation: run the operation on a copy of `input`, check the
// structural result, the changed flag, the stop status and that the original
// input is untouched (no mutation).
static auto expect_result(const char* id, Op op, const Expr& input,
                         const std::vector<Rule>& rules, const Expr& expected,
                         bool expect_changed) -> void {
    auto before = input.clone();
    RewriteResult r = (op == Op::Root) ? replace(UExpr(input.clone()), rules)
                                       : replace_all(UExpr(input.clone()), rules);
    bool ok = (r.changed == expect_changed) &&
              (r.stop == RewriteStop::SinglePass) &&
              structurally_equal(*r.expression, expected) &&
              structurally_equal(input, *before);
    check(id, ok, std::string("got ") + r.expression->print() +
                            (r.changed ? " (changed)" : " (unchanged)"));
}

static auto stop_name(RewriteStop s) -> std::string {
    switch (s) {
        case RewriteStop::SinglePass:    return "SinglePass";
        case RewriteStop::FixedPoint:    return "FixedPoint";
        case RewriteStop::CycleDetected: return "CycleDetected";
        case RewriteStop::ResourceLimit: return "ResourceLimit";
        case RewriteStop::Unsupported:   return "Unsupported";
    }
    return "?";
}

// ReplaceRepeated expectation: run replace_repeated on a copy of `input` and
// check the result tree, the stop status, and that the input is untouched.
static auto expect_repeated(const char* id, const Expr& input,
                            const std::vector<Rule>& rules, const Expr& expected,
                            RewriteStop expect_stop,
                            RepeatedOptions opts = {}) -> void {
    auto before = input.clone();
    RewriteResult r = replace_repeated(UExpr(input.clone()), rules, opts);
    bool ok = (r.stop == expect_stop) &&
              structurally_equal(*r.expression, expected) &&
              structurally_equal(input, *before);
    check(id, ok, "stop=" + stop_name(r.stop) + " (want " +
              stop_name(expect_stop) + "), got " + r.expression->print());
}

// MT suite ────────────────────────────────────────────────────────────────────
static auto mt_suite() -> void {
    // MT-01  f[x]  ~  f[$u] -> $u                ⇒  x
    {
        auto rules =
            mk_rules(mk_rule("MT-01", A("f", V("u")), {"u"}, V("u"), {"u"}));
        expect_result("MT-01", Op::Root, *A("f", V("x")), rules, *V("x"), true);
    }
    // MT-02  f[x+y] ~ f[$u] -> g[$u]             ⇒  g[x+y], association preserved
    {
        auto rules = mk_rules(
            mk_rule("MT-02", A("f", V("u")), {"u"}, A("g", V("u")), {"u"}));
        auto input = A("f", ADD(V("x"), V("y")));
        auto expected = A("g", ADD(V("x"), V("y")));
        expect_result("MT-02", Op::Root, *input, rules, *expected, true);
    }
    // MT-03  f[x,x] ~ f[$u,$u] -> same[$u]      ⇒  same[x]
    {
        auto rules = mk_rules(
            mk_rule("MT-03", A("f", V("u"), V("u")), {"u"},
                    A("same", V("u")), {"u"}));
        expect_result("MT-03", Op::Root, *A("f", V("x"), V("x")), rules,
                      *A("same", V("x")), true);
    }
    // MT-04  f[x,y] ~ f[$u,$u]                   ⇒  no application
    {
        auto rules = mk_rules(
            mk_rule("MT-04", A("f", V("u"), V("u")), {"u"},
                    A("same", V("u")), {"u"}));
        auto input = A("f", V("x"), V("y"));
        expect_result("MT-04", Op::Root, *input, rules, *input, false);
    }
    // MT-05  f[x+y,y+x] ~ f[$u,$u]              ⇒  no application (no commutativity)
    {
        auto rules = mk_rules(
            mk_rule("MT-05", A("f", V("u"), V("u")), {"u"}, N(1), {}));
        auto input = A("f", ADD(V("x"), V("y")), ADD(V("y"), V("x")));
        expect_result("MT-05", Op::Root, *input, rules, *input, false);
    }
    // MT-06  f[x,y] ~ f[$u,$v] -> g[$v,$u]      ⇒  g[y,x]
    {
        auto rules = mk_rules(
            mk_rule("MT-06", A("f", V("u"), V("v")), {"u", "v"},
                    A("g", V("v"), V("u")), {"u", "v"}));
        expect_result("MT-06", Op::Root, *A("f", V("x"), V("y")), rules,
                      *A("g", V("y"), V("x")), true);
    }
    // MT-07  f[x,y,z] ~ f[$u,$v]                ⇒  no application (arity)
    {
        auto rules = mk_rules(
            mk_rule("MT-07", A("f", V("u"), V("v")), {"u", "v"}, N(0), {}));
        auto input = A("f", V("x"), V("y"), V("z"));
        expect_result("MT-07", Op::Root, *input, rules, *input, false);
    }
    // MT-08  g[x] ~ f[$u]                        ⇒  no application (name)
    {
        auto rules = mk_rules(mk_rule("MT-08", A("f", V("u")), {"u"}, N(0), {}));
        auto input = A("g", V("x"));
        expect_result("MT-08", Op::Root, *input, rules, *input, false);
    }
    // MT-09  x+y  ~  x -> z (literal symbol rule at the root)  ⇒  no application
    {
        auto rules = mk_rules(mk_rule("MT-09", V("x"), {}, V("z"), {}));
        auto input = ADD(V("x"), V("y"));
        expect_result("MT-09", Op::Root, *input, rules, *input, false);
    }
    // MT-10  f[$u] -> g[$missing]               ⇒  rejected at rule creation
    {
        auto r = make_rule(A("f", V("u")), {"u"}, A("g", V("missing")),
                           {"missing"}, "MT-10");
        check("MT-10", !r.has_value(),
              "rule with a free template metavariable must be rejected");
    }
    // MT-11  f[x] ~ f[$u] -> g[$u,$u]          ⇒  g[x,x]; two independent trees
    {
        auto rules = mk_rules(
            mk_rule("MT-11", A("f", V("u")), {"u"}, A("g", V("u"), V("u")),
                    {"u"}));
        auto input = A("f", V("x"));
        auto before = input->clone();
        auto res = replace(UExpr(input->clone()), rules);
        auto& g = *res.expression;
        bool ok = res.changed && g.op == Expr::Op::Apply && g.name() == "g" &&
                 g.args().size() == 2 && structurally_equal(*g.args()[0], *V("x")) &&
                 structurally_equal(*g.args()[1], *V("x")) &&
                 structurally_equal(*input, *before);
        if (ok) {
            // Independent ownership: mutating one captured copy leaves the
            // other (and the input) intact.
            g.args()[0] = N(42);
            ok = structurally_equal(*g.args()[1], *V("x")) &&
                 !structurally_equal(*g.args()[1], *N(42)) &&
                 structurally_equal(*input, *before);
        }
        check("MT-11", ok,
              "g[x,x] expected with independent clones, got " + g.print());
    }
    // MT-12  x+(y+z) ~ (u+v)+w                 ⇒  no match (no associativity)
    {
        auto rules = mk_rules(
            mk_rule("MT-12", ADD(ADD(V("u"), V("v")), V("w")),
                    {"u", "v", "w"}, N(0), {}));
        auto input = ADD(V("x"), ADD(V("y"), V("z")));
        expect_result("MT-12", Op::Root, *input, rules, *input, false);
    }
}

// TR suite ────────────────────────────────────────────────────────────────────
static auto tr_suite() -> void {
    // TR-01  Replace(f[x], x->y)               ⇒  f[x]  (root only, no recursion)
    {
        auto rules = mk_rules(mk_rule("TR-01", V("x"), {}, V("y"), {}));
        auto input = A("f", V("x"));
        expect_result("TR-01", Op::Root, *input, rules, *input, false);
    }
    // TR-02  RA(f[x], x->y)                    ⇒  f[y]
    {
        auto rules = mk_rules(mk_rule("TR-02", V("x"), {}, V("y"), {}));
        auto input = A("f", V("x"));
        expect_result("TR-02", Op::All, *input, rules, *A("f", V("y")), true);
    }
    // TR-03  Replace(f[x], f[$u]->g[$u])       ⇒  g[x]
    {
        auto rules = mk_rules(
            mk_rule("TR-03", A("f", V("u")), {"u"}, A("g", V("u")), {"u"}));
        auto input = A("f", V("x"));
        expect_result("TR-03", Op::Root, *input, rules, *A("g", V("x")), true);
    }
    // TR-04  RA(x, [x->y, y->z])               ⇒  y  (first rule only)
    {
        auto rules = mk_rules(mk_rule("TR-04a", V("x"), {}, V("y"), {}),
                              mk_rule("TR-04b", V("y"), {}, V("z"), {}));
        auto input = V("x");
        expect_result("TR-04", Op::All, *input, rules, *V("y"), true);
    }
    // TR-05  RR(x, [x->y, y->z])                 ⇒  z, FixedPoint (ReplaceRepeated)
    {
        auto rules = mk_rules(mk_rule("TR-05a", V("x"), {}, V("y"), {}),
                              mk_rule("TR-05b", V("y"), {}, V("z"), {}));
        expect_repeated("TR-05", *V("x"), rules, *V("z"),
                        RewriteStop::FixedPoint);
    }
    // TR-06  RA(pair[x,y], [x->y, y->x])       ⇒  pair[y,x], no cascade
    {
        auto rules = mk_rules(mk_rule("TR-06a", V("x"), {}, V("y"), {}),
                              mk_rule("TR-06b", V("y"), {}, V("x"), {}));
        auto input = A("pair", V("x"), V("y"));
        expect_result("TR-06", Op::All, *input, rules,
                     *A("pair", V("y"), V("x")), true);
    }
    // TR-07  RA(h[h[x]], h[$u]->g[$u])         ⇒  g[h[x]], not g[g[x]]
    {
        auto rules = mk_rules(
            mk_rule("TR-07", A("h", V("u")), {"u"}, A("g", V("u")), {"u"}));
        auto input = A("h", A("h", V("x")));
        auto expected = A("g", A("h", V("x")));
        expect_result("TR-07", Op::All, *input, rules, *expected, true);
    }
    // TR-08  RA(x+y, [x+y->a, x->b])           ⇒  a  (parent replaced before children)
    {
        auto rules = mk_rules(
            mk_rule("TR-08a", ADD(V("x"), V("y")), {}, V("a"), {}),
            mk_rule("TR-08b", V("x"), {}, V("b"), {}));
        auto input = ADD(V("x"), V("y"));
        expect_result("TR-08", Op::All, *input, rules, *V("a"), true);
    }
    // TR-09  RA(f[x], [x->y, f[y]->z])         ⇒  f[y]; parent not re-tested
    {
        auto rules = mk_rules(
            mk_rule("TR-09a", V("x"), {}, V("y"), {}),
            mk_rule("TR-09b", A("f", V("y")), {}, V("z"), {}));
        auto input = A("f", V("x"));
        expect_result("TR-09", Op::All, *input, rules, *A("f", V("y")), true);
    }
    // TR-10  RR(f[x], [x->y, f[y]->z])         ⇒  z, FixedPoint (ReplaceRepeated)
    {
        auto rules = mk_rules(mk_rule("TR-10a", V("x"), {}, V("y"), {}),
                              mk_rule("TR-10b", A("f", V("y")), {}, V("z"), {}));
        expect_repeated("TR-10", *A("f", V("x")), rules, *V("z"),
                        RewriteStop::FixedPoint);
    }
    // TR-11  Replace(f[x], [f[$u]->a, f[x]->b])  ⇒  a  (explicit list order)
    {
        auto rules = mk_rules(
            mk_rule("TR-11a", A("f", V("u")), {"u"}, V("a"), {}),
            mk_rule("TR-11b", A("f", V("x")), {}, V("b"), {}));
        auto input = A("f", V("x"));
        expect_result("TR-11", Op::Root, *input, rules, *V("a"), true);
    }
    // TR-12  Same query, list inverted                       ⇒  b
    {
        auto rules = mk_rules(
            mk_rule("TR-12a", A("f", V("x")), {}, V("b"), {}),
            mk_rule("TR-12b", A("f", V("u")), {"u"}, V("a"), {}));
        auto input = A("f", V("x"));
        expect_result("TR-12", Op::Root, *input, rules, *V("b"), true);
    }
    // TR-13  RA(x, x->x+1)                        ⇒  x+1, no recursion into the output
    {
        auto rules = mk_rules(
            mk_rule("TR-13", V("x"), {}, ADD(V("x"), N(1)), {}));
        auto input = V("x");
        expect_result("TR-13", Op::All, *input, rules, *ADD(V("x"), N(1)),
                      true);
    }
    // TR-14  RA(f[x]+f[y], f[$u]->g[$u])         ⇒  g[x]+g[y]
    {
        auto rules = mk_rules(
            mk_rule("TR-14", A("f", V("u")), {"u"}, A("g", V("u")), {"u"}));
        auto input = ADD(A("f", V("x")), A("f", V("y")));
        auto expected = ADD(A("g", V("x")), A("g", V("y")));
        expect_result("TR-14", Op::All, *input, rules, *expected, true);
    }
}

// RR suite — ReplaceRepeated: the three terminal conditions are distinct and
// never collapsed into a fixed point (spec §4, BG-03/BG-04).
static auto rr_suite() -> void {
    test::section("ReplaceRepeated: FixedPoint / CycleDetected / ResourceLimit");
    // RR-01 (BG-03): a three-state cycle is a cycle, not a fixed point.
    {
        auto rules = mk_rules(mk_rule("RR01a", V("x"), {}, V("y"), {}),
                              mk_rule("RR01b", V("y"), {}, V("z"), {}),
                              mk_rule("RR01c", V("z"), {}, V("x"), {}));
        expect_repeated("RR-01 three-cycle -> CycleDetected", *V("x"), rules,
                        *V("x"), RewriteStop::CycleDetected);
    }
    // RR-02 (BG-04): monotone growth hits the budget, never a cycle.
    {
        auto rules = mk_rules(
            mk_rule("RR02", V("x"), {}, ADD(V("x"), N(1)), {}));
        RepeatedOptions opts{.max_passes = 4, .max_total_firings = 100000};
        auto r = replace_repeated(UExpr(V("x")), rules, opts);
        bool ok = r.stop == RewriteStop::ResourceLimit;
        check("RR-02 monotone growth -> ResourceLimit (not a cycle)", ok,
              "stop=" + stop_name(r.stop));
    }
    // RR-03: a pass truncated by the shared budget is discarded; the last
    // committed state (the input, since no full pass ran) is returned.
    {
        auto rules = mk_rules(mk_rule("RR03", V("x"), {}, ADD(V("x"), N(1)), {}));
        auto input = ADD(V("x"), V("y"));
        RepeatedOptions opts{.max_passes = 10, .max_total_firings = 1};
        auto r = replace_repeated(input->clone(), rules, opts);
        bool ok = r.stop == RewriteStop::ResourceLimit &&
                  structurally_equal(*r.expression, *input);
        check("RR-03 truncated pass discarded, last committed state kept", ok,
              "stop=" + stop_name(r.stop) + ", got " + r.expression->print());
    }
    // RR-04: a rule that no longer matches its own output is a fixed point
    // (distinct from a cycle and from a budget limit).
    {
        auto rules = mk_rules(
            mk_rule("RR04", A("f", V("u")), {"u"}, A("g", V("u")), {"u"}));
        auto r = replace_repeated(A("f", V("x")), rules);
        bool ok = r.stop == RewriteStop::FixedPoint &&
                  structurally_equal(*r.expression, *A("g", V("x")));
        check("RR-04 rule that stops matching its output is a FixedPoint", ok,
              "stop=" + stop_name(r.stop) + ", got " + r.expression->print());
    }
    // RR-05: the ExprCons fast path for state identity must not change the
    // verdict on deep states — a three-cycle over a deep tree is still a
    // cycle (interning decides identity; structural equality confirms).
    {
        auto deep = V("x");
        for (int i = 0; i < 2000; ++i)
            deep = ADD(std::move(deep), N(1));
        // A swap rule cycles f(a,b) -> f(b,a) -> f(a,b) forever: two distinct
        // deep states alternating, so the cycle check must fire.
        auto swap_rule = mk_rule("RR05x", A("f", V("u"), V("v")), {"u", "v"},
                                 A("f", V("v"), V("u")), {"u", "v"});
        auto start = A("f", deep->clone(), N(7));
        auto r = replace_repeated(std::move(start), mk_rules(std::move(swap_rule)));
        check("RR-05 deep swap cycle -> CycleDetected via interning",
              r.stop == RewriteStop::CycleDetected,
              "stop=" + stop_name(r.stop));
    }
}

} // namespace test

namespace expr_tests {

auto run_rewrite_rules() -> void {
    test::section("Rule contracts: MT (matching/instantiation) + "
                 "TR (traversal/priority) + RR (ReplaceRepeated)");
    test::mt_suite();
    test::tr_suite();
    test::rr_suite();
}

} // namespace expr_tests
