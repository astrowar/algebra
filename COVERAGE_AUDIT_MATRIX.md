# COVERAGE AUDIT MATRIX — Cobertura, alcançabilidade e código morto (2026-12-25)

Baseline: HEAD `aabc240f`. Cobertura medida: lib-only (`build-cov`, 41/41) e REPL-driven (`build-ui-cov` + `build-repl-cov`, 383/394; 11 falhas pré-existentes de goldens, idênticas ao build otimizado). Cada arquivo de produção aparece uma vez; `—` = sem achado. Classificação de regiões não cobertas: `UNCOVERED_CODE_INVENTORY.md`.

| File | Lib-only | Via REPL | Classificação |
|---|---|---|---|
| `include/symmath/algebra/complex.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/algebra/expand.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/algebra/factor.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/algebra/groebner.hpp` | 4% | 4% | ver inventário |
| `include/symmath/algebra/parity.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/algebra/polynomial.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/algebra/rational.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/algebra/simplify.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/algebra/structural.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/algebra/trigonometric.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/calculus/continuity.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/calculus/differentiate.hpp` | 2% | 2% | ver inventário |
| `include/symmath/calculus/integrate.hpp` | 3% | 3% | ver inventário |
| `include/symmath/calculus/limit.hpp` | 6% | 6% | ver inventário |
| `include/symmath/calculus/rational_shape.hpp` | 1% | 1% | ver inventário |
| `include/symmath/calculus/series.hpp` | 3% | 3% | ver inventário |
| `include/symmath/calculus/sum_product.hpp` | 9% | 9% | ver inventário |
| `include/symmath/calculus/vector_ops.hpp` | 3% | 3% | ver inventário |
| `include/symmath/core/api.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/assumptions.hpp` | 4% | 4% | ver inventário |
| `include/symmath/core/attributes.hpp` | 5% | 5% | ver inventário |
| `include/symmath/core/complexity.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/constants.hpp` | 15% | 15% | ver inventário |
| `include/symmath/core/equivalence.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/error.hpp` | 16% | 16% | ver inventário |
| `include/symmath/core/expression.hpp` | 23% | 16% | ver inventário |
| `include/symmath/core/failure.hpp` | 1% | 1% | ver inventário |
| `include/symmath/core/failure_matrix.hpp` | 4% | 4% | ver inventário |
| `include/symmath/core/format.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/gaussian_value.hpp` | 5% | 5% | ver inventário |
| `include/symmath/core/head.hpp` | 6% | 6% | ver inventário |
| `include/symmath/core/identifier.hpp` | 3% | 3% | ver inventário |
| `include/symmath/core/identifier_generator.hpp` | 4% | 4% | ver inventário |
| `include/symmath/core/index.hpp` | 13% | 13% | ver inventário |
| `include/symmath/core/integer.hpp` | 2% | 2% | ver inventário |
| `include/symmath/core/interval.hpp` | 10% | 10% | ver inventário |
| `include/symmath/core/machine_precision.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/node_invariants.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/numeric_core.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/numeric_facade.hpp` | 2% | 2% | ver inventário |
| `include/symmath/core/numeric_value.hpp` | 25% | 25% | ver inventário |
| `include/symmath/core/proof_origin.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/rational_value.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/symbol.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/core/trap.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/engine/composition.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/engine/definitions.hpp` | 2% | 2% | ver inventário |
| `include/symmath/engine/limits.hpp` | 2% | 2% | ver inventário |
| `include/symmath/engine/patterns.hpp` | 2% | 2% | ver inventário |
| `include/symmath/engine/rules.hpp` | 18% | 18% | ver inventário |
| `include/symmath/engine/status.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/engine/traversal.hpp` | 12% | 12% | ver inventário |
| `include/symmath/inequalities/analysis.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/inequalities/inequality.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/inequalities/inequality_solve.hpp` | 1% | 1% | ver inventário |
| `include/symmath/inequalities/transformations.hpp` | 1% | 1% | ver inventário |
| `include/symmath/linalg/eigen.hpp` | 4% | 4% | ver inventário |
| `include/symmath/linalg/linear_programming.hpp` | 5% | 5% | ver inventário |
| `include/symmath/linalg/matrix.hpp` | 4% | 4% | ver inventário |
| `include/symmath/linalg/solve.hpp` | 6% | 6% | ver inventário |
| `include/symmath/linalg/vector_geometry.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/numeric/integrate.hpp` | 7% | 7% | ver inventário |
| `include/symmath/numeric/ode.hpp` | 3% | 3% | ver inventário |
| `include/symmath/numeric/ode_advanced.hpp` | 2% | 2% | ver inventário |
| `include/symmath/numeric/optimize.hpp` | 8% | 8% | ver inventário |
| `include/symmath/numeric/result.hpp` | 4% | 4% | ver inventário |
| `include/symmath/numeric/roots.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/numeric/sum.hpp` | 9% | 9% | ver inventário |
| `include/symmath/numeric/transcendent.hpp` | 5% | 5% | ver inventário |
| `include/symmath/numeric/value.hpp` | 2% | 2% | ver inventário |
| `include/symmath/solver/algebraic.hpp` | 9% | 9% | ver inventário |
| `include/symmath/solver/numeric.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/solver/ode_exact.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/solver/ode_families.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/solver/recurrence.hpp` | header (n/a) | header (n/a) | — |
| `include/symmath/solver/root_isolation.hpp` | 3% | 3% | ver inventário |
| `include/symmath/solver/solve.hpp` | 4% | 4% | ver inventário |
| `include/symmath/symmath.hpp` | header (n/a) | header (n/a) | — |
| `src/algebra/arith_fold.cpp` | 65% | 62% | ver inventário |
| `src/algebra/arith_fold.hpp` | header (n/a) | header (n/a) | — |
| `src/algebra/complex.cpp` | 53% | 53% | ver inventário |
| `src/algebra/expand.cpp` | 73% | 73% | — |
| `src/algebra/expand_factor_detail.cpp` | 59% | 59% | ver inventário |
| `src/algebra/expand_factor_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/algebra/factor.cpp` | 66% | 66% | ver inventário |
| `src/algebra/groebner.cpp` | 66% | 66% | ver inventário |
| `src/algebra/parity.cpp` | 53% | 53% | ver inventário |
| `src/algebra/polynomial.cpp` | 63% | 74% | ver inventário |
| `src/algebra/rational.cpp` | 65% | 65% | ver inventário |
| `src/algebra/rational_reduce.cpp` | 67% | 67% | ver inventário |
| `src/algebra/simplify.cpp` | 51% | 51% | ver inventário |
| `src/algebra/simplify_detail.cpp` | 75% | 75% | — |
| `src/algebra/simplify_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/algebra/structural.cpp` | 55% | 54% | ver inventário |
| `src/algebra/trigonometric.cpp` | 53% | 53% | ver inventário |
| `src/calculus/calc_detail.cpp` | 64% | 64% | ver inventário |
| `src/calculus/calc_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/calculus/continuity.cpp` | 60% | 60% | ver inventário |
| `src/calculus/diff_detail.cpp` | 70% | 59% | — |
| `src/calculus/diff_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/calculus/differentiate.cpp` | 49% | 49% | ver inventário |
| `src/calculus/integ_closure.cpp` | 70% | 70% | — |
| `src/calculus/integ_closure.hpp` | header (n/a) | header (n/a) | — |
| `src/calculus/integ_detail.cpp` | 60% | 60% | ver inventário |
| `src/calculus/integ_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/calculus/integ_radical.cpp` | 64% | 64% | ver inventário |
| `src/calculus/integ_radical.hpp` | header (n/a) | header (n/a) | — |
| `src/calculus/integ_trigpow.cpp` | 69% | 69% | ver inventário |
| `src/calculus/integ_trigpow.hpp` | header (n/a) | header (n/a) | — |
| `src/calculus/integrate.cpp` | 63% | 63% | ver inventário |
| `src/calculus/limit.cpp` | 63% | 63% | ver inventário |
| `src/calculus/limit_detail.cpp` | 61% | 61% | ver inventário |
| `src/calculus/limit_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/calculus/rational_shape.cpp` | 67% | 66% | ver inventário |
| `src/calculus/series.cpp` | 51% | 48% | ver inventário |
| `src/calculus/series_extensions.cpp` | 68% | 68% | ver inventário |
| `src/calculus/sum_product.cpp` | 69% | 69% | ver inventário |
| `src/calculus/vector_ops.cpp` | 61% | 61% | ver inventário |
| `src/core/assumptions.cpp` | 57% | 57% | ver inventário |
| `src/core/attributes.cpp` | 66% | 66% | ver inventário |
| `src/core/complexity.cpp` | 48% | 48% | ver inventário |
| `src/core/constants.cpp` | 37% | 37% | ver inventário |
| `src/core/equivalence.cpp` | 64% | 64% | ver inventário |
| `src/core/expression.cpp` | 73% | 60% | — |
| `src/core/failure.cpp` | 36% | 36% | ver inventário |
| `src/core/failure_matrix.cpp` | 58% | 58% | ver inventário |
| `src/core/format.cpp` | 74% | 67% | — |
| `src/core/gaussian_value.cpp` | 57% | 57% | ver inventário |
| `src/core/head.cpp` | 53% | 53% | ver inventário |
| `src/core/identifier.cpp` | 51% | 51% | ver inventário |
| `src/core/identifier.hpp` | header (n/a) | header (n/a) | — |
| `src/core/identifier_generator.cpp` | 46% | 46% | ver inventário |
| `src/core/index.cpp` | 40% | 40% | ver inventário |
| `src/core/integer.cpp` | 62% | 62% | ver inventário |
| `src/core/interval.cpp` | 69% | 69% | ver inventário |
| `src/core/machine_precision.cpp` | 46% | 46% | ver inventário |
| `src/core/node_invariants.cpp` | 57% | 57% | ver inventário |
| `src/core/nodes.cpp` | 58% | 58% | ver inventário |
| `src/core/numeric_core.cpp` | 62% | 62% | ver inventário |
| `src/core/numeric_value.cpp` | 41% | 41% | ver inventário |
| `src/core/proof_origin.cpp` | 55% | 55% | ver inventário |
| `src/core/rational_value.cpp` | 48% | 48% | ver inventário |
| `src/core/symbol.cpp` | 36% | 36% | ver inventário |
| `src/core/trap.cpp` | 0% | 0% | DEFENSIVO/config |
| `src/engine/composition.cpp` | 49% | 49% | ver inventário |
| `src/engine/definitions.cpp` | 52% | 52% | ver inventário |
| `src/engine/limits.cpp` | 30% | 30% | ver inventário |
| `src/engine/patterns.cpp` | 48% | 48% | ver inventário |
| `src/engine/rules.cpp` | 44% | 25% | ver inventário |
| `src/engine/status.cpp` | 20% | 20% | ver inventário |
| `src/engine/term_apply.cpp` | 34% | 34% | ver inventário |
| `src/engine/term_apply.hpp` | header (n/a) | header (n/a) | — |
| `src/engine/traversal.cpp` | 16% | 16% | ver inventário |
| `src/inequalities/analysis.cpp` | 50% | 50% | ver inventário |
| `src/inequalities/inequality.cpp` | 64% | 63% | ver inventário |
| `src/inequalities/inequality_solve.cpp` | 65% | 65% | ver inventário |
| `src/inequalities/transformations.cpp` | 51% | 51% | ver inventário |
| `src/internal/ast_args.cpp` | 74% | 73% | — |
| `src/internal/ast_args.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/atom_intern.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/canon_flat_map.hpp` | 44% | 44% | ver inventário |
| `src/internal/complex_rules.cpp` | 75% | 75% | — |
| `src/internal/complex_rules.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/conditional_rules.cpp` | 48% | 47% | ver inventário |
| `src/internal/conditional_rules.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/dense_rat_poly.cpp` | 79% | 79% | — |
| `src/internal/dense_rat_poly.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/embedded_eh_shim.cpp` | 0% | 0% | DEFENSIVO/config |
| `src/internal/exp_rules.cpp` | 68% | 68% | ver inventário |
| `src/internal/exp_rules.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/flat_hash_map.cpp` | 60% | 60% | ver inventário |
| `src/internal/flat_hash_map.hpp` | 2% | 2% | ver inventário |
| `src/internal/fn_catalog.cpp` | 25% | 25% | ver inventário |
| `src/internal/fn_catalog.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/gauss_detail.cpp` | 67% | 67% | ver inventário |
| `src/internal/gauss_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/input_guards.cpp` | 21% | 21% | ver inventário |
| `src/internal/input_guards.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/iterate.hpp` | 33% | 33% | ver inventário |
| `src/internal/linear_form.cpp` | 72% | 72% | — |
| `src/internal/linear_form.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/node_build.cpp` | 39% | 39% | ver inventário |
| `src/internal/node_build.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/nonzero_canon.cpp` | 53% | 53% | ver inventário |
| `src/internal/nonzero_canon.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/notable_angles.cpp` | 43% | 43% | ver inventário |
| `src/internal/notable_angles.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/poly_canon.cpp` | 65% | 63% | ver inventário |
| `src/internal/poly_canon.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/poly_divrem.hpp` | 53% | 53% | ver inventário |
| `src/internal/power_rules.cpp` | 66% | 66% | ver inventário |
| `src/internal/power_rules.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/rat_detail.cpp` | 76% | 76% | — |
| `src/internal/rat_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/rat_z.cpp` | 67% | 67% | ver inventário |
| `src/internal/rat_z.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/simplify_candidate.cpp` | 65% | 60% | ver inventário |
| `src/internal/simplify_candidate.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/small_sort.hpp` | 29% | 29% | ver inventário |
| `src/internal/special_values.cpp` | 67% | 62% | ver inventário |
| `src/internal/special_values.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/sqrt_detail.cpp` | 70% | 70% | — |
| `src/internal/sqrt_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/square_collapse.cpp` | 56% | 56% | ver inventário |
| `src/internal/square_collapse.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/stack_budget.cpp` | 22% | 22% | ver inventário |
| `src/internal/stack_budget.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/text.cpp` | 45% | 45% | ver inventário |
| `src/internal/text.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/trace.cpp` | não instrumentado | não instrumentado | — |
| `src/internal/trace.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/trig_identities.cpp` | 60% | 60% | ver inventário |
| `src/internal/trig_identities.hpp` | header (n/a) | header (n/a) | — |
| `src/internal/unreachable.hpp` | 0% | 0% | DEFENSIVO/config |
| `src/internal/walk.cpp` | 27% | 27% | ver inventário |
| `src/internal/walk.hpp` | header (n/a) | header (n/a) | — |
| `src/linalg/eigen.cpp` | 52% | 11% | ver inventário |
| `src/linalg/linear_programming.cpp` | 34% | 30% | ver inventário |
| `src/linalg/lp_detail.cpp` | 69% | 63% | ver inventário |
| `src/linalg/lp_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/linalg/matrix.cpp` | 51% | 51% | ver inventário |
| `src/linalg/solve.cpp` | 56% | 47% | ver inventário |
| `src/linalg/vector_geometry.cpp` | 70% | 68% | — |
| `src/numeric/integrate.cpp` | 52% | 52% | ver inventário |
| `src/numeric/num_detail.cpp` | 65% | 64% | ver inventário |
| `src/numeric/num_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/numeric/ode.cpp` | 61% | 61% | ver inventário |
| `src/numeric/ode_advanced.cpp` | 57% | 57% | ver inventário |
| `src/numeric/optimize.cpp` | 56% | 56% | ver inventário |
| `src/numeric/result.cpp` | 61% | 61% | ver inventário |
| `src/numeric/roots.cpp` | 63% | 63% | ver inventário |
| `src/numeric/sum.cpp` | 61% | 61% | ver inventário |
| `src/numeric/transcendent.cpp` | 72% | 72% | — |
| `src/numeric/value.cpp` | 54% | 54% | ver inventário |
| `src/solver/algebraic.cpp` | 57% | 57% | ver inventário |
| `src/solver/cardano_detail.cpp` | 53% | 45% | ver inventário |
| `src/solver/cardano_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/solver/numeric.cpp` | 50% | 50% | ver inventário |
| `src/solver/ode_classify.cpp` | 87% | 81% | — |
| `src/solver/ode_common.cpp` | 64% | 64% | ver inventário |
| `src/solver/ode_common.hpp` | header (n/a) | header (n/a) | — |
| `src/solver/ode_exact.cpp` | 72% | 59% | — |
| `src/solver/ode_families.cpp` | 69% | 51% | ver inventário |
| `src/solver/ode_special.cpp` | 41% | 41% | ver inventário |
| `src/solver/ode_special.hpp` | header (n/a) | header (n/a) | — |
| `src/solver/recurrence.cpp` | 66% | 66% | ver inventário |
| `src/solver/root_isolation.cpp` | 64% | 64% | ver inventário |
| `src/solver/solve.cpp` | 53% | 41% | ver inventário |
| `src/solver/solve_detail.cpp` | 56% | 54% | ver inventário |
| `src/solver/solve_detail.hpp` | header (n/a) | header (n/a) | — |
| `src/solver/trig_solve.cpp` | 57% | 57% | ver inventário |
| `src/solver/trig_solve.hpp` | header (n/a) | header (n/a) | — |
| `ui/adapter/adapter_common.h` | header (n/a) | header (n/a) | — |
| `ui/adapter/adapter_convert.cpp` | não instrumentado | 67% | — |
| `ui/adapter/adapter_dsolve.cpp` | não instrumentado | 79% | — |
| `ui/adapter/adapter_expr_ops.cpp` | não instrumentado | 83% | — |
| `ui/adapter/adapter_groebner.cpp` | não instrumentado | 81% | — |
| `ui/adapter/adapter_ineq.cpp` | não instrumentado | 75% | — |
| `ui/adapter/adapter_main.c` | não instrumentado | 46% | — |
| `ui/adapter/adapter_ops.cpp` | não instrumentado | 68% | — |
| `ui/adapter/adapter_patterns.cpp` | não instrumentado | 62% | — |
| `ui/build-adapter-cov/CMakeFiles/3.30.2/CompilerIdC/CMakeCCompilerId.c` | não instrumentado | não instrumentado | — |
| `ui/build-adapter-cov/CMakeFiles/3.30.2/CompilerIdCXX/CMakeCXXCompilerId.cpp` | não instrumentado | não instrumentado | — |
| `ui/build-adapter/CMakeFiles/3.30.2/CompilerIdC/CMakeCCompilerId.c` | não instrumentado | não instrumentado | — |
| `ui/build-adapter/CMakeFiles/3.30.2/CompilerIdCXX/CMakeCXXCompilerId.cpp` | não instrumentado | não instrumentado | — |
| `ui/build-ui-cov/CMakeFiles/3.30.2/CompilerIdC/CMakeCCompilerId.c` | não instrumentado | não instrumentado | — |
| `ui/build-ui-cov/CMakeFiles/3.30.2/CompilerIdCXX/CMakeCXXCompilerId.cpp` | não instrumentado | não instrumentado | — |
| `ui/examples/demo.c` | não instrumentado | 0% | — |
| `ui/include/sym/config.h` | header (n/a) | header (n/a) | — |
| `ui/include/sym/engine.h` | header (n/a) | header (n/a) | — |
| `ui/include/sym/lineedit.h` | header (n/a) | header (n/a) | — |
| `ui/include/sym/parser.h` | header (n/a) | header (n/a) | — |
| `ui/include/sym/plot.h` | header (n/a) | header (n/a) | — |
| `ui/include/sym/render.h` | header (n/a) | 28% | — |
| `ui/include/sym/session.h` | header (n/a) | header (n/a) | — |
| `ui/include/sym/types.h` | header (n/a) | header (n/a) | — |
| `ui/include/sym/util.h` | header (n/a) | header (n/a) | — |
| `ui/src/lineedit.c` | não instrumentado | 65% | — |
| `ui/src/parser.c` | não instrumentado | 86% | — |
| `ui/src/plot.c` | não instrumentado | 61% | — |
| `ui/src/render_2d.c` | não instrumentado | 59% | — |
| `ui/src/render_linear.c` | não instrumentado | 77% | — |
| `ui/src/render_pretty.c` | não instrumentado | 72% | — |
| `ui/src/render_result.c` | não instrumentado | 79% | — |
| `ui/src/session.c` | não instrumentado | 65% | — |
| `ui/src/session_cmds.c` | não instrumentado | 63% | — |
| `ui/src/session_expand.c` | não instrumentado | 67% | — |
| `ui/src/session_internal.h` | header (n/a) | header (n/a) | — |
| `ui/src/util.c` | não instrumentado | 54% | — |
| `ui/test_engine/test_engine.c` | não instrumentado | 55% | — |
| `ui/test_engine/test_engine.h` | header (n/a) | header (n/a) | — |
| `ui/tests/harness.h` | header (n/a) | header (n/a) | — |
| `ui/tests/test_fuzz.c` | não instrumentado | 70% | — |
| `ui/tests/test_lineedit.c` | não instrumentado | 83% | — |
| `ui/tests/test_parser.c` | não instrumentado | 79% | — |
| `ui/tests/test_plot.c` | não instrumentado | 80% | — |
| `ui/tests/test_portability.c` | não instrumentado | 80% | — |
| `ui/tests/test_regressions_c31.c` | não instrumentado | 84% | — |
| `ui/tests/test_regressions_c45.cpp` | não instrumentado | 74% | — |
| `ui/tests/test_render.c` | não instrumentado | 82% | — |
| `ui/tests/test_render2d.c` | não instrumentado | 65% | — |
| `ui/tests/test_render_pretty.c` | não instrumentado | 79% | — |
| `ui/tests/test_roundtrip_pretty.cpp` | não instrumentado | 71% | — |
| `ui/tests/test_session.c` | não instrumentado | 81% | — |
| `ui/tests/test_session_expansion.cpp` | não instrumentado | 81% | — |
| `ui/tests/test_universal_expr.cpp` | não instrumentado | 93% | — |
| `ui/tools/corpus_runner.c` | não instrumentado | 51% | — |
