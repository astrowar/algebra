# Findings — Full Repository Audit (Phase 1)

Baseline: HEAD `0587f932`, branch `v2`. Root ctest 48/48, UI adapter ctest
417/429 (12 failures, pre-existing). Every finding below was reproduced or
code-traced with a probe against the prebuilt `build/` / `ui/build-adapter/`
binaries before being written down. Severity: **HIGH** = wrong answer,
crash/abort, or unsafe publication; **MEDIUM** = wrong answer in a narrower
path or resource/UB risk; **LOW** = stale pin / documentation drift.

House-rule constraints applied throughout: absence over guess; additive-only
public headers; goldens are never loosened — a golden is only re-pinned when
the new output is independently verified as correct (differentiation,
substitution, or a second implementation such as SymPy); pending owner
decisions are not taken.

---

## F-01 — MEDIUM — REPL banner / catalog pin is stale (123 vs 124)

- Evidence: `ui/src/parser.c` `catalog_fns[]` has 124 entries;
  `sm_banner` (`ui/src/session_cmds.c:459`) prints the live
  `sm_catalog_fn_count()`. `ui/tests/test_session.c:399` pins `"123 funcs"`
  and fails. The test's own comment says any catalog addition must update the
  pin deliberately.
- Root cause: a catalog addition landed without the deliberate pin update.
  Code is correct; the pin is stale.
- Remediation: update the pin to 124 (test-only change), no production code.

## F-02 — HIGH — Pretty-printer absorbs a zero factor unconditionally

- Evidence (reproduced): `./ui/build-adapter/smu_adapter -c 'eval(0*x^(-1))'`
  prints `0`; corpus `414_eval_colapso_guardas` expects `0 * x^(-1)`, and
  `439_op_especiais` expects `eval(0 / 0)` → `0 * 0^(-1)` (got `0`).
  Affected forms also include `0*(1/x)`, `0*x^(-2)`, `0*(x+1)^(-1)`,
  `0*(x^(-1)+1)`, `1+0*x^(-1)` (prints `1 + 0`).
- Root cause: `ui/src/render_pretty.c:734-743` (`emit_mul_factors`) — any
  flattened factor whose span is the single character `'0'` prints `0` and
  returns, without inspecting other factors. The adapter fold guard that
  protects the AST (`has_unsafe_zero_factor` in
  `ui/adapter/adapter_expr_ops.cpp:175-185`, recursive on `Pow` with negative
  rational exponent and on `Extended` factors) works correctly — debug
  instrumentation proved it fires — but the pretty renderer then destroys
  the preserved form. `format` canonical mode prints `mul(0,pow(x,-1))`,
  confirming the AST survives.
- Why previous behaviour was inadequate: the zero-absorption shortcut was
  added to avoid `-0` in e.g. adjugate output, but as an unconditional
  presentation rule it changes semantics: at `x = 0` the factor is a pole,
  so `0 * x^(-1)` is not `0` (DEC-13/D04 guard in the adapter).
- Remediation: gate zero-absorption in `emit_mul_factors` — absorb only when
  no other (recursively scanned) factor contains a `PK_POW` with a negative
  numeric exponent or an infinity/indeterminate token. Keep the `-0` fix.
  No public-header change.

## F-03 — HIGH — `simplify` folds `0 * x^(-1)` to `0` (library)

- Evidence (probe against `build/libsymmath.a`):
  `simplify(0 * x^(-1))` → `0`; `simplify(0 * 2^(-1))` → `0` (correct,
  closed); `simplify(0/pi)` → `0` (correct). `expand(0*x^(-1))` preserves
  the form.
- Root cause: `src/algebra/simplify.cpp:148-151`
  (`rational_form_candidate`) returns `number(0)` whenever the numerator
  value is zero, unconditionally on the denominator. The canonical
  rational-form builder only declines for a literal-zero denominator or a
  zero-literal base (`src/internal/poly_canon.cpp:1423,1645`), so symbolic
  denominators such as `x^(-1)` slip through.
- Note: `src/algebra/arith_fold.cpp:586-589` (`fold_product`) has the same
  shape but additionally guards extended factors; it is a latent hole for
  internal `fold_exact` callers, not reachable via `eval`. Triaged before
  as F-02(e) in `docs/PENDENCIAS.md` — re-confirmed here.
- Remediation: in `rational_form_candidate`, take the zero-numerator
  shortcut only when the denominator is unit or the expression is closed
  (no free symbol / function atom); otherwise decline to the normal
  denominator rendering (absence over guess). Preserve `0 * 2^(-1)` and
  `0/pi` behaviour. No public-header change.

## F-04 — MEDIUM — `FnKind::Erfi` is missing from the serialization tables

- Evidence (probe): `serialize_expression(erfi(x))` → `functional.fn f:29
  (...)`; `deserialize_expression` of that text → `nullopt`. `erf(x)`
  round-trips correctly (`f:14`).
- Root cause: both `fn_kind_index` and `fn_kind_from_index`
  (`src/core/serialization.cpp:20-51`) declare `std::array<FnKind, 29>`
  but list only 28 initializers; the 29th element is a value-initialized
  `FnKind::None`, and `Erfi` (added in `5e0fdad3`, after the last touch of
  this file) is absent. `fn_kind_index(Erfi)` therefore returns
  `all.size()` (29), which `fn_kind_from_index` rejects.
- Remediation: append `FnKind::Erfi` as the 29th initializer in both tables
  (append-only: all existing indices stay stable, `f:29` was never a valid
  serialized form). Add a round-trip regression test for `erfi`.

## F-05 — HIGH — `deserialize_expression` aborts on deep input instead of refusing

- Evidence (probe): a nested `algebraic.add (...)` string 600 levels deep
  aborts the process (`std::abort`, exit 134); 20 levels parses fine.
- Root cause: `parse_node` (`src/core/serialization.cpp:233`) recurses on
  children before calling `push_operand`, and `push_operand` enforces the
  512 depth ceiling by calling `reject_overflow` → `trap` → `std::abort`.
  The deserializer has no depth budget of its own, so hostile or corrupted
  input crashes the host instead of returning `nullopt` (the function's
  documented failure channel).
- Remediation: add a `depth` parameter to `parse_node`; return `nullopt`
  when depth exceeds `internal::stack_budget_max_depth()` before recursing.
  No public-header change. Regression test: 600-deep input returns `nullopt`
  without aborting; a depth-20 input still round-trips.

## F-06 — MEDIUM — `sign_of` claims `0^(-1)` is Zero and `0^0` is Positive

- Evidence (probe, enum `Negative=0, NonPositive=1, Zero=2, NonNegative=3,
  Positive=4, NonZero=5, Unknown=6`):
  `sign_of(0^(-1))` → `Zero` (a pole, not zero); `sign_of(0^0)` → `Positive`
  (undefined, DEC-13); `sign_of(0^1)`, `sign_of(0^2)` → `Zero` (correct);
  `sign_of(x^0)` → `Positive` (correct).
- Root cause: `src/inequalities/analysis.cpp` Pow case — `exponent->is_zero()`
  returns `Positive` before classifying the base (the comment admits the
  zero-base case is undefined), and the integer-exponent branch returns
  `Zero` for a zero base regardless of exponent sign (`k < 0` should be a
  pole / `Unknown`, `k = 0` undefined).
- Impact: `sign_of` feeds transformation sign flips in
  `src/inequalities/transformations.cpp` — a wrong sign there can invert an
  inequality silently.
- Remediation: classify the base first; for a zero base return `Zero` only
  for positive integer exponents, `Unknown` for `k <= 0` and for non-integer
  exponents (the `x^0` non-negative-exponent branch keeps `Positive` for a
  non-zero base). Regression tests for `0^(-1)`, `0^0`, `0^1`, `x^0`.

## F-07 — MEDIUM — `n_evaluate` returns `1` for `(0+0i)^0`

- Evidence (probe): `n_evaluate(complex_number(0,0)^0)` → `1`, while
  `n_evaluate(0^0)` → `pow(0,0)` (preserved, per policy).
- Root cause: `src/algebra/structural.cpp:645-649` (`fold_pow`) returns `1`
  for exponent zero when the base is not a rational zero — `!base_rat`
  short-circuits before checking whether the base is a zero complex or an
  approximate `0.0`.
- Remediation: treat a complex zero (and approximate zero) base like the
  rational zero case: preserve `0^0` (return the power node / `nullopt` per
  the existing policy path). Audit the sibling rational-only `^0` checks
  listed in `TEST_GAPS.md` (`expand.cpp`, `arith_fold.cpp`,
  `power_rules.cpp`, `ode_exact.cpp`) and fix only those confirmed to
  misbehave; do not churn unproven sites.

## F-08 — MEDIUM — Stale refusal pins for `intg(exp(x^2))` (now `erfi`)

- Evidence: `test_session` selftest, `test_regressions_c45`,
  `test_universal_expr::pin_named_refusal_channel`, corpus `11` and `84`
  all expect a `no_verified_primitive` refusal for `intg(exp(x^2),x)`;
  the engine now returns `1/2 * pi^(1/2) * erfi(x) + C`.
- Verification: `diff(1/2*pi^(1/2)*erfi(x), x)` simplifies to `exp(x^2)`
  (`simplify(diff(...) - exp(x^2)) == 0`), and SymPy independently gives
  the same antiderivative. The new result is correct; the pins predate the
  `erfi` integration family (commit `0587f932` even adds an Erfi sample).
- Remediation: update these pins/goldens to the verified `erfi` result
  (documented re-pin, not loosening: the new expectation is stronger than
  the refusal it replaces). `smoke_adapter`'s selftest probe is fixed the
  same way.

## F-09 — LOW — Corpus 357: refusal qualifier drift (both refusals)

- Evidence: corpus `357_storm_cubica_root_recusa` expects
  `critical_points_not_complete`; the engine now returns
  `critical_root_not_verified` for `solve(x^3-2*x-2>0,x)`.
- Root cause: the Radicals re-run path in
  `src/inequalities/inequality_solve.cpp:300-321` now completes the first
  solve and only the verification step declines — a more precise diagnosis
  than the older, coarser qualifier. Both are named refusals (absence over
  guess preserved).
- Remediation: re-pin the golden to the more precise qualifier, after
  confirming the cubic's critical points are indeed unverified (no verified
  complete set is published).

## F-10 — LOW — Corpus 311 / 441 / 443: formatting drift, mathematically equivalent outputs

- `311` (hessian of `x*y*(x^2-y^2)/(x^2+y^2)`): expected and obtained forms
  differ in expansion ordering; both are `reported_unverified` second
  derivatives. **Not yet independently verified** — re-pin only after a
  numeric check of the obtained form at a sample point (SymPy hessian at
  `(2,3)` is `[[4968/2197, -2285/2197], [-2285/2197, -288/2197]]`).
- `441`: `diff(sqrt(2*x), x)` — expected unsimplified
  `1/2 * (2*x)^(-1/2) * 2`, obtained `(2*x)^(-1/2)` (the two are equal:
  `(1/2)*2 = 1`). Verified algebraically.
- `443`: `solve(x^3-x-1==0,x)` — expected `rootof`, obtained Cardano
  radical form; verified: residual of the radical form is `~1e-16`.
- Remediation: re-pin only after the 311 numeric check; 441 and 443 may be
  re-pinned now with the verification recorded above.

## F-11 — MEDIUM (unverified reachability) — Signed-overflow sites negating `LLONG_MIN` / `+1` on `LLONG_MAX`

- Reported by code trace (not yet reproduced under UBSan): 
  `src/calculus/integrate.cpp:1558`, `src/calculus/series.cpp:578`,
  `src/calculus/integ_detail.cpp:1865`, `src/algebra/parity.cpp:44`,
  `src/internal/poly_canon.cpp:94` negate `to_long_long()` values that
  `fits_long_long()` admits down to `LLONG_MIN`; `src/calculus/diff_detail.cpp:441`
  increments a value that may be `LLONG_MAX`. `src/calculus/series.cpp:1074-1079`
  already guards the analogous case, showing the pattern is known locally
  but not applied at sibling sites. No `-fwrapv` in presets.
- Status: **pending UBSan reproduction**. Remediation only at sites
  confirmed reachable with an overflowing input; otherwise record as
  defensive hardening with a guard, not a behaviour change.

## F-12 — MEDIUM — `RationalInterval::pow` is unbounded

- Evidence (code trace): `src/core/interval.cpp:95-103` loops
  `for (step = 0; step < exponent; ++step) accumulator.mul(*this)` with no
  cap, unlike `exact_power` (≤64) and `integer_root` (≤4096). A large
  exponent grows exact rationals without bound. Root tests only exercise
  exponents 0, 1, 3, -1.
- Remediation: add a documented exponent cap returning `nullopt` above it
  (consistent with the file's refusal style), plus a regression test that a
  large exponent returns `nullopt` promptly. The cap value is an internal
  resource policy, not a public-contract change.

## F-13 — LOW — `rebuild_node` never resets the cached `Node::depth`

- Evidence (code trace): `src/internal/node_build.cpp:97-104` copies the
  source node (including its cached depth), clears `args`, and
  `push_operand` only ever raises `depth`. A deep node rebuilt with shallow
  children keeps a stale high depth, so an ancestor `push_operand` can
  falsely abort with `reject_overflow`. Contrast
  `src/algebra/trigonometric.cpp:38-43`, which resets `depth = 1`.
  Introduced in `c5504dac`. Trigger requires a near-ceiling (≥512) tree.
- Remediation: reset `node->depth = 1` after `args.clear()` in
  `rebuild_node` (before pushing children, which raise it again).

## Not findings (checked, no defect)

- `src/algebra/arith_fold.cpp:589` zero absorption in `fold_product` —
  already triaged as F-02(e) in `docs/PENDENCIAS.md`; re-confirmed as the
  latent hole behind F-03, but not a new finding.
- `Integer::divmod` (Knuth-D), Bareiss determinant: zero-divisor and
  precondition guards verified present.
- Stub inventory: the five `operation_is_stub` entries are honest
  (measured, with a control leg). No stub claims support it lacks.
- Root suite 48/48 at HEAD; `build-asan-cov` 45/48 with only stale
  KF-1/shc024 pins (build predates HEAD's re-pin) and no sanitizer reports.

## Blockers / deferred by design

- Stack-ceiling policy (reduce deep cases vs. enlarge stack vs. iterativize
  destruction) and flash capability tiering are owner decisions — not taken.
- `esp32/` duplicates were censused only; a line-by-line esp32 audit is out
  of scope for this pass (see `TEST_GAPS.md`).

## Status update (after remediation)

- F-01, F-02, F-04, F-05, F-06, F-07, F-08, F-09, F-11, F-12, F-13: **FIXED**
  (see `REMEDIATION_REPORT.md`).
- F-03: **reclassified — by design** (`simplify` BUG-21 rational-function
  convention; the REPL `eval` boundary is fixed by F-02). A guarded fix
  attempt broke 5 root suites and was reverted; see `REMEDIATION_REPORT.md`.
- F-10: **311 FIXED** (verified numerically); **441 and 443 DEFERRED**
  (pending owner decisions in `docs/PENDENCIAS.md`).
- F-02(e) / corpus 439: fixed by the F-02 code fix plus a 5-line re-pin
  recording the deliberate `a42c5813` presentation change.
