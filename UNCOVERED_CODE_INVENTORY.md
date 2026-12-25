# UNCOVERED_CODE_INVENTORY — Cobertura, alcançabilidade e código morto

Baseline: HEAD `aabc240f` (2026-12-25). Cobertura medida em `build-cov` (suítes da lib, 41/41) e em `build-ui-cov` + `build-repl-cov` (REPL, 383/394 — as 11 falhas são as goldens pré-existentes). Classificações: **DEFENSIVO** (só dispara em entrada inválida), **ERRO** (caminho de ausência/recusa), **API-ONLY** (só alcançável pela API pública), **REPL** (alcançável pelo REPL, sem teste), **MORTO?** (candidato a remoção, exige prova).

## Arquivos com cobertura de linhas < 70% (lib-only)

| Arquivo | Lib-only | Via REPL | Classificação dominante |
|---|---|---|---|
| `src/core/trap.cpp` | 0% | 0% | DEFENSIVO/config |
| `src/internal/embedded_eh_shim.cpp` | 0% | 0% | DEFENSIVO/config |
| `src/internal/unreachable.hpp` | 0% | 0% | DEFENSIVO/config |
| `include/symmath/inequalities/transformations.hpp` | 1% | 1% | API-ONLY + ERRO (priorizar) |
| `include/symmath/calculus/rational_shape.hpp` | 1% | 1% | API-ONLY + ERRO (priorizar) |
| `include/symmath/inequalities/inequality_solve.hpp` | 1% | 1% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/failure.hpp` | 1% | 1% | API-ONLY + ERRO (priorizar) |
| `include/symmath/engine/definitions.hpp` | 2% | 2% | API-ONLY + ERRO (priorizar) |
| `include/symmath/engine/limits.hpp` | 2% | 2% | API-ONLY + ERRO (priorizar) |
| `include/symmath/numeric/ode_advanced.hpp` | 2% | 2% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/numeric_facade.hpp` | 2% | 2% | API-ONLY + ERRO (priorizar) |
| `src/internal/flat_hash_map.hpp` | 2% | 2% | API-ONLY + ERRO (priorizar) |
| `include/symmath/numeric/value.hpp` | 2% | 2% | API-ONLY + ERRO (priorizar) |
| `include/symmath/calculus/differentiate.hpp` | 2% | 2% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/integer.hpp` | 2% | 2% | API-ONLY + ERRO (priorizar) |
| `include/symmath/engine/patterns.hpp` | 2% | 2% | API-ONLY + ERRO (priorizar) |
| `include/symmath/calculus/integrate.hpp` | 3% | 3% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/identifier.hpp` | 3% | 3% | API-ONLY + ERRO (priorizar) |
| `include/symmath/numeric/ode.hpp` | 3% | 3% | API-ONLY + ERRO (priorizar) |
| `include/symmath/solver/root_isolation.hpp` | 3% | 3% | API-ONLY + ERRO (priorizar) |
| `include/symmath/calculus/vector_ops.hpp` | 3% | 3% | API-ONLY + ERRO (priorizar) |
| `include/symmath/calculus/series.hpp` | 3% | 3% | API-ONLY + ERRO (priorizar) |
| `include/symmath/linalg/eigen.hpp` | 4% | 4% | API-ONLY + ERRO (priorizar) |
| `include/symmath/algebra/groebner.hpp` | 4% | 4% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/assumptions.hpp` | 4% | 4% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/failure_matrix.hpp` | 4% | 4% | API-ONLY + ERRO (priorizar) |
| `include/symmath/numeric/result.hpp` | 4% | 4% | API-ONLY + ERRO (priorizar) |
| `include/symmath/solver/solve.hpp` | 4% | 4% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/identifier_generator.hpp` | 4% | 4% | API-ONLY + ERRO (priorizar) |
| `include/symmath/linalg/matrix.hpp` | 4% | 4% | API-ONLY + ERRO (priorizar) |
| `include/symmath/linalg/linear_programming.hpp` | 5% | 5% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/attributes.hpp` | 5% | 5% | API-ONLY + ERRO (priorizar) |
| `include/symmath/numeric/transcendent.hpp` | 5% | 5% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/gaussian_value.hpp` | 5% | 5% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/head.hpp` | 6% | 6% | API-ONLY + ERRO (priorizar) |
| `include/symmath/calculus/limit.hpp` | 6% | 6% | API-ONLY + ERRO (priorizar) |
| `include/symmath/linalg/solve.hpp` | 6% | 6% | API-ONLY + ERRO (priorizar) |
| `include/symmath/numeric/integrate.hpp` | 7% | 7% | API-ONLY + ERRO (priorizar) |
| `include/symmath/numeric/optimize.hpp` | 8% | 8% | API-ONLY + ERRO (priorizar) |
| `include/symmath/numeric/sum.hpp` | 9% | 9% | API-ONLY + ERRO (priorizar) |
| `include/symmath/calculus/sum_product.hpp` | 9% | 9% | API-ONLY + ERRO (priorizar) |
| `include/symmath/solver/algebraic.hpp` | 9% | 9% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/interval.hpp` | 10% | 10% | API-ONLY + ERRO (priorizar) |
| `include/symmath/engine/traversal.hpp` | 12% | 12% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/index.hpp` | 13% | 13% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/constants.hpp` | 15% | 15% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/error.hpp` | 16% | 16% | API-ONLY + ERRO (priorizar) |
| `src/engine/traversal.cpp` | 16% | 16% | API-ONLY + ERRO (priorizar) |
| `include/symmath/engine/rules.hpp` | 18% | 18% | API-ONLY + ERRO (priorizar) |
| `src/engine/status.cpp` | 20% | 20% | API-ONLY + ERRO (priorizar) |
| `src/internal/input_guards.cpp` | 21% | 21% | API-ONLY + ERRO (priorizar) |
| `src/internal/stack_budget.cpp` | 22% | 22% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/expression.hpp` | 23% | 16% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/numeric_value.hpp` | 25% | 25% | API-ONLY + ERRO (priorizar) |
| `src/internal/fn_catalog.cpp` | 25% | 25% | API-ONLY + ERRO (priorizar) |
| `src/internal/walk.cpp` | 27% | 27% | API-ONLY + ERRO (priorizar) |
| `src/internal/small_sort.hpp` | 29% | 29% | API-ONLY + ERRO (priorizar) |
| `src/engine/limits.cpp` | 30% | 30% | API-ONLY + ERRO (priorizar) |
| `src/internal/iterate.hpp` | 33% | 33% | API-ONLY + ERRO (priorizar) |
| `src/linalg/linear_programming.cpp` | 34% | 30% | API-ONLY + ERRO (priorizar) |
| `src/engine/term_apply.cpp` | 34% | 34% | API-ONLY + ERRO (priorizar) |
| `src/core/symbol.cpp` | 36% | 36% | API-ONLY + ERRO (priorizar) |
| `src/core/failure.cpp` | 36% | 36% | API-ONLY + ERRO (priorizar) |
| `src/core/constants.cpp` | 37% | 37% | API-ONLY + ERRO (priorizar) |
| `src/internal/node_build.cpp` | 39% | 39% | API-ONLY + ERRO (priorizar) |
| `src/core/index.cpp` | 40% | 40% | API-ONLY + ERRO (priorizar) |
| `src/solver/ode_special.cpp` | 41% | 41% | API-ONLY + ERRO (priorizar) |
| `src/core/numeric_value.cpp` | 41% | 41% | API-ONLY + ERRO (priorizar) |
| `src/internal/notable_angles.cpp` | 43% | 43% | API-ONLY + ERRO (priorizar) |
| `src/internal/canon_flat_map.hpp` | 44% | 44% | API-ONLY + ERRO (priorizar) |
| `src/engine/rules.cpp` | 44% | 25% | API-ONLY + ERRO (priorizar) |
| `src/internal/text.cpp` | 45% | 45% | API-ONLY + ERRO (priorizar) |
| `src/core/identifier_generator.cpp` | 46% | 46% | API-ONLY + ERRO (priorizar) |
| `src/core/machine_precision.cpp` | 46% | 46% | API-ONLY + ERRO (priorizar) |
| `src/internal/conditional_rules.cpp` | 48% | 47% | API-ONLY + ERRO (priorizar) |
| `src/core/complexity.cpp` | 48% | 48% | API-ONLY + ERRO (priorizar) |
| `src/core/rational_value.cpp` | 48% | 48% | API-ONLY + ERRO (priorizar) |
| `src/engine/patterns.cpp` | 48% | 48% | API-ONLY + ERRO (priorizar) |
| `src/engine/composition.cpp` | 49% | 49% | API-ONLY + ERRO (priorizar) |
| `src/calculus/differentiate.cpp` | 49% | 49% | API-ONLY + ERRO (priorizar) |
| `src/solver/numeric.cpp` | 50% | 50% | API-ONLY + ERRO (priorizar) |
| `src/inequalities/analysis.cpp` | 50% | 50% | API-ONLY + ERRO (priorizar) |
| `src/inequalities/transformations.cpp` | 51% | 51% | API-ONLY + ERRO (priorizar) |
| `src/core/identifier.cpp` | 51% | 51% | API-ONLY + ERRO (priorizar) |
| `src/algebra/simplify.cpp` | 51% | 51% | API-ONLY + ERRO (priorizar) |
| `src/calculus/series.cpp` | 51% | 48% | API-ONLY + ERRO (priorizar) |
| `src/linalg/matrix.cpp` | 51% | 51% | API-ONLY + ERRO (priorizar) |
| `src/engine/definitions.cpp` | 52% | 52% | API-ONLY + ERRO (priorizar) |
| `src/numeric/integrate.cpp` | 52% | 52% | API-ONLY + ERRO (priorizar) |
| `src/linalg/eigen.cpp` | 52% | 11% | API-ONLY + ERRO (priorizar) |
| `src/internal/poly_divrem.hpp` | 53% | 53% | API-ONLY + ERRO (priorizar) |
| `src/solver/cardano_detail.cpp` | 53% | 45% | API-ONLY + ERRO (priorizar) |
| `src/algebra/trigonometric.cpp` | 53% | 53% | API-ONLY + ERRO (priorizar) |
| `src/internal/nonzero_canon.cpp` | 53% | 53% | API-ONLY + ERRO (priorizar) |
| `src/core/head.cpp` | 53% | 53% | API-ONLY + ERRO (priorizar) |
| `src/algebra/complex.cpp` | 53% | 53% | API-ONLY + ERRO (priorizar) |
| `src/algebra/parity.cpp` | 53% | 53% | API-ONLY + ERRO (priorizar) |
| `src/solver/solve.cpp` | 53% | 41% | API-ONLY + ERRO (priorizar) |
| `src/numeric/value.cpp` | 54% | 54% | API-ONLY + ERRO (priorizar) |
| `src/algebra/structural.cpp` | 55% | 54% | REPL + ERRO |
| `src/core/proof_origin.cpp` | 55% | 55% | REPL + ERRO |
| `src/solver/solve_detail.cpp` | 56% | 54% | REPL + ERRO |
| `src/numeric/optimize.cpp` | 56% | 56% | REPL + ERRO |
| `src/internal/square_collapse.cpp` | 56% | 56% | REPL + ERRO |
| `src/linalg/solve.cpp` | 56% | 47% | REPL + ERRO |
| `src/solver/algebraic.cpp` | 57% | 57% | REPL + ERRO |
| `src/core/assumptions.cpp` | 57% | 57% | REPL + ERRO |
| `src/solver/trig_solve.cpp` | 57% | 57% | REPL + ERRO |
| `src/numeric/ode_advanced.cpp` | 57% | 57% | REPL + ERRO |
| `src/core/gaussian_value.cpp` | 57% | 57% | REPL + ERRO |
| `src/core/node_invariants.cpp` | 57% | 57% | REPL + ERRO |
| `src/core/nodes.cpp` | 58% | 58% | REPL + ERRO |
| `src/core/failure_matrix.cpp` | 58% | 58% | REPL + ERRO |
| `src/algebra/expand_factor_detail.cpp` | 59% | 59% | REPL + ERRO |
| `src/calculus/continuity.cpp` | 60% | 60% | REPL + ERRO |
| `src/calculus/integ_detail.cpp` | 60% | 60% | REPL + ERRO |
| `src/internal/flat_hash_map.cpp` | 60% | 60% | REPL + ERRO |
| `src/internal/trig_identities.cpp` | 60% | 60% | REPL + ERRO |
| `src/numeric/sum.cpp` | 61% | 61% | REPL + ERRO |
| `src/numeric/ode.cpp` | 61% | 61% | REPL + ERRO |
| `src/numeric/result.cpp` | 61% | 61% | REPL + ERRO |
| `src/calculus/limit_detail.cpp` | 61% | 61% | REPL + ERRO |
| `src/calculus/vector_ops.cpp` | 61% | 61% | REPL + ERRO |
| `src/core/integer.cpp` | 62% | 62% | REPL + ERRO |
| `src/core/numeric_core.cpp` | 62% | 62% | REPL + ERRO |
| `src/calculus/limit.cpp` | 63% | 63% | REPL + ERRO |
| `src/algebra/polynomial.cpp` | 63% | 74% | REPL + ERRO |
| `src/numeric/roots.cpp` | 63% | 63% | REPL + ERRO |
| `src/calculus/integrate.cpp` | 63% | 63% | REPL + ERRO |
| `src/calculus/integ_radical.cpp` | 64% | 64% | REPL + ERRO |
| `src/solver/root_isolation.cpp` | 64% | 64% | REPL + ERRO |
| `src/inequalities/inequality.cpp` | 64% | 63% | REPL + ERRO |
| `src/solver/ode_common.cpp` | 64% | 64% | REPL + ERRO |
| `src/calculus/calc_detail.cpp` | 64% | 64% | REPL + ERRO |
| `src/core/equivalence.cpp` | 64% | 64% | REPL + ERRO |
| `src/internal/simplify_candidate.cpp` | 65% | 60% | REPL + ERRO |
| `src/numeric/num_detail.cpp` | 65% | 64% | REPL + ERRO |
| `src/algebra/arith_fold.cpp` | 65% | 62% | REPL + ERRO |
| `src/algebra/rational.cpp` | 65% | 65% | REPL + ERRO |
| `src/inequalities/inequality_solve.cpp` | 65% | 65% | REPL + ERRO |
| `src/internal/poly_canon.cpp` | 65% | 63% | REPL + ERRO |
| `src/core/attributes.cpp` | 66% | 66% | REPL + ERRO |
| `src/algebra/groebner.cpp` | 66% | 66% | REPL + ERRO |
| `src/internal/power_rules.cpp` | 66% | 66% | REPL + ERRO |
| `src/algebra/factor.cpp` | 66% | 66% | REPL + ERRO |
| `src/solver/recurrence.cpp` | 66% | 66% | REPL + ERRO |
| `src/calculus/rational_shape.cpp` | 67% | 66% | REPL + ERRO |
| `src/algebra/rational_reduce.cpp` | 67% | 67% | REPL + ERRO |
| `src/internal/special_values.cpp` | 67% | 62% | REPL + ERRO |
| `src/internal/gauss_detail.cpp` | 67% | 67% | REPL + ERRO |
| `src/internal/rat_z.cpp` | 67% | 67% | REPL + ERRO |
| `src/calculus/series_extensions.cpp` | 68% | 68% | REPL + ERRO |
| `src/internal/exp_rules.cpp` | 68% | 68% | REPL + ERRO |
| `src/linalg/lp_detail.cpp` | 69% | 63% | REPL + ERRO |
| `src/calculus/integ_trigpow.cpp` | 69% | 69% | REPL + ERRO |
| `src/calculus/sum_product.cpp` | 69% | 69% | REPL + ERRO |
| `src/core/interval.cpp` | 69% | 69% | REPL + ERRO |
| `src/solver/ode_families.cpp` | 69% | 51% | REPL + ERRO |

## Código morto confirmado

- `pv_trim` (`src/algebra/polynomial.cpp`, namespace anônimo): zero call sites — **removido** nesta missão (commit sobre `aabc240f`); suíte `math_algebra` + `contract_core` verdes após a remoção.

## API pública sem referência interna nem no REPL (19 funções)

Diagnósticos `*_name` e helpers declarados em `include/` sem caller em árvore: `transcendent_refusal_name`, `sign_name`, `relation_verdict_name`, `combine_additive`, `constraint_sense_name`, `convergence_verdict_name`, `convergence_test_name`, `constant_policy_name`, `antiderivative_domain_name`, `hold_kind_name`, `algebraic_refusal_name`, `algebraic_order_name`, `special_function_name`, `is_special_function`, `special_function_kind`, `groebner_order_name`, `groebner_verification_name`, `default_rewrite_functors`, `matrix_negate`. Superfície pública legítima (§2 do brief); não remover — justificar e, onde barato, pin de teste. Ver `REACHABILITY_ANALYSIS.md`.

## Funções com cobertura parcial relevante

- `src/linalg/linear_programming.cpp` (51% lib-only): simplex restrito — caminhos de restrição recusam com `unsupported_constraints` (diagnóstico corrigido, capacidade ainda ausente, `docs/gaps.md` B1). Testes de recusa existem; caminhos de ótimo irrestrito subcobertos.
- `src/linalg/eigen.cpp` (76% lib-only, **16% via REPL**): alcançável só pela API (`eigensystem` sem face REPL). API-ONLY justificado; verificação só por testes de lib.
- `src/solver/ode_special.cpp` (61%): famílias especiais (Airy/Bessel/Hermite) — caminhos de recusa e parâmetros simbólicos; cobertura REPL 61% (dsolve exerce parte).
- `src/engine/rules.cpp` (41% via REPL): regras de reescrita — exercidas via simplify, mas ramos de guarda subcobertos.
- `src/internal/walk.cpp` (51% via REPL) e `src/engine/term_apply.cpp` (51% via REPL): travessias genéricas; ramos de profundidade/orçamento subcobertos.
