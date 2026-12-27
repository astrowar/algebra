# ARCHITECTURE ANALYSIS — Synthesis

**Scope:** `src/` (184 files) + `include/symmath/` (95 files) =
**279 files, 95,161 LOC**. Documentation only: no production code,
header, UI code or test was modified. Baseline: HEAD `0587f932`
with 30 pre-existing uncommitted modifications (the prior audit's
remediation, `docs/audit/*`) preserved untouched. Method:
batch-selective analysis — pattern scans over all 279 files plus
targeted reads of the largest/highest-risk files and the five
recent-fix worked examples. **Not** a line-by-line read of 95k LOC;
see `FILE_TRACKER.md` for the honest status per file.

## Current architecture and boundaries

From `docs/audit/ARCHITECTURE_OVERVIEW.md` (verified, not re-audited):

```
include/symmath/   public headers (declarations only)
src/core/          Expression nodes, Integer/Rational/Numeric, failure channels
src/engine/        patterns, rules, ResourceLimits, status
src/algebra/       expand/factor/simplify, CanonPoly (via internal)
src/calculus/      diff/integrate/limit/series (integrate.cpp: 5,167 LOC)
src/solver/        solve/Cardano/Ferrari, exact ODE families (ode_exact.cpp: 3,435 LOC)
src/linalg/        matrices, exact solve, eigen, LP
src/numeric/       opt-in approximate (n_ faces)
src/inequalities/  sign oracle, inequality solving
src/internal/      shared machinery: poly_canon, node_build, fn_catalog, text
ui/                C99 REPL + C++ adapter (ui → library only)
esp32/             a divergent fork of lib/ui (measured below)
```

Dependency rule: modules depend on `internal/` and `core/`, never
the reverse; node construction goes through
`internal/node_build.cpp` (`push_operand`/`new_node`/`rebuild_node`)
with a 512 depth ceiling. Two undocumented edges were found:
`src/solver/solve.cpp` includes `src/calculus/calc_detail.hpp`
(`fold_exact`), and `src/calculus/integ_closure.cpp` builds its own
`std::map<Expression, Rational>` canonical maps beside
`poly_canon`. Both are small, both are the kind of drift a
"single canonical truth" claim must actually enforce (C-01).

What is already good (do not regress): `ProofOrigin` vocabulary
(append-only, default `Unverified`); `IntegrationResult` with
`IntegrationRefusal` and `ProofOrigin`; `SolveRefusal` /
`SolveProvenance` / `*_report` pattern; `Operation` registry with
honest stub declaration; no mutable globals in `src/` except
`AtomInterner::global()` and immutable tables; additive-only
public headers.

## Cross-cutting defects

### 1. State lifetime across a state change

The `tried` bug (`src/solver/solve.cpp:436-455`, fixed) is the
archetype: attempt state declared outside the deflation loop
accumulated across polynomials, so a multiple root was removed
once. The same *shape* exists in `basis`/`proofs` accumulation in
`binomial_basis`, in `publish_basis` mutating `result` in place,
and in every retry loop that reuses a container. The type system
sees a well-formed set in both versions; only the *scope* differs.
**Fix: T-07/S-01 (attempt-scoped state, RAII).** Priority P0,
effort S — the pattern is already demonstrated once.

### 2. Opaque `Expression` vs typed representations

Everything is `Expression`; consumers re-derive "is this rational?
is this zero? which form produced this root?" via `try_rational()`,
`is_kind()`, `expr_equal` linear scans (290 sites), and tree
inspection. The `characteristic_basis` duplicate-chain bug,
the `0^0` divergence (F-07), and the `format()`-as-key pattern
(`calc_detail.cpp:237`) are all consequences: the producer knew
the shape, the consumer had to guess it. **Fix: T-01/T-02/T-09/T-10
(ClosedFormRoot, RootSet, PowerClass, branded types).** P0, L.

### 3. Error taxonomy: `ResourceLimit` as catch-all

`FailureKind` has four values; `ResourceLimit` (120 uses, 40 in
solver) means *budget cut*, *not proven*, *incomplete*, and
*catch-all* simultaneously — defined as such in
`ode_exact.hpp:12`. `NotSupported` (226 uses) is the zero value of
many result structs. A caller cannot retry, complete, or diagnose
from the kind. **Fix: E-01 (append-only split into
`BudgetExhausted`/`NotProven`/`Incomplete`), E-02 (typed
refusal enums), T-06 (`GateReport`).** P1, L.

### 4. Canonical-form duplication

`poly_canon.cpp` is claimed as the single canonical kernel, but
`cardano_residual_is_zero` had to re-implement radical-key
normalization locally (fixed: squarefree decomposition +
`radical_counts` + sorted `others`, `ode_exact.cpp:1538-`); the
algebra module has five near-duplicate "distinct atoms" helpers;
`CanonRatForm` (linalg) is a second rational form beside
`CanonPoly`. **Fix: C-01/C-02 (single key type, extracted radical
key), C-04 (dedup discipline).** P0/P1.

### 5. Proof-as-bool

`residual_verified`, `verified`, `converged`, `determined` are
single bools that hide which gate ran. `publish_basis` publishes
with `residual_verified=true` while independence is unproven
(backlog, in its own comment). `equivalence.cpp:268`
`default: Equal` equates unknown orders by fallthrough.
**Fix: T-06/P-01/P-02 (GateReport, derived ProofOrigin,
completeness by constructive count).** P1, M.

### 6. Boundaries that force callers to invent failure kinds

`bool publish_*` / `bool *_proven` functions (4 + 44 sites) return
one bit for many failure modes; `*_report` provenance siblings
exist but the lossy form is the first overload; `FrontierReport.reason`
is a `const char*` whose normative table (`failure_matrix.hpp`)
is a discipline, not an enforcement. **Fix: T-05/E-02/E-03.**
P1, M.

### 7. esp32 is a divergent fork, not a mirror

Measured: of 130 `src/` files with a mirror in
`esp32/repl_cardputer_slim/src/lib/src/`, only **6 are
byte-identical**; the rest differ, including a different node API
(`NodeType::Symbol` / `FnKind::EvEqual` vs host
`identity_of(AtomicNodeType::Symbol)` / `relation_kind_of`).
Any new host type must be ported/stubbed/feature-flagged
explicitly, or the fork drifts further on every change.
**Fix: S-05 (owner decision + conformance testing).** P2, L.

### 8. Dedup without ordering (latent)

`std::unique` only removes *adjacent* duplicates. Three sites do
not sort first: `cardano_detail.cpp:506, 559, 580`. All algebra
sites were verified sorted. This is a latent bug of exactly the
class the recent fixes addressed. **Fix: C-04 (sort-before-unique,
or `DistinctSet`).** P0, S.

## Prioritized proposal index

| ID | Proposal | Category | Priority | Effort | Doc |
|---|---|---|---|---|---|
| T-01 | `ClosedFormRoot` variant | types | P0 | L | TYPES_AND_STATES |
| T-02 | `RootSet` distinct→multiplicity | types | P0 | L | TYPES_AND_STATES |
| T-03 | `CanonicalKey` + `DistinctSet` | types/canonical | P0 | M | TYPES_AND_STATES |
| T-04 | `DensePoly` invariant wrapper | types | P1 | M | TYPES_AND_STATES |
| T-05 | `PublishResult<T>` | types/boundaries | P1 | M | TYPES_AND_STATES |
| T-06 | `GateReport` / `ProofReport` | proof | P1 | M | TYPES_AND_STATES |
| T-07 | `AttemptScope` (RAII tried) | state | P0 | S | TYPES_AND_STATES |
| T-08 | `FnKind` registry + static_assert | canonical | P0 | S | TYPES_AND_STATES |
| T-09 | `PowerClass` | types | P0 | S | TYPES_AND_STATES |
| T-10 | Branded expression / index types | types | P1 | M | TYPES_AND_STATES |
| T-11 | `OdeBasis` + generalized `RootProof` | types | P1 | M | TYPES_AND_STATES |
| T-12 | `ResourceBudget` typed caps | types | P2 | S/M | TYPES_AND_STATES |
| S-01 | Deflation state machine | state | P0 | S | TYPES_AND_STATES |
| S-02 | Publish pipeline Propose→Verify→Publish | state | P1 | M | TYPES_AND_STATES |
| S-03 | Strategy chain with attempt records | state | P1 | L | TYPES_AND_STATES |
| S-04 | Fallible construction boundary | boundary | P0 | M | TYPES_AND_STATES |
| S-05 | esp32 divergence boundary | boundary | P2 | L | TYPES_AND_STATES |
| C-01 | Single canonicalization entry | canonical | P1 | M | TYPES_AND_STATES |
| C-02 | Extracted radical key | canonical | P1 | M | TYPES_AND_STATES |
| C-03 | Zero policy as a parameter | canonical | P1 | M | TYPES_AND_STATES |
| C-04 | Dedup discipline (sort-before-unique) | canonical | P0 | S | TYPES_AND_STATES |
| P-01 | Proof as derived report | proof | P1 | M | TYPES_AND_STATES |
| P-02 | Completeness by constructive count | proof | P1 | M | TYPES_AND_STATES |
| P-03 | Sign/parity proof as report | proof | P1 | S | TYPES_AND_STATES |
| E-01 | Split `ResourceLimit` | error taxonomy | P1 | L | ERROR_TAXONOMY |
| E-02 | Typed refusal enums / gate reporting | error taxonomy | P1 | S/M | ERROR_TAXONOMY |
| E-03 | One `AttemptResult` shape | error taxonomy | P1 | M | ERROR_TAXONOMY |
| E-04 | Numeric `Halt` split | error taxonomy | P1 | M | ERROR_TAXONOMY |
| E-05 | `NotSupported` defaults | error taxonomy | P1 | S | ERROR_TAXONOMY |
| X-01..X-05 | Property / oracle / mutation / fuzz strategy | testability | P1 | M | TEST_STRATEGY |

**Counts:** 29 proposals (12 types, 5 state/boundary, 4 canonical,
3 proof, 5 error taxonomy) + 5 test-strategy items. By priority:
P0 = 9, P1 = 18, P2 = 2. By category: types 12, state/boundaries
5, error taxonomy 5, canonical 4, proof 3.

## Migration roadmap (quick wins first)

**Phase 0 — quick wins (S effort, no API shape change):**
C-04 (sort-before-unique at the three `cardano_detail.cpp` sites;
`DistinctSet` helper), T-08 (FnKind registry + `static_assert`),
T-09 (`PowerClass` table; replace four zero-power guards),
T-07/S-01 (attempt-scoping checklist applied to `binomial_basis`
accumulation and any new retry loop), T-12 cap audit (name and
document local caps; `kOrbitCap`, `kSld01ProbeLimit`, …).

**Phase 1 — proof and taxonomy (M effort, additive):**
T-06 `GateReport` (engine first — it is decoupled; then
`publish_basis`, `limit_detail`, `eigen`), E-02 typed refusal
enums for the faces still using string reasons
(`differentiate`, `inequality_solve`), E-05 `NotSupported`
defaults, P-01 derived `ProofOrigin`, C-02 extracted radical key.

**Phase 2 — structural types (L effort, consumer-by-consumer):**
T-01/T-02 `ClosedFormRoot`/`RootSet` in `solver_detail`, then
`characteristic_basis` and the `SolutionSet` projection;
T-11 `OdeBasis`; S-02 publish pipeline; E-01 `FailureKind`
extension (append, migrate solver first, keep `ResourceLimit`
as legacy); S-03 strategy chain for `integrate`.

**Phase 3 — boundaries (needs owner decisions):**
S-04 fallible builder (deserializer + construction), T-10
branding, S-05 esp32 policy (port/stub/feature-flag per type;
conformance tests on the shared subset), C-03 zero-policy mode
(DEC-level: `simplify`'s BUG-21 convention stays as a mode, not
a default).

**Phase 4 — testability:** X-01 property kernels, X-02 coverage
matrix as a generated report, X-03 mutation kill-rate targets
per defect class, X-04 fuzzing under `host-sanitize`.

## What static analysis / compilers cannot catch, and why

- **State lifetime across a state change.** `tried` outside vs
  inside the loop is the same well-formed code; only the *scope*
  differs. No compiler warns about a container that should have
  been reset. (T-07/S-01.)
- **Occurrence vs distinct conflation.** A `vector<Expression>`
  with a repeated entry is well-formed; only a type that carries
  multiplicity (T-02) makes the conflation unrepresentable.
- **Proof strength.** `residual_verified = true` compiles
  identically whether or not independence was checked. Only a
  `GateReport` (T-06) makes the missing gate *visible*; the
  compiler cannot know which gates a `bool` summarises.
- **Error-kind misuse.** `FailureKind::ResourceLimit` is a legal
  assignment for a failed residual check (E-01). The kind system
  is a vocabulary, not a proof; only gate-typed reporting makes
  "not proven" a field rather than a guess.
- **Canonical-key drift.** Two `format()` strings can compare
  equal while the trees differ, and vice versa; `std::unique`
  without sort is legal C++. Only a `CanonicalKey` type (T-03)
  or a `DistinctSet` makes dedup order-independent by
  construction.
- **Cache-invariant staleness.** `Node::depth` is a cached value
  with no invariant-enforcing type; F-13 was a stale cache that
  compiled cleanly. Only recomputation by construction (S-04)
  removes the class.
- **Enum-value completeness.** A new `FnKind` that is missing
  from a hand-synced table (F-04) is a runtime failure, not a
  compile error. Only a registry with `static_assert` (T-08)
  makes it a build failure.

The common thread: these are *semantic* invariants (multiplicity,
proof gates, attempt lifetime, canonical identity) that C++'s
type system does not express in `vector<Expression>` + `bool` +
`FailureKind`. The proposals above move each invariant into a
type or a state machine, so that the compiler — not the test
suite — rejects the invalid state.

## Limitations and blockers

- **Not a line-by-line audit.** 279 files were batch-analyzed
  (pattern scans + targeted reads); 95,161 LOC were not each
  read. A file marked `analyzed` in the tracker was covered by
  the module's scans and spot reads, not exhaustively. The
  deepest reads were `solver/` (worked examples), `core/`,
  `internal/` and the largest files (`integrate.cpp`,
  `ode_exact.cpp`, `solve.cpp`, `limit_detail.cpp`).
- **esp32, ui, tests, tools** were not analyzed per-file (out of
  scope per brief); esp32 was measured (mirror divergence) but
  not audited, and its port/stub policy (S-05) needs an owner
  decision.
- **Stack-ceiling policy** (512 depth, recursive destruction,
  N* = 202 embedded ceiling) and **flash capability tiering**
  remain owner decisions (prior audit); S-04 generalizes the
  fallible boundary but does not change the ceiling policy.
- **No builds or tests were run** for this documentation-only
  mission; all line references were verified by reading/grep
  against the working tree as found (including the pre-existing
  uncommitted fixes).
