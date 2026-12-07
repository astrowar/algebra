// Expression tests — Derivative sections (basic, advanced, general power
// rule).
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_derivative() -> void {
    std::cout << "\n== Derivative ==\n";
    // Basic rules
    test::expect_derivative("x", "x", "1");
    test::expect_derivative("5", "x", "0");
    test::expect_derivative("y", "x", "0");
    test::expect_derivative("x^2", "x", "2x");
    test::expect_derivative("x^3", "x", "3 * x^2");
    test::expect_derivative("3*x^2", "x", "6x");
    test::expect_derivative("x^2+2*x+1", "x", "2x + 2");
    test::expect_derivative("x^3+2*x^2-5*x+7", "x", "3 * x^2 + 4x - 5");
    // Product rule
    test::expect_derivative("x*x", "x", "2x");
    test::expect_derivative("x*y", "x", "y");
    test::expect_derivative("x*y", "y", "x");
    // Quotient rule
    test::expect_derivative("1/x", "x", "-1 / x^2");
    // Chain rule
    test::expect_derivative("sin(x)", "x", "cos(x)");
    test::expect_derivative("cos(x)", "x", "-sin(x)");
    test::expect_derivative("exp(x)", "x", "exp(x)");
    test::expect_derivative("log(x)", "x", "1 / x");
    test::expect_derivative("sin(x^2)", "x", "cos(x^2) * (2x)");
    test::expect_derivative("exp(x^2)", "x", "exp(x^2) * (2x)");
    test::expect_derivative("sqrt(x)", "x", "1 / (2 * sqrt(x))");
    test::expect_derivative("sin(exp(x))", "x", "cos(exp(x)) * exp(x)");

    std::cout << "\n== Derivative (advanced) ==\n";
    test::expect_derivative("sin(x^3+2*x)", "x", "cos(x^3 + 2x) * (3 * x^2 + 2)");
    test::expect_derivative("exp(sin(x^2))", "x", "exp(sin(x^2)) * (cos(x^2) * (2x))");
    test::expect_derivative("log(exp(x^2+1))", "x", "1 / exp(x^2 + 1) * (exp(x^2 + 1) * (2x))");
    test::expect_derivative("sin(cos(exp(x)))", "x", "cos(cos(exp(x))) * (-sin(exp(x)) * exp(x))");
    test::expect_derivative("sqrt(sin(x^2)+1)", "x", "1 / (2 * sqrt(1 + sin(x^2))) * (cos(x^2) * (2x))");
    test::expect_derivative("(x^2+1)*(x^3-2*x)", "x", "2 * (x * (x^3 + -2x)) + (x^2 + 1) * (3 * x^2 - 2)");
    test::expect_derivative("(x^2+1)/(x^3+1)", "x", "(-3 * ((x^2 + 1) * x^2) + 2 * (x * (x^3 + 1))) / (x^3 + 1)^2");
    // A Neg factor is printed parenthesized ( (-sin(x)) ): the old bare rendering
    // "-sin(x)" was only unambiguous by parser accident, and the same rule on a Pow
    // base printed (-2)^2 as -2^2, which re-parses to -4. See ISSUES.md 2026-10-22 R13.
    // The two expectations below changed on 2026-10-23 (ISSUES.md R27): the product
    // rule built sin(x)·Neg(sin(x)) and simplify re-applied the sign it had already
    // counted, so the pinned strings were not just a different shape — they denoted
    // cos²x + sin²x, i.e. d/dx(sin x·cos x) = 1. Both strings here are pinned to
    // values verified against a central-difference derivative.
    test::expect_derivative("sin(x)*cos(x)", "x", "cos(x) * cos(x) - sin(x) * sin(x)");
    test::expect_derivative("exp(x)*sin(x)*cos(x)", "x", "(exp(x) * sin(x) + exp(x) * cos(x)) * cos(x) - exp(x) * sin(x) * sin(x)");
    test::expect_derivative("sin(x^2)*exp(x^3)", "x", "3 * (sin(x^2) * exp(x^3) * x^2) + 2 * (cos(x^2) * x * exp(x^3))");
    test::expect_derivative("log(sin(x))", "x", "1 / sin(x) * cos(x)");
    test::expect_derivative("log(sin(exp(x)))", "x", "1 / sin(exp(x)) * (cos(exp(x)) * exp(x))");
    test::expect_derivative("sqrt(exp(sin(x^2)))", "x", "1 / (2 * sqrt(exp(sin(x^2)))) * (exp(sin(x^2)) * (cos(x^2) * (2x)))");
    test::expect_derivative("sin(x^2+sin(x))", "x", "cos(x^2 + sin(x)) * (2x + cos(x))");
    test::expect_derivative("exp(x^2*sin(x))", "x", "exp(x^2 * sin(x)) * (x^2 * cos(x) + 2 * (x * sin(x)))");
    test::expect_derivative("sin(exp(log(x)))", "x", "cos(x)");

    // ── sec / csc / cot (stage-9 kernel registration; IN-47) ─────────────
    // d/dx sec = sec*tan, d/dx csc = -csc*cot, d/dx cot = -1/sin^2 (the
    // cot form mirrors tan -> 1/cos^2). These also unlock the integration
    // rules below and the DerivativeChecked validation for them.
    // The Neg printer wraps products/quotients in -(…) (R13 reparse safety).
    test::expect_derivative("sec(x)", "x", "sec(x) * tan(x)");
    test::expect_derivative("csc(x)", "x", "-(csc(x) * cot(x))");
    test::expect_derivative("cot(x)", "x", "-(1 / sin(x)^2)");
    test::expect_derivative("sec(x^2)", "x", "sec(x^2) * tan(x^2) * (2x)");
    test::expect_derivative("cot(3*x)", "x", "-(1 / sin(3x)^2) * 3");
    test::expect_derivative("(sin(x)+cos(x))^4", "x", "4 * ((sin(x) + cos(x))^3 * (cos(x) - sin(x)))");
    test::expect_derivative("(x^2+sin(x))^5", "x", "5 * ((x^2 + sin(x))^4 * (2x + cos(x)))");
    test::expect_derivative("(sin(x^2)+exp(x))^3", "x", "3 * ((sin(x^2) + exp(x))^2 * (2 * (cos(x^2) * x) + exp(x)))");
    test::expect_derivative("sqrt((x^2+1)^3)", "x", "1 / (2 * sqrt((x^2 + 1)^3)) * (3 * ((x^2 + 1)^2 * (2x)))");
    test::expect_derivative("sin(sin(sin(x)))", "x", "cos(sin(sin(x))) * (cos(sin(x)) * cos(x))");
    test::expect_derivative("exp(exp(exp(x)))", "x", "exp(exp(exp(x))) * (exp(exp(x)) * exp(x))");
    test::expect_derivative("log(log(log(x)))", "x", "1 / log(log(x)) * (1 / log(x) * (1 / x))");
    test::expect_derivative("sqrt(sqrt(sqrt(x)))", "x", "1 / (2 * sqrt(sqrt(sqrt(x)))) * (1 / (2 * sqrt(sqrt(x))) * (1 / (2 * sqrt(x))))");
    test::expect_derivative("sin(exp(sqrt(log(x^2+1))))", "x", "cos(exp(sqrt(log(x^2 + 1)))) * (exp(sqrt(log(x^2 + 1))) * (1 / (2 * sqrt(log(x^2 + 1))) * (1 / (x^2 + 1) * (2x))))");
    test::expect_derivative("(sin(x^2)+cos(x^3))/(exp(x)+1)", "x", "((-3 * (sin(x^3) * x^2) + 2 * (cos(x^2) * x)) * (1 + exp(x)) - (sin(x^2) + cos(x^3)) * exp(x)) / (1 + exp(x))^2");
    test::expect_derivative("sin(x)*sin(x)*sin(x)", "x", "3 * (cos(x) * sin(x) * sin(x))");
    test::expect_derivative("(x^2+1)*(x^3+1)*(x^4+1)", "x", "4 * ((x^2 + 1) * (x^3 + 1) * x^3) + (3 * ((x^2 + 1) * x^2) + 2 * (x * (x^3 + 1))) * (x^4 + 1)");
    test::expect_derivative("exp(sin(cos(log(x^2+1))))", "x", "exp(sin(cos(log(x^2 + 1)))) * (cos(cos(log(x^2 + 1))) * (-sin(log(x^2 + 1)) * (1 / (x^2 + 1) * (2x))))");
    test::expect_derivative("sin(exp(x^2))*log(sqrt(x^3+1))", "x", "3 * (sin(exp(x^2)) * (1 / sqrt(x^3 + 1)) * (1 / (2 * sqrt(x^3 + 1))) * x^2) + 2 * (cos(exp(x^2)) * exp(x^2) * x * log(sqrt(x^3 + 1)))");

    std::cout << "\n== Derivative (general power rule) ==\n";
    test::expect_derivative("x^x", "x", "x^x * (1 + log(x))");
    test::expect_derivative("(x+1)^x", "x", "(x + 1)^x * (x * (1 / (x + 1)) + log(x + 1))");
    test::expect_derivative("x^(x^2)", "x", "x^(x^2) * (x^2 * (1 / x) + 2 * (x * log(x)))");
    // R27 (2026-10-23): the inner Neg used to survive with its sign counted twice,
    // which flipped the first term to +sin(x)·log(sin(x)). Value verified against a
    // central-difference derivative.
    test::expect_derivative("(sin(x))^(cos(x))", "x", "sin(x)^cos(x) * (-(sin(x) * log(sin(x))) + cos(x) * (cos(x) / sin(x)))");
}

}  // namespace expr_tests
