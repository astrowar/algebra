# AUDIT COVERAGE MATRIX — Repository-Wide Semantic Consolidation Audit

Baseline: HEAD `ea43dac7` (2026-12-23). Production code NOT modified. `build-gcc/` is stale (pre-dates current file names; `libalgebra.a` contains `canonicalize.cpp.o` etc.) and was used only to establish that no fresh baseline exists. No `build-cov/` / `.gcda` / `.gcov` artifacts exist in this checkout; coverage evidence is therefore the committed `docs/coverage_solver_calculus_numeric_inequalities_core.md` (pre-`ad7a56c9`/`e40a388e`, `build-cov` Debug `-O0 --coverage`, 38/38 + 390/390 at that time), treated as dated evidence, not current measurement. No ROM numbers below are measured in this audit; size claims cite `docs/size_ledger.md` / `SYMMATH_ROM_IMPLEMENTATION.md`.

Method: (A) normalized function-body hash (1,804 parsed definitions, whitespace/number-normalized) + duplicate-name census; (B) structural grep of control-flow/rewrite loops; (C) semantic grep by responsibility (`gcd`, `rational_to_double`, `same_var`, `linear_form`, `is_zero`, `expr_equal`, failure channels); (D) algorithm inventory by module; (E) pipeline grep of `simplify`/`rewrite`/`fixed_point` chains; (F) failure/status channel inventory; (G) representation inventory (`CanonPoly`/`DensePoly`/`ExprPoly`/`PVoly`/`KFrac`/`LinearForm`/`RatGrid`); (H) module/dependency + `CMakeLists.txt` target inventory; (I) unused-definition census (definition grep-count ≤ 2 across `src/include/tests/examples/ui`) + disabled-by-default module check. Intra-function analysis: full-read/sampled for the 42 hot files marked `HOT`; all other files: declaration-level + grep-level (signatures, includes, call sites) — see `Uncertainties`. A file with no finding is listed with `—`.

| File | LOC | Inspected | Passes | Intra-function | Cross-module | Ownership | Coverage evidence | Findings | Uncertainties |
|---|---|---|---|---|---|---|---|---|---|
| `include/symmath/algebra/complex.hpp` | 40 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/algebra/expand.hpp` | 61 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/algebra/factor.hpp` | 78 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/algebra/groebner.hpp` | 259 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/algebra/parity.hpp` | 54 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/algebra/polynomial.hpp` | 156 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/algebra/rational.hpp` | 134 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/algebra/simplify.hpp` | 127 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/algebra/structural.hpp` | 106 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/algebra/trigonometric.hpp` | 62 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/calculus/continuity.hpp` | 52 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/calculus/differentiate.hpp` | 194 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/calculus/integrate.hpp` | 231 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/calculus/limit.hpp` | 135 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/calculus/rational_shape.hpp` | 120 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/calculus/series.hpp` | 183 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/calculus/sum_product.hpp` | 134 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/calculus/vector_ops.hpp` | 214 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/api.hpp` | 46 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/assumptions.hpp` | 155 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/attributes.hpp` | 52 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/complexity.hpp` | 41 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/constants.hpp` | 26 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/equivalence.hpp` | 93 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/error.hpp` | 68 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/expression.hpp` | 644 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/failure.hpp` | 71 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/failure_matrix.hpp` | 417 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/format.hpp` | 55 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/gaussian_value.hpp` | 85 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/head.hpp` | 59 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/identifier.hpp` | 67 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/identifier_generator.hpp` | 38 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/index.hpp` | 64 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/integer.hpp` | 186 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/interval.hpp` | 67 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/machine_precision.hpp` | 61 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/node_invariants.hpp` | 30 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/numeric_core.hpp` | 38 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/numeric_facade.hpp` | 140 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/numeric_value.hpp` | 76 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/proof_origin.hpp` | 47 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/rational_value.hpp` | 83 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/symbol.hpp` | 24 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/core/trap.hpp` | 29 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/engine/composition.hpp` | 252 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/engine/definitions.hpp` | 144 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/engine/limits.hpp` | 66 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/engine/patterns.hpp` | 224 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/engine/rules.hpp` | 142 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/engine/status.hpp` | 127 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/engine/traversal.hpp` | 27 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/inequalities/analysis.hpp` | 78 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/inequalities/inequality.hpp` | 93 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/inequalities/inequality_solve.hpp` | 73 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/inequalities/transformations.hpp` | 127 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/linalg/eigen.hpp` | 49 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/linalg/linear_programming.hpp` | 54 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/linalg/matrix.hpp` | 156 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/linalg/solve.hpp` | 120 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/linalg/vector_geometry.hpp` | 76 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/numeric/integrate.hpp` | 77 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/numeric/ode.hpp` | 117 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/numeric/ode_advanced.hpp` | 267 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/numeric/optimize.hpp` | 57 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/numeric/result.hpp` | 100 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/numeric/roots.hpp` | 94 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/numeric/sum.hpp` | 52 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/numeric/transcendent.hpp` | 136 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/numeric/value.hpp` | 139 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/solver/algebraic.hpp` | 95 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/solver/numeric.hpp` | 87 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/solver/ode_exact.hpp` | 219 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/solver/ode_families.hpp` | 295 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/solver/recurrence.hpp` | 86 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/solver/root_isolation.hpp` | 85 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/solver/solve.hpp` | 199 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `include/symmath/symmath.hpp` | 78 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/algebra/arith_fold.cpp` | 588 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-28 | see §2 |
| `src/algebra/arith_fold.hpp` | 74 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/algebra/complex.cpp` | 330 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-31 | see §2 |
| `src/algebra/expand.cpp` | 482 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-28 | — |
| `src/algebra/expand_factor_detail.cpp` | 586 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/algebra/expand_factor_detail.hpp` | 79 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/algebra/factor.cpp` | 223 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/algebra/groebner.cpp` | 1387 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-01,SC-10 | — |
| `src/algebra/parity.cpp` | 125 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/algebra/polynomial.cpp` | 1023 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-01,SC-05,SC-10 | — |
| `src/algebra/rational.cpp` | 462 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-01 | — |
| `src/algebra/rational_reduce.cpp` | 255 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-01 | see §2 |
| `src/algebra/simplify.cpp` | 734 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-20 | — |
| `src/algebra/simplify_detail.cpp` | 354 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-28 | see §2 |
| `src/algebra/simplify_detail.hpp` | 101 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/algebra/structural.cpp` | 524 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-07,SC-09 | — |
| `src/algebra/trigonometric.cpp` | 656 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/calculus/calc_detail.cpp` | 303 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/calc_detail.hpp` | 86 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/continuity.cpp` | 105 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/diff_detail.cpp` | 513 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-08 | — |
| `src/calculus/diff_detail.hpp` | 33 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/differentiate.cpp` | 339 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/calculus/integ_closure.cpp` | 243 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/integ_closure.hpp` | 29 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/integ_detail.cpp` | 2150 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-11,SC-12,SC-13,SC-14 | — |
| `src/calculus/integ_detail.hpp` | 284 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-11 | see §2 |
| `src/calculus/integ_radical.cpp` | 357 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/integ_radical.hpp` | 36 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/integ_trigpow.cpp` | 303 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/integ_trigpow.hpp` | 37 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/integrate.cpp` | 4038 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-11,SC-12,SC-13 | — |
| `src/calculus/limit.cpp` | 258 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/limit_detail.cpp` | 2166 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-08,SC-15 | — |
| `src/calculus/limit_detail.hpp` | 96 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/rational_shape.cpp` | 308 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/series.cpp` | 1213 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-30 | — |
| `src/calculus/series_extensions.cpp` | 248 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-08 | see §2 |
| `src/calculus/sum_product.cpp` | 1502 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/calculus/vector_ops.cpp` | 542 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/core/assumptions.cpp` | 306 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/core/attributes.cpp` | 54 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/complexity.cpp` | 92 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/constants.cpp` | 11 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/equivalence.cpp` | 202 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/expression.cpp` | 618 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-09 | — |
| `src/core/failure.cpp` | 22 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/failure_matrix.cpp` | 66 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/format.cpp` | 521 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/core/gaussian_value.cpp` | 79 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-31 | see §2 |
| `src/core/head.cpp` | 88 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/identifier.cpp` | 65 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/identifier.hpp` | 0 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/identifier_generator.cpp` | 35 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/index.cpp` | 23 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/integer.cpp` | 671 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/core/interval.cpp` | 136 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/machine_precision.cpp` | 97 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/node_invariants.cpp` | 126 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/nodes.cpp` | 259 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/numeric_core.cpp` | 329 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-07 | — |
| `src/core/numeric_value.cpp` | 17 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/proof_origin.cpp` | 21 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/rational_value.cpp` | 97 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/core/symbol.cpp` | 14 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/core/trap.cpp` | 37 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/engine/composition.cpp` | 599 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-20 | see §2 |
| `src/engine/definitions.cpp` | 194 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/engine/limits.cpp` | 52 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/engine/patterns.cpp` | 632 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-20 | see §2 |
| `src/engine/rules.cpp` | 495 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-20,SC-21 | — |
| `src/engine/status.cpp` | 190 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/engine/term_apply.cpp` | 216 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/engine/term_apply.hpp` | 40 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/engine/traversal.cpp` | 15 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/inequalities/analysis.cpp` | 520 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/inequalities/inequality.cpp` | 164 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/inequalities/inequality_solve.cpp` | 945 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-26 | — |
| `src/inequalities/transformations.cpp` | 477 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/ast_args.cpp` | 155 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/ast_args.hpp` | 89 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/atom_intern.hpp` | 83 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/canon_flat_map.hpp` | 232 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-32 | see §2 |
| `src/internal/complex_rules.cpp` | 116 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/complex_rules.hpp` | 19 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/conditional_rules.cpp` | 157 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/conditional_rules.hpp` | 25 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/dense_rat_poly.cpp` | 176 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-01,SC-05 | — |
| `src/internal/dense_rat_poly.hpp` | 63 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/embedded_eh_shim.cpp` | 19 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/exp_rules.cpp` | 109 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/exp_rules.hpp` | 17 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/flat_hash_map.cpp` | 71 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-32 | see §2 |
| `src/internal/flat_hash_map.hpp` | 69 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/fn_catalog.cpp` | 59 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/fn_catalog.hpp` | 98 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/gauss_detail.cpp` | 61 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/gauss_detail.hpp` | 56 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/input_guards.cpp` | 35 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/input_guards.hpp` | 32 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/linear_form.cpp` | 105 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-05 | — |
| `src/internal/linear_form.hpp` | 43 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/node_build.cpp` | 84 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/node_build.hpp` | 28 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/nonzero_canon.cpp` | 55 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-03 | see §2 |
| `src/internal/nonzero_canon.hpp` | 54 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-03 | see §2 |
| `src/internal/notable_angles.cpp` | 137 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/notable_angles.hpp` | 53 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/pattern_match.cpp` | 624 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-22 | — |
| `src/internal/pattern_match.hpp` | 151 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/poly_canon.cpp` | 1217 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-01,SC-02,SC-03,SC-04 | — |
| `src/internal/poly_canon.hpp` | 270 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-01,SC-02 | see §2 |
| `src/internal/power_rules.cpp` | 78 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/power_rules.hpp` | 15 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/rat_detail.cpp` | 278 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-02,SC-06 | — |
| `src/internal/rat_detail.hpp` | 92 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-02,SC-06 | see §2 |
| `src/internal/rat_z.cpp` | 227 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/rat_z.hpp` | 29 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/simplify_candidate.cpp` | 122 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/simplify_candidate.hpp` | 16 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/small_sort.hpp` | 26 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-32 | see §2 |
| `src/internal/special_values.cpp` | 231 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/special_values.hpp` | 31 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/sqrt_detail.cpp` | 33 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/sqrt_detail.hpp` | 22 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/square_collapse.cpp` | 143 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/square_collapse.hpp` | 19 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/stack_budget.cpp` | 40 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/stack_budget.hpp` | 45 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/text.cpp` | 170 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/text.hpp` | 73 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/trace.cpp` | 53 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-23 | see §2 |
| `src/internal/trace.hpp` | 69 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/trig_identities.cpp` | 187 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/trig_identities.hpp` | 72 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/unreachable.hpp` | 33 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/walk.cpp` | 83 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/internal/walk.hpp` | 45 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/linalg/eigen.cpp` | 922 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | excluded in dated doc (owner decision) | SC-29 | see §2 |
| `src/linalg/linear_programming.cpp` | 542 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | excluded in dated doc (owner decision) | — | see §2 |
| `src/linalg/lp_detail.cpp` | 199 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | excluded in dated doc (owner decision) | — | see §2 |
| `src/linalg/lp_detail.hpp` | 49 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | excluded in dated doc (owner decision) | — | see §2 |
| `src/linalg/matrix.cpp` | 466 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | excluded in dated doc (owner decision) | — | see §2 |
| `src/linalg/solve.cpp` | 1078 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | excluded in dated doc (owner decision) | SC-29 | — |
| `src/linalg/vector_geometry.cpp` | 362 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | excluded in dated doc (owner decision) | — | see §2 |
| `src/numeric/integrate.cpp` | 923 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-11 | — |
| `src/numeric/num_detail.cpp` | 547 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-07,SC-08 | — |
| `src/numeric/num_detail.hpp` | 122 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-07 | see §2 |
| `src/numeric/ode.cpp` | 1049 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-24 | — |
| `src/numeric/ode_advanced.cpp` | 193 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/numeric/optimize.cpp` | 231 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/numeric/result.cpp` | 130 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/numeric/roots.cpp` | 761 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-24,SC-25 | — |
| `src/numeric/sum.cpp` | 366 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/numeric/transcendent.cpp` | 854 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/numeric/value.cpp` | 114 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/solver/algebraic.cpp` | 232 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/solver/cardano_detail.cpp` | 683 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | — | — |
| `src/solver/cardano_detail.hpp` | 138 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/solver/numeric.cpp` | 208 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/solver/ode_classify.cpp` | 807 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-18 | see §2 |
| `src/solver/ode_common.cpp` | 62 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/solver/ode_common.hpp` | 45 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/solver/ode_exact.cpp` | 2306 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-05,SC-18 | — |
| `src/solver/ode_families.cpp` | 773 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-18 | see §2 |
| `src/solver/ode_special.cpp` | 1265 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-18 | see §2 |
| `src/solver/ode_special.hpp` | 22 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/solver/recurrence.cpp` | 311 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/solver/root_isolation.cpp` | 306 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/solver/solve.cpp` | 1772 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-05,SC-16,SC-17 | — |
| `src/solver/solve_detail.cpp` | 879 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | SC-01,SC-05,SC-16 | see §2 |
| `src/solver/solve_detail.hpp` | 175 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |
| `src/solver/trig_solve.cpp` | 738 | yes | A B C D E F G H I | yes (hot, sampled+grep) | yes | yes | dated doc only | SC-19 | — |
| `src/solver/trig_solve.hpp` | 39 | yes | A B C D F G H I | no — declaration/grep level only | partial (grep call-sites) | partial | dated doc only | — | see §2 |

Total production files inventoried: 252. `ui/` (13,660 LOC, C REPL + C++ adapter), `esp32/`, `tests/`, `examples/`, `tools/` were inventoried at module level and are covered in `SEMANTIC_CONSOLIDATION_AUDIT.md` findings SC-33/SC-34; per-file rows for non-library code are omitted deliberately and recorded here so the omission is explicit, not silent.

## 1. Passes not fully completed (explicit)

- **Intra-function analysis** was not completed line-by-line for non-hot files (67,135 LOC total; this audit sampled hot TUs and grep-probed all others). Findings from non-hot files are therefore hypotheses (confidence ≤ Medium) until a full read confirms them.
- **Coverage**: no fresh gcov run was performed (would require a build; baseline build is stale). The dated coverage table in `docs/coverage_solver_calculus_numeric_inequalities_core.md` is the only evidence; `src/linalg` was excluded there by owner decision and remains a coverage blind spot.
- **ROM measurement**: none performed. All ROM impacts in the audit are *expected/unmeasured* and must be re-measured with the `host-embed`/`wsl-embed` presets per `docs/size_ledger.md` §8–§10 before any batch is accepted.
- **Differential testing**: not run (no production change made). Every unification proposal requires the characterization/differential tests listed in `CONSOLIDATION_ROADMAP.md`.

## 2. Common uncertainties for non-hot files

- Whether an internal helper is truly single-use or called only via macro/template instantiation (grep-count method undercounts template instantiations).
- Whether a `static` helper duplicates logic in another TU at statement level (hash pass only catches near-verbatim bodies; statement-level clones in different representations are flagged as hypotheses SC-xx).
- Whether disabled-by-default code paths (`SYMMATH_PATTERN_MATCH_ENABLED=OFF`, `SYMMATH_TRACE`) are exercised in any CI preset (no preset enables either).
