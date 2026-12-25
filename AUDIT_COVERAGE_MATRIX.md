# AUDIT COVERAGE MATRIX — Re-execução 2026-12-25

Baseline: HEAD `d4fb3b4a` (2026-12-25). Production code NOT modified. Cobertura medida em `build-cov` (41/41 ctest verde): **86,5% linhas / 67,2% branches** em `src/` (gcovr). `ui/` não instrumentada nesta passada — ver §2. O registro da campanha original (baseline `ea43dac7`) foi substituído por esta matriz, que é a evidência desta re-execução; achados re-verificados sem mudança de status estão em `MATHEMATICAL_OWNERSHIP.md` §2.

Método desta passada: (A) censo de definições (3.140, heurística col-0) + nomes definidos em >1 arquivo; (B/C) leitura de pares por responsabilidade; (F) inventário de canais de falha (`operation_is_stub`); (G) inventário de representações e donos (`canon_rat_*`, `DensePoly`); (H) inventário de módulos/alvos; (I) censo de API pública sem uso (618 declarações, zero sem uso). Intra-function: leitura profunda apenas dos arquivos marcados `deep`; os demais são censo/grep (assinaturas, inclui, call sites). Arquivo sem achado aparece com `—` — ausência de achado não é ausência de análise.

| File | LOC | Cobertura (linhas) | Intra-function | Achados |
|---|---|---|---|---|
| `include/symmath/algebra/complex.hpp` | 40 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/expand.hpp` | 61 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/factor.hpp` | 78 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/groebner.hpp` | 259 | 5/123 (4%) | no — censo/grep apenas | — |
| `include/symmath/algebra/parity.hpp` | 54 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/polynomial.hpp` | 156 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/rational.hpp` | 134 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/simplify.hpp` | 127 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/structural.hpp` | 106 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/algebra/trigonometric.hpp` | 62 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/calculus/continuity.hpp` | 52 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/calculus/differentiate.hpp` | 194 | 4/140 (2%) | no — censo/grep apenas | — |
| `include/symmath/calculus/integrate.hpp` | 231 | 3/99 (3%) | no — censo/grep apenas | — |
| `include/symmath/calculus/limit.hpp` | 135 | 5/73 (6%) | no — censo/grep apenas | — |
| `include/symmath/calculus/rational_shape.hpp` | 120 | 1/60 (1%) | no — censo/grep apenas | — |
| `include/symmath/calculus/series.hpp` | 183 | 5/131 (3%) | no — censo/grep apenas | — |
| `include/symmath/calculus/sum_product.hpp` | 138 | 6/65 (9%) | no — censo/grep apenas | — |
| `include/symmath/calculus/vector_ops.hpp` | 214 | 5/134 (3%) | no — censo/grep apenas | — |
| `include/symmath/core/api.hpp` | 46 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/assumptions.hpp` | 158 | 4/96 (4%) | no — censo/grep apenas | — |
| `include/symmath/core/attributes.hpp` | 52 | 1/19 (5%) | no — censo/grep apenas | — |
| `include/symmath/core/complexity.hpp` | 41 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/constants.hpp` | 26 | 3/19 (15%) | no — censo/grep apenas | — |
| `include/symmath/core/equivalence.hpp` | 93 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/error.hpp` | 68 | 8/48 (16%) | no — censo/grep apenas | — |
| `include/symmath/core/expression.hpp` | 665 | 97/408 (23%) | no — censo/grep apenas | — |
| `include/symmath/core/failure.hpp` | 71 | 1/53 (1%) | no — censo/grep apenas | — |
| `include/symmath/core/failure_matrix.hpp` | 417 | 7/168 (4%) | no — censo/grep apenas | — |
| `include/symmath/core/format.hpp` | 55 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/gaussian_value.hpp` | 85 | 3/53 (5%) | no — censo/grep apenas | — |
| `include/symmath/core/head.hpp` | 59 | 2/33 (6%) | no — censo/grep apenas | — |
| `include/symmath/core/identifier.hpp` | 67 | 1/33 (3%) | no — censo/grep apenas | — |
| `include/symmath/core/identifier_generator.hpp` | 38 | 1/21 (4%) | no — censo/grep apenas | — |
| `include/symmath/core/index.hpp` | 64 | 7/51 (13%) | no — censo/grep apenas | — |
| `include/symmath/core/integer.hpp` | 186 | 2/68 (2%) | no — censo/grep apenas | — |
| `include/symmath/core/interval.hpp` | 67 | 3/30 (10%) | no — censo/grep apenas | — |
| `include/symmath/core/machine_precision.hpp` | 61 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/node_invariants.hpp` | 30 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/numeric_core.hpp` | 38 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/numeric_facade.hpp` | 140 | 2/77 (2%) | no — censo/grep apenas | — |
| `include/symmath/core/numeric_value.hpp` | 76 | 12/48 (25%) | no — censo/grep apenas | — |
| `include/symmath/core/proof_origin.hpp` | 47 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/rational_value.hpp` | 83 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/symbol.hpp` | 24 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/core/trap.hpp` | 29 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/engine/composition.hpp` | 252 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/engine/definitions.hpp` | 144 | 2/93 (2%) | no — censo/grep apenas | — |
| `include/symmath/engine/limits.hpp` | 66 | 1/43 (2%) | no — censo/grep apenas | — |
| `include/symmath/engine/patterns.hpp` | 224 | 4/135 (2%) | no — censo/grep apenas | — |
| `include/symmath/engine/rules.hpp` | 142 | 13/71 (18%) | no — censo/grep apenas | — |
| `include/symmath/engine/status.hpp` | 127 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/engine/traversal.hpp` | 27 | 2/16 (12%) | no — censo/grep apenas | — |
| `include/symmath/inequalities/analysis.hpp` | 78 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/inequalities/inequality.hpp` | 93 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/inequalities/inequality_solve.hpp` | 73 | 1/56 (1%) | no — censo/grep apenas | — |
| `include/symmath/inequalities/transformations.hpp` | 127 | 1/78 (1%) | no — censo/grep apenas | — |
| `include/symmath/linalg/eigen.hpp` | 49 | 1/25 (4%) | no — censo/grep apenas | — |
| `include/symmath/linalg/linear_programming.hpp` | 54 | 1/20 (5%) | no — censo/grep apenas | — |
| `include/symmath/linalg/matrix.hpp` | 156 | 5/105 (4%) | no — censo/grep apenas | — |
| `include/symmath/linalg/solve.hpp` | 150 | 5/73 (6%) | no — censo/grep apenas | — |
| `include/symmath/linalg/vector_geometry.hpp` | 76 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/numeric/integrate.hpp` | 77 | 2/26 (7%) | no — censo/grep apenas | — |
| `include/symmath/numeric/ode.hpp` | 117 | 2/64 (3%) | no — censo/grep apenas | — |
| `include/symmath/numeric/ode_advanced.hpp` | 267 | 5/194 (2%) | no — censo/grep apenas | — |
| `include/symmath/numeric/optimize.hpp` | 61 | 2/25 (8%) | no — censo/grep apenas | — |
| `include/symmath/numeric/result.hpp` | 100 | 2/48 (4%) | no — censo/grep apenas | — |
| `include/symmath/numeric/roots.hpp` | 94 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/numeric/sum.hpp` | 52 | 2/22 (9%) | no — censo/grep apenas | — |
| `include/symmath/numeric/transcendent.hpp` | 138 | 4/74 (5%) | no — censo/grep apenas | — |
| `include/symmath/numeric/value.hpp` | 139 | 2/71 (2%) | no — censo/grep apenas | — |
| `include/symmath/solver/algebraic.hpp` | 95 | 4/43 (9%) | no — censo/grep apenas | — |
| `include/symmath/solver/numeric.hpp` | 87 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/solver/ode_exact.hpp` | 234 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/solver/ode_families.hpp` | 295 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/solver/recurrence.hpp` | 86 | header (n/a) | no — censo/grep apenas | — |
| `include/symmath/solver/root_isolation.hpp` | 85 | 1/30 (3%) | no — censo/grep apenas | — |
| `include/symmath/solver/solve.hpp` | 199 | 4/92 (4%) | no — censo/grep apenas | — |
| `include/symmath/symmath.hpp` | 78 | header (n/a) | no — censo/grep apenas | — |
| `src/algebra/arith_fold.cpp` | 695 | 427/652 (65%) | deep (amostrado) | SC-41 |
| `src/algebra/arith_fold.hpp` | 88 | header (n/a) | no — censo/grep apenas | — |
| `src/algebra/complex.cpp` | 330 | 161/299 (53%) | deep (amostrado) | — |
| `src/algebra/expand.cpp` | 541 | 371/506 (73%) | no — censo/grep apenas | — |
| `src/algebra/expand_factor_detail.cpp` | 583 | 316/529 (59%) | deep (amostrado) | SC-43 |
| `src/algebra/expand_factor_detail.hpp` | 79 | header (n/a) | no — censo/grep apenas | — |
| `src/algebra/factor.cpp` | 223 | 136/205 (66%) | no — censo/grep apenas | — |
| `src/algebra/groebner.cpp` | 1387 | 851/1287 (66%) | no — censo/grep apenas | — |
| `src/algebra/parity.cpp` | 129 | 62/115 (53%) | no — censo/grep apenas | — |
| `src/algebra/polynomial.cpp` | 1011 | 588/926 (63%) | no — censo/grep apenas | — |
| `src/algebra/rational.cpp` | 462 | 267/406 (65%) | no — censo/grep apenas | — |
| `src/algebra/rational_reduce.cpp` | 255 | 157/234 (67%) | no — censo/grep apenas | — |
| `src/algebra/simplify.cpp` | 750 | 345/666 (51%) | no — censo/grep apenas | — |
| `src/algebra/simplify_detail.cpp` | 354 | 253/334 (75%) | deep (amostrado) | SC-46 (dono) |
| `src/algebra/simplify_detail.hpp` | 101 | header (n/a) | no — censo/grep apenas | — |
| `src/algebra/structural.cpp` | 525 | 267/482 (55%) | deep (amostrado) | — |
| `src/algebra/trigonometric.cpp` | 656 | 325/610 (53%) | no — censo/grep apenas | — |
| `src/calculus/calc_detail.cpp` | 303 | 176/272 (64%) | no — censo/grep apenas | — |
| `src/calculus/calc_detail.hpp` | 86 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/continuity.cpp` | 105 | 57/95 (60%) | no — censo/grep apenas | — |
| `src/calculus/diff_detail.cpp` | 546 | 338/478 (70%) | deep (amostrado) | — |
| `src/calculus/diff_detail.hpp` | 33 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/differentiate.cpp` | 340 | 158/318 (49%) | no — censo/grep apenas | — |
| `src/calculus/integ_closure.cpp` | 243 | 151/213 (70%) | no — censo/grep apenas | — |
| `src/calculus/integ_closure.hpp` | 29 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/integ_detail.cpp` | 2143 | 1163/1930 (60%) | no — censo/grep apenas | — |
| `src/calculus/integ_detail.hpp` | 284 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/integ_radical.cpp` | 357 | 210/327 (64%) | no — censo/grep apenas | — |
| `src/calculus/integ_radical.hpp` | 36 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/integ_trigpow.cpp` | 303 | 185/266 (69%) | no — censo/grep apenas | — |
| `src/calculus/integ_trigpow.hpp` | 37 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/integrate.cpp` | 4195 | 2214/3463 (63%) | deep (amostrado) | — |
| `src/calculus/limit.cpp` | 258 | 142/225 (63%) | no — censo/grep apenas | — |
| `src/calculus/limit_detail.cpp` | 2226 | 1245/2011 (61%) | deep (amostrado) | SC-45 |
| `src/calculus/limit_detail.hpp` | 96 | header (n/a) | no — censo/grep apenas | — |
| `src/calculus/rational_shape.cpp` | 308 | 185/276 (67%) | no — censo/grep apenas | — |
| `src/calculus/series.cpp` | 1213 | 569/1096 (51%) | no — censo/grep apenas | — |
| `src/calculus/series_extensions.cpp` | 248 | 154/226 (68%) | no — censo/grep apenas | — |
| `src/calculus/sum_product.cpp` | 1513 | 988/1416 (69%) | deep (amostrado) | — |
| `src/calculus/vector_ops.cpp` | 514 | 291/470 (61%) | no — censo/grep apenas | — |
| `src/core/assumptions.cpp` | 319 | 173/302 (57%) | no — censo/grep apenas | — |
| `src/core/attributes.cpp` | 54 | 33/50 (66%) | no — censo/grep apenas | — |
| `src/core/complexity.cpp` | 92 | 38/79 (48%) | no — censo/grep apenas | — |
| `src/core/constants.cpp` | 11 | 3/8 (37%) | no — censo/grep apenas | — |
| `src/core/equivalence.cpp` | 332 | 203/313 (64%) | deep (amostrado) | SC-41 |
| `src/core/expression.cpp` | 622 | 431/585 (73%) | deep (amostrado) | — |
| `src/core/failure.cpp` | 22 | 7/19 (36%) | no — censo/grep apenas | — |
| `src/core/failure_matrix.cpp` | 66 | 34/58 (58%) | no — censo/grep apenas | — |
| `src/core/format.cpp` | 677 | 469/633 (74%) | deep (amostrado) | SC-45 |
| `src/core/gaussian_value.cpp` | 79 | 41/71 (57%) | no — censo/grep apenas | — |
| `src/core/head.cpp` | 88 | 44/82 (53%) | no — censo/grep apenas | — |
| `src/core/identifier.cpp` | 65 | 30/58 (51%) | no — censo/grep apenas | — |
| `src/core/identifier.hpp` | 0 | header (n/a) | no — censo/grep apenas | — |
| `src/core/identifier_generator.cpp` | 35 | 13/28 (46%) | no — censo/grep apenas | — |
| `src/core/index.cpp` | 23 | 8/20 (40%) | no — censo/grep apenas | — |
| `src/core/integer.cpp` | 671 | 397/633 (62%) | no — censo/grep apenas | — |
| `src/core/interval.cpp` | 136 | 88/126 (69%) | no — censo/grep apenas | — |
| `src/core/machine_precision.cpp` | 97 | 37/79 (46%) | no — censo/grep apenas | — |
| `src/core/node_invariants.cpp` | 126 | 67/116 (57%) | no — censo/grep apenas | — |
| `src/core/nodes.cpp` | 259 | 136/233 (58%) | no — censo/grep apenas | — |
| `src/core/numeric_core.cpp` | 314 | 182/289 (62%) | no — censo/grep apenas | — |
| `src/core/numeric_value.cpp` | 17 | 5/12 (41%) | no — censo/grep apenas | — |
| `src/core/proof_origin.cpp` | 21 | 10/18 (55%) | no — censo/grep apenas | — |
| `src/core/rational_value.cpp` | 97 | 42/87 (48%) | no — censo/grep apenas | — |
| `src/core/symbol.cpp` | 14 | 4/11 (36%) | no — censo/grep apenas | — |
| `src/core/trap.cpp` | 37 | 0/26 (0%) | no — censo/grep apenas | — |
| `src/engine/composition.cpp` | 597 | 270/550 (49%) | no — censo/grep apenas | — |
| `src/engine/definitions.cpp` | 194 | 90/171 (52%) | no — censo/grep apenas | — |
| `src/engine/limits.cpp` | 52 | 14/46 (30%) | no — censo/grep apenas | — |
| `src/engine/patterns.cpp` | 640 | 287/588 (48%) | no — censo/grep apenas | — |
| `src/engine/rules.cpp` | 495 | 204/458 (44%) | no — censo/grep apenas | — |
| `src/engine/status.cpp` | 193 | 13/63 (20%) | deep (amostrado) | — |
| `src/engine/term_apply.cpp` | 216 | 64/185 (34%) | no — censo/grep apenas | — |
| `src/engine/term_apply.hpp` | 40 | header (n/a) | no — censo/grep apenas | — |
| `src/engine/traversal.cpp` | 15 | 2/12 (16%) | no — censo/grep apenas | — |
| `src/inequalities/analysis.cpp` | 519 | 246/486 (50%) | no — censo/grep apenas | — |
| `src/inequalities/inequality.cpp` | 164 | 100/155 (64%) | no — censo/grep apenas | — |
| `src/inequalities/inequality_solve.cpp` | 910 | 486/738 (65%) | no — censo/grep apenas | — |
| `src/inequalities/transformations.cpp` | 477 | 209/406 (51%) | no — censo/grep apenas | — |
| `src/internal/ast_args.cpp` | 155 | 111/149 (74%) | no — censo/grep apenas | — |
| `src/internal/ast_args.hpp` | 89 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/atom_intern.hpp` | 83 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/canon_flat_map.hpp` | 232 | 79/179 (44%) | no — censo/grep apenas | — |
| `src/internal/complex_rules.cpp` | 116 | 80/106 (75%) | no — censo/grep apenas | — |
| `src/internal/complex_rules.hpp` | 19 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/conditional_rules.cpp` | 157 | 63/131 (48%) | no — censo/grep apenas | — |
| `src/internal/conditional_rules.hpp` | 25 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/dense_rat_poly.cpp` | 181 | 133/168 (79%) | deep (amostrado) | SC-43 |
| `src/internal/dense_rat_poly.hpp` | 69 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/embedded_eh_shim.cpp` | 19 | 0/18 (0%) | no — censo/grep apenas | — |
| `src/internal/exp_rules.cpp` | 109 | 66/96 (68%) | no — censo/grep apenas | — |
| `src/internal/exp_rules.hpp` | 17 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/flat_hash_map.cpp` | 71 | 35/58 (60%) | no — censo/grep apenas | — |
| `src/internal/flat_hash_map.hpp` | 69 | 1/37 (2%) | no — censo/grep apenas | — |
| `src/internal/fn_catalog.cpp` | 69 | 7/28 (25%) | no — censo/grep apenas | — |
| `src/internal/fn_catalog.hpp` | 101 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/gauss_detail.cpp` | 61 | 37/55 (67%) | no — censo/grep apenas | — |
| `src/internal/gauss_detail.hpp` | 56 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/input_guards.cpp` | 35 | 6/28 (21%) | deep (amostrado) | — |
| `src/internal/input_guards.hpp` | 32 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/iterate.hpp` | 78 | 18/53 (33%) | no — censo/grep apenas | — |
| `src/internal/linear_form.cpp` | 105 | 66/91 (72%) | no — censo/grep apenas | — |
| `src/internal/linear_form.hpp` | 43 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/node_build.cpp` | 84 | 27/69 (39%) | no — censo/grep apenas | — |
| `src/internal/node_build.hpp` | 28 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/nonzero_canon.cpp` | 55 | 24/45 (53%) | no — censo/grep apenas | — |
| `src/internal/nonzero_canon.hpp` | 54 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/notable_angles.cpp` | 137 | 41/94 (43%) | no — censo/grep apenas | — |
| `src/internal/notable_angles.hpp` | 53 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/poly_canon.cpp` | 1219 | 742/1125 (65%) | no — censo/grep apenas | — |
| `src/internal/poly_canon.hpp` | 270 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/poly_divrem.hpp` | 63 | 26/49 (53%) | no — censo/grep apenas | — |
| `src/internal/power_rules.cpp` | 78 | 45/68 (66%) | no — censo/grep apenas | — |
| `src/internal/power_rules.hpp` | 15 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/rat_detail.cpp` | 278 | 191/250 (76%) | no — censo/grep apenas | — |
| `src/internal/rat_detail.hpp` | 92 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/rat_z.cpp` | 227 | 146/217 (67%) | no — censo/grep apenas | — |
| `src/internal/rat_z.hpp` | 29 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/simplify_candidate.cpp` | 135 | 73/112 (65%) | deep (amostrado) | SC-42 |
| `src/internal/simplify_candidate.hpp` | 16 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/small_sort.hpp` | 26 | 5/17 (29%) | no — censo/grep apenas | — |
| `src/internal/special_values.cpp` | 479 | 312/465 (67%) | no — censo/grep apenas | — |
| `src/internal/special_values.hpp` | 31 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/sqrt_detail.cpp` | 33 | 19/27 (70%) | deep (amostrado) | — |
| `src/internal/sqrt_detail.hpp` | 22 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/square_collapse.cpp` | 143 | 66/117 (56%) | no — censo/grep apenas | — |
| `src/internal/square_collapse.hpp` | 19 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/stack_budget.cpp` | 40 | 6/27 (22%) | no — censo/grep apenas | — |
| `src/internal/stack_budget.hpp` | 45 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/text.cpp` | 170 | 68/151 (45%) | no — censo/grep apenas | — |
| `src/internal/text.hpp` | 73 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/trace.cpp` | 53 | não instrumentado | no — censo/grep apenas | — |
| `src/internal/trace.hpp` | 69 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/trig_identities.cpp` | 196 | 93/154 (60%) | deep (amostrado) | SC-42 |
| `src/internal/trig_identities.hpp` | 72 | header (n/a) | no — censo/grep apenas | — |
| `src/internal/unreachable.hpp` | 33 | 0/18 (0%) | no — censo/grep apenas | — |
| `src/internal/walk.cpp` | 83 | 20/72 (27%) | no — censo/grep apenas | — |
| `src/internal/walk.hpp` | 45 | header (n/a) | no — censo/grep apenas | — |
| `src/linalg/eigen.cpp` | 922 | 454/857 (52%) | no — censo/grep apenas | — |
| `src/linalg/linear_programming.cpp` | 542 | 161/473 (34%) | no — censo/grep apenas | — |
| `src/linalg/lp_detail.cpp` | 199 | 128/185 (69%) | no — censo/grep apenas | — |
| `src/linalg/lp_detail.hpp` | 49 | header (n/a) | no — censo/grep apenas | — |
| `src/linalg/matrix.cpp` | 466 | 229/441 (51%) | no — censo/grep apenas | — |
| `src/linalg/solve.cpp` | 1209 | 640/1129 (56%) | no — censo/grep apenas | — |
| `src/linalg/vector_geometry.cpp` | 362 | 230/326 (70%) | deep (amostrado) | SC-40 |
| `src/numeric/integrate.cpp` | 946 | 392/743 (52%) | no — censo/grep apenas | — |
| `src/numeric/num_detail.cpp` | 1043 | 636/972 (65%) | deep (amostrado) | SC-44 |
| `src/numeric/num_detail.hpp` | 137 | header (n/a) | no — censo/grep apenas | — |
| `src/numeric/ode.cpp` | 1049 | 559/909 (61%) | no — censo/grep apenas | — |
| `src/numeric/ode_advanced.cpp` | 194 | 106/184 (57%) | no — censo/grep apenas | — |
| `src/numeric/optimize.cpp` | 237 | 107/190 (56%) | no — censo/grep apenas | — |
| `src/numeric/result.cpp` | 134 | 73/118 (61%) | no — censo/grep apenas | — |
| `src/numeric/roots.cpp` | 754 | 409/640 (63%) | deep (amostrado) | — |
| `src/numeric/sum.cpp` | 366 | 198/322 (61%) | no — censo/grep apenas | — |
| `src/numeric/transcendent.cpp` | 1137 | 683/947 (72%) | no — censo/grep apenas | — |
| `src/numeric/value.cpp` | 114 | 51/94 (54%) | no — censo/grep apenas | — |
| `src/solver/algebraic.cpp` | 232 | 124/217 (57%) | deep (amostrado) | SC-40 |
| `src/solver/cardano_detail.cpp` | 685 | 329/620 (53%) | no — censo/grep apenas | — |
| `src/solver/cardano_detail.hpp` | 138 | header (n/a) | no — censo/grep apenas | — |
| `src/solver/numeric.cpp` | 208 | 88/175 (50%) | no — censo/grep apenas | — |
| `src/solver/ode_classify.cpp` | 1363 | 1048/1193 (87%) | deep (amostrado) | — |
| `src/solver/ode_common.cpp` | 62 | 31/48 (64%) | deep (amostrado) | — |
| `src/solver/ode_common.hpp` | 45 | header (n/a) | no — censo/grep apenas | — |
| `src/solver/ode_exact.cpp` | 2450 | 1704/2338 (72%) | deep (amostrado) | — |
| `src/solver/ode_families.cpp` | 776 | 529/756 (69%) | deep (amostrado) | — |
| `src/solver/ode_special.cpp` | 1266 | 462/1121 (41%) | deep (amostrado) | — |
| `src/solver/ode_special.hpp` | 22 | header (n/a) | no — censo/grep apenas | — |
| `src/solver/recurrence.cpp` | 310 | 189/284 (66%) | no — censo/grep apenas | — |
| `src/solver/root_isolation.cpp` | 295 | 168/261 (64%) | no — censo/grep apenas | — |
| `src/solver/solve.cpp` | 2234 | 998/1851 (53%) | deep (amostrado) | SC-40 (dono de integer_nth_root/rational_nth_root) |
| `src/solver/solve_detail.cpp` | 896 | 460/818 (56%) | deep (amostrado) | SC-44 |
| `src/solver/solve_detail.hpp` | 178 | header (n/a) | deep (amostrado) | — |
| `src/solver/trig_solve.cpp` | 738 | 382/666 (57%) | deep (amostrado) | SC-46 |
| `src/solver/trig_solve.hpp` | 39 | header (n/a) | no — censo/grep apenas | — |

## 2. Uncertainties

- `ui/` (C/C++ do REPL e adaptador) e `esp32/`: nesta passada apenas censo + leitura profunda de `adapter_dsolve.cpp`/`adapter_expr_ops.cpp`/`adapter_common.h`. Cobertura de `ui/` não medida (build-cov cobre só a lib).
- Achados dos Groups 1–7 da campanha original (baseline `ea43dac7`) não foram re-verificados individualmente; permanecem no `SEMANTIC_CONSOLIDATION_AUDIT.md` como histórico. Os re-verificados nesta passada: R2 (`exact_sqrt`), R7 (`cauchy_bound`), `canon_rat_*`, `DensePoly` alias, `rational_to_double` wrapper.
- ROM: nenhum número medido nesta passada; estimativas seguem *expected/unmeasured* (metodologia em `docs/size_ledger.md`).
- Branches: 67,2% agregado; arquivos < 70% listados no audit §0 (pior: `linalg/linear_programming.cpp` 51%).
