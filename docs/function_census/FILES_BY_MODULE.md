# Arquivos por modulo (.cpp / .hpp) — censo

> Gerado de `docs/function_census/functions.json` (biblioteca canonica: `src/` + `include/symmath/`).
> Escopo dos agentes de documentacao: apenas os arquivos listados na sua secao.
> `esp32/`, `build*/`, `ui/`, `tests/` e `tools/` ficam fora (copia vendorizada / artefatos / nao sao a lib).
> Colunas: arquivo, funcoes censadas, sem doc (`doc_kind == none`).

## algebra — 27 arquivos · 663 funcoes · 385 sem doc

| Arquivo |
|---|
| `include/symmath/algebra/complex.hpp` |
| `include/symmath/algebra/expand.hpp` |
| `include/symmath/algebra/factor.hpp` |
| `include/symmath/algebra/groebner.hpp` |
| `include/symmath/algebra/parity.hpp` |
| `include/symmath/algebra/polynomial.hpp` |
| `include/symmath/algebra/rational.hpp` |
| `include/symmath/algebra/simplify.hpp` |
| `include/symmath/algebra/structural.hpp` |
| `include/symmath/algebra/trigonometric.hpp` |
| `src/algebra/arith_fold.cpp` |
| `src/algebra/arith_fold.hpp` |
| `src/algebra/complex.cpp` |
| `src/algebra/expand.cpp` |
| `src/algebra/expand_factor_detail.cpp` |
| `src/algebra/expand_factor_detail.hpp` |
| `src/algebra/factor.cpp` |
| `src/algebra/groebner.cpp` |
| `src/algebra/parity.cpp` |
| `src/algebra/polynomial.cpp` |
| `src/algebra/rational.cpp` |
| `src/algebra/rational_reduce.cpp` |
| `src/algebra/simplify.cpp` |
| `src/algebra/simplify_detail.cpp` |
| `src/algebra/simplify_detail.hpp` |
| `src/algebra/structural.cpp` |
| `src/algebra/trigonometric.cpp` |

## calculus — 31 arquivos · 830 funcoes · 409 sem doc

| Arquivo |
|---|
| `include/symmath/calculus/continuity.hpp` |
| `include/symmath/calculus/differentiate.hpp` |
| `include/symmath/calculus/integrate.hpp` |
| `include/symmath/calculus/limit.hpp` |
| `include/symmath/calculus/rational_shape.hpp` |
| `include/symmath/calculus/series.hpp` |
| `include/symmath/calculus/sum_product.hpp` |
| `include/symmath/calculus/vector_ops.hpp` |
| `src/calculus/calc_detail.cpp` |
| `src/calculus/calc_detail.hpp` |
| `src/calculus/continuity.cpp` |
| `src/calculus/diff_detail.cpp` |
| `src/calculus/diff_detail.hpp` |
| `src/calculus/differentiate.cpp` |
| `src/calculus/integ_closure.cpp` |
| `src/calculus/integ_closure.hpp` |
| `src/calculus/integ_detail.cpp` |
| `src/calculus/integ_detail.hpp` |
| `src/calculus/integ_radical.cpp` |
| `src/calculus/integ_radical.hpp` |
| `src/calculus/integ_trigpow.cpp` |
| `src/calculus/integ_trigpow.hpp` |
| `src/calculus/integrate.cpp` |
| `src/calculus/limit.cpp` |
| `src/calculus/limit_detail.cpp` |
| `src/calculus/limit_detail.hpp` |
| `src/calculus/rational_shape.cpp` |
| `src/calculus/series.cpp` |
| `src/calculus/series_extensions.cpp` |
| `src/calculus/sum_product.cpp` |
| `src/calculus/vector_ops.cpp` |

## core — 51 arquivos · 885 funcoes · 651 sem doc

| Arquivo |
|---|
| `include/symmath/core/assumptions.hpp` |
| `include/symmath/core/attributes.hpp` |
| `include/symmath/core/complexity.hpp` |
| `include/symmath/core/constants.hpp` |
| `include/symmath/core/equivalence.hpp` |
| `include/symmath/core/error.hpp` |
| `include/symmath/core/expression.hpp` |
| `include/symmath/core/failure.hpp` |
| `include/symmath/core/failure_matrix.hpp` |
| `include/symmath/core/format.hpp` |
| `include/symmath/core/gaussian_value.hpp` |
| `include/symmath/core/head.hpp` |
| `include/symmath/core/identifier.hpp` |
| `include/symmath/core/identifier_generator.hpp` |
| `include/symmath/core/index.hpp` |
| `include/symmath/core/integer.hpp` |
| `include/symmath/core/interval.hpp` |
| `include/symmath/core/machine_precision.hpp` |
| `include/symmath/core/node_invariants.hpp` |
| `include/symmath/core/numeric_core.hpp` |
| `include/symmath/core/numeric_facade.hpp` |
| `include/symmath/core/numeric_value.hpp` |
| `include/symmath/core/proof_origin.hpp` |
| `include/symmath/core/rational_value.hpp` |
| `include/symmath/core/symbol.hpp` |
| `include/symmath/core/trap.hpp` |
| `src/core/assumptions.cpp` |
| `src/core/attributes.cpp` |
| `src/core/complexity.cpp` |
| `src/core/constants.cpp` |
| `src/core/equivalence.cpp` |
| `src/core/expression.cpp` |
| `src/core/failure.cpp` |
| `src/core/failure_matrix.cpp` |
| `src/core/format.cpp` |
| `src/core/gaussian_value.cpp` |
| `src/core/head.cpp` |
| `src/core/identifier.cpp` |
| `src/core/identifier_generator.cpp` |
| `src/core/index.cpp` |
| `src/core/integer.cpp` |
| `src/core/interval.cpp` |
| `src/core/machine_precision.cpp` |
| `src/core/node_invariants.cpp` |
| `src/core/nodes.cpp` |
| `src/core/numeric_core.cpp` |
| `src/core/numeric_value.cpp` |
| `src/core/proof_origin.cpp` |
| `src/core/rational_value.cpp` |
| `src/core/symbol.cpp` |
| `src/core/trap.cpp` |

## engine — 16 arquivos · 295 funcoes · 180 sem doc

| Arquivo |
|---|
| `include/symmath/engine/composition.hpp` |
| `include/symmath/engine/definitions.hpp` |
| `include/symmath/engine/limits.hpp` |
| `include/symmath/engine/patterns.hpp` |
| `include/symmath/engine/rules.hpp` |
| `include/symmath/engine/status.hpp` |
| `include/symmath/engine/traversal.hpp` |
| `src/engine/composition.cpp` |
| `src/engine/definitions.cpp` |
| `src/engine/limits.cpp` |
| `src/engine/patterns.cpp` |
| `src/engine/rules.cpp` |
| `src/engine/status.cpp` |
| `src/engine/term_apply.cpp` |
| `src/engine/term_apply.hpp` |
| `src/engine/traversal.cpp` |

## inequalities — 8 arquivos · 108 funcoes · 55 sem doc

| Arquivo |
|---|
| `include/symmath/inequalities/analysis.hpp` |
| `include/symmath/inequalities/inequality.hpp` |
| `include/symmath/inequalities/inequality_solve.hpp` |
| `include/symmath/inequalities/transformations.hpp` |
| `src/inequalities/analysis.cpp` |
| `src/inequalities/inequality.cpp` |
| `src/inequalities/inequality_solve.cpp` |
| `src/inequalities/transformations.cpp` |

## internal — 61 arquivos · 515 funcoes · 320 sem doc

| Arquivo |
|---|
| `src/internal/ast_args.cpp` |
| `src/internal/ast_args.hpp` |
| `src/internal/atom_intern.hpp` |
| `src/internal/canon_flat_map.hpp` |
| `src/internal/complex_rules.cpp` |
| `src/internal/complex_rules.hpp` |
| `src/internal/conditional_rules.cpp` |
| `src/internal/conditional_rules.hpp` |
| `src/internal/dense_rat_poly.cpp` |
| `src/internal/dense_rat_poly.hpp` |
| `src/internal/embedded_eh_shim.cpp` |
| `src/internal/exp_rules.cpp` |
| `src/internal/exp_rules.hpp` |
| `src/internal/flat_hash_map.cpp` |
| `src/internal/flat_hash_map.hpp` |
| `src/internal/fn_catalog.cpp` |
| `src/internal/fn_catalog.hpp` |
| `src/internal/gauss_detail.cpp` |
| `src/internal/gauss_detail.hpp` |
| `src/internal/gauss_rat.hpp` |
| `src/internal/input_guards.cpp` |
| `src/internal/input_guards.hpp` |
| `src/internal/iterate.hpp` |
| `src/internal/linear_form.cpp` |
| `src/internal/linear_form.hpp` |
| `src/internal/node_build.cpp` |
| `src/internal/node_build.hpp` |
| `src/internal/nonzero_canon.cpp` |
| `src/internal/nonzero_canon.hpp` |
| `src/internal/notable_angles.cpp` |
| `src/internal/notable_angles.hpp` |
| `src/internal/poly_canon.cpp` |
| `src/internal/poly_canon.hpp` |
| `src/internal/poly_divrem.hpp` |
| `src/internal/positivity.hpp` |
| `src/internal/power_rules.cpp` |
| `src/internal/power_rules.hpp` |
| `src/internal/rat_detail.cpp` |
| `src/internal/rat_detail.hpp` |
| `src/internal/rat_z.cpp` |
| `src/internal/rat_z.hpp` |
| `src/internal/simplify_candidate.cpp` |
| `src/internal/simplify_candidate.hpp` |
| `src/internal/small_sort.hpp` |
| `src/internal/special_values.cpp` |
| `src/internal/special_values.hpp` |
| `src/internal/sqrt_detail.cpp` |
| `src/internal/sqrt_detail.hpp` |
| `src/internal/square_collapse.cpp` |
| `src/internal/square_collapse.hpp` |
| `src/internal/stack_budget.cpp` |
| `src/internal/stack_budget.hpp` |
| `src/internal/text.cpp` |
| `src/internal/text.hpp` |
| `src/internal/trace.cpp` |
| `src/internal/trace.hpp` |
| `src/internal/trig_identities.cpp` |
| `src/internal/trig_identities.hpp` |
| `src/internal/unreachable.hpp` |
| `src/internal/walk.cpp` |
| `src/internal/walk.hpp` |

## linalg — 12 arquivos · 300 funcoes · 188 sem doc

| Arquivo |
|---|
| `include/symmath/linalg/eigen.hpp` |
| `include/symmath/linalg/linear_programming.hpp` |
| `include/symmath/linalg/matrix.hpp` |
| `include/symmath/linalg/solve.hpp` |
| `include/symmath/linalg/vector_geometry.hpp` |
| `src/linalg/eigen.cpp` |
| `src/linalg/linear_programming.cpp` |
| `src/linalg/lp_detail.cpp` |
| `src/linalg/lp_detail.hpp` |
| `src/linalg/matrix.cpp` |
| `src/linalg/solve.cpp` |
| `src/linalg/vector_geometry.cpp` |

## numeric — 20 arquivos · 357 funcoes · 187 sem doc

| Arquivo |
|---|
| `include/symmath/numeric/integrate.hpp` |
| `include/symmath/numeric/ode.hpp` |
| `include/symmath/numeric/ode_advanced.hpp` |
| `include/symmath/numeric/optimize.hpp` |
| `include/symmath/numeric/result.hpp` |
| `include/symmath/numeric/roots.hpp` |
| `include/symmath/numeric/sum.hpp` |
| `include/symmath/numeric/transcendent.hpp` |
| `include/symmath/numeric/value.hpp` |
| `src/numeric/integrate.cpp` |
| `src/numeric/num_detail.cpp` |
| `src/numeric/num_detail.hpp` |
| `src/numeric/ode.cpp` |
| `src/numeric/ode_advanced.cpp` |
| `src/numeric/optimize.cpp` |
| `src/numeric/result.cpp` |
| `src/numeric/roots.cpp` |
| `src/numeric/sum.cpp` |
| `src/numeric/transcendent.cpp` |
| `src/numeric/value.cpp` |

## solver — 25 arquivos · 595 funcoes · 290 sem doc

| Arquivo |
|---|
| `include/symmath/solver/algebraic.hpp` |
| `include/symmath/solver/numeric.hpp` |
| `include/symmath/solver/ode_exact.hpp` |
| `include/symmath/solver/ode_families.hpp` |
| `include/symmath/solver/recurrence.hpp` |
| `include/symmath/solver/root_isolation.hpp` |
| `include/symmath/solver/solve.hpp` |
| `src/solver/algebraic.cpp` |
| `src/solver/cardano_detail.cpp` |
| `src/solver/cardano_detail.hpp` |
| `src/solver/numeric.cpp` |
| `src/solver/ode_classify.cpp` |
| `src/solver/ode_common.cpp` |
| `src/solver/ode_common.hpp` |
| `src/solver/ode_exact.cpp` |
| `src/solver/ode_families.cpp` |
| `src/solver/ode_special.cpp` |
| `src/solver/ode_special.hpp` |
| `src/solver/recurrence.cpp` |
| `src/solver/root_isolation.cpp` |
| `src/solver/solve.cpp` |
| `src/solver/solve_detail.cpp` |
| `src/solver/solve_detail.hpp` |
| `src/solver/trig_solve.cpp` |
| `src/solver/trig_solve.hpp` |
