// Expression tests — Expand (distribution) section.
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_expand() -> void {
    std::cout << "\n== Expand (distribution) ==\n";
    test::expect_expand("(2*x)*(4*x)", "8 * x^2");
    test::expect_expand("5x*(x+1)", "5 * x^2 + 5x");
    test::expect_expand("(x+1)*(x+1)", "x^2 + 2x + 1");
    test::expect_expand("(x+y)*(x-y)", "x^2 - y^2");
    test::expect_expand("2*(x+y)", "2x + 2y");
    test::expect_expand("(x+1)*(x+2)", "x^2 + 3x + 2");
    test::expect_expand("(x-1)*(x+1)*(x^2+1) + 1", "x^4");

    std::cout << "\n== Expand (integer powers) ==\n";
    test::expect_expand("(x+1)^2", "x^2 + 2x + 1");
    test::expect_expand("(x+y)^3", "x^3 + 3 * (x^2 * y) + 3 * (x * y^2) + y^3");
    test::expect_expand("(x+1)^0", "1");
    test::expect_expand("(x+1)^1", "x + 1");
    // (x+y+z)^2 → x^2 + y^2 + z^2 + 2xy + 2xz + 2yz
    {
        using namespace algebra;
        auto e = parse("(x+y+z)^2");
        auto r = expand(std::move(e));
        auto s = r->print();
        // All 6 monomials should be present
        bool ok = s.find("x^2") != std::string::npos
               && s.find("y^2") != std::string::npos
               && s.find("z^2") != std::string::npos
               && s.find("2 * (x * y)") != std::string::npos
               && s.find("2 * (x * z)") != std::string::npos
               && s.find("2 * (y * z)") != std::string::npos;
        test::check("E6-03 (x+y+z)^2 has all 6 monomials", ok, s);
    }
    // Negative exponent: unchanged
    {
        using namespace algebra;
        auto e = parse("(x+1)^-1");
        auto r = expand(std::move(e));
        // Should still be a Pow (not expanded)
        bool ok = (r->op == Expr::Op::Pow);
        test::check("E6-06 (x+1)^-1 unchanged (still Pow)", ok, r->print());
    }
    // Budget: (x+1)^20 succeeds within int64
    {
        using namespace algebra;
        auto e = parse("(x+1)^20");
        auto r = expand(std::move(e));
        // Should be a sum (Add at top or single Number if x^20 dominates)
        bool ok = (r->op == Expr::Op::Add || r->op == Expr::Op::Number
                   || r->op == Expr::Op::Mul);
        test::check("E6-11 (x+1)^20 expands without overflow", ok,
                    r->print().substr(0, 80));
    }

    std::cout << "\n== Expand (products of powers, R27) ==\n";
    // The power backend builds negative coefficients as Neg(Mul(c, x)); the old
    // combine re-applied that sign when the distributed product was gathered, so
    // these inputs came back denoting a different polynomial — (x+1)^2*(x-1)^2 used
    // to print "x^4 + -8 * (x^2 * (-(2x))) + ...", which is x^4 + 18x^3 - 62x^2 + 1:
    // worth -87 at x = 2 where the input is 9 (ISSUES.md 2026-10-23 R27). Each
    // expectation below is the value-correct expansion.
    test::expect_expand("(x+1)^2*(x-1)^2", "x^4 + -2 * x^2 + 1");
    test::expect_expand("(x+2)^2*(x-2)^2", "x^4 + -8 * x^2 + 16");
    test::expect_expand("(x+1)^2*(x-1)^3", "x^5 - x^4 + -2 * x^3 + 2 * x^2 + x - 1");
    test::expect_expand("(x+1)^3*(x-1)^2", "x^5 + x^4 + -2 * x^3 + -2 * x^2 + x + 1");
    test::expect_expand("(x+1)^2*(x-1)^2*(x+2)", "x^5 + 2 * x^4 + -2 * x^3 + -4 * x^2 + x + 2");
    test::expect_expand("(2*x+1)^2*(x-1)^2", "4 * x^4 + -4 * x^3 + -3 * x^2 + 2x + 1");

    std::cout << "\n== Expand (signs moved out, like terms merged, R29) ==\n";
    // Two defects used to show in these printed forms. A minus over a sum nested
    // deeper than the top one survived as a single term, whose own leading sign
    // was then applied twice (R29): `a - (b - (c - d))` expanded to
    // `a - b - c - d`. And the distributed sum was handed to `simplify` in signed
    // chunks, so like powers stayed apart — (x+1)*(x-1)*(x+2)*(x-2) printed as
    // `x^4 + 2 * x^3 - x^2 + 4 - 2 * x^3 + 4 * x^2`, which does not even re-parse
    // to the same value (R28 is the printing half of that). `expand` now runs
    // `simplify_low` before `simplify`: flat sums, one sign per term, powers
    // merged, degree-ordered.
    test::expect_expand("a - (b - (c - d))", "a - b + c - d");
    test::expect_expand("1 - (x + (y + z))", "-x - y - z + 1");
    test::expect_expand("x - (y - (z - w))", "x - y + z - w");
    test::expect_expand("-(x^2+1)", "-x^2 - 1");
    test::expect_expand("-(x+1)*(x-1)", "-x^2 + 1");
    test::expect_expand("-(x+1)*(x+2)", "-x^2 + -3x - 2");
    test::expect_expand("-(2x+1)*(x-1)", "-2 * x^2 + x + 1");
    // Highest monomial first, sign attached to its term (R31 order): the map is
    // presented grevlex-descending, the same direction simplify sorts in.
    test::expect_expand("-(x+y)^2", "-x^2 + -2 * (x * y) - y^2");
    test::expect_expand("x*-(x+1) + 2*x*-(x+1)", "-3 * x^2 + -3x");
    test::expect_expand("(x+1)*(x-1)*(x+2)*(x-2)", "x^4 + -5 * x^2 + 4");
    test::expect_expand("(x^2+x+1)*(x^2-x+1)", "x^4 + x^2 + 1");
}

}  // namespace expr_tests
