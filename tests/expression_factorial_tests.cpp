// Expression tests — Factorial section (folding, evaluation, derivative).
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_factorial() -> void {
    std::cout << "\n== Factorial ==\n";
    // Constant folding
    test::expect_simplify("5!", "120");
    test::expect_simplify("0!", "1");
    test::expect_simplify("1!", "1");
    test::expect_simplify("3!", "6");
    test::expect_simplify("6!", "720");
    // Factorial in expressions
    test::expect_simplify("5!*2", "240");
    test::expect_simplify("5!+3!", "126");
    test::expect_simplify("5!-3!", "114");
    test::expect_simplify("2*5!", "240");
    // Factorial with power precedence: 3!^2 = (3!)^2 = 36
    test::expect_simplify("3!^2", "36");
    // Factorial in denominator
    test::expect_simplify("6!/3!", "120");
    // Evaluate
    test::expect_eval("5!+1", 121);
    test::expect_eval("4!*3", 72);
    // Derivative of constant factorial → 0
    test::expect_derivative("5!+x", "x", "1");
}

}  // namespace expr_tests
