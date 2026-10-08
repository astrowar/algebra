// Equality tests — Structural tier section.
#include "equality_framework.hpp"

#include <iostream>

namespace eq_tests {

auto run_structural() -> void {
    using namespace algebra;

    std::cout << "Structural tier:\n";
    test::expect_method<int>("EQ-29 identical trees → Structural", ProofMethod::Structural,
                             "x^2+1", "x^2+1");
    test::expect_method<int>("identical call trees → Structural", ProofMethod::Structural,
                             "f(x+y)", "f(x+y)");
}

}  // namespace eq_tests
