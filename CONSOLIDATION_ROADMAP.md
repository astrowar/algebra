# Consolidation Roadmap

Baseline: HEAD `ea43dac7` (campanha original). **Re-execução 2026-12-25**
(baseline `d4fb3b4a`): os lotes novos abaixo (R1–R6) nascem dos achados
SC-40…SC-46 re-verificados nesta passada; os lotes 0+ abaixo permanecem
como backlog da campanha original, pendentes de re-verificação individual
antes de despachar. Every batch is independent and reviewable; no batch
depends on a pending owner decision unless marked **DECISION-GATED**.
Global gates for every batch (from `agents.txt`):

- Build with `cmake --preset host-dev` and `cmake --preset host-embed`;
  measure ROM with the `wsl-embed` preset and `docs/size_ledger.md` §8.1
  methodology (linker map attribution, not `nm` symbol sums — they account for
  only ~28% of `.text` on this toolchain).
- Run the full `ctest` suite in both presets; embedded `contract_core` failure
  is pre-existing (`size_ledger.md` §4) and must not grow.
- Golden/corpus expectations (`ui/tests/repl_corpus/*.expect.txt`, `*.gt.txt`)
  are never edited. A golden break means the change is wrong.
- Public headers: additive-only. Internal files (`src/internal/`) are free to
  be reorganized.
- No batch may weaken a refusal: `nullopt`/`NotSupported`/`ResourceLimit`
  semantics and reason strings are preserved exactly.
- First rebuild a fresh baseline (`build/` via `host-dev` preset) — `build-gcc/`
  is stale and must not be used as evidence.

Estimated LOC savings are source-level estimates from this audit; ROM impact
must be measured per batch and reported in `docs/size_ledger.md` style.

---


## Lotes da re-execução (2026-12-25)

### Batch R1 — Duplicações byte-idênticas / triviais (P0, zero-risk)
- **Scope:** `literal_rational_of` (mover para dono único em `internal/` ou
  `core`; `equivalence.cpp` delega), `covered_kind` (extrair para
  `fn_catalog`), `horner` sobre span de `Rational` (ou justificar os dois
  containers), `collect_symbols` (dono único + adaptador de saída).
- **Dependencies:** nenhuma. **Preserve:** comportamento byte-a-byte; os
  dois `literal_rational_of` são idênticos, então a delegação é segura.
- **Characterization:** pins existentes de `equivalence` e `simplify`
  cobrem os dois lados; rodar `contract_core` + `math_algebra`.
- **Acceptance:** zero cópias restantes (grep); suíte verde sem mexer em
  goldens.

### Batch R2 — Raízes n-ésimas com dono único (P1)
- **Scope:** unificar `integer_nth_root` (`solve.cpp`, com budget) como
  dono; `vector_geometry.cpp` e `algebraic.cpp::rational_nth_root`
  delegam. Preservar o canal de ausência por budget e os guards de índice.
- **Dependencies:** Batch R1 (mesmo padrão de delegação).
- **Characterization:** pins de `solve` (raízes radicais) e
  `vector_geometry`; verificar que o chamador de `vector_geometry` não
  depende da rejeição de negativos de grau ímpar (hoje "fora do escopo" —
  se depender, preservar o guard no chamador, não no dono).
- **Acceptance:** um `integer_nth_root` e um `rational_nth_root` na base.

### Batch R3 — `provably_positive`: decisão de semântica (DECISION-GATED)
- **Scope:** decidir se o dono único adota o contrato forte de
  `limit_detail` (qualquer expoente racional de base positiva) ou mantém
  o conservador de `format` (expoente > 0). A impressão de `format` usa a
  versão conservadora por decisão de apresentação.
- **Dependencies:** decisão do dono. **Preserve:** até a decisão, nenhuma
  fusão — os contratos divergem de propósito.

### Batch R4 — Renomear `collect_denominators` de `trig_solve` (P2)
- **Scope:** renomear para algo como `collect_negative_power_bases` para
  parar de sugerir que é o mesmo `collect_denominators` de
  `simplify_detail` (que delega a `walk_denominators`).
- **Dependencies:** nenhuma (renomeio local).

### Batch R5 — Higiene de referências a `docs/TODO.md` inexistente (P2)
- **Scope:** 22 arquivos em `src/`/`include/` citam `docs/TODO.md`
  (inexistente; a consolidação vive em `TODO_CONSOLIDATION.md` /
  `docs/gaps.md`). Reapontar as citações para o documento vivo ou remover
  o marcador quando o fato já está provado por pin.
- **Dependencies:** nenhuma. **Acceptance:** `grep -r docs/TODO.md src include` vazio.

### Batch R6 — `eval_expression_op` em tabela de handlers (R5 da fila anterior)
- **Scope:** converter a cadeia de 74 `if (name == …)` de
  `ui/adapter/adapter_expr_ops.cpp` em tabela `nome → handler`, um handler
  por commit, preservando ordem e recusas (ver `docs/archive/refactor_repl_plan.md`).
- **Dependencies:** nenhuma. **Risk:** MEDIUM (borda de expressão inteira).
  **Acceptance:** `ctest` do adapter a cada handler; 383/394 mantido.

## Batch 0 — Baseline & characterization harness (no production change)
- **Scope:** Fresh `host-dev` + `host-embed` + `wsl-embed` builds; record
  `ctest` results and embed stripped sizes (the `app_cs` probe from
  `size_ledger.md` §8, plus `embedded_min`); capture characterization outputs
  for every function named in SC-02/SC-05/SC-08/SC-20/SC-21/SC-26/SC-29
  (inputs → outputs + refusal kinds) into a scratch test TU.
- **Dependencies:** none. **Preserve:** everything. **Remove:** nothing.
- **Acceptance:** baseline numbers recorded; characterization tests pass on
  unmodified code. **Rollback:** n/a (no production change).
- **Risk:** none. **Priority:** P0 — blocks all other batches.

## Batch 1 — Mechanical internal cleanups (P0, zero-risk)
- **Scope:** SC-08 (`same_var` ×4 → `expr_equal`), SC-21
  (`is_integer_literal` helper in `internal/ast_args.hpp`; `rules::is_zero` →
  one-liner), SC-26 item 1 (hoist `CriticalBoundary` comparator to file-static
  in `inequality_solve.cpp`), SC-02 (`rat_*`/`rat_abs` single owner in
  `internal/rat_detail.hpp`; delete `canon_rat_*` aliases, `abs_ratio`,
  `pv_abs`).
- **Dependencies:** Batch 0. **Preserve:** all public behavior; `Rational`
  operators unchanged. **Remove:** wrapper/alias bodies only.
- **Characterization:** Batch 0 pins for `rat_div` by zero, `rat_abs` sign,
  `is_zero` on non-literal inputs.
- **Expected reduction:** ~100–150 LOC. **ROM:** small; measure anyway.
- **Risk:** Low. **Acceptance:** full `ctest` green in both presets.
- **Rollback:** single revert of the batch commit.

## Batch 2 — Decide and dispose of `pattern_match` (DECISION-GATED)
- **Scope:** SC-22. Owner decides: (a) delete `src/internal/pattern_match.*`
  (624 + 151 LOC) + its gated `add_test`, or (b) keep and document the
  activation preset, or (c) schedule unification with `engine/patterns`.
- **Dependencies:** Batch 0 (confirm no preset enables the flag — already
  verified: none of the three presets does). **Preserve:** if keeping, all
  current behavior. **Remove:** if deleting, the module + gate.
- **Characterization:** if deleting, prove zero consumers: grep for
  `pattern_match` outside its own files (only `composition.cpp` references it —
  verify that reference is itself gated).
- **Expected reduction:** 0 or ~775 LOC. **ROM:** 0 if kept (gc-sections);
  the win is maintenance, not ROM — do not oversell it.
- **Risk:** Medium if deleted (a planned feature may depend on it).
- **Acceptance:** owner decision recorded; `ctest` green.
- **Rollback:** revert.

## Batch 3 — `linear_form` adoption (SC-05)
- **Scope:** Route affine-in-one-variable extraction in `ode_exact`,
  `calc_detail`, `limit_detail` through `internal/linear_form.hpp`.
  **Do not** touch `eigen`/`linalg::solve` (matrix systems — justified
  exception) unless the read shows single-variable extraction.
- **Dependencies:** Batch 1. **Preserve:** refusal semantics per caller
  (pin each caller's refusal set in characterization tests first).
- **Remove:** local affine-extraction bodies. **Expected reduction:** ~150–250 LOC.
- **Risk:** Medium (refusal-kind mismatches). **Acceptance:** `math_solver`,
  `math_calculus` suites + corpus cases for affected faces.
- **Rollback:** per-caller commits, revert individually.

## Batch 4 — Exact-Gauss unification (SC-29)
- **Scope:** `linalg/solve.cpp` `mat04_*` RREF/LU/nullspace/particular over
  `rat_detail`; `eigen.cpp` charpoly elimination over `rat_detail`.
  Preserve `bareiss_determinant` as a separate primitive.
- **Dependencies:** Batch 1 (rat helpers); Batch 0 characterization.
- **Preserve:** `mat04_render_lu`/`mat04_publish_lu` publication formats;
  `linalg` had **no coverage evidence** in the dated doc — add per-TU
  characterization tests *before* migrating.
- **Remove:** duplicated RREF/LU/nullspace bodies. **Expected reduction:** ~300–500 LOC.
- **Risk:** Medium. **Acceptance:** `math_linalg` green + new coverage evidence.
- **Rollback:** revert (single TU pair).

## Batch 5 — Fixed-point core (SC-20)
- **Scope:** One internal `iterate_until_stable` parameterized on step,
  equality, budget check, max passes, and stop-reason sink; migrate
  `rules::rewrite`, `patterns::rewrite_to_stable`, `composition::fixed_point`,
  and `simplify`'s 4-pass loop onto it. **Each face keeps its own reason
  vocabulary** (`StopReason`, `FailureKind::ResourceLimit` via `*_report`,
  `CompositionOutcome` strings, simplify's cap as an explicit parameter).
- **Dependencies:** Batch 0 characterization of termination behavior
  (including the measured 4-pass requirement for `pow(pow(k,1/3),2)` fusion).
- **Preserve:** pre-pass + on-adoption budget checks; fixed-point detection
  by structural equality of consecutive passes.
- **Remove:** three duplicate loop bodies. **Expected reduction:** ~120–180 LOC
  of loop, plus one termination contract instead of four.
- **Risk:** High (hot path, subtle termination). **Acceptance:** `math_algebra`,
  `math_algebra_engine_patterns`, `math_algebra_rational_reduce`, `alloc_stress`
  green; no change in simplify output on the corpus.
- **Rollback:** revert; the core is internal-only.

## Batch 6 — Polynomial kernel (SC-01, SC-10, SC-14)
- **Scope:** Univariate divrem/GCD/content/Horner kernel parameterized on
  coefficient type (Rational / Integer / field) with optional budget sink;
  `solve_detail::DensePoly` → alias of shared `Dense`; `polynomial.cpp::pv_*`
  routed through the kernel; `integ_detail::ExprPoly` inlined or documented
  as one-way conversion; `poly_degree_in` decision helper.
- **Dependencies:** Batches 1, 3, 4. **Preserve:** `CanonPoly` as the sole
  multivariate representation; `CanonBudget` semantics; `DegreeResult` public
  contract.
- **Remove:** duplicate division/GCD bodies in `dense_rat_poly.cpp`,
  `polynomial.cpp`, `groebner.cpp` coefficient layer. **Expected reduction:**
  300–600 LOC.
- **Risk:** High (central kernel). **Acceptance:** differential tests across
  the three former implementations (rational, integer, modular coefficients);
  `math_algebra`, `math_algebra_groebner`, `math_calculus` green.
- **Rollback:** revert; kernel is internal-only.

## Batch 7 — Integration decisions (SC-11, SC-12, SC-13, SC-15)
- **Scope:** Unify the four `row_atan*` on denominator shape; `pick_liate` →
  `liate_rank`; single `pole_scan` consumed by `integ_detail` + `integrate`
  (keep the principal-value audit gate separate); confirm and remove any
  duplicate definite-verification; route `limit_detail` GCD through the
  Batch 6 kernel.
- **Dependencies:** Batch 6 (kernel) for SC-15. **Preserve:** `integ_detail`
  (rational/partial-fraction kernel) vs `integrate.cpp` (dispatch) boundary —
  do not merge the TUs.
- **Remove:** duplicate `row_atan` bodies, duplicate LIATE table, duplicate
  pole traversals. **Expected reduction:** 250–450 LOC.
- **Risk:** Medium. **Acceptance:** `integration_campaign`, `math_calculus`,
  REPL corpus 64–84, 335–349, 436.
- **Rollback:** per-item commits.

## Batch 8 — ODE classification adoption (SC-18) + trig angle (SC-19)
- **Scope:** `ode_classify` returns structured `OdeClass` (order, leading
  coefficient, separability, pre-extracted linear forms); family solvers
  consume it. Single `affine_angle` extractor shared by `trig_solve`,
  `notable_angles`, `trig_identities`.
- **Dependencies:** Batch 3 (`linear_form`). **Preserve:** `ode_special`
  (Airy/Hermite) registry; `trig_family_folder` affine flag semantics.
- **Remove:** per-family order/leading-coefficient re-derivation.
  **Expected reduction:** 200–350 LOC.
- **Risk:** Medium. **Acceptance:** all five `math_ode_*` suites; corpus
  34–47, 62, 91–99.
- **Rollback:** per-family commits.

## Batch 9 — `rational_to_double` ownership (DECISION-GATED, SC-07)
- **Scope:** Delete the `numeric_core.cpp:76` static duplicate; route
  `NumericValue::to_double()` through the single owner. Owner decides the
  layering fix: promote `rational_double` to `internal/` or accept a
  `core → internal` include direction.
- **Dependencies:** Batch 0 characterization on magnitudes beyond
  `long long` (the case the duplicate mishandles). **Preserve:** `DoubleView`
  wrapper in `structural.cpp`.
- **Remove:** ~20 LOC duplicate + its weaker contract. **Risk:** Medium
  (layering). **Acceptance:** differential tests on large-magnitude rationals.
- **Rollback:** revert.

## Batch 10 — ESP32 UI generation (SC-33) + adapter audit (SC-34)
- **Scope:** Generate `esp32/repl_nolib` UI from `ui/` at build time
  (copy + stub compile definition); delete the vendored copy after a
  line-by-line diff review of the five divergent files (especially
  `session.c`, 1,275 diff lines) to separate intentional ESP32 behavior
  from drift. Then audit `ui/adapter` arg-dispatch duplication.
- **Dependencies:** none (independent of library batches). **Preserve:**
  all corpus expectations; ESP32 stub refusal behavior.
- **Remove:** ~12,689 LOC of vendored C (minus generated output).
- **Risk:** Medium (build system + diff review). **Acceptance:** `ui/tests`
  suite green; ESP32 stub builds; corpus expectations unchanged.
- **Rollback:** revert (vendored copy restorable from git).

## Batch 11 — Investigate-first leftovers (SC-03, SC-04, SC-06, SC-16,
## SC-17, SC-24, SC-25, SC-28, SC-30, SC-31, SC-32, SC-35, SC-36)
- **Scope:** Read-first investigations; implement only what the read
  confirms. SC-03 (sign authority), SC-17 (equation-set parse), SC-28
  (expand/arith_fold/simplify_detail), SC-24/SC-25 (numeric ODE/roots
  acceptance & witness sharing) are the realistic candidates; the rest are
  close-out checks.
- **Dependencies:** Batches 1–8 landed (many depend on the shared helpers).
- **Acceptance:** each item closed as *implemented* or *no-action with
  evidence* (as SC-09/SC-16/SC-27 were closed in this audit).
- **Rollback:** n/a until a change is made.

## Explicitly out of scope
- Unifying failure/status vocabularies (SC-27) — harmful.
- Merging `integrate.cpp` and `integ_detail.cpp` (SC-11) — boundary is correct.
- Unifying `CanonPoly` with `DensePoly` (SC-01) — different invariants.
- Deleting `trace` (SC-23) — measured and refused in `size_ledger.md`.
- Any public-header change beyond additive declarations.
- Editing golden/corpus data to make tests pass.
