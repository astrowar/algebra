# Regression pins — cycle-36 output/serialization layer ([cases-c36])

Source (read-only): `tmp/briefs/reports/shc_cycle_036_cases.tsv` (96 measured cases) and
`shc_cycle_036_serialization_layer_map.md`. Series pattern absorbed from the established conversion
commits `f1d5eec`, `2d767b0`, `f13e8eb`, `ee65a50`: one additive new test translation unit, no
existing suite modified, exclusion list documented in the lot fragment, every pin labelled CONTRACT
or CHARACTERIZATION per Directive 2.

New file: `tests/output_serialization_c36_test.cpp` (family `core`, registered through the existing
runner via `SYM_MATH_REGISTER("output_serialization_c36", "core", ...)`), plus a single additive line
in `CMakeLists.txt`. Production footprint: zero files under `src/` or `include/` touched.

## Measurement protocol

Every pinned value was re-measured pre-conversion against the pristine HEAD library
(`git archive HEAD | tar -x` into `tmp/exec-cases-c36/pristine`; probe `probe_c36_conv.cpp`, literal
output in `tmp/exec-cases-c36/out_c36_conv.txt`). Pins assert the MEASURED behaviour, not the audit
table verbatim; where the table predates a fix landed during the day, the pin records the current
measured behaviour and says so.

## What is pinned (47 checks / 9 groups)

- **R01–R09 (CONTRACT)** — exact Integer/Rational emission: zero, negative integers, fractions with
  constructor sign normalization (`rational(1,-4)` → `-1/4`), LONG_MAX boundary, and arbitrary
  precision digits verbatim (`900000000000000000/7`, ±2^80 as full 25-digit strings).
- **N02/N04–N12 (CONTRACT)** — Numeric display magnitudes under the SHC-186 scale guard (fix
  `47ae900`, permanent since `a5c4358`): true decimal digits for 1.9e13 (the first magnitude that
  previously collapsed silently to `~0.000000`), 1e12/1.8e13 below-ceiling controls, 1e17/1e18/9.99e17,
  negative 1e15 with preserved sign, and 1e19 through the documented snprintf reservation. These
  complement, without duplicating, the pins already in `tests/core_format_test.cpp` (SHC-186 group).
- **N13–N17/O18 (CONTRACT + one CHARACTERIZATION)** — honest labels: `<numeric-fora-de-range>` beyond
  any representation, `~nan`/`~inf`/`~-inf` under the approximation marker, the null node as `<null>`;
  negative zero printing `~0.000000` is pinned as a registered observation (sign loss, c36-OBS).
- **BND1/BND2/E2E1 (mixed)** — exact u64 ceiling neighbourhood: below-ceiling ulp artifact kept honest
  (relative ≈5e-17, registered as representation noise); above-ceiling input prints true digits where
  the pre-fix behaviour was silent zero-collapse (tripwire). End-to-end: `evaluate_numeric(exp(35))`
  publishes `~1586013452313430.750000` byte-exact through the public API (mpmath cross-check .17g =
  1586013452313430.8; the binary double expands to ...430.75 at six decimals).
- **PAR1–PAR4 (CONTRACT)** — internal channel parity: `operator<<(Expression)` equals `format()`;
  Integer stream equals `to_decimal`; Rational stream equals the node format; `Numeric::to_string(6)`
  equals `format(approximate(...))` minus the `~` marker. Single numeric rule source confirmed.
- **D100/D1000 (CONTRACT)** — the defensive AST depth budget formats nesting depth ~100 successfully
  and refuses depth 1000 by name (`std::overflow_error`) before any formatter runs.
- **O06/O07/O10/O15/O16/O17 (CHARACTERIZATION)** — canonical library-side dumps of composite operator
  nodes the ui text grammar cannot express: `==(x,y)`, `and(x,y)`, `hold(1,x,y)` (mode as bare numeral,
  c21-A5 observation), piecewise with operator-prefixed relational heads, `lambda(t,add(x,y))`,
  `apply(sin(x),1,2)`. Tripwire comments state that these are house labels without a reparse contract.
- **X03/X05/X07/X11 (CONTRACT complements)** — Complex emission forms not yet pinned anywhere:
  `0+4i`, `-3+4i`, `3-3/4i`, and a 30-digit bignum imaginary part verbatim.
- **S01/S05/C01/C02 (CONTRACT controls)** — grammar-safe bare-name emission stays stable and constants
  keep their identity through emission; these names are immune to any pending B-10 escaping decision,
  which makes them valid positive controls for the future D17 fix.

## Exclusions and duplicates

The full exclusion list with per-case reasons and all dedup matches (file:line) is recorded in the lot
fragment `tmp/orch-integration/frag-cases-c36.md`. In summary:

- Cases whose raw identifier emission is owned by open bug **B-10** (SHC-187; owner arbitration mesa
  D17 / DEC-56 still open) are NOT pinned: S02–S04, S06–S15 (metacharacter names), X12, E02–E04, O11,
  and the string-collision rows COLL-A/B/C (SHC-130 addenda). Encoding that surface as correct is
  forbidden while the fix direction is undecided; see `docs/BUGS.md` Section 1 (B-10) and Section 4.
- The task-listed exclusions (SHC-179/SHC-180/O1/SHC-178 open bugs B-01/B-02/B-07, O5-stale, F1 family)
  were scanned against all 96 rows: none of the cycle-36 cases owns those surfaces; they live in the
  input/numeric layers of cycles 31/33/34 and are already pinned there. Zero overlap confirmed.
- Duplicates of existing suites skipped with file:line evidence in the fragment (for example X01/X02/
  X04/X06 versus `tests/core_format_test.cpp` CPL-07 pins, N07/D18-a/D18-b versus the SHC-186 group in
  the same file, E01 versus `tests/api_shape_test.cpp:1241`, O01/O05/O08/O09/O12/O13/O14 versus
  DEC-52 and c27 pins).
- O02/O03 (empty Add/Mul) are consumer-layer refusals whose library-side counterpart emits degenerate
  shapes; pinning malformed-node output would freeze an unvalidated shape, so they are omitted.

## Gates

- Suite green in BOTH profiles: 47/47 checks with `SYMMATH_ALLOW_EXCEPTIONS=ON` (Debug) and 47/47 with
  the default NO_EXCEPTIONS profile, which compiles warning-free.
- Isolated gate on pristine HEAD + this additive lot only: full ctest 31/31 passed.
- On the shared working tree, the two math families fail solely inside foreign active WIP zones
  (`math_algebra`: CLUSTER-harm simplify pin; `math_calculus`: integ partial-fractions/domain pins —
  the same external WIP noted in commit `47ae900`); `contract_core` passes on the shared tree.
- `tools/function_length.py --check` exit code 0; no violations added by this file (baseline unchanged).
- Module budget delta: zero bytes for every module — no production object changed (tests-only lot).