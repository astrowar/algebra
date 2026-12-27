# File Tracker — Full Repository Audit (branch `v2`, HEAD `0587f932`)

This tracker is the continuous record required by the user instruction.
It distinguishes pre-existing user changes from changes made by this audit.
Status values: `not inspected` / `inspected` / `audited` / `modified` / `tested` / `pending`.

## Initial state (before any modification by this audit)

- `git status --short` at start (2026-12-27 session):
  - `?? coverage-asan/` (untracked, pre-existing — **not touched**)
  - `?? tools/mutation/repl_results_adapter_ops.json` (untracked, pre-existing — **not touched**)
  - `?? tools/mutation/repl_results_catalog.json` (untracked, pre-existing — **not touched**)
  - No tracked file was modified by the user. Working tree was clean apart from the three untracked items above.
- Branch: `v2`. HEAD: `0587f932 fix(test): KF-1 re-pin de tamanhos crus (641/589/589/628) + amostra Erfi no shc024`.
- Pre-existing build directories (`build/`, `build-asan/`, `build-embed/`, `ui/build-adapter/`, …) were used read-only / rebuilt only via their own CMake presets; no generated file was edited by hand.

## Files created by this audit (Phase 1, documentation before code changes)

| Path | Role | Status | Summary / reason |
|---|---|---|---|
| `docs/audit/ARCHITECTURE_OVERVIEW.md` | Architecture map, build/test baseline | created | Phase 1 deliverable |
| `docs/audit/FINDINGS.md` | Findings with severity and evidence | created, pending agent confirmations | Phase 1 deliverable |
| `docs/audit/TEST_GAPS.md` | Test coverage / gaps | created | Phase 1 deliverable |
| `docs/audit/REMEDIATION_PLAN.md` | Ordered remediation plan | created | Phase 1 deliverable |
| `docs/audit/FILE_TRACKER.md` | This tracker | created, updated continuously | User restriction 2 |
| `docs/audit/REMEDIATION_REPORT.md` | Per-finding remediation record | pending (Phase 2) | Required deliverable |
| `docs/audit/FINAL_REVIEW.md` | Final review | pending (Phase 3) | Required deliverable |

## Files inspected / audited (batch-wise, selective reads)

| Path | Role | Status | Conclusion |
|---|---|---|---|
| `CMakeLists.txt`, `CMakePresets.json` | Root build, presets (`host-dev`, `host-sanitize`, embeds) | inspected | Baseline build/test commands established |
| `README.md` (head/sections) | Architecture, known limitations, version 0.6.0 | inspected | Root suite claimed 41/41 at old HEAD; measured now 48/48 |
| `agents.txt` | House rules: absence over guess, additive-only public headers, goldens never loosened, pending decisions not taken | inspected | Binding constraints for remediation choices |
| `src/engine/status.cpp` | `declared_operations()` / `operation_is_stub()` | inspected | 5 stubs remain: `ExpToTrig`, `FunctionExpand`, `ComplexExpand`, `LimitMultivariate`, `IntegrateOverRegion` (no public API) — honest |
| `src/core/expression.cpp` (operators, `mul`/`pow` factories) | Expression construction | inspected | Factories build plain nodes, no folding — folding lives in simplify/adapter |
| `src/internal/node_build.cpp` | Depth-ceiling guard on node construction | inspected | AST depth bounded via `stack_budget_max_depth()` (512) |
| `src/algebra/arith_fold.cpp` (`fold_product`, `fold_pow`) | Exact arithmetic fold | inspected | Zero absorption in `fold_product` checks only extended factors, not negative powers (pending verification vs. `rules.cpp` DEC-13) |
| `src/core/format.cpp` | Canonical formatting | inspected | Extended kinds print as `+infinity` / `-infinity` / `indeterminate` |
| `ui/adapter/adapter_expr_ops.cpp` (`fold_numeric_subtrees`) | REPL `eval` fold | inspected + temporarily instrumented then **reverted byte-identical** (`git status` clean for the file) | Guard `has_unsafe_zero_factor` fires correctly for `Pow(x,-1)`; collapse is downstream in pretty rendering |
| `ui/adapter/adapter_convert.cpp` (`normalize_basic`, `convert`) | Text → Expression | inspected | `a * b`, `a / b`, `a ^ b` are plain library operators |
| `ui/adapter/adapter_ops.cpp` (`op_eval`) | `eval` entry | inspected | Applies only `fold_numeric_subtrees` |
| `ui/src/render_pretty.c` (`emit_mul_factors`) | Canonical → infix presentation | **audited — defect confirmed** | Zero factor absorbs product unconditionally (line ~738), ignoring negative-power / infinity factors; root cause of corpus 414 and 439 failures |
| `ui/src/parser.c` (`catalog_fns`) | Closed REPL catalog | inspected | Catalog count is now 124; `test_session` pins 123 (stale pin) |
| `ui/src/session_cmds.c` (`sm_banner`) | Banner | inspected | Banner prints live `sm_catalog_fn_count()` — code correct, pin stale |
| `ui/adapter/adapter_main.c` (`run_selftest`, `run_c_mode`) | Selftest / `-c` mode | inspected | Selftest probes `intg(exp(x^2),x)` expecting a refusal — superseded by verified `erfi` antiderivative |
| `ui/tests/test_session.c` (banner pin), `ui/tests/test_universal_expr.cpp` (`pin_named_refusal_channel`), `ui/tests/test_regressions_c45.cpp` (`exp(x^2)` pins) | UI tests pinning refusal | inspected | Pins assume `exp(x^2)` has no primitive; engine now returns `erfi` (verified by differentiation) |
| `ui/tests/repl_corpus/11_*, 84_*, 357_*, 414_*, 439_*, 441_*, 443_*, 311_*` | Corpus goldens | inspected (expect/in) | 11/84: stale refusal; 414/439: real presentation bug; 357: qualifier drift; 311: formatting drift; 441/443: pending classification |
| `tests/` (106 test files, listing + spot checks) | Root test suite | inspected (listing + baseline run) | 48/48 ctest pass at baseline |
| `ui/build-adapter` ctest (429 tests) | UI adapter suite | **tested (baseline)** | 417 pass, 12 fail (pre-existing) |
| `docs/size_ledger.md`, `AUDIT_COVERAGE_MATRIX.md`, `CODE_COVERAGE_BASELINE.md` | Prior audits / coverage claims | inspected (head only) | Prior coverage 81.2% lines in `src/`; not re-measured in this audit except sanitizer subset if run |

## Files modified by this audit (Phase 2 — after Phase-1 docs)

| Path | Role | Status | Reason |
|---|---|---|---|
| `ui/src/render_pretty.c` | Canonical → infix presentation | modified, tested | F-02: gate zero absorption on unsafe (pole/infinity) factors |
| `src/core/serialization.cpp` | Structural serialization | modified, tested | F-04: append `FnKind::Erfi`; F-05: depth budget → `nullopt` |
| `src/inequalities/analysis.cpp` | Sign oracle | modified, tested | F-06: classify base before exponent shortcuts |
| `src/algebra/structural.cpp` | `n_evaluate` | modified, tested | F-07: zero-base check for rational/approximate/complex |
| `src/core/interval.cpp` | `RationalInterval::pow` | modified, tested | F-12: exponent cap 1024 |
| `src/internal/node_build.cpp` | `rebuild_node` | modified, tested (suite) | F-13: reset cached depth |
| `src/calculus/integrate.cpp`, `src/calculus/series.cpp`, `src/calculus/integ_detail.cpp` (×2), `src/algebra/parity.cpp`, `src/algebra/simplify_detail.cpp`, `src/internal/poly_canon.cpp`, `src/calculus/diff_detail.cpp` | Overflow sites | modified, tested (sanitizer) | F-11: guard `LLONG_MIN` negation / `LLONG_MAX` increment |
| `ui/adapter/adapter_main.c` | `--selftest` probe | modified, tested | F-08: refusal probe `exp(x^2)` → `exp(x^3)` |
| `ui/tests/test_session.c`, `ui/tests/test_regressions_c45.cpp`, `ui/tests/test_universal_expr.cpp`, `ui/tests/test_render_pretty.c` | UI tests | modified, tested | F-01, F-08, F-02 regression pins |
| `tests/core_serialization_test.cpp`, `tests/inequalities_test.cpp`, `tests/algebra_trig_structural_test.cpp`, `tests/interval_arithmetic_test.cpp` | Root tests | modified, tested | Regression tests for F-04…F-07, F-12 |
| `ui/tests/repl_corpus/{11,84,357,311,439}.expect.txt` | Corpus goldens | modified, tested | Verified re-pins only (F-08, F-09, F-10/311, F-02(e)); 441/443 left failing by owner-decision deferral |
| `docs/audit/REMEDIATION_REPORT.md`, `docs/audit/FINAL_REVIEW.md` | Phase 2/3 docs | created | Required deliverables |

## Checkpoint log

- 2026-12-27 (session start): baseline root 48/48, UI adapter 417/429, catalog count measured 124, `erfi` antiderivative verified by `simplify(diff(...) - exp(x^2)) == 0` and SymPy. Zero-collapse root cause traced to `ui/src/render_pretty.c:emit_mul_factors`; temporary debug instrumentation in `ui/adapter/adapter_expr_ops.cpp` reverted, file clean.
- Concurrency: user restriction applied — at most 3 agents total (including this one). Four subagents were spawned before the restriction arrived; the sanitizer-baseline agent was stopped. The remaining investigators are read-only.

## Final summary (to complete at end)

- Inspected: see table above (batch-wise, not a full 147k-LOC line-by-line read; census + targeted deep reads as documented).
- Created: `docs/audit/ARCHITECTURE_OVERVIEW.md`, `FINDINGS.md`, `TEST_GAPS.md`, `REMEDIATION_PLAN.md`, `FILE_TRACKER.md`, `REMEDIATION_REPORT.md`, `FINAL_REVIEW.md`.
- Modified: 27 files (14 implementation, 9 test, 5 corpus goldens, plus docs) — full list in the table above. No public header modified. No pre-existing user file overwritten (initial tree was clean apart from 3 untracked items, untouched).
- Pending / not executed: corpus 441 and 443 (owner decisions); embedded profile size gates; `ui/build` (pure C99) baseline; `esp32/` line-by-line; `clang-tidy` pass. See `FINAL_REVIEW.md`.
