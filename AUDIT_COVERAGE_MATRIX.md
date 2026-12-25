# AUDIT COVERAGE MATRIX — Re-execução 2026-12-25

Baseline: HEAD `32b52bad` (2026-12-25). Production code NOT modified nesta passada (só `pv_trim` removido no commit `32b52bad`, após a medição). Cobertura medida em `build-cov` (41/41 ctest verde) com o método corrigido do `CODE_COVERAGE_BASELINE.md`: **81,2% linhas (28.688/35.336) / 63,0% branches** em `src/` (gcovr 5.0, busca restrita ao build, linhas não-código excluídas). `ui/` foi instrumentada na missão de cobertura seguinte — ver §2 e `CODE_COVERAGE_BASELINE.md`. O registro da campanha original (baseline `ea43dac7`) foi substituído por esta matriz, que é a evidência desta re-execução; achados re-verificados sem mudança de status estão em `MATHEMATICAL_OWNERSHIP.md` §2.

Método desta passada: (A) censo de definições (3.140, heurística col-0) + nomes definidos em >1 arquivo; (B/C) leitura de pares por responsabilidade; (F) inventário de canais de falha (`operation_is_stub`); (G) inventário de representações e donos (`canon_rat_*`, `DensePoly`); (H) inventário de módulos/alvos; (I) censo de API pública sem uso (762 nomes únicos com `SYMMATH_API`; 349 com ocorrência em `ui/`, 413 API-only — ver `REACHABILITY_ANALYSIS.md`). Intra-function: leitura profunda apenas dos arquivos marcados `deep`; os demais são censo/grep (assinaturas, inclui, call sites). Arquivo sem achado aparece com `—` — ausência de achado não é ausência de análise.

| File | LOC | Cobertura (linhas) | Intra-function | Achados |
|---|---|---|---|---|
| `include/symmath/algebra/complex.hpp` | 40 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/expand.hpp` | 61 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/factor.hpp` | 78 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/groebner.hpp` | 259 | 5/5 (100.0%) | no — censo/grep apenas | —
| `include/symmath/algebra/parity.hpp` | 54 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/polynomial.hpp` | 156 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/rational.hpp` | 134 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/simplify.hpp` | 127 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/structural.hpp` | 106 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/trigonometric.hpp` | 62 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/calculus/continuity.hpp` | 52 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/calculus/differentiate.hpp` | 194 | 4/4 (100.0%) | no — censo/grep apenas | —
| `include/symmath/calculus/integrate.hpp` | 231 | 3/3 (100.0%) | no — censo/grep apenas | —
| `include/symmath/calculus/limit.hpp` | 135 | 5/5 (100.0%) | no — censo/grep apenas | —
| `include/symmath/calculus/rational_shape.hpp` | 120 | 1/60 (1%) | no — censo/grep apenas | — |
| `include/symmath/calculus/series.hpp` | 183 | 5/5 (100.0%) | no — censo/grep apenas | —
| `include/symmath/calculus/sum_product.hpp` | 138 | 6/6 (100.0%) | no — censo/grep apenas | —
| `include/symmath/calculus/vector_ops.hpp` | 214 | 5/5 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/api.hpp` | 46 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/assumptions.hpp` | 158 | 4/4 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/attributes.hpp` | 52 | 1/1 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/complexity.hpp` | 41 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/constants.hpp` | 26 | 3/3 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/equivalence.hpp` | 93 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/error.hpp` | 68 | 8/13 (61.5%) | no — censo/grep apenas | —
| `include/symmath/core/expression.hpp` | 665 | 59/59 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/failure.hpp` | 71 | 1/1 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/failure_matrix.hpp` | 417 | 7/7 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/format.hpp` | 55 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/gaussian_value.hpp` | 85 | 3/3 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/head.hpp` | 59 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/identifier.hpp` | 67 | 1/1 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/identifier_generator.hpp` | 38 | 1/1 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/index.hpp` | 64 | 7/9 (77.8%) | no — censo/grep apenas | —
| `include/symmath/core/integer.hpp` | 186 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/interval.hpp` | 67 | 3/3 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/machine_precision.hpp` | 61 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/node_invariants.hpp` | 30 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/numeric_core.hpp` | 38 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/numeric_facade.hpp` | 140 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/core/numeric_value.hpp` | 76 | 12/13 (92.3%) | no — censo/grep apenas | —
| `include/symmath/core/proof_origin.hpp` | 47 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/rational_value.hpp` | 83 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/symbol.hpp` | 24 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/trap.hpp` | 29 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/engine/composition.hpp` | 252 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/engine/definitions.hpp` | 144 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/engine/limits.hpp` | 66 | 1/1 (100.0%) | no — censo/grep apenas | —
| `include/symmath/engine/patterns.hpp` | 224 | 4/4 (100.0%) | no — censo/grep apenas | —
| `include/symmath/engine/rules.hpp` | 142 | 13/13 (100.0%) | no — censo/grep apenas | —
| `include/symmath/engine/status.hpp` | 127 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/engine/traversal.hpp` | 27 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/inequalities/analysis.hpp` | 78 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/inequalities/inequality.hpp` | 93 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/inequalities/inequality_solve.hpp` | 73 | 1/1 (100.0%) | no — censo/grep apenas | —
| `include/symmath/inequalities/transformations.hpp` | 127 | 1/1 (100.0%) | no — censo/grep apenas | —
| `include/symmath/linalg/eigen.hpp` | 49 | 1/1 (100.0%) | no — censo/grep apenas | —
| `include/symmath/linalg/linear_programming.hpp` | 54 | 1/20 (5%) | no — censo/grep apenas | — |
| `include/symmath/linalg/matrix.hpp` | 156 | 5/5 (100.0%) | no — censo/grep apenas | —
| `include/symmath/linalg/solve.hpp` | 150 | 5/5 (100.0%) | no — censo/grep apenas | —
| `include/symmath/linalg/vector_geometry.hpp` | 76 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/numeric/integrate.hpp` | 77 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/numeric/ode.hpp` | 117 | 2/64 (3%) | no — censo/grep apenas | — |
| `include/symmath/numeric/ode_advanced.hpp` | 267 | 5/5 (100.0%) | no — censo/grep apenas | —
| `include/symmath/numeric/optimize.hpp` | 61 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/numeric/result.hpp` | 100 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/numeric/roots.hpp` | 94 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/numeric/sum.hpp` | 52 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/numeric/transcendent.hpp` | 138 | 4/4 (100.0%) | no — censo/grep apenas | —
| `include/symmath/numeric/value.hpp` | 139 | 2/2 (100.0%) | no — censo/grep apenas | —
| `include/symmath/solver/algebraic.hpp` | 95 | 4/4 (100.0%) | no — censo/grep apenas | —
| `include/symmath/solver/numeric.hpp` | 87 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/solver/ode_exact.hpp` | 234 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/solver/ode_families.hpp` | 295 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/solver/recurrence.hpp` | 86 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/solver/root_isolation.hpp` | 85 | 1/1 (100.0%) | no — censo/grep apenas | —
| `include/symmath/solver/solve.hpp` | 199 | 4/4 (100.0%) | no — censo/grep apenas | —
| `include/symmath/symmath.hpp` | 78 | header (n/a) | no — censo/grep apenas | — |
| `src/algebra/arith_fold.cpp` | 695 | 403/444 (90.8%) | deep (amostrado) | SC-41
| `src/algebra/arith_fold.hpp` | 88 | header (n/a) | no — censo/grep apenas | — |
| `src/algebra/complex.cpp` | 330 | 141/200 (70.5%) | deep (amostrado) | —
| `src/algebra/expand.cpp` | 541 | 371/374 (99.2%) | no — censo/grep apenas | —
| `src/algebra/expand_factor_detail.cpp` | 583 | 316/323 (97.8%) | deep (amostrado) | SC-43
| `src/algebra/expand_factor_detail.hpp` | 79 | header (n/a) | no — censo/grep apenas | — |
| `src/algebra/factor.cpp` | 223 | 136/138 (98.6%) | no — censo/grep apenas | —
| `src/algebra/groebner.cpp` | 1387 | 851/1045 (81.4%) | no — censo/grep apenas | —
| `src/algebra/parity.cpp` | 129 | 57/75 (76.0%) | no — censo/grep apenas | —
| `src/algebra/polynomial.cpp` | 1011 | 586/649 (90.3%) | no — censo/grep apenas | —
| `src/algebra/rational.cpp` | 462 | 243/273 (89.0%) | no — censo/grep apenas | —
| `src/algebra/rational_reduce.cpp` | 255 | 157/181 (86.7%) | no — censo/grep apenas | —
| `src/algebra/simplify.cpp` | 750 | 335/399 (84.0%) | no — censo/grep apenas | —
| `src/algebra/simplify_detail.cpp` | 354 | 251/253 (99.2%) | deep (amostrado) | SC-46 (dono)
| `src/algebra/simplify_detail.hpp` | 101 | header (n/a) | no — censo/grep apenas | — |
| `src/algebra/structural.cpp` | 525 | 257/296 (86.8%) | deep (amostrado) | —
| `src/algebra/trigonometric.cpp` | 656 | 325/416 (78.1%) | no — censo/grep apenas | —
| `src/calculus/calc_detail.cpp` | 303 | 176/184 (95.7%) | no — censo/grep apenas | —
| `src/calculus/calc_detail.hpp` | 86 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/continuity.cpp` | 105 | 57/62 (91.9%) | no — censo/grep apenas | —
| `src/calculus/diff_detail.cpp` | 546 | 275/320 (85.9%) | deep (amostrado) | —
| `src/calculus/diff_detail.hpp` | 33 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/differentiate.cpp` | 340 | 157/225 (69.8%) | no — censo/grep apenas | —
| `src/calculus/integ_closure.cpp` | 243 | 150/153 (98.0%) | no — censo/grep apenas | —
| `src/calculus/integ_closure.hpp` | 29 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/integ_detail.cpp` | 2143 | 1162/1379 (84.3%) | no — censo/grep apenas | —
| `src/calculus/integ_detail.hpp` | 284 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/integ_radical.cpp` | 357 | 210/212 (99.1%) | no — censo/grep apenas | —
| `src/calculus/integ_radical.hpp` | 36 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/integ_trigpow.cpp` | 303 | 185/187 (98.9%) | no — censo/grep apenas | —
| `src/calculus/integ_trigpow.hpp` | 37 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/integrate.cpp` | 4195 | 2083/2450 (85.0%) | deep (amostrado) | —
| `src/calculus/limit.cpp` | 258 | 142/148 (95.9%) | no — censo/grep apenas | —
| `src/calculus/limit_detail.cpp` | 2226 | 1186/1431 (82.9%) | deep (amostrado) | SC-45
| `src/calculus/limit_detail.hpp` | 96 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/rational_shape.cpp` | 308 | 175/196 (89.3%) | no — censo/grep apenas | —
| `src/calculus/series.cpp` | 1213 | 527/721 (73.1%) | no — censo/grep apenas | —
| `src/calculus/series_extensions.cpp` | 248 | 154/173 (89.0%) | no — censo/grep apenas | —
| `src/calculus/sum_product.cpp` | 1513 | 963/1154 (83.4%) | deep (amostrado) | —
| `src/calculus/vector_ops.cpp` | 514 | 284/317 (89.6%) | no — censo/grep apenas | —
| `src/core/assumptions.cpp` | 319 | 173/190 (91.1%) | no — censo/grep apenas | —
| `src/core/attributes.cpp` | 54 | 33/34 (97.1%) | no — censo/grep apenas | —
| `src/core/complexity.cpp` | 92 | 38/38 (100.0%) | no — censo/grep apenas | —
| `src/core/constants.cpp` | 11 | 3/3 (100.0%) | no — censo/grep apenas | —
| `src/core/equivalence.cpp` | 332 | 201/214 (93.9%) | deep (amostrado) | SC-41
| `src/core/expression.cpp` | 622 | 349/378 (92.3%) | deep (amostrado) | —
| `src/core/failure.cpp` | 22 | 7/8 (87.5%) | no — censo/grep apenas | —
| `src/core/failure_matrix.cpp` | 66 | 34/34 (100.0%) | no — censo/grep apenas | —
| `src/core/format.cpp` | 677 | 412/453 (90.9%) | deep (amostrado) | SC-45
| `src/core/gaussian_value.cpp` | 79 | 41/41 (100.0%) | no — censo/grep apenas | —
| `src/core/head.cpp` | 88 | 44/47 (93.6%) | no — censo/grep apenas | —
| `src/core/identifier.cpp` | 65 | 30/32 (93.8%) | no — censo/grep apenas | —
| `src/core/identifier.hpp` | 0 | header (n/a) | no — censo/grep apenas | — |
| `src/core/identifier_generator.cpp` | 35 | 13/14 (92.9%) | no — censo/grep apenas | —
| `src/core/index.cpp` | 23 | 8/9 (88.9%) | no — censo/grep apenas | —
| `src/core/integer.cpp` | 671 | 397/408 (97.3%) | no — censo/grep apenas | —
| `src/core/interval.cpp` | 136 | 88/90 (97.8%) | no — censo/grep apenas | —
| `src/core/machine_precision.cpp` | 97 | 37/38 (97.4%) | no — censo/grep apenas | —
| `src/core/node_invariants.cpp` | 126 | 67/70 (95.7%) | no — censo/grep apenas | —
| `src/core/nodes.cpp` | 259 | 134/146 (91.8%) | no — censo/grep apenas | —
| `src/core/numeric_core.cpp` | 314 | 182/188 (96.8%) | no — censo/grep apenas | —
| `src/core/numeric_value.cpp` | 17 | 5/5 (100.0%) | no — censo/grep apenas | —
| `src/core/proof_origin.cpp` | 21 | 10/10 (100.0%) | no — censo/grep apenas | —
| `src/core/rational_value.cpp` | 97 | 42/45 (93.3%) | no — censo/grep apenas | —
| `src/core/symbol.cpp` | 14 | 4/4 (100.0%) | no — censo/grep apenas | —
| `src/core/trap.cpp` | 37 | 0/6 (0.0%) | no — censo/grep apenas | —
| `src/engine/composition.cpp` | 597 | 270/373 (72.4%) | no — censo/grep apenas | —
| `src/engine/definitions.cpp` | 194 | 90/110 (81.8%) | no — censo/grep apenas | —
| `src/engine/limits.cpp` | 52 | 14/18 (77.8%) | no — censo/grep apenas | —
| `src/engine/patterns.cpp` | 640 | 285/379 (75.2%) | no — censo/grep apenas | —
| `src/engine/rules.cpp` | 495 | 117/283 (41.3%) | no — censo/grep apenas | —
| `src/engine/status.cpp` | 193 | 13/13 (100.0%) | deep (amostrado) | —
| `src/engine/term_apply.cpp` | 216 | 64/124 (51.6%) | no — censo/grep apenas | —
| `src/engine/term_apply.hpp` | 40 | header (n/a) | no — censo/grep apenas | — |
| `src/engine/traversal.cpp` | 15 | 2/2 (100.0%) | no — censo/grep apenas | —
| `src/inequalities/analysis.cpp` | 519 | 246/356 (69.1%) | no — censo/grep apenas | —
| `src/inequalities/inequality.cpp` | 164 | 98/107 (91.6%) | no — censo/grep apenas | —
| `src/inequalities/inequality_solve.cpp` | 910 | 465/553 (84.1%) | no — censo/grep apenas | —
| `src/inequalities/transformations.cpp` | 477 | 209/283 (73.9%) | no — censo/grep apenas | —
| `src/internal/ast_args.cpp` | 155 | 107/111 (96.4%) | no — censo/grep apenas | —
| `src/internal/ast_args.hpp` | 89 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/atom_intern.hpp` | 83 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/canon_flat_map.hpp` | 232 | 78/95 (82.1%) | no — censo/grep apenas | —
| `src/internal/complex_rules.cpp` | 116 | 80/81 (98.8%) | no — censo/grep apenas | —
| `src/internal/complex_rules.hpp` | 19 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/conditional_rules.cpp` | 157 | 60/82 (73.2%) | no — censo/grep apenas | —
| `src/internal/conditional_rules.hpp` | 25 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/dense_rat_poly.cpp` | 181 | 133/135 (98.5%) | deep (amostrado) | SC-43
| `src/internal/dense_rat_poly.hpp` | 69 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/embedded_eh_shim.cpp` | 19 | 0/3 (0.0%) | no — censo/grep apenas | —
| `src/internal/exp_rules.cpp` | 109 | 66/69 (95.7%) | no — censo/grep apenas | —
| `src/internal/exp_rules.hpp` | 17 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/flat_hash_map.cpp` | 71 | 35/37 (94.6%) | no — censo/grep apenas | —
| `src/internal/flat_hash_map.hpp` | 69 | 1/1 (100.0%) | no — censo/grep apenas | —
| `src/internal/fn_catalog.cpp` | 69 | 7/7 (100.0%) | no — censo/grep apenas | —
| `src/internal/fn_catalog.hpp` | 101 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/gauss_detail.cpp` | 61 | 37/37 (100.0%) | no — censo/grep apenas | —
| `src/internal/gauss_detail.hpp` | 56 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/input_guards.cpp` | 35 | 6/15 (40.0%) | deep (amostrado) | —
| `src/internal/input_guards.hpp` | 32 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/iterate.hpp` | 78 | 18/19 (94.7%) | no — censo/grep apenas | —
| `src/internal/linear_form.cpp` | 105 | 61/67 (91.0%) | no — censo/grep apenas | —
| `src/internal/linear_form.hpp` | 43 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/node_build.cpp` | 84 | 27/29 (93.1%) | no — censo/grep apenas | —
| `src/internal/node_build.hpp` | 28 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/nonzero_canon.cpp` | 55 | 22/31 (71.0%) | no — censo/grep apenas | —
| `src/internal/nonzero_canon.hpp` | 54 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/notable_angles.cpp` | 137 | 38/41 (92.7%) | no — censo/grep apenas | —
| `src/internal/notable_angles.hpp` | 53 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/poly_canon.cpp` | 1219 | 714/741 (96.4%) | no — censo/grep apenas | —
| `src/internal/poly_canon.hpp` | 270 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/poly_divrem.hpp` | 63 | 26/27 (96.3%) | no — censo/grep apenas | —
| `src/internal/power_rules.cpp` | 78 | 33/45 (73.3%) | no — censo/grep apenas | —
| `src/internal/power_rules.hpp` | 15 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/rat_detail.cpp` | 278 | 191/191 (100.0%) | no — censo/grep apenas | —
| `src/internal/rat_detail.hpp` | 92 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/rat_z.cpp` | 227 | 146/161 (90.7%) | no — censo/grep apenas | —
| `src/internal/rat_z.hpp` | 29 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/simplify_candidate.cpp` | 135 | 68/73 (93.2%) | deep (amostrado) | SC-42
| `src/internal/simplify_candidate.hpp` | 16 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/small_sort.hpp` | 26 | 5/5 (100.0%) | no — censo/grep apenas | —
| `src/internal/special_values.cpp` | 479 | 281/342 (82.2%) | no — censo/grep apenas | —
| `src/internal/special_values.hpp` | 31 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/sqrt_detail.cpp` | 33 | 19/19 (100.0%) | deep (amostrado) | —
| `src/internal/sqrt_detail.hpp` | 22 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/square_collapse.cpp` | 143 | 66/71 (93.0%) | no — censo/grep apenas | —
| `src/internal/square_collapse.hpp` | 19 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/stack_budget.cpp` | 40 | 6/6 (100.0%) | no — censo/grep apenas | —
| `src/internal/stack_budget.hpp` | 45 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/text.cpp` | 170 | 68/78 (87.2%) | no — censo/grep apenas | —
| `src/internal/text.hpp` | 73 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/trace.cpp` | 53 | não instrumentado | no — censo/grep apenas | — |
| `src/internal/trace.hpp` | 69 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/trig_identities.cpp` | 196 | 93/94 (98.9%) | deep (amostrado) | SC-42
| `src/internal/trig_identities.hpp` | 72 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/unreachable.hpp` | 33 | 0/2 (0.0%) | no — censo/grep apenas | —
| `src/internal/walk.cpp` | 83 | 20/39 (51.3%) | no — censo/grep apenas | —
| `src/internal/walk.hpp` | 45 | header (n/a) | no — censo/grep apenas | — |
| `src/linalg/eigen.cpp` | 922 | 95/561 (16.9%) | no — censo/grep apenas | —
| `src/linalg/linear_programming.cpp` | 542 | 146/314 (46.5%) | no — censo/grep apenas | —
| `src/linalg/lp_detail.cpp` | 199 | 117/140 (83.6%) | no — censo/grep apenas | —
| `src/linalg/lp_detail.hpp` | 49 | header (n/a) | no — censo/grep apenas | — |
| `src/linalg/matrix.cpp` | 466 | 229/327 (70.0%) | no — censo/grep apenas | —
| `src/linalg/solve.cpp` | 1209 | 531/837 (63.4%) | no — censo/grep apenas | —
| `src/linalg/vector_geometry.cpp` | 362 | 203/247 (82.2%) | deep (amostrado) | SC-40
| `src/numeric/integrate.cpp` | 946 | 392/470 (83.4%) | no — censo/grep apenas | —
| `src/numeric/num_detail.cpp` | 1043 | 603/716 (84.2%) | deep (amostrado) | SC-44
| `src/numeric/num_detail.hpp` | 137 | header (n/a) | no — censo/grep apenas | — |
| `src/numeric/ode.cpp` | 1049 | 559/599 (93.3%) | no — censo/grep apenas | —
| `src/numeric/ode_advanced.cpp` | 194 | 106/109 (97.2%) | no — censo/grep apenas | —
| `src/numeric/optimize.cpp` | 237 | 107/108 (99.1%) | no — censo/grep apenas | —
| `src/numeric/result.cpp` | 134 | 73/79 (92.4%) | no — censo/grep apenas | —
| `src/numeric/roots.cpp` | 754 | 409/436 (93.8%) | deep (amostrado) | —
| `src/numeric/sum.cpp` | 366 | 198/210 (94.3%) | no — censo/grep apenas | —
| `src/numeric/transcendent.cpp` | 1137 | 682/766 (89.0%) | no — censo/grep apenas | —
| `src/numeric/value.cpp` | 114 | 51/55 (92.7%) | no — censo/grep apenas | —
| `src/solver/algebraic.cpp` | 232 | 124/157 (79.0%) | deep (amostrado) | SC-40
| `src/solver/cardano_detail.cpp` | 685 | 272/452 (60.2%) | no — censo/grep apenas | —
| `src/solver/cardano_detail.hpp` | 138 | header (n/a) | no — censo/grep apenas | — |
| `src/solver/numeric.cpp` | 208 | 88/117 (75.2%) | no — censo/grep apenas | —
| `src/solver/ode_classify.cpp` | 1363 | 864/912 (94.7%) | deep (amostrado) | —
| `src/solver/ode_common.cpp` | 62 | 31/31 (100.0%) | deep (amostrado) | —
| `src/solver/ode_common.hpp` | 45 | header (n/a) | no — censo/grep apenas | — |
| `src/solver/ode_exact.cpp` | 2450 | 1203/1622 (74.2%) | deep (amostrado) | —
| `src/solver/ode_families.cpp` | 776 | 383/493 (77.7%) | deep (amostrado) | —
| `src/solver/ode_special.cpp` | 1266 | 462/754 (61.3%) | deep (amostrado) | —
| `src/solver/ode_special.hpp` | 22 | header (n/a) | no — censo/grep apenas | — |
| `src/solver/recurrence.cpp` | 310 | 189/202 (93.6%) | no — censo/grep apenas | —
| `src/solver/root_isolation.cpp` | 295 | 168/182 (92.3%) | no — censo/grep apenas | —
| `src/solver/solve.cpp` | 2234 | 625/1222 (51.1%) | deep (amostrado) | SC-40 (dono de integer_nth_root/rational_nth_root)
| `src/solver/solve_detail.cpp` | 896 | 431/579 (74.4%) | deep (amostrado) | SC-44
| `src/solver/solve_detail.hpp` | 178 | header (n/a) | deep (amostrado) | — |
| `src/solver/trig_solve.cpp` | 738 | 295/401 (73.6%) | deep (amostrado) | SC-46
| `src/solver/trig_solve.hpp` | 39 | header (n/a) | no — censo/grep apenas | — |

## 2. Uncertainties

- `ui/` (C/C++ do REPL e adaptador) e `esp32/`: nesta passada apenas censo + leitura profunda de `adapter_dsolve.cpp`/`adapter_expr_ops.cpp`/`adapter_common.h`. A cobertura de `ui/` foi medida na missão seguinte (`ui/build-ui-cov`: 84,7% linhas) — ver `CODE_COVERAGE_BASELINE.md`. `esp32/` segue apenas censo.
- Achados dos Groups 1–7 da campanha original (baseline `ea43dac7`) não foram re-verificados individualmente nesta passada; permanecem no `SEMANTIC_CONSOLIDATION_AUDIT.md` como histórico. **Reconciliação posterior (2026-12-25):** a campanha `TODO_CONSOLIDATION.md` (T0–T11) já resolveu SC-01…SC-37 como DONE/NO-ACTION com evidência — ver a tabela de reconciliação no topo do `SEMANTIC_CONSOLIDATION_AUDIT.md`. Os re-verificados nesta passada: R2 (`exact_sqrt`), R7 (`cauchy_bound`), `canon_rat_*`, `DensePoly` alias, `rational_to_double` wrapper.
- ROM: nenhum número medido nesta passada; estimativas seguem *expected/unmeasured* (metodologia em `docs/size_ledger.md`).
- Branches: 63,0% agregado em `src/`; arquivos < 70% de linhas listados em `UNCOVERED_CODE_INVENTORY.md` (pior: `linalg/eigen.cpp` 16,9%).
