# Architecture Overview — Full Repository Audit

Branch `v2`, HEAD `0587f932` (2026-12-27 session). All statements below were
verified against the tree, the build presets, or a baseline test run; prior
documents were treated as claims, not as evidence.

## What the repository is

`symmath` 0.6.0 — a computer-algebra system (CAS) in C++20, exception-free in
every profile (user errors are collected through an `err` parameter, never
thrown). The public surface is header-only declarations in `include/symmath/`
(about 90 headers, one per module, umbrella `symmath.hpp`); the implementation
is about 147,700 lines across `src/`, `include/`, `tests/`, `ui/`, `examples/`
and `esp32/`. There are no third-party dependencies in the build: CMake 3.20+,
a C++20 compiler, Ninja/Make, and (optionally) `gcovr` / `clang-tidy` /
`clang-format` for measurement and linting. The project is an embedded-first
design (about 1 MiB program-memory target class) measured with MinGW-w64/COFF
and Linux/ELF proxies; size policy lives in `docs/size_ledger.md`.

## Module layout and dependency direction

```text
include/symmath/     public headers, one directory per module
src/core/            Expression nodes, Integer/Rational/Numeric, assumptions,
                     attributes, format, equivalence, failure channels, trap,
                     node invariants, serialization
src/engine/          patterns and bindings, rewrite rules and definitions,
                     composition, level traversal, resource limits, status
src/algebra/         expand/factor/simplify, exact rational layer, polynomials,
                     trigonometric identities, complex arithmetic over Q(i)
src/calculus/        differentiation, integration engine, limits, series,
                     sum/product, vector calculus
src/solver/          equation solving (Cardano/Ferrari detail), trigonometric
                     solve, exact ODE classes and special-function faces
src/linalg/          matrices, exact linear solve, eigen decomposition, LP
src/numeric/         opt-in approximate evaluation, root finding, quadrature,
                     sums, ODE stepping, optimization
src/inequalities/    inequality analysis, solving, transformations
src/internal/        shared machinery, not public: poly_canon (canonical
                     polynomial kernel), fn_catalog, text (single formatting
                     boundary), node_build, walk, stack_budget, rat_detail,
                     sqrt_detail, simplify_candidate, …
tests/               three-runner layout, one file per area (106 files),
                     self-registering suites, harness in tests/harness.hpp
examples/            consumers that double as regression tests (ctest)
ui/                  standalone C99 text layer (parser, session, pretty
                     renderer) + optional C++ adapter linking libsymmath.a;
                     unidirectional dependency: ui → library, never the reverse
esp32/               Arduino sketches (M5Stack Cardputer ADV); self-contained
                     copies of lib/ui sources — a port, not a build dependency
```

Dependency rule (stated in `README.md`, verified by inspection of the
includes): modules may depend on `src/internal/` and on `core/`, never the
reverse; `ui/` includes library headers, the library never includes `ui/`.
Construction of every node goes through `src/internal/node_build.cpp`
(`push_operand`, `new_node`, `rebuild_node`), which enforces the AST depth
ceiling `stack_budget_max_depth()` (512) at construction time.

Honesty contract (house rules in `agents.txt`, enforced throughout): absence
over guess — `std::nullopt` / named refusal / `Unknown` is a valid result; a
fabricated value or a stronger status than was proven is a defect even when
tests are green. Public headers are additive-only; golden/reference data is
never edited or loosened to make a test pass; decisions marked pending are not
taken by executors. `operation_is_stub()` (`src/engine/status.cpp`) currently
honestly names five stubs: `ExpToTrig`, `FunctionExpand`, `ComplexExpand`,
`LimitMultivariate`, and `IntegrateOverRegion` (the last with no public API).

## Entry points

1. **Public C++ API** — `include/symmath/symmath.hpp`; functions such as
   `simplify`, `integrate`, `solve`, `sign_of`, `serialize_expression`.
2. **REPL (`ui/`)** — C99 core (`ui/src/`: `parser.c`, `session.c`,
   `render_pretty.c`, `session_cmds.c`) plus a C++ adapter
   (`ui/adapter/`: `adapter_convert.cpp` text→Expression,
   `adapter_expr_ops.cpp` expression-form ops, `adapter_ops.cpp` commands).
   `op_eval` converts text, then applies only the adapter fold
   `fold_numeric_subtrees`; presentation goes through
   `sm_render_pretty` (canonical `mul(...)`/`pow(...)` → infix).
3. **Examples / demos** — compiled consumers registered in ctest.
4. **Embedded profile** — `SYMMATH_EMBEDDED_PROFILE` adds `-Oz`/`gc-sections`
   etc.; measured, not a separate test gate.

## Build and test baseline (measured before any change)

```sh
cmake --build --preset host-dev -j"$(nproc)"          # no work to do (prebuilt)
ctest --test-dir build -j"$(nproc)"                    # 48/48 pass, 9.2 s
ctest --test-dir ui/build-adapter -j"$(nproc)"         # 417/429 pass, 12 fail
```

- Root suite: **48/48 passed** at HEAD. This supersedes the README's older
  "41/41" figure (it predates later test additions).
- UI adapter suite: **12 pre-existing failures**, listed in
  `FINDINGS.md` (F-01…F-03, F-07…F-10). They are golden/pin drift in most
  cases, but two of them (corpus 414, 439) expose a real presentation defect
  (F-02) and one (`simplify`/`expand` zero-collapse) a real library defect
  (F-03). The UI core build (`ui/build`) did not exist in this checkout, so
  its baseline was not measured.
- Sanitizer build (`build-asan`) existed but predated HEAD's test re-pin;
  a subagent measured `build-asan-cov` at 45/48 with only stale KF-1/shc024
  pin failures and no ASan/UBSan reports. A full clean sanitizer run at HEAD
  is listed as pending validation (see `REMEDIATION_PLAN.md`).

## Test infrastructure

Root tests use a self-registering runner (`tests/harness.hpp`,
`tests/case_runner.hpp`) grouped into consolidated binaries
(`contract_core`, `math_calculus`, `math_ode_*`, …) plus standalone
executables for examples. Conventions, naming rules and API-usage rules are in
`tests/CONVENTIONS.md`. UI tests are C (`ui/tests/test_*.c`) and C++
(`test_*_expr.cpp`, `test_regressions_c45.cpp`) suites plus a 429-entry
`repl_corpus` golden set (`ui/tests/repl_corpus/*.expect.txt`), run by
`corpus_runner`.

## Known architectural tensions (documented, not new)

- Deep recursion is bounded by construction (512), but destruction and
  several traversals are recursive; the embedded working ceiling was bisected
  to N* = 202 (see README "Known limitations"). Choosing between reducing
  deep cases, enlarging the stack, or iterativizing destruction is an owner
  decision — **not taken in this audit**.
- Capability tiering for flash reduction (which heavy integration family to
  drop) is an owner decision (INT-SZ-5) — not taken.
- `esp32/` duplicates lib/ui sources by design; it was censused, not audited
  line-by-line in this pass.
- Prior audits (`AUDIT_COVERAGE_MATRIX.md`, `CODE_COVERAGE_BASELINE.md`)
  measured 81.2% line coverage in `src/`; coverage was not re-measured in
  this pass (instrumented builds predated HEAD).

## Files audited in this pass

See `docs/audit/FILE_TRACKER.md` for the batch-wise tracker. This pass was a
census + targeted deep-read audit focused on confirmed, reproducible defects
(pretty-printer zero absorption, simplify zero-numerator shortcut,
serialization, sign oracle, depth handling, interval powers, overflow sites),
not a line-by-line review of all 147,700 lines. Findings that could not be
reproduced are recorded as `NOT REPRODUCED` rather than fixed speculatively.
