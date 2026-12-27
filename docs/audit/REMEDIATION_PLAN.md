# Remediation Plan — Full Repository Audit

Order: correctness first (wrong answers), then crash/resource safety, then
stale pins. Every fix gets a regression test first (or in the same change),
the relevant suite is re-run, and the finding is updated in
`REMEDIATION_REPORT.md`. No public header is modified (all fixes are
internal/implementation or test-only). No golden is re-pinned without an
independent verification recorded in the report.

## Wave 1 — Wrong answers (library)

1. **F-03 simplify zero-numerator shortcut** (`src/algebra/simplify.cpp`)
   Gate the shortcut on a unit denominator or a closed expression; decline
   otherwise. Regression tests in `tests/algebra_simplify_rational_test.cpp`
   (or the consolidated algebra suite): `0*x^(-1)`, `0*(1/x)`, `0*x^(-2)`
   preserved; `0*2^(-1)`, `0/pi`, `0*x` still fold to `0`.
2. **F-06 sign oracle** (`src/inequalities/analysis.cpp`)
   Classify the base before the exponent-zero / integer-exponent shortcuts.
   Regression tests: `0^(-1)`, `0^0`, `0^(1/2)`, `0^1`, `x^0`, `0^(-2)`.
3. **F-07 `n_evaluate` complex zero `^0`** (`src/algebra/structural.cpp`)
   Treat complex/approximate zero bases like rational zero. Regression test
   in the structural test file. Then check (probe, do not assume) the four
   sibling `^0` sites; fix only confirmed misbehaviours.
4. **F-02 pretty-printer zero absorption** (`ui/src/render_pretty.c`)
   Gate absorption on no negative-power / infinity factor. Regression tests
   in `ui/tests/test_render_pretty.c`; corpus 414 and 439 should pass
   unmodified (their goldens are the contract).

## Wave 2 — Crash / resource safety

5. **F-05 deserializer depth** (`src/core/serialization.cpp`)
   Depth parameter on `parse_node`, `nullopt` above
   `stack_budget_max_depth()`. Regression test: 600-deep input returns
   `nullopt` (process survives), depth-20 still parses.
6. **F-04 Erfi serialization** (`src/core/serialization.cpp`)
   Append `FnKind::Erfi` to both tables. Regression test: round-trip every
   function kind with a factory, including `erfi`.
7. **F-12 `RationalInterval::pow` cap** (`src/core/interval.cpp`)
   Documented exponent cap returning `nullopt`. Regression test: large
   exponent returns `nullopt` promptly.
8. **F-13 `rebuild_node` depth reset** (`src/internal/node_build.cpp`)
   Reset `depth = 1` after `args.clear()`. Regression test if a
   near-ceiling construction is feasible in the test harness; otherwise
   unit-check via rebuild + push_operand behaviour.

## Wave 3 — Stale pins (verified re-pins only)

9. **F-01** banner pin 123 → 124 (test only).
10. **F-08** `intg(exp(x^2))` pins: selftest probe, `test_regressions_c45`,
    `test_universal_expr::pin_named_refusal_channel`, corpus 11 and 84 →
    verified `erfi` result. Record the differentiation verification in the
    report. (Choose a replacement refusal example for
    `pin_named_refusal_channel` only if a still-refused integral is
    available; otherwise retarget the pin at the `erfi` success and keep
    the named-refusal coverage in `test_regressions_c45`.)
11. **F-09** corpus 357 qualifier → `critical_root_not_verified`.
12. **F-10** corpus 441 and 443 (verified above); corpus 311 only after a
    numeric check of the obtained hessian at `(2,3)` against SymPy's
    `[[4968/2197, -2285/2197], [-2285/2197, -288/2197]]`.

## Wave 4 — Overflow hardening (only if reproduced)

13. **F-11** Run a clean `host-sanitize` build at HEAD and probe the five
    negation sites plus the `+1` site with `LLONG_MIN` / `LLONG_MAX`
    exponents. Guard only confirmed-reachable sites (following the existing
    `series.cpp:1074-1079` pattern); record unreproduced sites as
    `NOT REPRODUCED` / deferred defensive hardening, not as fixed bugs.

## Deferred / blockers (no speculative change)

- Stack-ceiling policy and flash capability tiering: owner decisions.
- `esp32/` line-by-line audit; embedded size gates; full mutation re-run:
  out of scope, recorded in `TEST_GAPS.md` G-8.
- Semantic-equivalence checking for corpus goldens (G-7): process
  improvement, not a code fix in this pass.

## Validation

- After each wave: rebuild `host-dev`, run the affected suites, then the
  full root ctest and the UI adapter ctest.
- Final: full root + UI adapter runs, a clean `host-sanitize` run if
  feasible within the session, `git diff` review for unrelated changes,
  and `FINAL_REVIEW.md`.
