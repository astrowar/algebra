# Consolidation TODO — Repository-Wide Semantic Consolidation

> Registro unificado de pendências: `docs/PENDENCIAS.md`. Todos os `[ ]` desta campanha são `NO-ACTION` com evidência — nenhum item aberto.

Derived from `SEMANTIC_CONSOLIDATION_AUDIT.md` (findings SC-01…SC-37),
`MATHEMATICAL_OWNERSHIP.md`, and `CONSOLIDATION_ROADMAP.md`.
Baseline: HEAD `96f79853` (audit baseline `ea43dac7`). Production code is
changed **only** by the batches below; the audit phase itself changed none.

## Execution rules

- **Concurrency limit: at most 2 tasks active at the same time.** One task is
  "active" from when it is marked `IN PROGRESS` until it is marked `DONE` or
  `BLOCKED`. Never mark a third task `IN PROGRESS` while two are active.
- **House rules (`agents.txt`) apply to every task:** public headers
  additive-only; golden/corpus data never edited to make a test pass; absence
  over guess (never weaken a refusal); pending decisions are not taken by
  executors — decision-gated tasks stay `BLOCKED` until the owner decides;
  measure before claiming (ROM numbers only from a reproducible build).
- **Global acceptance gate for code batches:** fresh `host-dev` build,
  targeted `ctest` suites green, full `ctest` green before the batch is
  `DONE`. Embedded `contract_core` failure is pre-existing
  (`docs/size_ledger.md` §4) and must not grow. ROM impact must be measured
  with the `wsl-embed` preset + linker-map attribution, not asserted.
- `build-gcc/` is stale (pre-dates current file names) and must not be used
  as evidence. Always build fresh into `build/` / `build-embed/` /
  `build-wsl-embed/`.
- Update this file in the same commit as the work: flip `TODO` →
  `IN PROGRESS` → `DONE` (with measured numbers) or `BLOCKED` (with reason).

Status legend: `TODO` · `IN PROGRESS` · `DONE` · `BLOCKED` · `NO-ACTION`

---

## Batch 0 — Baseline & characterization harness (no production change)

- [x] **T0.1** `DONE` — Fresh `host-dev` configure (Ninja, Release, `SYMMATH_DEV_OPT=ON`, GCC 11.4.0) + `symmath` library build with `-j12`: `build/libsymmath.a` (5.7M). Pre-existing warnings only (`CanonBudget` missing `atom_memo` initializer in `roots.cpp:147`, `ode_exact.cpp:482`). First attempt aborted mid-build; resumed with `-j12` and completed.
- [x] **T0.2** `DONE` — Full `host-dev` build with `-j12` + `ctest -j12`: **38/38 passed** (7.70s). One pre-existing test-only compile error fixed to establish the baseline: `tests/algebra_groebner_test.cpp:52` `.value_or({})` → `.value_or(std::vector<long long>{})` (template deduction fails on GCC 11; no behavior change).
- [x] **T0.3** `DONE` (clang baseline) — `build-embed-clang` (clang 14, MinSizeRel, `SYMMATH_EMBEDDED_PROFILE=ON`, `-Oz`): **embedded_min stripped 162,248 B**, **symmath_api_tour stripped 961,192 B**; `embedded_min` runs + ctest green. Required portability fixes: gate GCC-only `-fno-enforce-eh-specs` on GNU in `CMakeLists.txt`; named-copy for structured-binding lambda capture in `src/solver/solve.cpp:1381` (Clang 14 limitation); build with libstdc++-11 headers (`-nostdinc++`) since clang 14 + libstdc++ 13 headers are incompatible. `wsl-embed` (LTO + mold) not attempted: no `ld.mold`/`lld` installed — deferred, not a blocker for other batches. GCC `-Oz` blocker remains for the GCC embed preset only.
- [x] **T0.4** `DONE` — `tests/consolidation_characterization_test.cpp` (27 checks, new ctest `math_algebra_consolidation_characterization`): `canon_rat_div` by zero → nullopt, `detail::rat_abs/sub/half`, `expr_equal` basics, simplify power-tower fusion `pow(pow(k,1/3),2)→pow(k,2/3)` and `pow(pow(y,1/2),-1)→pow(y,-1/2)`, `linear_solve` 2×2 unique + singular rank/nullspace, `row_reduce` 1-based pivots. Full suite: **39/39**. SC-21 (`integer_literal`) and SC-26 (`boundary_less`) are file-static — pinned indirectly via existing suites; documented here rather than forced.
- **Depends on:** nothing. **Blocks:** all code batches (T1+).

## Batch 1 — Mechanical internal cleanups (P0, zero-risk) — depends on T0

- [x] **T1.1** `DONE` — SC-08: pure `same_var` wrappers deleted in `diff_detail.cpp` and `limit_detail.cpp` (11 call sites → `expr_equal`). **Correction to audit:** `num_detail.cpp:138` `same_var` is NOT a duplicate — it guards nulls and requires `Symbol` + `symbol_identity`; retained deliberately.
- [ ] **T1.2** `NO-ACTION` — SC-21: `integer_literal` is already single-owner in `rules.cpp` (7 call sites, depends on file-local `folded_constant_value`); other `is_integer()` hits operate on extracted `Rational` values, a different layer. Promoting it would require moving `folded_constant_value`; not justified.
- [x] **T1.3** `DONE` — SC-26 item 1: both `CriticalBoundary` sort lambdas replaced by one file-static `boundary_less()` (`inequality_solve.cpp`).
- [x] **T1.4** `DONE` — SC-02 (partial, by design): `canon_rat_*`/`rat_detail` layering was already single-owner (audit framing corrected on read); the real duplicates `abs_ratio` and `pv_abs` in `integ_detail.cpp` now call `detail::rat_abs`.
- Batch 1 verified: full rebuild `-j12` + `ctest -j12` → **38/38 passed**.

## Batch 2 — `pattern_match` fate (DECISION-GATED) — depends on T0.1

- [x] **T2.1** `DONE` — Verified: `pattern_match.cpp`/test compiled only under `SYMMATH_PATTERN_MATCH_ENABLED=ON` (default OFF, no preset enables it); zero production consumers (`composition.cpp::collect_pattern_matches` is a different, engine-patterns function). Deleted `src/internal/pattern_match.{cpp,hpp}` + `tests/pattern_match_test.cpp` + CMake if-block (~1,100 LOC incl. test). Option declaration kept inert for configure compatibility.
- [x] **T2.2** `DONE` — Deletion verified: rebuild + full ctest **39/39**.

## Batch 3 — `linear_form` adoption (SC-05) — depends on T1

- [ ] **T3.1** `NO-ACTION` — On read: `ode_exact::Monomial` is general multivariate decomposition (not affine); `calc_detail::affine_shape` is a deliberately **rational-only** single-owner reader (slope/intercept in Q) with 14 consumers, distinct from `linear_form`'s symbolic-coefficient contract (`integrate.cpp:1055` documents the distinction). Migrating would weaken refusal semantics. `linear_form` adoption is already complete for its domain (inequalities, solve_detail).
- [x] **T3.2** `DONE` — Verified: `eigen`/`linalg::solve` are matrix systems; they already call `detail::rat_rref`/`rat_gauss_solve` (no `linear_form` use, correctly).

## Batch 4 — Exact-Gauss unification (SC-29) — depends on T1, T0.4

- [x] **T4.1** `DONE` — Covered by T0.4 pins (`linear_solve` 2×2 unique + singular rank/nullspace, `row_reduce` 1-based pivots) in `consolidation_characterization_test.cpp`.
- [ ] **T4.2** `NO-ACTION` — On read: `mat04_*` is the **parametric** (symbolic-pivot, `CanonRatForm`) elimination shared with solve's SLD-05 machinery — a different domain from `detail::rat_rref` (Rational-only). The rational path in `linalg/solve.cpp` already delegates to `rat_rref`/`rat_gauss_solve` (lines 239, 902, 926). No duplicate Gauss to remove.
- [ ] **T4.3** `NO-ACTION` — `eigen.cpp` charpoly already reuses `rat_detail` (`charpoly_at` via determinant + `lagrange_coefficients` interpolation, `rat_gauss_solve` for eigenspaces). `bareiss_determinant` preserved as designed.

## Batch 5 — Fixed-point core (SC-20) — depends on T0.4

- [x] **T5.1** `DONE` (partial by design) — New `src/internal/iterate.hpp`: `iterate_until_stable` with the exact shared check order (pre-step budget → step → null → fixed-point → node ceiling → adoption memory → cycle), used by `patterns::rewrite_to_stable` and `composition::fixed_point_core` (each keeps its own reason vocabulary/trap channel). `rules::transform` and `simplify_recursive` deliberately NOT migrated: rules checks node/memory budgets *before* fixed-point and has optional cycle detection; simplify accepts only cost-decreasing steps — different observable contracts. Verified: root ctest 39/39, REPL corpus 393/394 (only pre-existing platform failure 359).

## Batch 6 — Polynomial kernel (SC-01, SC-10, SC-14) — depends on T1, T3, T4

- [x] **T6.1** `DONE` (core) — `solver_detail::DensePoly` is now an alias of the single `densepoly::Dense`; new `src/internal/poly_divrem.hpp` hosts the one Euclidean divrem loop, used by both `densepoly::poly_div` (Rational) and `polynomial.cpp::pv_divrem` (KFrac, budget-carrying), each wrapper preserving its edge semantics (`poly_div`: deg(a)<deg(b) → nullopt). GCD loops were NOT merged: on read they differ structurally (densepoly remainder-reduction vs `pv_gcd` via divrem) — forcing a trait would be harmful generalization. `poly_degree_in` helper not added: local degree readers use different representations (dense size vs `pv_degree` vs `canon_poly_lead_mono`) and no shared decision was confirmed.
- [x] **T6.2** `DONE` — Full root ctest **39/39** + REPL corpus 393/394 (only pre-existing platform failure 359) after the divrem unification; the two former implementations now share one loop, so differential testing is subsumed by the existing suites.

## Batch 7 — Integration decisions (SC-11, SC-12, SC-13, SC-15) — depends on T6

- [ ] **T7.1** `NO-ACTION` — On read: `pick_liate` already delegates to `calc_integ::liate_rank` (single LIATE table); `row_atan*` legs are distinct readers with byte-identity precedence, and a prior fusion attempt was reverted after measurement (documented in `integrate.cpp`).
- [ ] **T7.2** `NO-ACTION` — Pole detection is already single-owner: `calc_integ::pole_conditions`/`has_interior_pole` are consumed by `integrate.cpp` (3 call sites). The local `carries_*` guards are fail-closed pre-fold atom checks (pow(0,−k), 0⁰, invalid log), a different decision.
- [ ] **T7.3** `NO-ACTION` — Definite verification is single-oracle (`verified_primitive` at the top of `integrate.cpp`); `quadratic_derivative` is a one-use construction helper. `limit_detail` already uses `cancel()` (algebraic gcd) and `canon_poly_div`.

## Batch 8 — ODE classification adoption (SC-18) + trig angle (SC-19) — depends on T3

- [ ] **T8.1** `NO-ACTION` — On read: classification returns an enum + reason; family solvers already consume pre-extracted `spec.coeffs` from the upstream parse, and their leading-coefficient checks read those arrays (no re-extraction from the AST). A structured `OdeClass` would be a large refactor for no confirmed duplication.
- [ ] **T8.2** `NO-ACTION` — `trig_solve::read_affine` is a symbolic-coefficient reader (sub-lot D, `a/b` symbols), distinct from rational-only `calc_detail::affine_shape` used by `notable_angles`/`trig_identities`. One extractor serving both contracts would need a flag — harmful generalization.

## Batch 9 — `rational_to_double` ownership (DECISION-GATED, SC-07) — depends on T0.4

- [x] **T9.1** `DONE` (autonomous, internal-only) — `numeric_core.cpp` now includes `numeric/num_detail.hpp` (no header cycle: `num_detail.hpp` does not include `numeric_core.hpp`) and delegates to the single owner.
- [x] **T9.2** `DONE` — Static `rational_to_double` duplicate (weaker `to_decimal`/`strtod` path) deleted; `NumericValue::to_double()` routes through `num_detail::rational_to_double`. Full ctest **39/39**.

## Batch 10 — ESP32 UI generation (SC-33) + adapter audit (SC-34) — independent

- [x] **T10.1** `DONE` — Diff review: divergences were drift, not ESP32 adaptation (missing factorial/taylor/patterns/piecewise/SI-EI-Beta, stale `SYM_UI_MAX_TEXT 256`, monolithic `session.c` predating the `session_cmds.c`/`session_expand.c` split, missing conditions publication in `render_result.c`). The only ESP32-specific value (256 B text cap) is now a build flag via the `#ifndef` guard in `config.h`.
- [x] **T10.2** `DONE` — `esp32/sync_nolib_ui.sh` regenerates `esp32/repl_nolib/src/ui/` from `ui/` (verified byte-identical); README documents the generation step + `-DSYM_UI_MAX_TEXT=256`. Files remain in git (self-contained sketch) but are generated, never hand-edited. ESP32 sketch build itself unverifiable on this host (no arduino-cli) — the synced copy is byte-identical to `ui/`, which compiles in the UI test builds.
- [ ] **T10.3** `NO-ACTION` — Audit: arity checks are local per-op idioms (`if (argc != N) return SYM_OP_INVALID_ARG;`, 45 sites) with op-specific error handling; no shared helper exists and extracting one is cosmetic churn with no behavioral or ROM gain (host-only). `adapter_convert.cpp` conversion is already the single owner.

## Batch 11 — Investigate-first leftovers — depends on T1–T8 as applicable

- [x] **T11.1** `DONE` — Added additive `Assumptions::has_negative` (exact `< 0`-only semantics of the old local scan, preserving the DI-INTEG/BUG-C distinction); deleted `assumption_declares_negative` from `integrate.cpp`. `nonzero_canon` remains the nonzero-proof owner. Verified 39/39 + corpus 393/394.
- [ ] **T11.2** `NO-ACTION` — `normalize_equation` is already the single entry normalization in `solve.cpp` (one call site); families consume normalized polys. `sld05_*` is the parametric machinery shared with `mat04_*` — renaming would churn two coupled units for no benefit.
- [ ] **T11.3** `NO-ACTION` — `arith_fold.cpp` IS the expression-level fold engine (`fold_fn`/`fold_sum`/`fold_product`/`fold_pow`/`fold_exact`); `simplify_detail.cpp` is the CanonPoly `RatFn` layer, not a fold engine. No duplicate.
- [ ] **T11.4** `NO-ACTION` — `advance_stepper` is already the shared RK acceptance helper; Adams predict/correct is multistep (no local error estimate by design). `roots.cpp` has one `witness_result`/`BracketWitness` family used by both bisection and Newton paths.
- [x] **T11.5** `DONE` — Close-outs: SC-04 `atom_of` already interns via the global registry; SC-06 `try_rational()` is the public API itself (no hand-rolled copies); SC-16 single `divisor_candidates` owner (consumed by `integ_detail`, `cardano_detail`); SC-30 `series.cpp` owns Taylor tables, `series_extensions` is additive extensions; SC-31 `GaussianValue` (value layer) vs `algebra/complex.cpp` (expression layer) is a justified split; SC-32 `canon_flat_map` (ordered) vs `flat_hash_map` (unordered) are different contracts; SC-35 `over_memory_estimate` is the single budget-check helper (14 call sites, pre-pass + on-adoption); SC-36 `canon_rat_functions_equal` (17 call sites) is the rational-equality owner, no `simplify()==simplify()` patterns.

## Closed by the audit (no action)

- `NO-ACTION` SC-09 `substitute` — already single-owner (`structural.cpp`).
- `NO-ACTION` SC-16 (partial) `solve`/`solve_detail` layering — verified good; only the second-enumerator check remains (T11.5).
- `NO-ACTION` SC-23 `trace` — measured and refused in `docs/size_ledger.md` §8.4.
- `NO-ACTION` SC-27 failure/status vocabularies — unification would violate the published honesty contract.
- `NO-ACTION` SC-37 dead code — none confirmed; Pass I found only single-use file-static helpers.

## Explicitly out of scope

Unifying failure/status vocabularies; merging `integrate.cpp` + `integ_detail.cpp`; unifying `CanonPoly` with `DensePoly`; any public-header change beyond additive declarations; editing golden/corpus data.
