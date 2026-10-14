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
}

}  // namespace expr_tests
