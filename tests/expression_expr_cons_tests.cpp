// Expression tests — Hash-consing (CONS) section: ExprCons interning must
// agree with structurally_equal exactly — same class, same pointer — and must
// refuse honestly over budget. The hash itself is iterative (stack-safe), so
// deep chains are part of the contract, not an afterthought.
#include "expression_framework.hpp"

#include <algebra/expr/expr_cons.hpp>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

auto run_expr_cons() -> void {
    test::section("Expression Hash-Consing (CONS)");
    using namespace algebra;

    ExprCons cons;

    // CONS-01: structurally equal trees intern to the same canonical node.
    {
        auto a = parse("x + y");
        auto b = parse("x + y");
        test::check("CONS-01 equal trees share a node",
                    a && b && cons.intern(*a) == cons.intern(*b),
                    "intern(x+y) twice -> same pointer");
    }

    // CONS-02: structural order matters — Add is ordered, no canonicalization
    // happens inside interning (that is canonicalize's job).
    {
        auto a = parse("x + y");
        auto b = parse("y + x");
        test::check("CONS-02 operand order distinguishes nodes",
                    a && b && cons.intern(*a) != cons.intern(*b),
                    "x+y vs y+x -> distinct pointers");
    }

    // CONS-03: numeric equality is kind-agnostic (NumValue::operator==), so
    // 2, 2/1 and 2.0 are ONE structural class and must intern together.
    {
        auto i = Expr::number_int(2);
        auto r = Expr::number_rational(Rational(2, 1));
        auto d = Expr::number_real(2.0);
        const Expr* pi = cons.intern(*i);
        const Expr* pr = cons.intern(*r);
        const Expr* pd = cons.intern(*d);
        test::check("CONS-03 2 == 2/1 == 2.0 intern together",
                    pi && pi == pr && pr == pd,
                    "Int/Rational/Real integral leaves share a node");
        // Non-integral across kinds: 1/2 and 0.5 are == (promoted double
        // comparison) and hash by the same promoted bits, so they merge.
        auto h1 = Expr::number_rational(Rational(1, 2));
        auto h2 = Expr::number_real(0.5);
        test::check("CONS-03b 1/2 == 0.5 interns together",
                    cons.intern(*h1) == cons.intern(*h2) &&
                        structurally_equal(*h1, *h2),
                    "Rational 1/2 and Real 0.5 share a node");
        // The invariant in both directions: whatever interning decided must
        // match structurally_equal — here, unequal values stay distinct.
        auto u1 = Expr::number_real(0.25);
        auto u2 = Expr::number_rational(Rational(1, 3));
        test::check("CONS-03c unequal values stay distinct (and agree with ==)",
                    cons.intern(*u1) != cons.intern(*u2) &&
                        !structurally_equal(*u1, *u2),
                    "0.25 vs 1/3 -> distinct pointers");
    }

    // CONS-04: poison (bad) values are never equal to anything — two poison
    // leaves must stay distinct even though they share a hash tag.
    {
        auto p1 = Expr::number(NumValue::invalid());
        auto p2 = Expr::number(NumValue::invalid());
        test::check("CONS-04 poison leaves never merge",
                    cons.intern(*p1) != cons.intern(*p2),
                    "invalid() x2 -> distinct pointers");
    }

    // CONS-05: variables — same name merges, different names do not.
    {
        auto a1 = parse("a");
        auto a2 = parse("a");
        auto b  = parse("b");
        test::check("CONS-05 variable identity",
                    cons.intern(*a1) == cons.intern(*a2) &&
                        cons.intern(*a1) != cons.intern(*b),
                    "a==a, a!=b");
    }

    // CONS-06: variadic Apply — name and argument list are part of identity.
    {
        auto f1 = parse("f(x, y)");
        auto f2 = parse("f(x, y)");
        auto f3 = parse("f(y, x)");
        auto f4 = parse("f(x)");
        test::check("CONS-06 apply identity (name + args, in order)",
                    cons.intern(*f1) == cons.intern(*f2) &&
                        cons.intern(*f1) != cons.intern(*f3) &&
                        cons.intern(*f1) != cons.intern(*f4),
                    "f(x,y)==f(x,y), != f(y,x), != f(x)");
    }

    // CONS-07: nested trees.
    {
        auto a = parse("sin(x)^2 + 1");
        auto b = parse("sin(x)^2 + 1");
        test::check("CONS-07 nested tree dedup",
                    cons.intern(*a) == cons.intern(*b),
                    "sin(x)^2+1 twice -> same pointer");
    }

    // CONS-08: honest refusal above the node budget — nullptr, never a claim.
    {
        auto e = parse("x + y + z + w");
        ConsOptions tiny;
        tiny.max_nodes = 2;
        test::check("CONS-08 over-budget refusal",
                    cons.intern(*e, tiny) == nullptr,
                    "max_nodes=2 on a 9-node tree -> nullptr");
    }

    // CONS-09: stack safety — a deep chain must hash without overflowing.
    // 5000 levels: the destructor and clone() are already iterative; the hash
    // joins them. Interning the equal chain again exercises the verification
    // path against a deep canonical node.
    {
        auto build = [](std::int64_t n) -> UExpr {
            auto e = Expr::variable("x");
            for (std::int64_t i = 0; i < n; ++i)
                e = Expr::add(std::move(e), Expr::number_int(1));
            return e;
        };
        auto deep1 = build(5000);
        auto deep2 = build(5000);
        const Expr* p1 = cons.intern(*deep1);
        const Expr* p2 = cons.intern(*deep2);
        test::check("CONS-09 deep chain (5000) interns without overflow",
                    p1 != nullptr && p1 == p2,
                    "deep(x+1+...+1) dedups");
    }

    // CONS-10: dedup accounting — five equal trees, one node.
    {
        ExprCons fresh;
        const Expr* first = nullptr;
        bool all_same = true;
        for (int i = 0; i < 5; ++i) {
            auto e = parse("(a+b)*c - sin(x)");
            const Expr* p = fresh.intern(*e);
            if (!p) { all_same = false; break; }
            if (i == 0) first = p;
            else all_same = all_same && (p == first);
        }
        test::check("CONS-10 five equal trees -> one node",
                    all_same && fresh.size() == 1,
                    "size()==1 after 5 interns");
    }

    // CONS-11: golden invariant sweep — for a sample of pairs, "same pointer"
    // must be EXACTLY "structurally_equal". Neither direction may drift.
    {
        const std::vector<std::string> samples = {
            "x", "y", "x + y", "y + x", "x * y", "2", "2.0", "1/2",
            "sin(x)", "sin(x)^2", "-x", "f(x, y)", "x^2 + 2*x + 1",
            "1/(x+1)", "exp(x)*cos(y)"};
        std::vector<UExpr> trees;
        for (const auto& s : samples) {
            auto t = parse(s);
            if (t) trees.push_back(std::move(t));
        }
        bool invariant = true;
        for (std::size_t i = 0; i < trees.size() && invariant; ++i)
            for (std::size_t j = i + 1; j < trees.size(); ++j) {
                const bool same_ptr = cons.intern(*trees[i]) ==
                                      cons.intern(*trees[j]);
                const bool eq = structurally_equal(*trees[i], *trees[j]);
                if (same_ptr != eq) invariant = false;
            }
        test::check("CONS-11 same pointer <=> structurally_equal (pairwise sweep)",
                    invariant,
                    "interning agrees with the equality it claims to canonicalize");
    }

    // CONS-12: clear() invalidates pointers and resets accounting.
    {
        ExprCons fresh;
        auto e = parse("x + 1");
        const Expr* before = fresh.intern(*e);
        fresh.clear();
        test::check("CONS-12 clear resets the table",
                    before != nullptr && fresh.size() == 0 &&
                        fresh.intern(*e) != nullptr,
                    "size()==0, re-intern works");
    }
}

} // namespace expr_tests