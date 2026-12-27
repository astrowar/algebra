# Test Gaps — Full Repository Audit (Phase 1)

Baseline: root ctest 48/48 pass (HEAD `0587f932`); UI adapter 417/429 pass.
Gaps below are ordered by risk, not by coverage percentage. Prior coverage
claims (81.2% lines in `src/`, measured on `build-cov` at `32b52bad`) were
not re-measured in this pass; instrumented builds predated HEAD.

## G-1 — Serialization round-trip: only `sin` is exercised

`tests/core_serialization_test.cpp` round-trips a single function (`sin`).
This is exactly how F-04 (missing `Erfi`) shipped: the table drifted by one
entry with no test that enumerates `FnKind`. **Fix:** add a test that
round-trips every `FnKind` value that has a factory (or at minimum
`erf`, `erfi`, `zeta`, `zeta_deriv`, `lambert_w`, `si`, `ei`), plus a
deep-input refusal test for F-05.

## G-2 — Depth / resource boundaries are shallow

- `deserialize_expression` is tested only with shallow corruption cases;
  nothing approaches the 512 construction ceiling (F-05).
- `tests/core_stack_budget_test.cpp` covers the budget constant, not
  deserializer behaviour.
- `RationalInterval::pow` is tested only at exponents 0, 1, 3, -1 (F-12);
  no large-exponent refusal test exists.
- `rebuild_node` depth staleness (F-13) has no test at all.

## G-3 — Sign oracle: zero-base powers untested

`tests/inequalities_test.cpp:134-146` uses symbolic bases only. No test
covers `sign_of(0^k)` for `k < 0`, `k = 0`, or non-integer `k` (F-06).
Add a sign-matrix test for zero base × exponent sign, plus a transformation
test that an inequality with a `0^(-1)` factor is not silently inverted.

## G-4 — Zero-collapse contract is pinned only in the REPL corpus

The `0 * x^(-1)` guard exists in the adapter fold
(`has_unsafe_zero_factor`) and in REPL corpus 414/439, but the library
`tests/algebra_simplify_rational_test.cpp:484` pins only `0*x == 0`.
There is no library-level test that `simplify(0*x^(-1))` preserves the
form while `simplify(0*2^(-1))` and `simplify(0/pi)` fold to `0` (F-03).
The pretty-printer has no unit test for zero absorption with a negative
power factor (`ui/tests/test_render_pretty.c` covers the `-0` case only).

## G-5 — `n_evaluate` zero-base powers: rational case only

`tests/algebra_trig_structural_test.cpp:467` pins `0^0` for a rational
base. Complex-zero and approximate-zero bases are untested (F-07).
Sibling rational-only `^0` checks (`src/algebra/expand.cpp:345-352`,
`src/algebra/arith_fold.cpp:646-649`, `src/internal/power_rules.cpp:98-102`,
`src/solver/ode_exact.cpp:558-560`) have no comparative tests; verify
each before touching (see F-07 remediation note).

## G-6 — Overflow boundaries (`LLONG_MIN` / `LLONG_MAX`) untested

No test feeds an exponent of `LLONG_MIN` or `LLONG_MAX` into
`integrate`, `series`, `integ_detail`, `parity`, `poly_canon`, or
`diff_detail` (F-11). The one guarded site (`series.cpp:1074-1079`)
documents the hazard; the others have no pin. A UBSan run at HEAD is
required before classifying these as confirmed defects.

## G-7 — UI goldens are byte-exact and fragile to legitimate improvements

429 corpus entries compare byte-for-byte, so any correct improvement
(`erfi` antiderivative, cancelled derivative factors, Cardano instead of
`rootof`, hessian expansion ordering) fails a golden even though the output
is better (F-08, F-10). Mitigation is process, not code: every re-pin must
carry an independent verification recorded in `REMEDIATION_REPORT.md`.
A longer-term improvement (semantic equivalence check instead of byte
comparison for selected families) is recommended but not implemented here —
it would change the corpus contract.

## G-8 — Not executed in this pass

- Full clean sanitizer run at HEAD (`host-sanitize` preset, halt_on_error).
  Only a stale `build-asan-cov` (45/48, stale pins only) was available.
- `ui/build` (UI core, pure C99) baseline — directory did not exist in the
  checkout; only `ui/build-adapter` was measured.
- Embedded profile (`host-embed` / `wsl-embed`) size gates — out of scope
  for a correctness audit; no size numbers were re-measured.
- `esp32/` — censused only (duplicate sources by design).
- Mutation testing (`tools/mutation/`) — pre-existing untracked results
  were not re-run.

## G-9 — Coverage by entry point

REPL-driven coverage is the richest (429 corpus entries). Public-API
coverage is strong in `tests/` but several internal helpers
(`fold_exact` paths, `rebuild_node`) are reachable only through
higher-level operations, which is how F-13 survived. No entry-point
separated coverage profile (REPL vs API vs internal) was produced in this
pass; the prior `CODE_COVERAGE_BASELINE.md` is the reference for that
measurement.
