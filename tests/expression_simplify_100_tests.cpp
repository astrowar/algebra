// Expression tests — 100 simplify acceptance tests (roadmap / not all passing yet).
// P0 basic, P1 algebraic, P2 symbolic, P3 advanced.
// Some exact forms require a documented preferred normal form.
// Domain-sensitive rewrites must retain guards in the equality/domain layer.
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_simplify_100() -> void {

    std::cout << "\n== Arithmetic and signs [P0] ==\n";
    // EX01-01
    test::expect_simplify("7+8", "15");
    // EX01-02
    test::expect_simplify("12-19", "-7");
    // EX01-03
    test::expect_simplify("(-3)*(-4)", "12");
    // EX01-04
    test::expect_simplify("5*(3+0)", "15");
    // EX01-05
    test::expect_simplify("(-2)^3", "-8");
    // EX01-06
    test::expect_simplify("(-2)^4", "16");
    // EX01-07
    test::expect_simplify("3*(4-2)", "6");
    // EX01-08
    test::expect_simplify("0-(x+1)", "-(x + 1)");
    // EX01-09
    test::expect_simplify("-(x-y)", "-(x - y)");
    // EX01-10
    test::expect_simplify("x+(-x)", "0");

    std::cout << "\n== Like terms and normalization [P0] ==\n";
    // EX02-01
    test::expect_simplify("x+x+x", "3x");
    // EX02-02
    test::expect_simplify("4*x-7*x", "-3x");
    // EX02-03
    test::expect_simplify("x^2+3*x^2", "4 * x^2");
    // EX02-04
    test::expect_simplify("3*x*y+2*y*x", "5 * (x * y)");
    // EX02-05
    test::expect_simplify("x*y-y*x", "0");
    // EX02-06
    test::expect_simplify("2*x+3*y-x", "x + 3y");
    // EX02-07
    test::expect_simplify("5*x^2-2*x^2+x", "3 * x^2 + x");
    // EX02-08
    test::expect_simplify("3*(2*x)", "6x");
    // EX02-09
    test::expect_simplify("2*x*3*y", "6x * y");
    // EX02-10
    test::expect_simplify("x*x*x", "x^3");

    std::cout << "\n== Powers and monomials [P1] ==\n";
    // EX03-01
    test::expect_simplify("x^2*x^3", "x^5");
    // EX03-02
    test::expect_simplify("(x^2)^3", "x^6");
    // EX03-03
    test::expect_simplify("x^2*y*x", "x^3*y");
    // EX03-04
    test::expect_simplify("2^5", "32");
    // EX03-05
    test::expect_simplify("10^0", "1");
    // EX03-06
    test::expect_simplify("x^2*x", "x^3");
    // EX03-07
    test::expect_simplify("x^3*x^2*y", "x^5 * y");
    // EX03-08
    test::expect_simplify("(-x)^2", "x^2");
    // EX03-09
    test::expect_simplify("(-x)^3", "-x^3");
    // EX03-10
    test::expect_simplify("2*x^2*3*x^3", "6 * x^5");

    std::cout << "\n== Rational expression arithmetic [P1] ==\n";
    // EX04-01
    test::expect_simplify("1/2+1/3", "5/6");
    // EX04-02
    test::expect_simplify("3/4-1/2", "1/4");
    // EX04-03
    test::expect_simplify("2/3*9/4", "3/2");
    // EX04-04
    test::expect_simplify("(2/3)/(4/5)", "5/6");
    // EX04-05
    test::expect_simplify("x/2+x/3", "5x / 6");
    // EX04-06
    test::expect_simplify("1/x+2/x", "3 / x");
    // EX04-07
    test::expect_simplify("3/x-1/x", "2 / x");
    // EX04-08
    test::expect_simplify("x/(2*y)+x/(2*y)", "x / y");
    // EX04-09 (domain-sensitive: equivalence on original domain)
    test::expect_simplify("2*x/(3*x)", "2/3");
    // EX04-10 (domain-sensitive: equivalence on original domain)
    test::expect_simplify("(x+1)/(x+1)", "1");

    std::cout << "\n== Square roots and exact radicals [P2] ==\n";
    // EX05-01
    test::expect_simplify("sqrt(25)", "5");
    // EX05-02
    test::expect_simplify("sqrt(144)", "12");
    // EX05-03
    test::expect_simplify("sqrt(0)+x", "x");
    // EX05-04
    test::expect_simplify("sqrt(4)+sqrt(9)", "5");
    // EX05-05
    test::expect_simplify("sqrt(8)", "2*sqrt(2)");
    // EX05-06
    test::expect_simplify("sqrt(18)", "3*sqrt(2)");
    // EX05-07
    test::expect_simplify("sqrt(2)*sqrt(2)", "2");
    // EX05-08
    test::expect_simplify("sqrt(3)^2", "3");
    // EX05-09
    test::expect_simplify("sqrt(x^2)", "abs(x)");
    // EX05-10
    test::expect_simplify("sqrt((-x)^2)", "abs(x)");

    std::cout << "\n== Absolute values with assumptions [P2] ==\n";
    // EX06-01
    test::expect_simplify_assumed("abs(x)", "x >= 0", "x");
    // EX06-02
    test::expect_simplify_assumed("abs(x)", "x < 0", "-x");
    // EX06-03
    test::expect_simplify_assumed("abs(-x)", "x >= 0", "x");
    // EX06-04
    test::expect_simplify("abs(x)^2", "x^2");
    // EX06-05
    test::expect_simplify_assumed("sqrt(x^2)", "x >= 0", "x");
    // EX06-06
    test::expect_simplify_assumed("sqrt(x^2)", "x <= 0", "-x");
    // EX06-07
    test::expect_simplify_assumed("abs(x*y)", "x >= 0 && y >= 0", "x * y");
    // EX06-08
    test::expect_simplify_assumed("abs(x*y)", "x < 0 && y > 0", "-(x * y)");
    // EX06-09
    test::expect_simplify_assumed("sqrt(x)*sqrt(x)", "x >= 0", "x");
    // EX06-10
    test::expect_simplify_assumed("sqrt(x^2+2*x+1)", "x >= -1", "x + 1");

    std::cout << "\n== Trigonometric elementary identities [P2] ==\n";
    // EX07-01
    test::expect_simplify("sin(0)", "0");
    // EX07-02
    test::expect_simplify("cos(0)", "1");
    // EX07-03
    test::expect_simplify("tan(0)", "0");
    // EX07-04
    test::expect_simplify("sin(-x)", "-sin(x)");
    // EX07-05
    test::expect_simplify("cos(-x)", "cos(x)");
    // EX07-06
    test::expect_simplify("tan(-x)", "-tan(x)");
    // EX07-07
    test::expect_simplify("sin(x)^2+cos(x)^2", "1");
    // EX07-08
    test::expect_simplify("1-sin(x)^2", "cos(x)^2");
    // EX07-09
    test::expect_simplify("1-cos(x)^2", "sin(x)^2");
    // EX07-10
    test::expect_simplify("sin(x)^2+cos(x)^2+y", "y + 1");

    std::cout << "\n== Trigonometric reductions [P3] ==\n";
    // EX08-01
    test::expect_simplify("2*sin(x)*cos(x)", "sin(2*x)");
    // EX08-02
    test::expect_simplify("sin(x)*cos(x)", "sin(2*x)/2");
    // EX08-03
    test::expect_simplify("cos(x)^2-sin(x)^2", "cos(2*x)");
    // EX08-04
    test::expect_simplify("2*cos(x)^2-1", "cos(2*x)");
    // EX08-05
    test::expect_simplify("1-2*sin(x)^2", "cos(2*x)");
    // EX08-06
    test::expect_simplify("sin(x+y)+sin(x-y)", "2*sin(x)*cos(y)");
    // EX08-07
    test::expect_simplify("cos(x+y)+cos(x-y)", "2*cos(x)*cos(y)");
    // EX08-08
    test::expect_simplify("sin(x)^2-cos(x)^2", "-cos(2*x)");
    // EX08-09 (domain-sensitive)
    test::expect_simplify("2*tan(x)/(1+tan(x)^2)", "sin(2*x)");
    // EX08-10 (domain-sensitive)
    test::expect_simplify("2*tan(3*x)/(1+tan(3*x)^2)", "sin(6*x)");

    std::cout << "\n== Exp and logarithm identities [P3] ==\n";
    // EX09-01
    test::expect_simplify("exp(0)", "1");
    // EX09-02
    test::expect_simplify("log(1)", "0");
    // EX09-03
    test::expect_simplify_assumed("exp(log(x))", "x > 0", "x");
    // EX09-04
    test::expect_simplify("log(exp(x))", "x");
    // EX09-05
    test::expect_simplify("exp(x)*exp(y)", "exp(x+y)");
    // EX09-06
    test::expect_simplify("exp(x)/exp(x)", "1");
    // EX09-07
    test::expect_simplify("exp(x)*exp(-x)", "1");
    // EX09-08
    test::expect_simplify_assumed("log(x*y)", "x > 0 && y > 0", "log(x) + log(y)");
    // EX09-09
    test::expect_simplify_assumed("log(x/y)", "x > 0 && y > 0", "log(x) - log(y)");
    // EX09-10
    test::expect_simplify_assumed("log(x^2)", "x > 0", "2 * log(x)");

    std::cout << "\n== Cross-domain and composite simplifications [P3] ==\n";
    // EX10-01
    test::expect_simplify_assumed("sqrt(x/y)", "x >= 0 && y > 0", "sqrt(x) / sqrt(y)");
    // EX10-02
    test::expect_simplify_assumed("sqrt(1/x^2)", "x != 0", "1 / abs(x)");
    // EX10-03
    test::expect_simplify_assumed("1/sqrt(x)-sqrt(1/x)", "x > 0", "0");
    // EX10-04
    test::expect_simplify_assumed("abs(x)/x", "x > 0", "1");
    // EX10-05
    test::expect_simplify_assumed("abs(x)/x", "x < 0", "-1");
    // EX10-06
    test::expect_simplify_assumed("sqrt(x^2)/x", "x > 0", "1");
    // EX10-07
    test::expect_simplify_assumed("sqrt(x^2)/x", "x < 0", "-1");
    // EX10-08
    test::expect_simplify_assumed("log(x)-log(y)", "x > 0 && y > 0", "log(x / y)");
    // EX10-09 (domain-sensitive)
    test::expect_simplify("tan(x)*cos(x)", "sin(x)");
    // EX10-10 (domain-sensitive)
    test::expect_simplify("1/(1+tan(x)^2)", "cos(x)^2");

}

}  // namespace expr_tests
