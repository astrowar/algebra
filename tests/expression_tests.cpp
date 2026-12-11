// Expression engine tests — driver.
//
// Holds the section table: one row per concern in tests/expression_<topic>_tests.cpp
// (one file per concern). The shared harness lives in framework.hpp +
// expression_framework.hpp; test_sections.hpp adds the registry/selection layer
// that ctest drives (`--list`, id filter, stress tiering).
#include "test_sections.hpp"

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
auto run_keys() -> void;
auto run_sqrt_extract() -> void;
auto run_gcd_concept() -> void;
} // namespace expr_tests

// ── The section table ────────────────────────────────────────────────────────
// One row per concern, in run order. This table is the single source of truth for
// what ctest registers: CMake parses the SEC(...) lines below (the "section-level
// ctest entries" block), keeps the ids whose body is compiled into this target,
// and registers one entry each — so `ctest -R expression.match` selects a concern
// instead of re-running 2018 checks. Renaming a row renames its ctest entry.
#define SEC(symbol, tier)     { ::test::section_id(#symbol), &expr_tests::symbol, ::test::tier_##tier },

static const ::test::Section kSections[] = {
    SEC(run_evaluate, quick)
    SEC(run_simplify, quick)
    SEC(run_reciprocal_cancellation, quick)
    SEC(run_domain_guards, quick)
    SEC(run_expand, quick)
    SEC(run_simplify_low, quick)
    SEC(run_match, quick)
    SEC(run_derivative, quick)
    SEC(run_factorial, quick)
    SEC(run_sqrt_fold, quick)
    SEC(run_numeric, quick)
    SEC(run_overflow, quick)
    SEC(run_robustness, quick)
    SEC(run_value_preservation, quick)
    SEC(run_defensive, quick)
    SEC(run_collect_factor, quick)
    SEC(run_solve, quick)
    SEC(run_tree, quick)
    SEC(run_canonicalize, quick)
    SEC(run_systems, quick)
    SEC(run_trig, quick)
    SEC(run_formula, quick)
    SEC(run_gcd_checked, quick)
    SEC(run_simplify_100, quick)
    SEC(run_trig_nested, quick)
    SEC(run_match_200_p0, quick)
    // Stress tier: heavy by construction (deep nesting, interacting
    // metavariables). Its own ctest entry sets ALGEBRA_STRESS=1.
    SEC(run_match_stress_50, stress)
    SEC(run_match_ac, quick)
    SEC(run_match_status, quick)
    SEC(run_match_integration, quick)
    SEC(run_rewrite, quick)
    SEC(run_rewrite_rules, quick)
    SEC(run_eliminate, quick)
    SEC(run_elementary, quick)
    SEC(run_formal, quick)
#ifndef ALGEBRA_NO_INTEGRATION
    SEC(run_integration, quick)
    SEC(run_integration_100, quick)
    SEC(run_integration_table_coverage, quick)
    SEC(run_integration_adversarial, quick)
    SEC(run_integration_adversarial_80, stress)
#endif
#ifndef ALGEBRA_NO_INTEGRATION_ENGINE
    SEC(run_integration_engine, quick)
    SEC(run_formula_matrix, quick)       // §2.02 general-formula matrix (data-driven acceptance)
    SEC(run_hyper_derivatives, quick)
    SEC(run_hyperbolic_inverse_trig, quick)
#endif
    SEC(run_expr_cons, quick)
    SEC(run_sort, quick)
    SEC(run_numeric_N, quick)
    SEC(run_complex, quick)
    SEC(run_complex_b, quick)
    SEC(run_complex_plan, quick)
    SEC(run_complex_ct, quick)
    SEC(run_complex_parse, quick)
    SEC(run_funclib, quick)         // ungated: the function registry is core, not integration
    SEC(run_user_functions, quick)  // runtime user-defined functions (rules/definitions)
    SEC(run_axioms, quick)          // declarative axiom registry (Batch A)
    SEC(run_axiom_eval, quick)      // literal evaluation by recurrence (Batch B)
    SEC(run_axiom_edge, quick)      // Batch B edges: negatives, funclib, parser
    SEC(run_axiom_equality, quick)  // axioms as equality premisses (Batch C)
    SEC(run_axiom_blueprint, quick) // blueprint acceptance table migrated (Batch C close)
    SEC(run_match_pm, quick)        // PM tables S7/S8/S10 (M2 of the matching plan)
    SEC(run_match_guard, quick)     // guarded AC matching (M3 of the matching plan)
    SEC(run_print_depth, quick)     // iterative printer depth contract (PRN)
    SEC(run_product_pairs, quick)   // structural product-pair decomposition (core)
    SEC(run_radical_forms, quick)   // sqrtdenest / radsimp equivalents (core)
    SEC(run_keys, quick)             // structural-key injectivity (KEY)
    SEC(run_sqrt_extract, quick)     // exact-number radical extraction + overflow refusal (SX)
    SEC(run_gcd_concept, quick)      // Euclidean property at the module border (GEC)
};

#undef SEC

int main(int argc, char** argv) {
    return ::test::run_suite("expression suite", kSections, argc, argv);
}
