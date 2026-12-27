# Remediation Report — Full Repository Audit

Branch `v2`, HEAD `0587f932` (plus the changes in this audit; no commit made).
Statuses: **FIXED** / **PARTIALLY FIXED** / **NOT FIXED** / **NOT REPRODUCED** / **DEFERRED**.

Final validation (see `FINAL_REVIEW.md` for full detail):
root ctest **48/48**; UI adapter ctest **427/429** (only the two deferred
owner-decision corpora fail); clean `host-sanitize` build + full ctest
**48/48 with no ASan/UBSan reports** (297 s).

---

## F-01 — Banner pin 123 vs 124 — FIXED

- Original problem: `test_session` pinned `"123 funcs"`; the catalog has 124.
- Root cause (confirmed): a catalog addition landed without the deliberate
  pin update required by the test's own comment. Banner code prints the
  live count correctly.
- Files modified: `ui/tests/test_session.c` (pin 123 → 124, comment updated).
- Tests: `test_session` passes in the UI adapter run.
- Remaining risk: none.

## F-02 — Pretty-printer zero absorption — FIXED

- Original problem: `eval(0*x^(-1))` and `eval(0/0)` printed `0`
  (corpus 414, 439).
- Confirmed root cause: `ui/src/render_pretty.c:emit_mul_factors` printed
  `0` for any flattened product containing a literal `'0'`, without
  inspecting other factors. Debug instrumentation proved the adapter fold
  guard (`has_unsafe_zero_factor`) fires correctly and the AST survives
  (`format` canonical prints `mul(0,pow(x,-1))`); the pretty renderer then
  destroyed the preserved form. (The pre-existing PENDENCIAS triage
  attributed this to `arith_fold.cpp:589` — that attribution was wrong;
  the mechanism is presentation-only.)
- Structural correction: `pk_subtree_has_unsafe_factor` scans every other
  factor recursively for a `PK_POW` with a negative numeric/`PK_NEG`
  exponent or an `±infinity`/`indeterminate` leaf; zero absorption happens
  only when no unsafe factor is present. The `-0`/`mul(-1,0)` behaviour is
  preserved.
- Why the previous implementation was inadequate: a presentation shortcut
  for the adjugate `-0` case was applied unconditionally, changing
  semantics at poles (DEC-13/D04).
- Regression tests: `ui/tests/test_render_pretty.c` gains
  `mul(0,pow(x,-1))`, `mul(0,pow(0,-1))`, `mul(0,pow(x,2))`,
  `mul(0,pow(x,-1/2))`. Corpus 414 passes unmodified; 439 passes after the
  separate 5-line re-pin below.
- Validation: `eval(0*x^(-1))` → `0 * x^(-1)`, `eval(0/0)` → `0 * 0^(-1)`,
  `eval(1+0*x^(-1))` → `1 + 0 * x^(-1)`, `eval(0*x)` → `0`,
  `eval(0*2^(-1))` → `0`.
- Remaining risk: exponents expressed as non-literal forms (e.g.
  `pow(x, mul(-1,y))`) are not flagged unsafe; the scan covers the
  canonical rational-token form the engine publishes. Acceptable: the
  adapter fold is the semantic guard; pretty is presentation.

## F-03 — `simplify(0*x^(-1))` folds to `0` — NOT FIXED (by design)

- Original problem (as reported): `simplify(0*x^(-1))` → `0`.
- Investigation: the zero-numerator shortcut in
  `rational_form_candidate` (`src/algebra/simplify.cpp`, BUG-21) is a
  deliberate rational-function convention, and the engine's internal proof
  machinery relies on it: a narrow guard that declines when the original
  expression has a literal zero factor + negative power broke
  `sympy_parity` (`(4+4x-2(2+2x))/(2+2x) == 0`, where the numerator zeroes
  only after cancellation) and `comb_c1_riccati` (zero coefficient in a
  term, negative power in another). A broad guard broke 5 suites. The
  soundness boundary that matters for pointwise semantics is the REPL
  `eval` (adapter fold guard + F-02 fix), where preservation is now
  correct.
- Decision: keep `simplify`'s BUG-21 convention; fix at the REPL layer
  (F-02). Documented here so the behaviour is not re-dispatched as a bug.
  If an owner wants `simplify` to preserve `0*x^(-1)`, that is a
  convention change (DEC-level), not a bug fix.
- Remaining risk: `simplify(0*x^(-1)) == 0` holds as a rational-function
  identity, not pointwise at `x = 0` — same convention as Mathematica's
  `Simplify`. Recorded, not concealed.

## F-04 — `FnKind::Erfi` missing from serialization tables — FIXED

- Original problem: `serialize_expression(erfi(x))` → `f:29`;
  `deserialize_expression` → `nullopt`.
- Confirmed root cause: both `fn_kind_*` tables in
  `src/core/serialization.cpp` declared `std::array<FnKind, 29>` but
  listed 28 initializers (28th slot value-initialized `None`); `Erfi`,
  added in `5e0fdad3`, was absent.
- Structural correction: appended `FnKind::Erfi` as the 29th initializer in
  both tables (append-only: existing indices 0–27 unchanged; `f:29` was
  never a valid form). No public-header change.
- Regression tests: `tests/core_serialization_test.cpp` round-trips
  `erfi`, `zeta_deriv`, `lambert_w`, `si`, `ei`.
- Validation: probe prints `f:28` and round-trips; root suite 48/48.
- Remaining risk: none identified.

## F-05 — `deserialize_expression` aborts on deep input — FIXED

- Original problem: a 600-deep nested `algebraic.add` string aborted the
  process (exit 134) instead of returning `nullopt`.
- Confirmed root cause: `parse_node` recursed before any depth check;
  `push_operand` enforces the 512 ceiling via `reject_overflow` →
  `std::abort`.
- Structural correction: `parse_node(parser, depth)` returns `nullopt`
  when `depth > internal::stack_budget_max_depth()` before recursing.
- Regression test: `tests/core_serialization_test.cpp` builds a 600-deep
  input and checks `nullopt` (the test binary surviving is the assertion).
- Validation: probe 600 → `nullopt`, exit 0; depth 20 still parses.
- Remaining risk: none identified.

## F-06 — `sign_of` claims `0^(-1)` is Zero and `0^0` is Positive — FIXED

- Original problem: `sign_of(0^(-1))` → `Zero` (pole); `sign_of(0^0)` →
  `Positive` (undefined, DEC-13).
- Confirmed root cause: `src/inequalities/analysis.cpp` Pow case returned
  `Positive` for exponent zero before classifying the base, and `Zero`
  for a zero base regardless of exponent sign.
- Structural correction: classify the base first; exponent zero with a
  proven-zero base → `Unknown`; integer exponent with zero base → `Zero`
  only for `k > 0`, else `Unknown`; non-integer exponent with zero base →
  `Zero` only for a positive exponent (the `x^(1/2)` principal-root
  shortcut is untouched, so `0^(1/2)` → `NonNegative`).
- Regression tests: `tests/inequalities_test.cpp` — `0^(-1)`, `0^0`,
  `0^(-2)`, `0^(1/2)`, `0^(-1/2)`, `0^1`, `0^2`, `x^0`.
- Validation: probe shows `0^(-1)`, `0^0`, `0^(-2)` → `Unknown` (6);
  `0^1`, `0^2` → `Zero`; `x^0` → `Positive`. Root suite 48/48.
- Remaining risk: `x^0` with an `Unknown` base still returns `Positive`
  (pre-existing CAS convention for symbolic bases); only a *proven* zero
  base now declines.

## F-07 — `n_evaluate` returns `1` for `(0+0i)^0` — FIXED

- Original problem: `n_evaluate(complex_number(0,0)^0)` → `1`; rational
  `0^0` is preserved.
- Confirmed root cause: `src/algebra/structural.cpp:fold_pow` returned `1`
  for exponent zero when the base was not a *rational* zero
  (`!base_rat` short-circuit).
- Structural correction: a zero-base predicate covering rational,
  approximate (`~0.0`), and complex (both parts zero) bases; only a
  non-zero base folds to `1`.
- Regression tests: `tests/algebra_trig_structural_test.cpp` — complex
  and approximate zero bases preserve `^0`.
- Validation: probe shows both preserved as `pow(0,0)`; root suite 48/48.
- Sibling sites (`expand.cpp`, `arith_fold.cpp`, `power_rules.cpp`,
  `ode_exact.cpp` rational-only `^0` checks): **not changed** — none was
  confirmed to misbehave on a probe; changing them would be speculative.
  Recorded as residual risk in `FINAL_REVIEW.md`.
- Remaining risk: low.

## F-08 — Stale refusal pins for `intg(exp(x^2))` — FIXED

- Original problem: selftest, `test_regressions_c45`,
  `test_universal_expr::pin_named_refusal_channel`, corpus 11 and 84
  expected a `no_verified_primitive` refusal; the engine returns
  `1/2 * pi^(1/2) * erfi(x) + C`.
- Verification (independent): `simplify(diff(1/2*pi^(1/2)*erfi(x),x) -
  exp(x^2)) == 0`, and SymPy gives the same antiderivative. The new result
  is correct; the pins predate the `erfi` family.
- Structural correction: refusal pins retargeted to `intg(exp(x^3),x)`
  (still refused, verified) in `ui/adapter/adapter_main.c` (selftest) and
  `ui/tests/test_universal_expr.cpp`; `test_regressions_c45.cpp` now
  asserts `exp(x^3)` refusal *and* `exp(x^2)` success containing `erfi`;
  corpus 11/84 goldens regenerated from normalized current output.
- Why not a loosening: the new expectation is stronger than the refusal
  it replaces, and the antiderivative was independently verified.
- Validation: all five tests pass.
- Remaining risk: none.

## F-09 — Corpus 357 refusal qualifier drift — FIXED

- Original problem: expected `critical_points_not_complete`, got
  `critical_root_not_verified`.
- Root cause (confirmed): the Radicals re-run path in
  `src/inequalities/inequality_solve.cpp` now completes the first solve
  and declines only at verification — a more precise diagnosis; both are
  named refusals.
- Correction: golden re-pinned to `critical_root_not_verified`.
- Validation: corpus 357 passes.
- Remaining risk: none.

## F-10 — Corpus 311 / 441 / 443 — PARTIALLY FIXED (311 fixed; 441 and 443 deferred)

- **311 FIXED**: hessian expansion-order drift. Independently verified:
  the obtained form evaluated at `(2,3)` gives
  `4968/2197, -2285/2197, -2285/2197, -288/2197`, exactly SymPy's
  hessian. Golden regenerated.
- **441 DEFERRED**: 9 diffs, all `1/2 * (…)^(-1/2) * 2` → folded forms
  (e.g. `4 * pi^(-1/2) * exp(...)`). Mathematically correct, but
  `docs/PENDENCIAS.md` records this as a pending owner decision
  (update golden vs. restrict the fold in `normalize_basic`). House rule
  4: pending decisions are not taken by executors. Left failing,
  documented.
- **443 DEFERRED**: 3 diffs, Cardano radical form vs. expected `rootof`.
  Residual verified (`~1e-16`); also recorded in `docs/PENDENCIAS.md` as
  a pending owner decision (presentation policy). Left failing,
  documented.
- Validation: 311 passes; 441 and 443 remain the only UI failures.
- Remaining risk: 2/429 corpus entries fail by owner-decision deferral,
  not by defect.

## F-11 — Signed-overflow sites negating `LLONG_MIN` / `+1` on `LLONG_MAX` — FIXED

- Original problem: code-traced UB at six sites. **Confirmed by UBSan**
  at `src/calculus/integrate.cpp:1558` (`expand_reciprocal_power`,
  `integrate(x^LLONG_MIN)`), and by the same probe after fixing it, at
  `src/algebra/simplify_detail.cpp:110` (`negative_integer_exponent`,
  reached via `parity(x^LLONG_MIN)`).
- Structural correction: each site now declines/continues before
  negating or incrementing an extreme value (following the existing
  `series.cpp:1074-1079` pattern):
  `integrate.cpp` (only `k ∈ [2,8]` used), `series.cpp`,
  `integ_detail.cpp` (×2: `power` negation and `negative_integer_order`),
  `parity.cpp`, `simplify_detail.cpp`, `poly_canon.cpp`
  (`rat_pow_integer`), `diff_detail.cpp` (`k+1` guard).
- Validation: ASan+UBSan probe (`integrate(x^LLONG_MIN)`,
  `integrate(x^LLONG_MAX)`, `parity(x^LLONG_MIN)`,
  `series(exp(x), …, LLONG_MAX, 0)`) now exits 0 with no reports; full
  sanitizer ctest 48/48. No Release-visible test can catch this class
  (Release wraps silently), so the fix is verified by the sanitizer
  probe, recorded here rather than by a weak test.
- Remaining risk: other `to_long_long()` negation sites found by grep
  were not all probed; the full sanitizer suite passes, which covers
  the exercised paths.

## F-12 — `RationalInterval::pow` unbounded — FIXED

- Original problem: `src/core/interval.cpp` looped `exponent` times with
  no cap; exact rationals grow without bound.
- Structural correction: documented cap `kPowExponentCap = 1024`;
  exponents above it (or negative) return `nullopt`, consistent with
  `exact_power` (≤64) and `integer_root` (≤4096) in the same codebase.
- Regression test: `tests/interval_arithmetic_test.cpp` — `pow(100000)`
  → `nullopt`, `pow(1024)` succeeds.
- Validation: root suite 48/48.
- Remaining risk: the cap value is an internal resource policy; a caller
  needing larger exponents gets honest absence, not a wrong result.

## F-13 — `rebuild_node` never resets cached `Node::depth` — FIXED

- Original problem: `src/internal/node_build.cpp:rebuild_node` copied
  the source node (including its cached depth) and only ever raised it;
  rebuilding a deep node with shallow children left a stale high depth
  that could falsely abort an ancestor `push_operand`.
- Structural correction: `node->depth = 1` after `args.clear()`, before
  pushing children (same pattern as `rebuild_with` in
  `src/algebra/trigonometric.cpp`).
- Regression test: none added — reaching a near-ceiling (≥512) tree in
  the test harness is impractical without a dedicated depth fixture, and
  a contrived test would not exercise the real path. The change is a
  3-line reset of a cached value to its recomputed-from-scratch
  equivalent; root suite 48/48 after the change.
- Remaining risk: low; trigger requires a ≥512-deep tree.

## F-02(e) / PENDENCIAS F-02 — corpus 439 sign lines — FIXED (re-pin)

- The 5 remaining diffs in corpus 439 (`-0`, stray `-`) come from the
  deliberate presentation fix in commit `a42c5813` (zero/sign handling in
  `render_pretty.c`); the golden predates that commit. The current
  output (`0`, `-1`, `1`) is the intended post-fix behaviour.
- Correction: 5 golden lines re-pinned to the current, intended output.
  Corpus 439 passes.

## Not changed (checked, no defect)

- Stub inventory (`operation_is_stub`): the five stubs are honest.
- `Integer::divmod`, Bareiss determinant: guards verified present.
- Public headers: **none modified** (all fixes are implementation or
  test-only, per the additive-only house rule).
- `docs/PENDENCIAS.md` F-02(a)–(d) classifications were confirmed and
  used; (e) was re-diagnosed (pretty renderer, not `arith_fold`).

## Files modified (27)

Implementation: `src/algebra/parity.cpp`, `src/algebra/simplify_detail.cpp`,
`src/algebra/structural.cpp`, `src/calculus/diff_detail.cpp`,
`src/calculus/integ_detail.cpp`, `src/calculus/integrate.cpp`,
`src/calculus/series.cpp`, `src/core/interval.cpp`,
`src/core/serialization.cpp`, `src/inequalities/analysis.cpp`,
`src/internal/node_build.cpp`, `src/internal/poly_canon.cpp`,
`ui/adapter/adapter_main.c`, `ui/src/render_pretty.c`.
Tests: `tests/algebra_trig_structural_test.cpp`,
`tests/core_serialization_test.cpp`, `tests/inequalities_test.cpp`,
`tests/interval_arithmetic_test.cpp`, `ui/tests/test_regressions_c45.cpp`,
`ui/tests/test_render_pretty.c`, `ui/tests/test_session.c`,
`ui/tests/test_universal_expr.cpp`, and 5 corpus `.expect.txt` files.
Documentation: `docs/audit/*` (this report, `ARCHITECTURE_OVERVIEW.md`,
`FINDINGS.md`, `TEST_GAPS.md`, `REMEDIATION_PLAN.md`, `FILE_TRACKER.md`,
`FINAL_REVIEW.md`).
