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
auto run_domain_contract() -> void;
auto run_rational() -> void;
auto run_policy_rp() -> void;
auto run_context_consistency() -> void;
auto run_other_numeric() -> void;
auto run_equals_wrapper() -> void;
auto run_budget() -> void;
auto run_explain() -> void;
auto run_trace() -> void;
auto run_certificate() -> void;
auto run_robustness() -> void;
auto run_adversarial_ps() -> void;
auto run_adversarial_ct() -> void;
auto run_adversarial_cw() -> void;
auto run_adversarial_cp() -> void;
auto run_adversarial_bg() -> void;
auto run_adversarial_ns() -> void;
auto run_adversarial_mt() -> void;
auto run_adversarial_rm() -> void;
}  // namespace eq_tests

int main() {
    // See expression_tests.cpp: unitbuf keeps section-timing tools honest.
    std::cout.setf(std::ios::unitbuf);
    using namespace eq_tests;

    std::cout << "Equality engine — Phase 1+2+3+4+5+6A+6B+6C+6D+6E "
                 "+ adversarial suite\n\n";

    run_structural();
    run_canonical();
    run_polynomial();
    run_tier_boundary();
    run_domain();
    run_domain_contract();
    run_rational();
    run_policy_rp();
    run_context_consistency();
    run_other_numeric();
    run_equals_wrapper();
    run_budget();
    run_explain();
    run_trace();
    run_certificate();
    run_robustness();
    run_adversarial_ps();
    run_adversarial_ct();
    run_adversarial_cw();
    run_adversarial_cp();
    run_adversarial_bg();
    run_adversarial_ns();
    run_adversarial_mt();
    run_adversarial_rm();

    std::cout << (test::g_failures == 0 ? "\nAll equality tests passed.\n"
                                        : "\nEQUALITY FAILURES: "
                                          + std::to_string(test::g_failures) + "\n");
    return test::g_failures == 0 ? 0 : 1;
}
