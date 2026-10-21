// Expression tests — Canonicalization (CA) section: AC normalization,
// idempotence, ordering policy, domain safety, and property tests.
#include "expression_framework.hpp"

#include <algebra/manipulation/manipulation.hpp>

#include <iostream>

namespace expr_tests {

auto run_canonicalize() -> void {
    std::cout << "\n== Canonicalization (CA) ==\n";
    using namespace algebra;
    using Op = Expr::Op;

    // Associativity + commutativity → stable canonical form
    test::expect_canon_eq("CA-01", "x+y", "y+x", true);
    test::expect_canon_eq("CA-02", "(x+y)+z", "x+(y+z)", true);
    test::expect_canon_eq("CA-03", "x*y", "y*x", true);
    test::expect_canon_eq("CA-04", "(x*y)*z", "x*(y*z)", true);

    // Identity elimination (universal)
    test::expect_canon_eq("CA-05", "x+0", "x", true);
    test::expect_canon_eq("CA-06", "1*x", "x", true);

    // Like-term combination is NOT part of the canonicalization contract
    test::expect_canon_eq("CA-07", "x+x", "2*x", false);

    // CA-08: canonicalization does not force expansion
    {
        auto c = canonicalize(parse("(x+1)*(x+2)"));
        bool ok = (c->op == Op::Mul);
        test::check_structure("CA-08", ok,
                              std::string("(x+1)*(x+2) stays factored  [") + c->print() + "]");
    }

    // CA-09: idempotence  C(C(e)) == C(e)
    test::expect_canon_idem("CA-09", "x+y");
    test::expect_canon_idem("CA-09", "(x+y)+z");
    test::expect_canon_idem("CA-09", "x*y*z");
    test::expect_canon_idem("CA-09", "(x+1)*(x+2)");
    test::expect_canon_idem("CA-09", "x + 0 + 1*x + y");

    // CA-10: function-argument order is preserved (no symmetry assumed)
    test::expect_canon_eq("CA-10", "f(x,y)", "f(y,x)", false);

    // CA-11 / CA-12: conditional rules must NOT be applied
    test::expect_canon_eq("CA-11", "x/x", "1", false);
    test::expect_canon_eq("CA-12", "sqrt(x^2)", "x", false);

    // Ordering policy: variable-bearing operands first, then constants
    test::expect_canon_print("CA-ord", "y + x", "x + y");
    test::expect_canon_print("CA-ord", "3 + x", "x + 3");
    test::expect_canon_print("CA-ord", "x + 1", "x + 1");
    test::expect_canon_print("CA-ord", "z*y*x", "x * y * z");
    test::expect_canon_print("CA-ord", "2*x + 3", "2x + 3");

    // ── Next_Stage plan: sign normalization (Phase D) ──
    test::expect_canon_eq("CAN-09", "x-x", "0", true);
    test::expect_canon_eq("CAN-10", "0-x", "-x", true);
    test::expect_canon_eq("CAN-11", "(-1)*x", "-x", true);
    test::expect_canon_eq("CAN-14", "f(x+y,z)", "f(y+x,z)", true);

    // ── Next_Stage plan: domain safety (no exclusion erased) ──
    test::expect_canon_eq("DOM-02", "0*(1/x)", "0", false);          // 0 * (1/x) ≠ 0
    test::expect_canon_eq("DOM-03", "x^0", "1", false);              // no exponent rules in C
    test::expect_canon_eq("DOM-06", "(x^2-1)/(x-1)", "x+1", false);  // x=1 exclusion kept
    test::expect_canon_eq("PROP-09", "(x/x)-(x/x)", "0", false);     // no cancellation over a division

    // DOM-07: reassociation of an IEEE 754 sum is not sound — documented
    // hazard, not a bug: C sorts operands, which changes FP evaluation order.
    {
        auto e  = parse("1e100 + -1e100 + 1");
        auto ec = canonicalize(parse("1e100 + -1e100 + 1"));
        double v0 = e->evaluate().to_real();   // (1e100 - 1e100) + 1 = 1
        double vc = ec->evaluate().to_real();  // C reassociates: (-1e100 + 1) + 1e100 = 0
        test::check_structure("DOM-07", v0 != vc,
                              std::to_string(v0) + " vs C-eval " + std::to_string(vc)
                                  + "  [FP reassociation hazard — documented]");
    }

    // ── Next_Stage plan: property tests ──
    // PROP-06: C preserves the value under a sample assignment (exact arithmetic)
    {
        auto bind3 = [](UExpr e, int x, int y, int z) -> algebra::NumValue {
            e = replace(std::move(e), "x", Expr::number(x));
            e = replace(std::move(e), "y", Expr::number(y));
            e = replace(std::move(e), "z", Expr::number(z));
            return e->evaluate();
        };
        auto a = parse("(z+x)*(y+1) - x*y");
        auto b = canonicalize(parse("(z+x)*(y+1) - x*y"));
        // Print before the bind3(std::move(b)) call below: argument evaluation
        // order is unspecified, and Clang moves first, leaving b null.
        auto b_shown = b->print();
        test::check_structure("PROP-06",
                              bind3(std::move(a), 2, 3, 5) == bind3(std::move(b), 2, 3, 5),
                              std::string("C preserves value at x=2,y=3,z=5  [") + b_shown + "]");
    }

    // PROP-07: deep nesting — bounded work, still idempotent
    {
        UExpr e = Expr::variable("x");
        for (int i = 0; i < 500; ++i)
            e = Expr::add(std::move(e), Expr::number(1));
        auto c  = canonicalize(std::move(e));
        auto c2 = canonicalize(c->clone());
        test::check_structure("PROP-07", structurally_equal(*c, *c2),
                              "500-deep nested Add canonicalizes idempotently");
    }

    // PROP-08: repeated subtrees — no aliasing corruption
    {
        auto c = canonicalize(parse("x*y + x*y"));
        bool ok = c->op == Op::Add
             && c->lhs->op == Op::Mul && c->lhs->lhs->is_var("x")
             && c->rhs->op == Op::Mul && c->rhs->rhs->is_var("y");
        test::check_structure("PROP-08", ok,
                              std::string("repeated subtrees stay distinct  [") + c->print() + "]");
    }

    // PROP-10: parse → C → print → parse → C is stable
    {
        auto c1 = canonicalize(parse("(y+x)*z + 0"));
        auto c2 = canonicalize(parse(c1->print()));
        test::check_structure("PROP-10", structurally_equal(*c1, *c2),
                              std::string("C stable across print/parse round-trip  [") + c1->print() + "]");
    }

    std::cout << "  all canonicalization tests passed\n";
}

}  // namespace expr_tests
