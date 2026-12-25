# COVERAGE AUDIT MATRIX — Cobertura, alcançabilidade e código morto (2026-12-25)

Baseline: HEAD `32b52bad`. Cobertura medida com o método corrigido do
`CODE_COVERAGE_BASELINE.md` (lib-only: `build-cov`, 41/41; via REPL:
`ui/build-ui-cov` + `build-repl-cov`, `ctest` 383/394 — 11 falhas
pré-existentes de goldens, idênticas ao build otimizado). Cada arquivo
de produção aparece uma vez; `—` = sem achado. Classificação de regiões
não cobertas: `UNCOVERED_CODE_INVENTORY.md`. Percentuais de headers
com < 20 linhas executáveis são instáveis (poucas linhas inline).

| File | Lib-only | Via REPL | Classificação |
|---|---|---|---|
| `include/symmath/algebra/groebner.hpp` | 5/5=100.0% | 1/5=20.0% | ver inventário |
| `include/symmath/calculus/differentiate.hpp` | 4/4=100.0% | 0/4=0.0% | ver inventário |
| `include/symmath/calculus/integrate.hpp` | 3/3=100.0% | 0/3=0.0% | ver inventário |
| `include/symmath/calculus/limit.hpp` | 5/5=100.0% | 0/5=0.0% | ver inventário |
| `include/symmath/calculus/series.hpp` | 5/5=100.0% | 3/5=60.0% | ver inventário |
| `include/symmath/calculus/sum_product.hpp` | 6/6=100.0% | 0/6=0.0% | ver inventário |
| `include/symmath/calculus/vector_ops.hpp` | 5/5=100.0% | 0/5=0.0% | ver inventário |
| `include/symmath/core/assumptions.hpp` | 4/4=100.0% | 2/4=50.0% | ver inventário |
| `include/symmath/core/attributes.hpp` | 1/1=100.0% | 0/1=0.0% | ver inventário |
| `include/symmath/core/constants.hpp` | 3/3=100.0% | 0/3=0.0% | ver inventário |
| `include/symmath/core/error.hpp` | 8/13=61.5% | 0/13=0.0% | ver inventário |
| `include/symmath/core/expression.hpp` | 59/59=100.0% | 44/59=74.6% | — |
| `include/symmath/core/failure.hpp` | 1/1=100.0% | 0/1=0.0% | ver inventário |
| `include/symmath/core/failure_matrix.hpp` | 7/7=100.0% | 0/7=0.0% | ver inventário |
| `include/symmath/core/gaussian_value.hpp` | 3/3=100.0% | 3/3=100.0% | — |
| `include/symmath/core/head.hpp` | 2/2=100.0% | 0/2=0.0% | ver inventário |
| `include/symmath/core/identifier.hpp` | 1/1=100.0% | 1/1=100.0% | — |
| `include/symmath/core/identifier_generator.hpp` | 1/1=100.0% | 1/1=100.0% | — |
| `include/symmath/core/index.hpp` | 7/9=77.8% | 2/9=22.2% | ver inventário |
| `include/symmath/core/integer.hpp` | 2/2=100.0% | 2/2=100.0% | — |
| `include/symmath/core/interval.hpp` | 3/3=100.0% | 3/3=100.0% | — |
| `include/symmath/core/numeric_facade.hpp` | 2/2=100.0% | 2/2=100.0% | — |
| `include/symmath/core/numeric_value.hpp` | 12/13=92.3% | 1/13=7.7% | ver inventário |
| `include/symmath/engine/definitions.hpp` | 2/2=100.0% | 0/2=0.0% | ver inventário |
| `include/symmath/engine/limits.hpp` | 1/1=100.0% | 1/1=100.0% | — |
| `include/symmath/engine/patterns.hpp` | 4/4=100.0% | 2/4=50.0% | ver inventário |
| `include/symmath/engine/rules.hpp` | 13/13=100.0% | 0/13=0.0% | ver inventário |
| `include/symmath/engine/traversal.hpp` | 2/2=100.0% | 0/2=0.0% | ver inventário |
| `include/symmath/inequalities/inequality_solve.hpp` | 1/1=100.0% | 0/1=0.0% | ver inventário |
| `include/symmath/inequalities/transformations.hpp` | 1/1=100.0% | 0/1=0.0% | ver inventário |
| `include/symmath/linalg/eigen.hpp` | 1/1=100.0% | 0/1=0.0% | ver inventário |
| `include/symmath/linalg/matrix.hpp` | 5/5=100.0% | 0/5=0.0% | ver inventário |
| `include/symmath/linalg/solve.hpp` | 5/5=100.0% | 0/5=0.0% | ver inventário |
| `include/symmath/numeric/integrate.hpp` | 2/2=100.0% | 0/2=0.0% | ver inventário |
| `include/symmath/numeric/ode_advanced.hpp` | 5/5=100.0% | 0/5=0.0% | ver inventário |
| `include/symmath/numeric/optimize.hpp` | 2/2=100.0% | 0/2=0.0% | ver inventário |
| `include/symmath/numeric/result.hpp` | 2/2=100.0% | 0/2=0.0% | ver inventário |
| `include/symmath/numeric/sum.hpp` | 2/2=100.0% | 0/2=0.0% | ver inventário |
| `include/symmath/numeric/transcendent.hpp` | 4/4=100.0% | 0/4=0.0% | ver inventário |
| `include/symmath/numeric/value.hpp` | 2/2=100.0% | 0/2=0.0% | ver inventário |
| `include/symmath/solver/algebraic.hpp` | 4/4=100.0% | 0/4=0.0% | ver inventário |
| `include/symmath/solver/root_isolation.hpp` | 1/1=100.0% | 1/1=100.0% | — |
| `include/symmath/solver/solve.hpp` | 4/4=100.0% | 0/4=0.0% | ver inventário |
| `src/algebra/arith_fold.cpp` | 403/444=90.8% | 380/442=86.0% | — |
| `src/algebra/complex.cpp` | 141/200=70.5% | 150/201=74.6% | — |
| `src/algebra/expand.cpp` | 371/374=99.2% | 328/369=88.9% | — |
| `src/algebra/expand_factor_detail.cpp` | 316/323=97.8% | 300/322=93.2% | — |
| `src/algebra/factor.cpp` | 136/138=98.6% | 46/129=35.7% | ver inventário |
| `src/algebra/groebner.cpp` | 851/1045=81.4% | 509/1019=50.0% | ver inventário |
| `src/algebra/parity.cpp` | 57/75=76.0% | 58/75=77.3% | — |
| `src/algebra/polynomial.cpp` | 586/649=90.3% | 84/598=14.0% | ver inventário |
| `src/algebra/rational.cpp` | 243/273=89.0% | 196/270=72.6% | — |
| `src/algebra/rational_reduce.cpp` | 157/181=86.7% | 0/167=0.0% | ver inventário |
| `src/algebra/simplify.cpp` | 335/399=84.0% | 297/397=74.8% | — |
| `src/algebra/simplify_detail.cpp` | 251/253=99.2% | 252/253=99.6% | — |
| `src/algebra/structural.cpp` | 257/296=86.8% | 162/284=57.0% | ver inventário |
| `src/algebra/trigonometric.cpp` | 325/416=78.1% | 204/402=50.7% | ver inventário |
| `src/calculus/calc_detail.cpp` | 176/184=95.7% | 160/184=87.0% | — |
| `src/calculus/continuity.cpp` | 57/62=91.9% | 51/62=82.3% | — |
| `src/calculus/diff_detail.cpp` | 275/320=85.9% | 238/318=74.8% | — |
| `src/calculus/differentiate.cpp` | 157/225=69.8% | 50/213=23.5% | ver inventário |
| `src/calculus/integ_closure.cpp` | 150/153=98.0% | 122/150=81.3% | — |
| `src/calculus/integ_detail.cpp` | 1162/1379=84.3% | 578/1322=43.7% | ver inventário |
| `src/calculus/integ_radical.cpp` | 210/212=99.1% | 164/205=80.0% | — |
| `src/calculus/integ_trigpow.cpp` | 185/187=98.9% | 69/175=39.4% | ver inventário |
| `src/calculus/integrate.cpp` | 2083/2450=85.0% | 1686/2424=69.6% | ver inventário |
| `src/calculus/limit.cpp` | 142/148=95.9% | 73/142=51.4% | ver inventário |
| `src/calculus/limit_detail.cpp` | 1186/1431=82.9% | 929/1413=65.7% | ver inventário |
| `src/calculus/rational_shape.cpp` | 175/196=89.3% | 165/196=84.2% | — |
| `src/calculus/series.cpp` | 527/721=73.1% | 387/708=54.7% | ver inventário |
| `src/calculus/series_extensions.cpp` | 154/173=89.0% | 0/164=0.0% | ver inventário |
| `src/calculus/sum_product.cpp` | 963/1154=83.4% | 541/1110=48.7% | ver inventário |
| `src/calculus/vector_ops.cpp` | 284/317=89.6% | 248/317=78.2% | — |
| `src/core/assumptions.cpp` | 173/190=91.1% | 80/187=42.8% | ver inventário |
| `src/core/attributes.cpp` | 33/34=97.1% | 0/32=0.0% | ver inventário |
| `src/core/complexity.cpp` | 38/38=100.0% | 31/38=81.6% | — |
| `src/core/constants.cpp` | 3/3=100.0% | 3/3=100.0% | — |
| `src/core/equivalence.cpp` | 201/214=93.9% | 152/210=72.4% | — |
| `src/core/expression.cpp` | 349/378=92.3% | 313/375=83.5% | — |
| `src/core/failure.cpp` | 7/8=87.5% | 6/8=75.0% | — |
| `src/core/failure_matrix.cpp` | 34/34=100.0% | 0/34=0.0% | ver inventário |
| `src/core/format.cpp` | 412/453=90.9% | 277/445=62.2% | ver inventário |
| `src/core/gaussian_value.cpp` | 41/41=100.0% | 32/40=80.0% | — |
| `src/core/head.cpp` | 44/47=93.6% | 0/47=0.0% | ver inventário |
| `src/core/identifier.cpp` | 30/32=93.8% | 17/32=53.1% | ver inventário |
| `src/core/identifier_generator.cpp` | 13/14=92.9% | 13/14=92.9% | — |
| `src/core/index.cpp` | 8/9=88.9% | 0/9=0.0% | ver inventário |
| `src/core/integer.cpp` | 397/408=97.3% | 374/407=91.9% | — |
| `src/core/interval.cpp` | 88/90=97.8% | 7/83=8.4% | ver inventário |
| `src/core/machine_precision.cpp` | 37/38=97.4% | 24/37=64.9% | ver inventário |
| `src/core/node_invariants.cpp` | 67/70=95.7% | 0/69=0.0% | ver inventário |
| `src/core/nodes.cpp` | 134/146=91.8% | 101/143=70.6% | — |
| `src/core/numeric_core.cpp` | 182/188=96.8% | 29/183=15.8% | ver inventário |
| `src/core/numeric_value.cpp` | 5/5=100.0% | 5/5=100.0% | — |
| `src/core/proof_origin.cpp` | 10/10=100.0% | 0/10=0.0% | ver inventário |
| `src/core/rational_value.cpp` | 42/45=93.3% | 39/45=86.7% | — |
| `src/core/symbol.cpp` | 4/4=100.0% | 0/4=0.0% | ver inventário |
| `src/core/trap.cpp` | 0/6=0.0% | 0/6=0.0% | ver inventário |
| `src/engine/composition.cpp` | 270/373=72.4% | 17/359=4.7% | ver inventário |
| `src/engine/definitions.cpp` | 90/110=81.8% | 0/106=0.0% | ver inventário |
| `src/engine/limits.cpp` | 14/18=77.8% | 6/18=33.3% | ver inventário |
| `src/engine/patterns.cpp` | 285/379=75.2% | 196/377=52.0% | ver inventário |
| `src/engine/rules.cpp` | 117/283=41.3% | 0/272=0.0% | ver inventário |
| `src/engine/status.cpp` | 13/13=100.0% | 0/13=0.0% | ver inventário |
| `src/engine/term_apply.cpp` | 64/124=51.6% | 0/119=0.0% | ver inventário |
| `src/engine/traversal.cpp` | 2/2=100.0% | 0/2=0.0% | ver inventário |
| `src/inequalities/analysis.cpp` | 246/356=69.1% | 82/345=23.8% | ver inventário |
| `src/inequalities/inequality.cpp` | 98/107=91.6% | 35/103=34.0% | ver inventário |
| `src/inequalities/inequality_solve.cpp` | 465/553=84.1% | 458/554=82.7% | — |
| `src/inequalities/transformations.cpp` | 209/283=73.9% | 53/274=19.3% | ver inventário |
| `src/internal/ast_args.cpp` | 107/111=96.4% | 109/111=98.2% | — |
| `src/internal/canon_flat_map.hpp` | 78/95=82.1% | 78/95=82.1% | — |
| `src/internal/complex_rules.cpp` | 80/81=98.8% | 41/78=52.6% | ver inventário |
| `src/internal/conditional_rules.cpp` | 60/82=73.2% | 59/82=72.0% | — |
| `src/internal/dense_rat_poly.cpp` | 133/135=98.5% | 133/135=98.5% | — |
| `src/internal/embedded_eh_shim.cpp` | 0/3=0.0% | 0/3=0.0% | ver inventário |
| `src/internal/exp_rules.cpp` | 66/69=95.7% | 65/69=94.2% | — |
| `src/internal/flat_hash_map.cpp` | 35/37=94.6% | 35/37=94.6% | — |
| `src/internal/flat_hash_map.hpp` | 1/1=100.0% | 1/1=100.0% | — |
| `src/internal/fn_catalog.cpp` | 7/7=100.0% | 7/7=100.0% | — |
| `src/internal/gauss_detail.cpp` | 37/37=100.0% | 32/37=86.5% | — |
| `src/internal/input_guards.cpp` | 6/15=40.0% | 6/15=40.0% | ver inventário |
| `src/internal/iterate.hpp` | 18/19=94.7% | 15/19=78.9% | — |
| `src/internal/linear_form.cpp` | 61/67=91.0% | 58/66=87.9% | — |
| `src/internal/node_build.cpp` | 27/29=93.1% | 27/29=93.1% | — |
| `src/internal/nonzero_canon.cpp` | 22/31=71.0% | 24/31=77.4% | — |
| `src/internal/notable_angles.cpp` | 38/41=92.7% | 39/41=95.1% | — |
| `src/internal/poly_canon.cpp` | 714/741=96.4% | 700/741=94.5% | — |
| `src/internal/poly_divrem.hpp` | 26/27=96.3% | 26/27=96.3% | — |
| `src/internal/power_rules.cpp` | 33/45=73.3% | 45/45=100.0% | — |
| `src/internal/rat_detail.cpp` | 191/191=100.0% | 162/189=85.7% | — |
| `src/internal/rat_z.cpp` | 146/161=90.7% | 146/161=90.7% | — |
| `src/internal/simplify_candidate.cpp` | 68/73=93.2% | 68/73=93.2% | — |
| `src/internal/small_sort.hpp` | 5/5=100.0% | 5/5=100.0% | — |
| `src/internal/special_values.cpp` | 281/342=82.2% | 148/328=45.1% | ver inventário |
| `src/internal/sqrt_detail.cpp` | 19/19=100.0% | 19/19=100.0% | — |
| `src/internal/square_collapse.cpp` | 66/71=93.0% | 64/71=90.1% | — |
| `src/internal/stack_budget.cpp` | 6/6=100.0% | 2/6=33.3% | ver inventário |
| `src/internal/text.cpp` | 68/78=87.2% | 64/78=82.1% | — |
| `src/internal/trig_identities.cpp` | 93/94=98.9% | 84/93=90.3% | — |
| `src/internal/unreachable.hpp` | 0/2=0.0% | 0/2=0.0% | ver inventário |
| `src/internal/walk.cpp` | 20/39=51.3% | 16/39=41.0% | ver inventário |
| `src/linalg/eigen.cpp` | 95/561=16.9% | 0/552=0.0% | ver inventário |
| `src/linalg/linear_programming.cpp` | 146/314=46.5% | 0/300=0.0% | ver inventário |
| `src/linalg/lp_detail.cpp` | 117/140=83.6% | 0/127=0.0% | ver inventário |
| `src/linalg/matrix.cpp` | 229/327=70.0% | 111/314=35.4% | ver inventário |
| `src/linalg/solve.cpp` | 531/837=63.4% | 306/815=37.5% | ver inventário |
| `src/linalg/vector_geometry.cpp` | 203/247=82.2% | 218/251=86.9% | — |
| `src/numeric/integrate.cpp` | 392/470=83.4% | 238/462=51.5% | ver inventário |
| `src/numeric/num_detail.cpp` | 603/716=84.2% | 291/718=40.5% | ver inventário |
| `src/numeric/ode.cpp` | 559/599=93.3% | 0/558=0.0% | ver inventário |
| `src/numeric/ode_advanced.cpp` | 106/109=97.2% | 0/108=0.0% | ver inventário |
| `src/numeric/optimize.cpp` | 107/108=99.1% | 93/107=86.9% | — |
| `src/numeric/result.cpp` | 73/79=92.4% | 0/79=0.0% | ver inventário |
| `src/numeric/roots.cpp` | 409/436=93.8% | 271/426=63.6% | ver inventário |
| `src/numeric/sum.cpp` | 198/210=94.3% | 76/197=38.6% | ver inventário |
| `src/numeric/transcendent.cpp` | 682/766=89.0% | 482/760=63.4% | ver inventário |
| `src/numeric/value.cpp` | 51/55=92.7% | 24/54=44.4% | ver inventário |
| `src/solver/algebraic.cpp` | 124/157=79.0% | 0/147=0.0% | ver inventário |
| `src/solver/cardano_detail.cpp` | 272/452=60.2% | 208/442=47.1% | ver inventário |
| `src/solver/numeric.cpp` | 88/117=75.2% | 0/109=0.0% | ver inventário |
| `src/solver/ode_classify.cpp` | 864/912=94.7% | 736/907=81.1% | — |
| `src/solver/ode_common.cpp` | 31/31=100.0% | 31/31=100.0% | — |
| `src/solver/ode_exact.cpp` | 1203/1622=74.2% | 1020/1604=63.6% | ver inventário |
| `src/solver/ode_families.cpp` | 383/493=77.7% | 129/485=26.6% | ver inventário |
| `src/solver/ode_special.cpp` | 462/754=61.3% | 431/749=57.5% | ver inventário |
| `src/solver/recurrence.cpp` | 189/202=93.6% | 185/202=91.6% | — |
| `src/solver/root_isolation.cpp` | 168/182=92.3% | 137/181=75.7% | — |
| `src/solver/solve.cpp` | 625/1222=51.1% | 608/1219=49.9% | ver inventário |
| `src/solver/solve_detail.cpp` | 431/579=74.4% | 408/578=70.6% | — |
| `src/solver/trig_solve.cpp` | 295/401=73.6% | 382/407=93.9% | — |
| `ui/adapter/adapter_convert.cpp` | header (n/a) | 427/504=84.7% | ver inventário |
| `ui/adapter/adapter_dsolve.cpp` | header (n/a) | 584/711=82.1% | ver inventário |
| `ui/adapter/adapter_expr_ops.cpp` | header (n/a) | 854/1331=64.2% | ver inventário |
| `ui/adapter/adapter_groebner.cpp` | header (n/a) | 13/13=100.0% | ver inventário |
| `ui/adapter/adapter_ineq.cpp` | header (n/a) | 12/12=100.0% | ver inventário |
| `ui/adapter/adapter_main.c` | header (n/a) | 96/194=49.5% | ver inventário |
| `ui/adapter/adapter_ops.cpp` | header (n/a) | 1322/1586=83.4% | ver inventário |
| `ui/adapter/adapter_patterns.cpp` | header (n/a) | 371/493=75.3% | ver inventário |
| `ui/build-ui-cov/CMakeFiles/3.30.2/CompilerIdC/CMakeCCompilerId.c` | header (n/a) | 0/9=0.0% | ver inventário |
| `ui/build-ui-cov/CMakeFiles/3.30.2/CompilerIdCXX/CMakeCXXCompilerId.cpp` | header (n/a) | 0/9=0.0% | ver inventário |
| `ui/examples/demo.c` | header (n/a) | 0/10=0.0% | ver inventário |
| `ui/include/sym/render.h` | header (n/a) | 6/6=100.0% | ver inventário |
| `ui/src/lineedit.c` | header (n/a) | 129/144=89.6% | ver inventário |
| `ui/src/parser.c` | header (n/a) | 420/433=97.0% | ver inventário |
| `ui/src/plot.c` | header (n/a) | 211/248=85.1% | ver inventário |
| `ui/src/render_2d.c` | header (n/a) | 157/187=84.0% | ver inventário |
| `ui/src/render_linear.c` | header (n/a) | 102/107=95.3% | ver inventário |
| `ui/src/render_pretty.c` | header (n/a) | 653/713=91.6% | ver inventário |
| `ui/src/render_result.c` | header (n/a) | 87/91=95.6% | ver inventário |
| `ui/src/session.c` | header (n/a) | 815/913=89.3% | ver inventário |
| `ui/src/session_cmds.c` | header (n/a) | 382/445=85.8% | ver inventário |
| `ui/src/session_expand.c` | header (n/a) | 282/301=93.7% | ver inventário |
| `ui/src/util.c` | header (n/a) | 87/112=77.7% | ver inventário |
| `ui/test_engine/test_engine.c` | header (n/a) | 57/85=67.1% | ver inventário |
| `ui/tests/test_fuzz.c` | header (n/a) | 52/52=100.0% | ver inventário |
| `ui/tests/test_lineedit.c` | header (n/a) | 85/86=98.8% | ver inventário |
| `ui/tests/test_parser.c` | header (n/a) | 180/189=95.2% | ver inventário |
| `ui/tests/test_plot.c` | header (n/a) | 92/93=98.9% | ver inventário |
| `ui/tests/test_portability.c` | header (n/a) | 34/34=100.0% | ver inventário |
| `ui/tests/test_regressions_c31.c` | header (n/a) | 109/109=100.0% | ver inventário |
| `ui/tests/test_regressions_c45.cpp` | header (n/a) | 322/322=100.0% | ver inventário |
| `ui/tests/test_render.c` | header (n/a) | 64/67=95.5% | ver inventário |
| `ui/tests/test_render2d.c` | header (n/a) | 73/88=83.0% | ver inventário |
| `ui/tests/test_render_pretty.c` | header (n/a) | 158/160=98.8% | ver inventário |
| `ui/tests/test_roundtrip_pretty.cpp` | header (n/a) | 178/209=85.2% | ver inventário |
| `ui/tests/test_session.c` | header (n/a) | 486/486=100.0% | ver inventário |
| `ui/tests/test_session_expansion.cpp` | header (n/a) | 91/91=100.0% | ver inventário |
| `ui/tests/test_universal_expr.cpp` | header (n/a) | 454/465=97.6% | ver inventário |
| `ui/tools/corpus_runner.c` | header (n/a) | 123/184=66.8% | ver inventário |
