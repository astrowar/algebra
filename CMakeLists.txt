cmake_minimum_required(VERSION 3.16)
project(algebra CXX)

# Full C++23 (std::format, std::print, std::expected) needs GCC 13+ / Clang 16+.
# Bump CMAKE_CXX_STANDARD to 23 when the toolchain allows it.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Header-only except for the definitions moved out of the headers: they were
# inline, so every TU recompiled them. Adding a moved-out definition means
# listing its .cpp here.
add_library(algebra STATIC
    src/canonicalize/canonicalize.cpp
    src/canonicalize/canonicalize_detail.cpp
    src/condition/condition_detail_1.cpp
    src/condition/condition_detail_2.cpp
    src/derivative/derivative.cpp
    src/derivative/derivative_detail.cpp
    src/domain/domain.cpp
    src/domain/domain_analyze.cpp
    src/domain/domain_coerce.cpp
    src/domain/domain_detail.cpp
    src/domain/domain_eval.cpp
    src/domain/domain_witness.cpp
    src/elementary/elementary_factors.cpp
    src/elementary/elementary_rules_1.cpp
    src/elementary/elementary_rules_2.cpp
    src/elementary/elementary_sign.cpp
    src/elementary/elementary_tier.cpp
    src/elementary/elementary_trig.cpp
    src/elementary/simplify_elementary.cpp
    src/eliminate/eliminate_1.cpp
    src/eliminate/eliminate_2.cpp
    src/eliminate/eliminate_3.cpp
    src/eliminate/eliminate_resultant.cpp
    src/equality/equality_check_1.cpp
    src/equality/equality_check_2.cpp
    src/equality/equality_detail.cpp
    src/equality/equality_poly_tier.cpp
    src/equality/equality_rational_tier.cpp
    src/equality/equality_types_1.cpp
    src/equality/equality_types_2.cpp
    src/expr/expr_core.cpp
    src/expr/expr_eval_1.cpp
    src/expr/expr_eval_2.cpp
    src/expr/expr_print.cpp
    src/manipulation/apart_1.cpp
    src/manipulation/apart_2.cpp
    src/manipulation/apart_3.cpp
    src/manipulation/cancel.cpp
    src/manipulation/coefficient.cpp
    src/manipulation/collect.cpp
    src/manipulation/expand.cpp
    src/manipulation/factor.cpp
    src/manipulation/factor_terms.cpp
    src/manipulation/full_simplify.cpp
    src/manipulation/horner.cpp
    src/manipulation/parts.cpp
    src/manipulation/refine.cpp
    src/manipulation/replace.cpp
    src/manipulation/together.cpp
    src/matching/matching.cpp
    src/matching/matching_ac.cpp
    src/parser/parser.cpp
    src/parser/parser_condition.cpp
    src/parser/parser_detail.cpp
    src/polynomial/polynomial.cpp
    src/polynomial/polynomial_detail.cpp
    src/polynomial/polynomial_from.cpp
    src/polynomial/polynomial_ops.cpp
    src/polynomial/polynomial_witness.cpp
    src/proof/proof_verify_1.cpp
    src/proof/proof_verify_2.cpp
    src/rational/rational_extract.cpp
    src/rational/rational_form.cpp
    src/rational/rational_witness.cpp
    src/rewrite/replace.cpp
    src/rewrite/rule.cpp
    src/rewrite/rewrite.cpp
    src/rewrite/rewrite_common.cpp
    src/simplify/simplify.cpp
    src/simplify/simplify_checked.cpp
    src/simplify/simplify_combine_1.cpp
    src/simplify/simplify_combine_2.cpp
    src/simplify/simplify_context.cpp
    src/simplify/simplify_elementary.cpp
    src/simplify/simplify_flatten.cpp
    src/simplify/simplify_fractions.cpp
    src/simplify/simplify_pi.cpp
    src/simplify/simplify_term.cpp
    src/solve/solve_1.cpp
    src/solve/solve_2.cpp
    src/solve/solve_detail_1.cpp
    src/solve/solve_detail_2.cpp
    src/solve/solve_solvers_1.cpp
    src/solve/solve_solvers_2.cpp
    src/systems/systems.cpp
    src/systems/systems_bounds_1.cpp
    src/systems/systems_bounds_2.cpp
    src/systems/systems_bounds_3.cpp
    src/systems/systems_linear.cpp
    src/systems/systems_normalize.cpp
    src/systems/systems_search.cpp
    src/trig/trig_expand.cpp
    src/trig/trig_reduce_1.cpp
    src/trig/trig_reduce_2.cpp
)
target_include_directories(algebra PUBLIC include)
target_compile_options(algebra PRIVATE -Wall -Wextra)

add_executable(algebra_demo src/main.cpp)
target_include_directories(algebra_demo PRIVATE include)
target_compile_options(algebra_demo PRIVATE -Wall -Wextra)
target_link_libraries(algebra_demo PRIVATE algebra)

enable_testing()

# Expression engine tests: one file per section, expression_tests.cpp is the
# driver (main). Shared harness: framework.hpp + expression_framework.hpp.
add_executable(algebra_tests
    tests/expression_tests.cpp
    tests/expression_evaluate_tests.cpp
    tests/expression_simplify_tests.cpp
    tests/expression_expand_tests.cpp
    tests/expression_match_tests.cpp
    tests/expression_derivative_tests.cpp
    tests/expression_factorial_tests.cpp
    tests/expression_numeric_tests.cpp
    tests/expression_overflow_tests.cpp
    tests/expression_collect_factor_tests.cpp
    tests/expression_solve_tests.cpp
    tests/expression_tree_tests.cpp
    tests/expression_canonicalize_tests.cpp
    tests/expression_systems_tests.cpp
    tests/expression_trig_tests.cpp
    tests/expression_formula_tests.cpp
    tests/expression_simplify_100_tests.cpp
    tests/expression_trig_nested_tests.cpp
    tests/expression_match_200_tests.cpp
    tests/expression_match_stress_50_tests.cpp
    tests/expression_match_ac_tests.cpp
    tests/expression_match_integration_tests.cpp
    tests/expression_rewrite_tests.cpp
    tests/expression_rewrite_rules_tests.cpp
    tests/expression_eliminate_tests.cpp
    tests/expression_elementary_tests.cpp
    )
target_include_directories(algebra_tests PRIVATE include)
target_compile_options(algebra_tests PRIVATE -Wall -Wextra)
target_link_libraries(algebra_tests PRIVATE algebra)
add_test(NAME algebra_tests COMMAND algebra_tests)

# Equality engine tests: one file per tier / policy section,
# equality_tests.cpp is the driver (main). Shared harness: framework.hpp +
# equality_framework.hpp.
add_executable(algebra_equality_tests
    tests/equality_tests.cpp
    tests/equality_structural_tests.cpp
    tests/equality_canonical_tests.cpp
    tests/equality_polynomial_tests.cpp
    tests/equality_domain_tests.cpp
    tests/equality_rational_tests.cpp
    tests/equality_policy_tests.cpp
    tests/equality_budget_tests.cpp
    tests/equality_explain_tests.cpp
    tests/equality_trace_tests.cpp
    tests/equality_certificate_tests.cpp
    tests/equality_robustness_tests.cpp
    tests/equality_adversarial_ps_tests.cpp
    tests/equality_adversarial_ct_tests.cpp
    tests/equality_adversarial_cw_tests.cpp
    tests/equality_adversarial_cp_tests.cpp
    tests/equality_adversarial_bg_tests.cpp
    tests/equality_adversarial_ns_tests.cpp
    tests/equality_adversarial_mt_tests.cpp
    tests/equality_adversarial_rm_tests.cpp)
target_include_directories(algebra_equality_tests PRIVATE include)
target_compile_options(algebra_equality_tests PRIVATE -Wall -Wextra)
target_link_libraries(algebra_equality_tests PRIVATE algebra)
add_test(NAME algebra_equality_tests COMMAND algebra_equality_tests)
