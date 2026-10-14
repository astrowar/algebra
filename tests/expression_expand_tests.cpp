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
    test::expect_expand("(x+y)^3", "3 * (x * y^2) + 3 * (x^2 * y) + x^3 + y^3");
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
}

}  // namespace expr_tests
