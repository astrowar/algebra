// Expression engine tests — driver.
//
// Runs every section in tests/expression_<topic>_tests.cpp (one file per
// concern); the shared harness lives in framework.hpp and
// expression_framework.hpp.
#include "framework.hpp"

#include <iostream>

namespace expr_tests {
auto run_evaluate() -> void;
auto run_simplify() -> void;
auto run_reciprocal_cancellation() -> void;
auto run_sqrt_fold() -> void;
auto run_domain_guards() -> void;
auto run_expand() -> void;
auto run_simplify_low() -> void;
auto run_match() -> void;
auto run_derivative() -> void;
auto run_factorial() -> void;
auto run_numeric() -> void;
auto run_overflow() -> void;
auto run_robustness() -> void;
auto run_value_preservation() -> void;
auto run_defensive() -> void;
auto run_collect_factor() -> void;
auto run_solve() -> void;
auto run_tree() -> void;
auto run_canonicalize() -> void;
auto run_systems() -> void;
auto run_trig() -> void;
auto run_formula() -> void;
auto run_gcd_checked() -> void;
auto run_simplify_100() -> void;
auto run_trig_nested() -> void;
auto run_match_200_p0() -> void;
auto run_match_stress_50() -> void;
auto run_match_ac() -> void;
auto run_match_integration() -> void;
auto run_rewrite() -> void;
auto run_rewrite_rules() -> void;
auto run_eliminate() -> void;
auto run_elementary() -> void;
auto run_formal() -> void;
#ifndef ALGEBRA_NO_INTEGRATION
auto run_integration() -> void;
auto run_integration_100() -> void;
auto run_integration_table_coverage() -> void;
auto run_integration_adversarial() -> void;
auto run_integration_adversarial_80() -> void;
#endif
#ifndef ALGEBRA_NO_INTEGRATION_ENGINE
auto run_integration_engine() -> void;
auto run_formula_matrix() -> void;
auto run_hyper_derivatives() -> void;
auto run_hyperbolic_inverse_trig() -> void;
#endif
auto run_expr_cons() -> void;
auto run_sort() -> void;
auto run_numeric_N() -> void;
auto run_complex() -> void;
auto run_complex_b() -> void;
auto run_complex_plan() -> void;
auto run_complex_ct() -> void;
auto run_complex_parse() -> void;
auto run_funclib() -> void;
auto run_user_functions() -> void;
auto run_axioms() -> void;
auto run_match_status() -> void;
auto run_axiom_equality() -> void;
auto run_axiom_blueprint() -> void;
auto run_match_pm() -> void;
auto run_match_guard() -> void;
auto run_print_depth() -> void;
auto run_axiom_eval() -> void;
auto run_axiom_edge() -> void;
auto run_product_pairs() -> void;
auto run_radical_forms() -> void;
} // namespace expr_tests

int main() {
    // Line-buffered output: section wall-clock attribution (tools/sectime.py and
    // friends) relies on seeing each "== section ==" header the moment it is
    // printed; a block-buffered pipe batches them and mis-attributes seconds.
    std::cout.setf(std::ios::unitbuf);
    using namespace expr_tests;
    run_evaluate();
    run_simplify();
    run_reciprocal_cancellation();
    run_domain_guards();
    run_expand();
    run_simplify_low();
    run_match();
    run_derivative();
    run_factorial();
    run_sqrt_fold();
    run_numeric();
    run_overflow();
    run_robustness();
    run_value_preservation();
    run_defensive();
    run_collect_factor();
    run_solve();
    run_tree();
    run_canonicalize();
    run_systems();
    run_trig();
    run_formula();
    run_gcd_checked();
    run_simplify_100();
    run_trig_nested();
    run_match_200_p0();
    // Stress tier: heavy by construction (deep nesting, interacting metavariables).
    if (test::stress_mode())
        run_match_stress_50();
    else
        test::defer("match stress matrix (S-block)", "ALGEBRA_STRESS=1 runs it");
    run_match_ac();
    run_match_status();
    run_match_integration();
    run_rewrite();
    run_rewrite_rules();
    run_eliminate();
    run_elementary();
    run_formal();
#ifndef ALGEBRA_NO_INTEGRATION
    run_integration();
    run_integration_100();
    run_integration_table_coverage();
    run_integration_adversarial();
    if (test::stress_mode())
        run_integration_adversarial_80();
    else
        test::defer("integration adversarial 80", "ALGEBRA_STRESS=1 runs it");
#endif
#ifndef ALGEBRA_NO_INTEGRATION_ENGINE
    run_integration_engine();
    run_formula_matrix(); // §2.02 general-formula matrix (data-driven acceptance)
    run_hyper_derivatives();
    run_hyperbolic_inverse_trig();
#endif
    run_expr_cons();
    run_sort();
    run_numeric_N();
    run_complex();
    run_complex_b();
    run_complex_plan();
    run_complex_ct();
    run_complex_parse();
    run_funclib();       // ungated: the function registry is core, not integration
    run_user_functions(); // runtime user-defined functions (rules/definitions)
    run_axioms();         // declarative axiom registry (Batch A)
    run_axiom_eval();     // literal evaluation by recurrence (Batch B)
    run_axiom_edge();     // Batch B edges: negatives, funclib, parser
    run_axiom_equality(); // axioms as equality premisses (Batch C)
    run_axiom_blueprint(); // blueprint acceptance table migrated (Batch C close)
    run_match_pm();      // PM tables S7/S8/S10 (M2 of the matching plan)
    run_match_guard();    // guarded AC matching (M3 of the matching plan)
    run_print_depth();     // iterative printer depth contract (PRN)
    run_product_pairs(); // structural product-pair decomposition (core)
    run_radical_forms(); // sqrtdenest / radsimp equivalents (core)
    return test::suite_summary("expression suite");
}
