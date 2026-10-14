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

    std::cout << "\n== Fractions (common denominator, a/a) ==\n";
    test::expect_simplify("3/(x+3)", "3 / (x + 3)");
    test::expect_simplify("x/(x+3)", "x / (x + 3)");
    test::expect_simplify("(x+3)/(x+3)", "1");
    test::expect_simplify("3/(x+3) + x/(x+3)", "1");
    test::expect_simplify("1/(x+3) + 2/(x+3)", "3 / (x + 3)");

    std::cout << "\n== Simplify with assumptions (context rules) ==\n";
    // Without assumptions: domain-dependent rules must NOT fire.
    test::expect_simplify("sqrt(x / y)", "sqrt(x / y)");
    test::expect_simplify("sqrt(1 / x)", "sqrt(1 / x)");
    // Soundness: a partial assumption set must not unlock the rule.
    test::expect_simplify_assumed("sqrt(x/y)", "y > 0", "sqrt(x / y)");
    // WL: Simplify[1/Sqrt[x] - Sqrt[1/x], x > 0]  ->  0
    test::expect_simplify_assumed("1/sqrt(x) - sqrt(1/x)", "x > 0", "0");
    // WL: Simplify[Sqrt[x/y], x >= 0 && y > 0]  ->  Sqrt[x]/Sqrt[y]
    test::expect_simplify_assumed("sqrt(x/y)", "x >= 0 && y > 0",
                                  "sqrt(x) / sqrt(y)");
    // sqrt(1/u) form: x^2 > 0 is proved from x != 0 (squared sign), and the
    // context-free pass then folds sqrt(x^2) → abs(x).
    test::expect_simplify_assumed("sqrt(1 / x^2)", "x != 0", "1 / abs(x)");
    // WL: Simplify[Log[x/y], x > 0 && y > 0]  ->  Log[x] - Log[y]
    test::expect_simplify_assumed("log(x/y)", "x > 0 && y > 0",
                                  "log(x) - log(y)");
    // Contradictory assumptions are rejected (PL-04).
    bool threw = false;
    try {
        auto r = algebra::simplify(algebra::parse("x"), "x > 0 && x < 0");
        (void) r;
    } catch (const std::runtime_error&) {
        threw = true;
    }
    test::check_structure("contradictory assumptions", threw,
                          "x > 0 && x < 0 throws");
}

auto run_sqrt_fold() -> void {
    std::cout << "\n== Sqrt (constant folding) ==\n";
    test::expect_simplify("sqrt(64)", "8");
    test::expect_simplify("sqrt(1)", "1");
    test::expect_simplify("sqrt(0)", "0");
    test::expect_simplify("sqrt(2)+sqrt(4)", "2 + sqrt(2)");
    test::expect_simplify("sqrt(9)*2", "6");
    // WL: {Sqrt[4^2], Sqrt[(-4)^2]} -> {4, 4}
    test::expect_simplify("sqrt(4^2)", "4");
    test::expect_simplify("sqrt((-4)^2)", "4");
}

}  // namespace expr_tests
