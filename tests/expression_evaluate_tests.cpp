// Expression tests — Evaluate section.
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_evaluate() -> void {
    std::cout << "== Evaluate ==\n";
    test::expect_eval("1+1", 2);
    test::expect_eval("2*3+4", 10);
    test::expect_eval("-(-(-1))", -1);
    test::expect_eval("2--1", 3);
}

}  // namespace expr_tests
