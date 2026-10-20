cmake_minimum_required(VERSION 3.16)
project(algebra CXX)

# Full C++23 (std::format, std::print, std::expected) needs GCC 13+ / Clang 16+.
# Bump CMAKE_CXX_STANDARD to 23 when the toolchain allows it.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(algebra_demo src/main.cpp)
target_include_directories(algebra_demo PRIVATE include)
target_compile_options(algebra_demo PRIVATE -Wall -Wextra)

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
    tests/expression_match_200_tests.cpp
    tests/expression_match_stress_50_tests.cpp
    tests/expression_rewrite_tests.cpp
    tests/expression_eliminate_tests.cpp)
target_include_directories(algebra_tests PRIVATE include)
target_compile_options(algebra_tests PRIVATE -Wall -Wextra)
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
add_test(NAME algebra_equality_tests COMMAND algebra_equality_tests)
