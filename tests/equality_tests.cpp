// Equality engine tests — driver.
//
// Runs every section in tests/equality_<topic>_tests.cpp (one file per
// tier / policy concern); the shared harness lives in framework.hpp and
// equality_framework.hpp.
#include "framework.hpp"

#include <iostream>
#include <string>

namespace eq_tests {
auto run_structural() -> void;
auto run_canonical() -> void;
auto run_polynomial() -> void;
auto run_tier_boundary() -> void;
auto run_domain() -> void;
auto run_rational() -> void;
auto run_policy_rp() -> void;
auto run_context_consistency() -> void;
auto run_other_numeric() -> void;
auto run_equals_wrapper() -> void;
auto run_budget() -> void;
}  // namespace eq_tests

int main() {
    using namespace eq_tests;

    std::cout << "Equality engine — Phase 1+2+3+4+5+6A\n\n";

    run_structural();
    run_canonical();
    run_polynomial();
    run_tier_boundary();
    run_domain();
    run_rational();
    run_policy_rp();
    run_context_consistency();
    run_other_numeric();
    run_equals_wrapper();
    run_budget();

    std::cout << (test::g_failures == 0 ? "\nAll equality tests passed.\n"
                                        : "\nEQUALITY FAILURES: "
                                          + std::to_string(test::g_failures) + "\n");
    return test::g_failures == 0 ? 0 : 1;
}
