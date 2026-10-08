// Expression tests — simplify sections (identities, folding, combining)
// and the sqrt constant-folding fold.
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_simplify() -> void {
    std::cout << "\n== Zero / One identities ==\n";
    test::expect_simplify("x+0", "x");
    test::expect_simplify("0+x", "x");
    test::expect_simplify("x-0", "x");
    test::expect_simplify("0-x", "-x");
    test::expect_simplify("0*x", "0");
    test::expect_simplify("x*0", "0");
    test::expect_simplify("1*x", "x");
    test::expect_simplify("x*1", "x");
    test::expect_simplify("-1*x", "-x");
    test::expect_simplify("x*-1", "-x");
    test::expect_simplify("x^0", "1");
    test::expect_simplify("x^1", "x");
    test::expect_simplify("1^5", "1");
    test::expect_simplify("0^3", "0");

    std::cout << "\n== Constant folding ==\n";
    test::expect_simplify("2+3", "5");
    test::expect_simplify("2-3", "-1");
    test::expect_simplify("2*3", "6");
    test::expect_simplify("-(-1)", "1");
    test::expect_simplify("-(-(-1))", "-1");
    test::expect_simplify("2--1", "3");

    std::cout << "\n== Like terms + polynomial order ==\n";
    test::expect_simplify("2+x+x+x*x", "x^2 + 2x + 2");
    test::expect_simplify("3*x+2*x+x*x", "x^2 + 5x");
    test::expect_simplify("0*x+x", "x");
    test::expect_simplify("1*x+0", "x");

    std::cout << "\n== Mul combining ==\n";
    test::expect_simplify("(2*x)*(4*x)", "8 * x^2");
    test::expect_simplify("3*x*x", "3 * x^2");
    test::expect_simplify("2*x*x", "2 * x^2");
    test::expect_simplify("5*(2*x)", "10x");
}

auto run_sqrt_fold() -> void {
    std::cout << "\n== Sqrt (constant folding) ==\n";
    test::expect_simplify("sqrt(64)", "8");
    test::expect_simplify("sqrt(1)", "1");
    test::expect_simplify("sqrt(0)", "0");
    test::expect_simplify("sqrt(2)+sqrt(4)", "2 + sqrt(2)");
    test::expect_simplify("sqrt(9)*2", "6");
}

}  // namespace expr_tests
