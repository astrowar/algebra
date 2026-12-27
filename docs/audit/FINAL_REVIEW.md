# Final Review — Full Repository Audit

Branch `v2`, starting HEAD `0587f932`. No commit was made; all changes are
in the working tree and listed in `docs/audit/FILE_TRACKER.md` and
`docs/audit/REMEDIATION_REPORT.md`. Pre-existing untracked items
(`coverage-asan/`, `tools/mutation/*.json`) were never touched.

## Summary

The audit inspected the repository census-wide (CMake, presets, all
module directories, test layout, git history) and deep-read the paths
behind every finding. Baseline: root ctest **48/48**, UI adapter ctest
**417/429**. Final: root ctest **48/48**, UI adapter ctest **427/429**,
clean `host-sanitize` build + full ctest **48/48 with no ASan/UBSan
reports**.

## Problems identified

13 findings (F-01…F-13). By severity: 2 HIGH (pretty-printer zero
absorption; deserializer abort), 7 MEDIUM (Erfi serialization, sign
oracle, `n_evaluate` complex `^0`, overflow sites, interval `pow`,
`rebuild_node` depth, stale `erfi` pins), 4 LOW (banner pin, qualifier
drift, corpus formatting drift, `simplify` zero convention reclassified
as by-design).

## Problems corrected

- **F-02 (HIGH)**: pretty-printer no longer absorbs a zero factor when
  another factor is a pole/infinity; `eval(0*x^(-1))` and `eval(0/0)`
  now preserve their forms (corpus 414, 439).
- **F-04/F-05 (MEDIUM/HIGH)**: `FnKind::Erfi` serializes and
  round-trips; `deserialize_expression` returns `nullopt` above the
  depth ceiling instead of aborting.
- **F-06/F-07 (MEDIUM)**: `sign_of` no longer claims `0^(-1)` is zero
  or `0^0` is positive; `n_evaluate` preserves `(0+0i)^0`.
- **F-11 (MEDIUM)**: eight `LLONG_MIN`/`LLONG_MAX` overflow sites
  guarded, confirmed by ASan+UBSan probe and full sanitizer suite.
- **F-12/F-13 (MEDIUM/LOW)**: `RationalInterval::pow` capped at 1024;
  `rebuild_node` resets the cached depth.
- **F-01/F-08/F-09/F-10 (311)**: stale pins and goldens re-pinned only
  after independent verification (differentiation, SymPy hessian at
  `(2,3)`, residual computation, or the deliberate `a42c5813` commit).

## Problems remaining

- **F-10 (441, 443) — DEFERRED**: pending owner decisions recorded in
  `docs/PENDENCIAS.md` (diff presentation fold; `rootof` vs Cardano
  presentation). House rule 4 prohibits taking them. These are the only
  2 failing UI tests.
- **F-03**: `simplify(0*x^(-1)) == 0` is a deliberate BUG-21
  rational-function convention, kept by design after a guarded fix
  proved to break five suites. The pointwise soundness boundary is the
  REPL `eval`, which is now correct.
- **F-11 residual**: some `to_long_long()` sites found by grep were not
  individually probed; the full sanitizer suite passes.
- **F-07 residual**: sibling rational-only `^0` checks in
  `expand.cpp`, `arith_fold.cpp`, `power_rules.cpp`, `ode_exact.cpp`
  were not confirmed misbehaving and were left unchanged.

## Architectural improvements

No redesign was attempted (per the decision rules: simplest root-cause
fix, existing architecture preserved). The only structural corrections
are: a depth budget in the deserializer (matching the construction-time
ceiling), a recursive unsafe-factor scan in the pretty-printer (matching
the adapter fold guard), append-only serialization table growth, and a
cached-depth reset in `rebuild_node`. No public header was modified.

## Security findings

There is no network, authentication, or session-token surface in this
repository — it is an offline computer-algebra system and a C99 REPL.
The security-relevant findings were robustness issues: the deserializer
abort (F-05, now a named refusal), the unbounded `RationalInterval::pow`
loop (F-12, now capped), and signed-overflow UB (F-11, now guarded).
No secrets, credentials, or unsafe external integrations exist in the
tree.

## Tests executed and results

| Suite | Baseline | Final |
|---|---|---|
| Root ctest (`build`, `host-dev`) | 48/48 | **48/48** |
| UI adapter ctest (`ui/build-adapter`) | 417/429 (12 fail) | **427/429** (2 deferred) |
| Sanitizer ctest (`build-asan`, halt_on_error) | stale build: 45/48, stale pins only | **48/48, no ASan/UBSan reports** (297 s) |
| Targeted probes (ASan+UBSan) | — | all overflow cases survive; Erfi/depth/sign/`n_evaluate` verified |

Regression tests added: serialization (Erfi + other kinds, deep input),
inequalities (zero-base power sign matrix), structural (`n_evaluate`
zero bases), interval (`pow` cap), render_pretty (zero-guard goldens).
Static analysis: the build uses `-Werror` (implicit-declaration caught
during development); no separate `clang-tidy` pass was run over the
changed files — the sanitizer suite is the stronger gate here and it
passes. Embedded profile and `ui/build` (pure C99) baselines were not
re-measured; they are out of scope for a correctness audit of the host
surface (see `TEST_GAPS.md` G-8).

## Build results

- `cmake --build --preset host-dev` — clean.
- `cmake --build --preset host-sanitize` — clean (ASan+UBSan, Debug).
- `cmake --build ui/build-adapter` — clean.

## Known limitations

- The audit was census + targeted deep-read, not a line-by-line review
  of all 147,700 lines; coverage was not re-measured.
- `esp32/` duplicates were censused only.
- Corpus 441/443 presentation decisions are the owner's to take.
- The stack-ceiling policy and flash capability tiering remain owner
  decisions (documented in the README, not taken here).

## Residual risks and recommended future improvements

1. **441/443 owner decisions**: update the goldens or restrict the fold
   in `normalize_basic` / `rootof` presentation; until then, 2 corpus
   tests fail by deferral.
2. **Semantic corpus checking**: byte-exact goldens fail on any
   legitimate improvement (this audit re-pinned 5 files). A semantic
   equivalence check for selected families would reduce re-pin churn,
   at the cost of changing the corpus contract.
3. **Depth-aware deserialization fixture**: add a near-ceiling
   `rebuild_node` test with a dedicated depth fixture to cover F-13
   directly.
4. **Overflow sweep**: run a dedicated UBSan fuzzing pass over
   exponent-bearing entry points (`integrate`, `series`, `parity`,
   `poly_canon`) to confirm no negation site was missed.
5. **`simplify` zero convention**: if the owner wants `simplify` to
   preserve `0*x^(-1)`, that needs a DEC-level convention change plus
   rework of the proof machinery that relies on BUG-21, not a local
   guard.
