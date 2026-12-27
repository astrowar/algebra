# UNIFIED PROPOSALS — across all 12 modules (documentation only)

> **Only output of this unification.** No production/test code and no existing `docs/architecture/` file or review file was modified. Initial `git status --short` showed only pre-existing untracked entries (`coverage-asan/`, `docs/critical-analysis/reviews/`, `tools/mutation/repl_results_adapter_ops.json`, `tools/mutation/repl_results_catalog.json`); all preserved. Method: the prompt in `docs/critical-analysis/PROMPT.md` (read first), as applied by the 12 reviewers — evidence with `file:line`, before/after, impacts, alternatives, and no claim without a cited source. This document synthesises those reviews; it does not re-audit the code.

## 0. How to read this document

- **Canonical IDs.** Baseline IDs in `TYPES_AND_STATES.md` (T-01…T-12, S-01…S-05, C-01…C-04, P-01…P-03), `ERROR_TAXONOMY.md` (E-01…E-05) and `TEST_STRATEGY.md` (X-01…X-05) are **kept** — they never collided. Every *new* proposal from the per-module analyses is renumbered **U-001…U-081** (§1). After deduplication (§2) there are **107 unified canonical proposals** (34 baseline + 73 new-unified). Cite a proposal by its unified canonical ID, never by a bare `T-13`/`S-09`/`X-07` etc.

- **Verdicts.** `ACCEPT` = as written. `ACCEPT-WITH-CHANGES` = direction sound, sketch/ID/scope must be fixed first (the overwhelming majority). `NEEDS-TEST-FIRST` = a load-bearing behaviour/equivalence is unproven; pin it before restructuring. `REJECT` = do not implement in this form. A review verdict of "REJECT *as numbered*" (e.g. all 7 solver new IDs, linalg T-24/S-11) is **not** a substance REJECT: renumbering removes that objection. Substance REJECTs are listed separately in §5.2 so they are not lost.

- **Header halves are not new proposals.** `ADDENDUM_PER_FILE.md` counts 81 distinct `(ID, originating module)` new proposals. Sections that are header halves of an `src/` proposal (`include-core` §§2,4,6,8,15–16,19–20,22/25–26,38,41,43; `include-others` §§13–14, 44–50 applications) are mapped to the originating canonical in §1/§4, not given extra canonical IDs. `include-symmath` minted no new ID (UMB-01…UMB-25 are restatements of baseline IDs); its verdicts are used only as evidence/contradictions.

- **What was not done.** No builds or tests were run. Priorities/efforts below are copied from the originating module doc / baseline catalogue, then adjusted only where a review explicitly split or re-scoped a proposal; every such adjustment is flagged in §2–§5. The six ⚠ gap/partial entries in the addendum (X-06 solver, X-08 numeric, E-07 numeric, X-07 internal, T-27 include-others, C-10 include-others) are kept as gaps, not invented.

**Result:** 107 unified canonical proposals — 2 ACCEPT, 87 ACCEPT-WITH-CHANGES, 17 NEEDS-TEST-FIRST, 1 REJECT. Implementation candidates (§4) are the 89 ACCEPT / ACCEPT-WITH-CHANGES entries only.

## 1. Global ID registry — mapping table (old ID + module → canonical ID)

Baseline rows: old ID = canonical ID. New rows: the `U-` number is the registry number assigned here (prefix groups T, S, C, P, E, X; bare number ascending; module alphabetical within a bare number). The last column is the **unified** canonical after §2 deduplication — it differs from the `U-` number only for the five merged groups in §2. No proposal was dropped: all 34 baseline + all 81 distinct new `(ID, module)` pairs appear exactly once below (verified by construction).

| Old ID | Originating module | Registry (U-) | Unified canonical |
|---|---|---|---|
| T-01 | baseline catalogue | — | **T-01** |
| T-02 | baseline catalogue | — | **T-02** |
| T-03 | baseline catalogue | — | **T-03** |
| T-04 | baseline catalogue | — | **T-04** |
| T-05 | baseline catalogue | — | **T-05** |
| T-06 | baseline catalogue | — | **T-06** |
| T-07 | baseline catalogue | — | **T-07** |
| T-08 | baseline catalogue | — | **T-08** |
| T-09 | baseline catalogue | — | **T-09** |
| T-10 | baseline catalogue | — | **T-10** |
| T-11 | baseline catalogue | — | **T-11** |
| T-12 | baseline catalogue | — | **T-12** |
| S-01 | baseline catalogue | — | **S-01** |
| S-02 | baseline catalogue | — | **S-02** |
| S-03 | baseline catalogue | — | **S-03** |
| S-04 | baseline catalogue | — | **S-04** |
| S-05 | baseline catalogue | — | **S-05** |
| C-01 | baseline catalogue | — | **C-01** |
| C-02 | baseline catalogue | — | **C-02** |
| C-03 | baseline catalogue | — | **C-03** |
| C-04 | baseline catalogue | — | **C-04** |
| P-01 | baseline catalogue | — | **P-01** |
| P-02 | baseline catalogue | — | **P-02** |
| P-03 | baseline catalogue | — | **P-03** |
| E-01 | baseline catalogue | — | **E-01** |
| E-02 | baseline catalogue | — | **E-02** |
| E-03 | baseline catalogue | — | **E-03** |
| E-04 | baseline catalogue | — | **E-04** |
| E-05 | baseline catalogue | — | **E-05** |
| X-01 | baseline catalogue | — | **X-01** |
| X-02 | baseline catalogue | — | **X-02** |
| X-03 | baseline catalogue | — | **X-03** |
| X-04 | baseline catalogue | — | **X-04** |
| X-05 | baseline catalogue | — | **X-05** |
| T-13 | calculus | U-001 | **U-001** |
| T-13 | core | U-002 | **U-002** |
| T-13 | solver | U-003 | **U-003** |
| T-14 | core | U-004 | **U-004** |
| T-14 | solver | U-005 | **U-005** |
| T-15 | core | U-006 | **U-006** |
| T-15 | solver | U-007 | **U-007** |
| T-16 | core | U-008 | **U-008** |
| T-16 | solver | U-009 | **U-009** |
| T-17 | core | U-010 | **U-010** |
| T-18 | algebra | U-011 | **U-011** |
| T-18 | engine | U-012 | **U-012** |
| T-18 | internal | U-013 | **U-013** |
| T-19 | algebra | U-014 | **U-014** |
| T-19 | internal | U-015 | **U-015** |
| T-20 | algebra | U-016 | **U-016** |
| T-20 | internal | U-017 | **U-017** |
| T-21 | algebra | U-018 | **U-018** |
| T-21 | internal | U-019 | **U-022** |
| T-22 | algebra | U-020 | **U-020** |
| T-23 | algebra | U-021 | **U-021** |
| T-24 | inequalities | U-022 | **U-022** |
| T-24 | linalg | U-023 | **U-023** |
| T-24 | numeric | U-024 | **U-024** |
| T-25 | inequalities | U-025 | **U-025** |
| T-25 | numeric | U-026 | **U-026** |
| T-26 | inequalities | U-027 | **U-027** |
| T-27 | include-core | U-028 | **U-028** |
| T-27 | include-others | U-029 | **U-029** |
| T-28 | include-core | U-030 | **U-030** |
| T-28 | include-others | U-031 | **U-031** |
| T-29 | include-core | U-032 | **U-032** |
| T-29 | include-others | U-033 | **U-033** |
| T-30 | include-core | U-034 | **U-034** |
| T-30 | include-others | U-035 | **U-035** |
| T-31 | include-others | U-036 | **U-036** |
| T-33 | include-core | U-037 | **U-037** |
| S-06 | calculus | U-038 | **U-038** |
| S-06 | core | U-039 | **U-039** |
| S-06 | solver | U-040 | **U-040** |
| S-07 | core | U-041 | **U-041** |
| S-08 | core | U-042 | **U-042** |
| S-09 | algebra | U-043 | **U-045** |
| S-09 | engine | U-044 | **U-044** |
| S-09 | internal | U-045 | **U-045** |
| S-10 | algebra | U-046 | **U-046** |
| S-10 | engine | U-047 | **U-047** |
| S-11 | linalg | U-048 | **U-048** |
| S-11 | numeric | U-049 | **U-049** |
| S-12 | include-core | U-050 | **U-050** |
| S-12 | include-others | U-051 | **U-051** |
| S-13 | include-core | U-052 | **U-052** |
| S-13 | include-others | U-053 | **U-053** |
| C-05 | core | U-054 | **U-054** |
| C-05 | solver | U-055 | **U-055** |
| C-06 | core | U-056 | **U-056** |
| C-07 | algebra | U-057 | **U-057** |
| C-07 | engine | U-058 | **U-057** |
| C-07 | internal | U-059 | **U-057** |
| C-08 | algebra | U-060 | **U-060** |
| C-09 | linalg | U-061 | **U-061** |
| C-10 | include-others | U-062 | **U-080** |
| P-04 | core | U-063 | **U-063** |
| P-05 | algebra | U-064 | **U-064** |
| P-05 | engine | U-065 | **U-065** |
| P-05 | internal | U-066 | **U-066** |
| P-06 | inequalities | U-067 | **U-067** |
| P-06 | numeric | U-068 | **U-068** |
| E-06 | internal | U-069 | **U-069** |
| E-07 | numeric | U-070 | **U-070** |
| E-08 | include-core | U-071 | **U-071** |
| E-08 | include-others | U-072 | **U-072** |
| X-06 | calculus | U-073 | **U-073** |
| X-06 | core | U-074 | **U-074** |
| X-06 | solver | U-075 | **U-075** |
| X-07 | algebra | U-076 | **U-076** |
| X-07 | engine | U-077 | **U-076** |
| X-07 | internal | U-078 | **U-076** |
| X-08 | numeric | U-079 | **U-079** |
| X-09 | include-core | U-080 | **U-080** |
| X-09 | include-others | U-081 | **U-080** |

*Note:* `T-32` was never minted by any module (`ADDENDUM_PER_FILE.md:40`) and is not a proposal. `T-33` is unique (include-core, `SealedLimbs`, U-037). `E-06` (internal, U-069) is the only unique new E-ID.

## 2. Deduplication — merged proposals (and what was deliberately not merged)

A merge is claimed **only** where at least one review's "Unification candidates" section explicitly proposed it. Five groups were merged (81 distinct new → 73 new-unified). Everything else that shares a bare ID is a *collision*, not a duplicate — §3 lists those, and §6 lists the pairs left separate.

### 2.1 Merged groups

| Unified | Sources (old IDs) | Winner / shape adopted | Dropped / replaced sketch | Union of evidence & combined impact |
|---|---|---|---|
|---|---|---|---|
| **U-057** (pattern) | C-07 (algebra) U-057; C-07 (engine) U-058; C-07 (internal) U-059; plus pattern uses in inequalities §1 B and numeric §2 (not distinct new IDs) | **Pattern only**: one exhaustive dispatch-table rule + completeness check; tables stay per-module. Consult U-054 `NodeIdentityInfo`; do not replace it. | Algebra's claim that algebra tables are *views of one* `NodeIdentity` registry (algebra U-1) — rejected in favour of pattern-only (internal U-I4, engine U-E2; see §3.1). | Before: switches acting on 2–4 heads, silent `break`/fall-through (`arith_fold.cpp:780,887`; `binders.hpp:21-140`; `definitions.cpp:26-120`). After: one row per head + `static_assert`/property test. Impact: a new head becomes a row, not a switch edit in several TUs. |

| **U-045** (lease) | S-09 (internal) U-045; S-09 (algebra) U-043 | **Internal `BudgetLease` + `exhaustion_kind()`** on existing `CanonBudget`; algebra call sites draw leases. | Algebra `BudgetLedger` as a new type — **REJECTED as sketched** (algebra review: `CanonBudget` already exists, `poly_canon.hpp:61-76`). | Before: shared `CanonBudget` mutated through references, no per-attempt attribution; algebra `512` literal + silent canonical/legacy switch. After: lease per attempt; exhaustion is queryable → E-01 `BudgetExhausted`. Combined with U-013/U-069. |

| **U-076** (harness) | X-07 (algebra) U-076; X-07 (engine) U-077; X-07 (internal) U-078 | **One seeded harness discipline, three domain matrices** (algebra expand↔factor/Groebner; engine matcher/rewrite; internal dispatch/catalogue). Shared PRNG/shrink conventions from X-01. | No matrix merged into another; internal §17 completeness check against the *catalogued* 21 `fn_catalog` rows, not the full `FnKind` enum (internal review §17). | Before: example tests only; every fix added one counterexample. After: properties kill budget-as-domain, partial-as-complete, proof-as-bool classes. Harness is a prerequisite for U-044, U-014, U-020. |

| **U-080** (contract programme) | X-09 (include-core) U-080; X-09 (include-others) U-081; C-10 (include-others) U-062 | **One test programme, three tracks**: (a) API/stub inventory (U-052 marker), (b) `*_name()` totality (C-10 discipline, one agreed out-of-range literal), (c) header contracts + umbrella completeness (U-053). | include-core's conflation of inventory with totality (include-core U-10); include-others' claim that `EvaluationStrategy` has no `*_name()` (disproved: `evaluation_strategy_name`, `definitions.hpp:38` — include-others review F-4). | Before: `*_name()` returns `"?"`/`"unknown"`/real-value fall-through, untested. After: totality is a compile/test property, not review-dependent. |

| **U-022** (sign carrier) | T-24 (inequalities) U-022; T-21 (internal) U-019 | **Inequalities `SignVerdict` (7-value `Sign` + `GateReport`) as primary carrier**; internal `RealSignVerdict` demoted to a 3-state *projection* (ProvenZero/Negative/Positive/Unknown **with reason payload**). `Sign` itself never carries proof. | Internal's bare 3-state `RealSignVerdict { Kind }` with no reason (re-creates the two-call protocol it replaces — internal review §1). | Before: `combine_product` weak-sign flag lumping (`analysis.cpp:449-472`); two-call precondition protocol (`finite_real_sign` / `provably_positive`). After: generated 7×7 `sign_product`/`sign_sum` tables + `classify_power(PowerClass, SignVerdict)`; `Unknown` says why. |


### 2.2 Baseline roll-up (already deduplicated by the catalogues)

The 34 baseline canonicals each aggregate *many* per-file applications. They are counted once; the most-cited applications are:

- **T-06 `GateReport`** — calculus §§1–23, engine §§1,2,5, solver §8, linalg §1, inequalities §§1,3, numeric §§5,9, include-core §§7,9,21, include-others §§5,11,13–17,26–30,36–41,46–50. **One definition only** (`TYPES_AND_STATES.md:138-152`); divergent restatements (linalg `EigenGate`, engine `bool` gates, umbrella sketch dropping `GateId`) are corrections to T-06, not new proposals (see §3.5).

- **T-09 `PowerClass`** — algebra §§1,13,16; calculus §§2,18; engine §5; inequalities §1; internal §39. Internal's invented `classify_power` is dropped — reuse T-09 (internal U-I8).

- **E-01 / E-02 / E-03** — applied in every module. All kind changes go through `failure_matrix.hpp` first (inequalities U-I8, numeric U5); per-face refusal enums follow the `IntegrationRefusal`/`SolveRefusal` pattern, never free-text `reason` (E-02 rule 2).

- **T-12 `ResourceBudget`** — calculus, engine, inequalities, linalg, numeric, solver, include-core/others. Add the engine *memory* field and inequalities/solver `max_integer_power`/`k_max_power_exponent` fields **once** (engine U-E3, inequalities U-I10), not per module.

- **Header halves** — e.g. U-002 (core T-13) absorbs include-core §2; U-039 absorbs include-core §15; U-054 absorbs include-core §§22,25–36; U-055 absorbs solver §7; U-003/U-005/U-036 absorb include-others §§44–46/11–18. Where a header half restated the proposal with a different shape, §3 resolves the shape; the half does not become a second canonical.

## 3. Contradictions resolved (which verdict/shape wins, and why)

Each row cites the reviews that disagree. "Wins" is the shape/verdict adopted in §4; the losing shape is not silently dropped — it is either corrected, demoted to an increment, or kept as a separate canonical where the reviews show different substances.

| # | Contradiction | Verdict / shape that wins | Why (citing reviews) |
|---|---|---|
|---|---|---|
| 3.1 | C-07: one `NodeIdentity` registry (algebra U-1) vs pattern-only per-module tables (internal U-I4, engine U-E2, inequalities U-I3, numeric U4). | **Pattern-only (U-057)**; U-054 registry kept separate. | Majority + U-054 already defines identity metadata; handler tables ≠ identity metadata. Merging would conflate dispatch semantics with `reserved`/`properties`. |
| 3.2 | S-09: new `BudgetLedger` (algebra) vs `BudgetLease` (internal) vs single iteration core (engine) vs `ResourceLimits` check (engine S-10). | **Lease (U-045)**; engine iteration core is a separate canonical (U-044); engine S-10 check is U-047. | Algebra review rejects `BudgetLedger` as re-invention of `CanonBudget` (`poly_canon.hpp:61-76`). Engine core is loop de-duplication, not a budget shape (internal U-I3). |
| 3.3 | T-12 vs engine S-10: both claim to be the typed-budget view. | **T-12 is the view; U-047 `check()` is the single place a ceiling becomes `LimitExceeded`.** | Engine review U-E3: "Engine S-10 and T-12 must not both be implemented." T-12 gains a memory field from U-047. |
| 3.4 | T-04: dense `Polynomial<Rational>` (baseline) vs sparse `std::map` template (numeric §8). | **Dense baseline (T-04)**; numeric sparse sketch rejected as a T-04 label. | Numeric review C: baseline explicitly keeps dense storage; sparse needs its own decision + proof, not a relabel. |
| 3.5 | `GateReport` shape: linalg `EigenGate`/`GateResult<EigenProof>`, engine `bool` gates, include-others ~25 restatements, umbrella sketch dropping `GateId`/`all_proven()`. | **Baseline T-06 shape only** (`GateId`/`GateStatus`/`FailureKind`; `all_proven()` derived). | Umbrella U-S2 / linalg U-L3 / include-symmath: `GateReport` exists nowhere in code; five+ divergent sketches. One definition, all cite it. |
| 3.6 | E-01 vs E-05 attribution: umbrella UMB-02 and several modules call `NotSupported` defaults "E-01". | **E-01 = split `ResourceLimit`; E-05 = `NotSupported` defaults.** | Umbrella U-S3 + `ERROR_TAXONOMY.md:63-88` vs `:138-145`. E-01 does not change defaults; it supplies `NotProven`/`Incomplete` for E-05 to use. |
| 3.7 | Parity: algebra `ParityProof { GateId … }` vs include-others §5 `ProvenParity`/`GateReport`. | **Header `GateReport`-backed shape (U-064)**; `ParityProof` deleted. | Algebra review §9 + U-4: `GateId` values invented for a type that exists only as a sketch; header supplies branding, `src/` supplies gate names. |
| 3.8 | T-19: new algebra-layer `RationalFunction` vs factory on existing `CanonRatForm` (internal §36). | **Neither yet — U-014 is NEEDS-TEST-FIRST.** | Algebra §10: `CanonRatForm { num, den }` already owns num/den (`poly_canon.hpp:298-301`); migrating unreduced-`KFrac` consumers behind an X-07 oracle is the only safe order. Decision gate, not a winner. |
| 3.9 | S-03 "first proven wins" vs `stuck_dispatch` deliberate partial acceptance (`solve.cpp:386-392`) and root-of fallback rationale. | **Partial acceptance preserved.** First-proven only *within* the proven set. | Solver review C-2. S-03 is therefore NEEDS-TEST-FIRST: pin order + partial semantics before making the chain a state machine. |
| 3.10 | Bare-ID collisions mistaken for duplicates: T-13, T-14, T-15, T-16, S-06, C-05, X-06, T-24, T-25, P-06, S-11, S-12, S-13, E-08. | **Renumber, do not merge** (except §2). Each meaning keeps its own U- number. | `ADDENDUM_PER_FILE.md` index; core review §Unification table; solver/linalg/numeric reviews: "REJECT *as numbered*, content survives under a renumbered ID." |
| 3.11 | `LinalgFold`: §5 literal-only `rational_value_of` vs §7 `canon_polynomial` version (linalg P-7). | **Undecided — pick one semantics and prove it.** | Linalg U-L5: cannot both be the shared owner; property-test against `vector_geometry.cpp:69-113` before deleting `rational_tree_value`. U-061 stays ACCEPT-WITH-CHANGES only with this gate. |
| 3.12 | Numeric T-24: §6 `ErrorBound{Rational…}` (Origin includes `Resolution`) vs §10 `ErrorBound{double…}` (variant, `Derivative`); P-06: three incompatible shapes (ODE/sum/root). | **One `TrackedValue` (dual-track) + P-06 as one base, per-face proofs.** | Numeric review D1/D2 + U2/U3. A single-value variant loses the dual exact+approx tracks `numv_combine` propagates; do not force one proof struct across ODE/sums/roots. |
| 3.13 | `LpResult`: linalg §2 `LpRefusal`+`NotProven` default vs include-others §31 `LpStatus::Undecided`+`failure=None`. | **Validated construction + typed refusal + one neutral status (`Undecided`), decided once.** | Linalg U-L6 + P-4 (cause count). §2's sketch defaults to a `FailureKind` that does not exist yet; §31's `Unknown` vs `Undecided` must be settled once. |
| 3.14 | E-08: `FailureMatrix` validation (include-core) vs trap-vs-`InvalidArgument` (include-others). | **Separate canonicals (U-071, U-072)** sharing only a decision gate. | Include-core U-14 calls them "three faces of one decision", but mechanisms differ (compile-time matrix checks vs `Result`-not-trap). Merging would hide the `nullptr`-reason key problem in U-071. Not unified — see §6. |
| 3.15 | P-04: core `UnprovenReason`+`stage` vs include-core §6 `EquivalenceRefusal`+`GateReport`. | **Core shape (U-063)**. | Include-core U-13: header sketch invents a second refusal type; core's reason set is already the right vocabulary. |
| 3.16 | T-14: core keeps `ComplexityFunction` signature + `evaluate_cost_checked` vs include-core §4 changes the signature. | **Core shape; U-004 NEEDS-TEST-FIRST.** | Include-core review §4 + core U-3: changing `leaf_count_cost` changes `simplify` candidate choice — pin first. Same pattern for T-13 `found`/`Rule` (core wins over `holds`/`AssumptionRule`) and S-07 `MachinePrecisionConfig` (core wins over invented `LimitsScope`). |
| 3.17 | Umbrella completeness: include-symmath UMB-09/23 ("includes everything, no proposal needed") vs include-others §51 (14 headers missing). | **U-053 wins; umbrella demoted to an index.** | Include-symmath review UMB-09: 58/94 includes, 36 missing, 14 non-core; UMB-23 is a blank proposal field. `FILE_TRACKER.md:442` already records supersession. include-symmath review U-S1. |
| 3.18 | Internal `AtomKeyScheme` (P-05 §43) vs recorded RatZ decision EQ-23 and C-01 single-entry thesis. | **`AtomKeyScheme` REJECTED; RatZ key scheme preserved.** | Internal review §43 + U-I10: `rat_z.cpp:30-36` — fusing domains would change which expressions match. Only the `PolynomialZeroVerdict` return change proceeds. |
| 3.19 | Partial publications labelled `BudgetExhausted` (algebra §§4,17) vs E-01 definition. | **`Incomplete` for partial-but-published; `BudgetExhausted` only for cut work.** | Algebra review D + `ERROR_TAXONOMY.md` E-01 jobs 1 vs 3. Algebra §4 `complete=false` sketch needs `Incomplete`, not `BudgetExhausted`. |
| 3.20 | `BoundedValue`: solver §4 rejects an `im` slot vs include-others §45 T-04 factory for `BoundedValue`. | **No `im` slot; factory only for the ordering invariant.** | Solver review C-3. Real-only projection (U-005) is deliberate; factory (header half) is compatible only if it does not add a complex slot. |
| 3.21 | `RootCertificate` dedup by `CanonicalKey` hash vs interval equality (inequalities §4 B). | **Interval equality; do not invent `Location`.** | Inequalities U-I7: reuse `IsolatedRealRoot`/`RationalInterval`; `CanonicalKey` is not defined for this purpose. U-027 also stays NEEDS-TEST-FIRST on the `numv_eval` matching experiment. |
| 3.22 | T-05 vs `SolveProvenance`: umbrella UMB-01/05 calls both "T-05". | **T-05 = internal `PublishResult<T>`; provenance out-params are a public projection, distinct mechanism.** | Umbrella U-S4 + `TYPES_AND_STATES.md:115-136` vs `solve.hpp:246-250`. Terminology unified, mechanisms kept apart. |
## 4. Sequencing — quick wins first, then structural (with dependencies)

Phases are gates, not calendar promises. A `NEEDS-TEST-FIRST` entry blocks only its dependents, not the whole phase. E-01 and T-06 definitions gate the most proposals; land their *vocabularies* (append-only kinds, single `GateReport` shape) before migrating call sites.

### Phase 0 — pinning tests and quick wins (S effort, no API-shape change)

1. **Pin first (NEEDS-TEST-FIRST gates, cheap):** T-03 equivalence (`CanonicalKey` vs `expr_equal`, internal §§13/26/52); T-08 count source (derive `kFnKindCount` from last enumerator / `Count` sentinel — core §28, umbrella UMB-14); U-074 §22 gap only (`hasProperty`↔`getNodeProperties`, flag combos — drop the §20 duplicate); U-004 pin `leaf_count_cost`/`simplify` candidate choice.

2. **Quick wins (ACCEPT / ACCEPT-WITH-CHANGES, S):** C-04 (sort-before-`unique` at `cardano_detail.cpp:506,559,580`); U-011 `PowerMergePolicy`; T-07 attempt-scoping checklist (`binomial_basis` accumulation); T-09 `PowerClass` table (replace four zero-power guards, incl. internal §39 — reuse, do not invent `classify_power`); U-042 delete dead shadow header; U-039 checked counter (conditional duplicate only); U-021 `EulerForm`; U-056 `FunctionOf` presentation arm.

3. **Vocabulary-only landings:** E-01 append (`BudgetExhausted`/`NotProven`/`Incomplete` + `failure_kind_name()` + `failure_matrix.hpp` registration — U-071 first, since new kinds must pass through the matrix); T-06 single definition frozen; U-069 `CanonRefusal` enum; U-045 lease API (behaviour-neutral). No call-site kind migration yet.

### Phase 1 — proof and taxonomy (M effort, additive)

- T-06 migrations one family at a time: engine first (decoupled), then `publish_basis`, `limit_detail`, `eigen` (U-061's `EigenResult` gate). P-01 (`ProofOrigin` derived from `GateReport`) and P-02 (constructive counts) follow the first gate family.

- E-02 typed refusals per face (matrix-first, `*_refusal_name()` per face; preserve per-face capacity reasons — numeric U8); E-05 neutralise `NotSupported` defaults only after E-01 kinds exist. U-013 `CanonResult` (variant, not `optional`+enum) + U-045 leases; C-02 extracted `radical_key()`; U-063 `EquivalenceVerdict`.

- U-057 dispatch-table *pattern* (one table per module, completeness check against the catalogued set); U-036 `ComponentwiseResult`; U-067 `SignPremise` + `PredicateKind::NonNegative` (with the global `assumptions.cpp` switch audit, inequalities U-I9).

### Phase 2 — structural types (L effort, consumer-by-consumer)

- T-01/T-02 `ClosedFormRoot`/`RootSet` in `solver_detail`, then `characteristic_basis` and the `SolutionSet` projection (reconcile solver §16 sketch — keep `order`, drop ad-hoc `proof` field — with baseline T-02). T-11 `OdeBasis`; S-02 publish pipeline; E-01 solver-first migration; U-016 `Factorization` (start from `RootScanVerdict`, completeness derived via T-06); U-017 `GaussianRational`; U-022 sign carrier; U-045/U-013/U-069 internal canonicalisation family.

- S-03 strategy chain **only after** its Phase-0/1 pins (order, `stuck_dispatch` partial semantics, algebra §4 `expand` behaviour). U-001 `TrailGuard` (two-push, after T-03 pin). U-038 definite-gate machine (after gate-order pin).

### Phase 3 — boundaries and owner decisions

- S-04 fallible builder (deserializer first, then generalise — pin abort reachability, core §28, first); T-10 branding (`VerifiedExpression` at publish points only, `MatrixIndex` at the UI boundary); C-03 `ZeroPolicy` (DEC decision: `simplify` BUG-21 convention as a *mode*, not a default); U-047 `ResourceLimits` passed-value (T-12 as view); U-035 `Callback`; S-05 esp32 port/stub/feature-flag decision + conformance tests on the 6 byte-identical files.

### Phase 4 — testability

- X-01 property kernels (seeded PRNG harness is a build, not a config change); U-076 harness + three matrices; U-073/U-074/X-06 family; X-02 coverage matrix as a generated report; X-03 mutation targets per defect class; X-04 fuzzing under `host-sanitize`; U-080 name-totality/header contract programme; U-079 `X-08` numeric oracle matrix **only after** U-024/U-068 shapes are settled (U-079 is NEEDS-TEST-FIRST).


**Dependency summary (critical path):** T-08 count source → T-08 registry → S-04/T-06 consumers · T-03 pin → T-03 → C-04/T-02/U-001 · E-01 vocabulary → U-071 matrix → E-02/E-05/U-013/U-069/U-045 · T-06 definition → P-01/P-02/U-022/U-064/U-068 · U-013+U-045 → U-014/U-063/U-066/U-055. Everything else in §5 is blocked on its own pin, listed there.

## 5. Blocked proposals — REJECT and NEEDS-TEST-FIRST (not implementation candidates)

### 5.1 Canonical REJECT (1)

| Canonical | Title | Blocker |
|---|---|
| U-075 | Dispatch-order / completeness property tests (solver) | **No proposal body exists** — only a registry row + tracker summary (solver review §14; `ADDENDUM_PER_FILE.md:900-904`). No before/after, impacts, alternatives, priority/effort of its own. Write the body (properties over `stuck_dispatch`/`solve_single_unknown` route order and `partial` translation, with generators/oracle) under its renumbered ID, or delete the registry entry. Do not implement a test suite from a registry row. |


### 5.2 Rejected increments / rejected-as-numbered (not canonical REJECTs)

These were rejected in a review but their *substance* survives in §4 under a corrected shape or a renumbered ID. Listed so the rejection is not lost when the parent is implemented.

| Rejected increment | Where rejected | Survives as |
|---|---|
|---|---|
| Algebra `BudgetLedger` as a new type (S-09 §§1,3,12) | algebra review (sub-increments) | U-045 lease on existing `CanonBudget` |
| `try_reciprocal` for `ef::reciprocal` (algebra §6) | algebra review (sub-increments) | Nothing — precondition already discharged by `ef::content_of(...)` |
| `OrderedPoly` template-over-order as first step (algebra §8) | algebra review §8 | `check_order()` debug assert first; template after U-020 oracle pin |
| Internal `AtomKeyScheme` (P-05 §43) | internal review §43 | U-066 verdict return only; RatZ decision preserved |
| `X-06` §20 `NodeIdentity` conformance body (core) | core review §20 | U-074 §22 gap only (`hasProperty` agreement + flag combos) |
| include-core §§22, 32, 34, 35 sketches (`optional` for reserved/invalid, non-`Count` handling) | include-core review | U-054 / U-008 with a `Result`/reserved-specific refusal, not bare `optional` |
| include-core §38 `NumericValue` factory sketch (misattributed to T-16) | include-core review | Bare-`optional` arithmetic concern only, under a new ID; factories already exist |
| include-others §36 `ode_advanced` default change (`NotSupported` → `Undecided`/`None`) | include-others review §36 | Gate/completeness part only, split and re-submit; defaults are correct for unimplemented faces |
| include-others §39 `NumericalResult` `Undecided` default sketch | include-others review §39 | E-05 direction with an explicit carrier (e.g. append-only `NumericStatus::Undecided`) — sketch had no carrier |
| All 7 solver new IDs, linalg T-24/S-11, internal 8, engine 6, include-core 8, include-others 8 as *numbered* | solver/linalg/internal/engine/include reviews | Same content under the U- numbers in §1 (except U-075, above) |
| include-symmath UMB-09/23 ("umbrella includes everything, no proposal") | include-symmath review | U-053 umbrella completeness; umbrella demoted to index |

### 5.3 NEEDS-TEST-FIRST (17) — with blockers

| Canonical | Priority / effort | Blocker (test / pin / decision first) |
|---|---|
| **T-03** | P0 / M | Prove `CanonicalKey` equality ≡ `expr_equal` semantics for `ExpTerm`/`Expression` (internal §§13,26,52: `exp_rules` fusion, `iterate` cycle history, `square_collapse` primary/secondary assignment) before any `DistinctSet` replaces a linear scan. |
| **T-08** | P0 / S | Derive a count source — `FnKind` has no `Count` sentinel (`kFnKindCount` does not exist; 29 values, `expression.hpp:114-172`). A `static_assert` cannot be written until then (core §28, umbrella UMB-14). |
| **S-03** | P1 / L | Pin strategy order and partial semantics: `stuck_dispatch` partial acceptance (`solve.cpp:386-392`), calculus §15 gate order / `inconclusive` position, algebra §4 `expand` behaviour for canon-cut inputs. Do not make "first proven wins" until pinned. |
| **U-004** | P1 / M | Pin `leaf_count_cost` (alias for node count) and its effect on `simplify` candidate choice (`complexity.cpp:34-36`) before changing the leaf definition; header §4 signature-change shape rejected in favour of core shape (§3.16). |
| **U-012** | P1 / L | Pin cycle/held/cap mappings, `BudgetId` (undefined), and E-01 dependency; `BetaStop` is defined twice (§7 vs §8) — unify to one enum in `term_apply.hpp` first. |
| **U-014** | P1 / M | Decide: `RationalFunction` as a factory on existing `CanonRatForm` or a new algebra-layer type; migrate `pv_leading_is_rational` (depends on unreduced `KFrac`) only behind an X-07/U-076 oracle. |
| **U-020** | P1 / L | Pin `groebner_verify(generators, groebner(generators)) == Valid` over QQ and GF(p) before the template-over-order migration; `check_order()` assert first. |
| **U-027** | P1 / M | Matching experiment: can `numv_eval` bound a radical candidate inside exactly one `RationalInterval` leaf? Reuse `IsolatedRealRoot`/`RationalInterval`; dedup by interval equality, not `CanonicalKey` hash. |
| **U-033** | P1 / L | Prove from `src/` whether `MatchResult::bind` detects duplicate names (header-unproven; field count is 10, not 11). Do not build factory-only `Pattern` on an unproven bind claim. |
| **U-044** | P1 / L | Pin pure-face vs core differences in null/history/budget semantics (`nest`/`nest_list` vs `*_core`) with U-076 tests before collapsing to one implementation. |
| **U-046** | P1 / L | Pin the `groebner_verify` oracle (QQ + GF(p)) and land with the `include-others` §4 header half (`GroebnerLimits`/`GroebnerResult` defaults) — not after it. |
| **U-050** | P1 / L | Pin X-06/U-074 first; fix the non-compilable `symbol_of` overload-by-return-type (§43) and sequence the six-ID bundle (S-12/T-15/C-05/S-04/T-10/T-08). |
| **U-055** | P1 / M | Strategy×case golden matrix for `proof_zero`/`residual_is_zero`/`residual_zero_basic` before folding into one oracle (weaker provers were strengthened because they measurably failed — solver C-1). Only the `ode_families.cpp` wrapper deletion is safe now. |
| **U-065** | P1 / M | Gate evidence is not exposed by `RuleResult` or `rewrite()`'s options. Add the evidence channel (or embed T-06 `GateReport`) before building the `AppliedRule` trail; `bool assumptions_used` is not a proof. |
| **U-070** | P1 / M | ⚠ Partial, no standalone body. Split `Diverged`/`StepFloor`: stagnation vs pole is unvalidated (numeric review B2/B1). Test the split before mapping to `SingularityEncountered`; sequence after E-01. |
| **U-073** | P1 / M | Define the oracle/face/generator: `differentiate∘integrate` identity is for the indefinite face, not definite `Closed`; E-01 kinds are `BudgetExhausted`/`NotProven`/`Incomplete`, not `Divergent`/`NotSupported`. |
| **U-079** | — / — | ⚠ Gap, no body. Define cells (quadrature/ODE/roots/sums/`numv` × tolerance × refusal kind), tolerance source and baseline counts first; mpmath/SymPy as test-oracles only. |
## 6. What could not be unified (and why)

- **Same bare ID, different substances (kept separate).** T-13 (×3: `AssumptionVerdict` / `AlgebraicWitness` / `PathScopedTrail`), T-14 (×2), T-15 (×2), T-16 (×2), S-06 (×3), C-05 (×2: `NodeIdentityInfo` vs residual-zero oracle), T-24 (×3), T-25 (×2), P-06 (×2), S-11 (×2: `LinalgOptions` vs `QuadratureAttempt`), S-12 (×2: projection defaults vs compatibility-`Assumptions` honesty), S-13 (×2), E-08 (×2), X-06 (×3: conformance / pole-oracle / dispatch-order), T-27/T-28/T-29/T-30 (×2 each, include-core vs include-others). Reviews explicitly say "unrelated — renumber" for these (internal §3.4, linalg U-L1, include-others U-12). Merging them would invent a type that no module proposed.

- **P-05 (×3) and X-07/X-06 families.** P-05 carriers (`ParityProof` / `RewriteProof` / `PolynomialZeroVerdict`) share only the E-01 refusal vocabulary and T-06 `GateReport` (internal U-I9, engine U-E5) — proof *carriers* stay separate. X-07 was merged only as a harness (§2); X-06 was **not** merged: core and calculus have bodies, solver (U-075) has none, and the reviews say renumber + shared harness only (calculus U-3/U-11, core review). U-068 numeric P-06 is a per-face *family* (ODE/sum/root), not one struct (numeric U2).

- **Decision-gated, not yet decidable from the reviews.** U-014 (`CanonRatForm` factory vs new type), U-061 (`LinalgFold` semantics), U-024 numeric `TrackedValue` magnitude/dual-track, C-03 `ZeroPolicy` (`simplify` mode), S-05 esp32 port/stub/feature-flag policy, U-055 oracle folding. Each is recorded as a gate in §5.3 / §3, not resolved by fiat in this document.

- **⚠ Gap / partial proposals kept as gaps.** U-075 (solver X-06, REJECT), U-079 (numeric X-08), U-070 (numeric E-07), U-029 (`Variable`, no standalone definition — §§13–14 applications only), C-10 (U-062, merged into U-080; its definition is the §24 discipline + applications, no standalone section). Their missing before/after/impacts/alternatives are stated, not invented, per the addendum's own rule.

- **Phantom reuses excluded.** IDs that appear only in a module doc's closing "reused IDs" list with no section proposing them (core: T-03, C-03, P-01, T-10, X-03, X-04; internal: S-01, C-02, P-02, P-03, E-05, X-02, X-03, X-04, T-07) are **not** counted as proposals of that module; they are covered once, as baseline canonicals. Mislabelled reuses were corrected, not kept: internal T-10 (`linear_index` handles) → lifetime/handle concern, not branding; internal §45 S-02 → budget-lease plumbing, not the publish pipeline.

## 7. Summary table (all 107 unified canonical proposals)

Verdict, priority and effort are the unified verdicts (§2–§5). `—` for priority/effort means the source stated none (U-075, U-079) — a gap, not a default.

| Canonical ID | Unified title | Source modules / old IDs | Verdict | Priority | Effort | Dependencies |
|---|---|---|---|---|---|---|
| **T-01** | `ClosedFormRoot` variant (root form as type) | T-01 (baseline: TYPES_AND_STATES) | ACCEPT-WITH-CHANGES | P0 | L | T-02, S-03 |
| **T-02** | `RootSet` (distinct root + multiplicity) | T-02 (baseline) | ACCEPT-WITH-CHANGES | P0 | L | T-01, T-03 |
| **T-03** | `CanonicalKey` + `DistinctSet` | T-03 (baseline) | NEEDS-TEST-FIRST | P0 | M | — (equivalence pin is the gate) |
| **T-04** | `Polynomial<Rational>` / `DensePoly` invariant wrapper | T-04 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-03 |
| **T-05** | `PublishResult<T>` / publish as value | T-05 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-06, S-02 |
| **T-06** | `GateReport` / `ProofReport` (single definition) | T-06 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | E-01 (GateResult carries FailureKind) |
| **T-07** | `AttemptScope` / per-attempt RAII state | T-07 (baseline) | ACCEPT-WITH-CHANGES | P0 | S | — |
| **T-08** | `FnKind` registry + `static_assert` | T-08 (baseline) | NEEDS-TEST-FIRST | P0 | S | count source (see blocker) |
| **T-09** | `PowerClass` (single power classification) | T-09 (baseline) | ACCEPT-WITH-CHANGES | P0 | S | — |
| **T-10** | Branded expression / index types | T-10 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-06 (VerifiedExpression) |
| **T-11** | `OdeBasis` invariant type + generalized `RootProof` | T-11 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-01, T-02, T-06, P-02 |
| **T-12** | `ResourceBudget` (typed caps) | T-12 (baseline) | ACCEPT-WITH-CHANGES | P2 | S/M | E-01, U-047 (memory field) |
| **S-01** | Deflation loop as explicit state machine | S-01 (baseline) | ACCEPT-WITH-CHANGES | P0 | S | T-07 |
| **S-02** | Publish pipeline: Propose → Verify → Publish/Refuse | S-02 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-05, T-06 |
| **S-03** | Fallback cascade as ordered strategy chain | S-03 (baseline) | NEEDS-TEST-FIRST | P1 | L | T-06, E-03; pin strategy order first |
| **S-04** | Fallible construction boundary (deserializer / builder) | S-04 (baseline) | ACCEPT-WITH-CHANGES | P0 | M | U-006, T-08 |
| **S-05** | esp32 divergence boundary (owner decision) | S-05 (baseline) | ACCEPT-WITH-CHANGES | P2 | L | owner decision (see blocker) |
| **C-01** | Single canonicalization entry | C-01 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-03, C-02 |
| **C-02** | Radical key normalization (extracted `radical_key()`) | C-02 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | C-01 |
| **C-03** | Zero/absorption policy as a parameter (`ZeroPolicy`) | C-03 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-09; DEC decision on `simplify` mode |
| **C-04** | Dedup discipline: sort before `std::unique` / `DistinctSet` | C-04 (baseline) | ACCEPT-WITH-CHANGES | P0 | S | T-03 (preferred end state) |
| **P-01** | Proof as derived report, not asserted flag | P-01 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-06 |
| **P-02** | Completeness requires a constructive count | P-02 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-02, T-11, T-06 |
| **P-03** | Sign / parity proof as a report | P-03 (baseline) | ACCEPT-WITH-CHANGES | P1 | S | T-06, U-022 |
| **E-01** | Split `ResourceLimit` (append-only) | E-01 (baseline: ERROR_TAXONOMY) | ACCEPT-WITH-CHANGES | P1 | L | U-071 (matrix), `failure_kind_name()` |
| **E-02** | Typed refusal enums / gate reporting (per face) | E-02 (baseline) | ACCEPT-WITH-CHANGES | P1 | S/M | E-01, T-06; matrix-first |
| **E-03** | One `AttemptResult` shape (internal strategy chains) | E-03 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-06, E-01, S-03 |
| **E-04** | Numeric stop reasons are not resources (`Halt` split) | E-04 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | E-01, U-070, U-049 |
| **E-05** | `NotSupported` defaults → `NotProven`/`Incomplete` | E-05 (baseline) | ACCEPT-WITH-CHANGES | P1 | S | E-01 |
| **X-01** | Property tests for pure kernels (per module) | X-01 (baseline: TEST_STRATEGY) | ACCEPT-WITH-CHANGES | P1 | M | seeded PRNG harness (new) |
| **X-02** | Coverage matrix: class × order × root type | X-02 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | T-01, T-02 |
| **X-03** | Mutation testing of the solver (defect-class targets) | X-03 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | X-01 |
| **X-04** | Fuzzing seeds (untrusted-input boundaries) | X-04 (baseline) | ACCEPT-WITH-CHANGES | P1 | M | S-04 |
| **X-05** | Testability map (how each proposal changes testability) | X-05 (baseline) | ACCEPT | P1 | S | — (index, no standalone work) |
| **U-001** | `PathScopedTrail` / `TrailGuard` (calculus) | T-13 (calculus) [U-001] | ACCEPT-WITH-CHANGES | P1 | M | T-03, T-07, T-12; two-push guard |
| **U-002** | `AssumptionVerdict` (core) | T-13 (core) [U-002] | ACCEPT-WITH-CHANGES | P1 | M | E-02, P-03; header half `include-core` §2 |
| **U-003** | `AlgebraicWitness` separation (solver) | T-13 (solver) [U-003] | ACCEPT-WITH-CHANGES | P1 | S | header half `include-others` §44 |
| **U-004** | `CostVerdict` + `FootprintReport` (core) | T-14 (core) [U-004] | NEEDS-TEST-FIRST | P1 | M | T-12, X-01; pin `leaf_count_cost` first |
| **U-005** | `NumericProjection` (solver) | T-14 (solver) [U-005] | ACCEPT-WITH-CHANGES | P1 | M | E-01, T-06; header half `include-others` §45 |
| **U-006** | Fallible payload accessors (`try_*`) (core) | T-15 (core) [U-006] | ACCEPT-WITH-CHANGES | P1 | M | S-04, U-054 |
| **U-007** | `TrigCompleteness` proof carrier (solver) | T-15 (solver) [U-007] | ACCEPT-WITH-CHANGES | P1 | M | T-06, P-02; both rational-proxy sites |
| **U-008** | Typed scalar payloads (`HoldKind` etc.) (core) | T-16 (core) [U-008] | ACCEPT-WITH-CHANGES | P1 | M | U-006, S-04 |
| **U-009** | `QuadraticField<Q(√D)>` (solver) | T-16 (solver) [U-009] | ACCEPT-WITH-CHANGES | P1 | M | T-06 (verification chain) |
| **U-010** | `IntervalResult` (core) | T-17 (core) [U-010] | ACCEPT-WITH-CHANGES | P1 | M | E-01, T-12 |
| **U-011** | `PowerMergePolicy` (algebra) | T-18 (algebra) [U-011] | ACCEPT | P1 | M | — |
| **U-012** | `StopRecord` / `StopCause` (engine) | T-18 (engine) [U-012] | NEEDS-TEST-FIRST | P1 | L | E-01, T-06; pin cycle/held/cap mappings first |
| **U-013** | `CanonResult<T>` / `CanonOutcome` (internal) | T-18 (internal) [U-013] | ACCEPT-WITH-CHANGES | P0 | L | U-069, U-045 |
| **U-014** | `RationalFunction` (algebra) | T-19 (algebra) [U-014] | NEEDS-TEST-FIRST | P1 | M | U-013, U-060, U-076; decide `CanonRatForm` owner first |
| **U-015** | Explicit `AtomRegistry` (internal) | T-19 (internal) [U-015] | ACCEPT-WITH-CHANGES | P1 | L | U-013, U-045 |
| **U-016** | `Factorization` (algebra) | T-20 (algebra) [U-016] | ACCEPT-WITH-CHANGES | P1 | M | T-06, E-01; start from `RootScanVerdict` |
| **U-017** | Single `GaussianRational` (internal) | T-20 (internal) [U-017] | ACCEPT-WITH-CHANGES | P1 | M | U-013, T-12 |
| **U-018** | `FieldElement<F>` (algebra) | T-21 (algebra) [U-018] | ACCEPT-WITH-CHANGES | P1 | L | U-020, U-046; `check_order()` first |
| **U-020** | `OrderedSparsePoly` / `OrderedPoly` (algebra) | T-22 (algebra) [U-020] | NEEDS-TEST-FIRST | P1 | L | U-018; pin `groebner_verify` oracle first |
| **U-021** | `EulerForm` (algebra) | T-23 (algebra) [U-021] | ACCEPT-WITH-CHANGES | P1 | M | — |
| **U-022** | Sign carrier: `SignAlgebra` + `SignVerdict`, with `RealSignVerdict` projection | T-24 (inequalities) [U-022]; T-21 (internal) [U-019] | ACCEPT-WITH-CHANGES | P0 | M | T-06, T-09, P-03, E-01 |
| **U-023** | `SimplexTableau` invariant wrapper + `PivotDecision` (linalg) | T-24 (linalg) [U-023] | ACCEPT-WITH-CHANGES | P1 | S | E-01; single `build()` signature |
| **U-024** | `TrackedValue` / `ErrorBound` (numeric) | T-24 (numeric) [U-024] | ACCEPT-WITH-CHANGES | P1 | M | T-06, E-04; reconcile §§6/10 first |
| **U-025** | Validated `InequalityConstraint` construction (inequalities) | T-25 (inequalities) [U-025] | ACCEPT-WITH-CHANGES | P1 | M | X-01 |
| **U-026** | `BindingSet` (numeric) | T-25 (numeric) [U-026] | ACCEPT-WITH-CHANGES | P2 | S | narrow: `sample_double_with` only |
| **U-027** | `RootCertificate` / certified critical boundary (inequalities) | T-26 (inequalities) [U-027] | NEEDS-TEST-FIRST | P1 | M | T-01, T-06; interval-equality dedup |
| **U-028** | `ValidatedHead` (include-core) | T-27 (include-core) [U-028] | ACCEPT-WITH-CHANGES | P1 | M | U-054 (first) |
| **U-029** | `Variable` branded type (include-others) | T-27 (include-others) [U-029] | ACCEPT-WITH-CHANGES | P1 | M | U-025; reuse `DuplicateRangeVariable` |
| **U-030** | `AttributeSet` (include-core) | T-28 (include-core) [U-030] | ACCEPT-WITH-CHANGES | P2 | S | T-03 |
| **U-031** | `QueryResult<T>` (include-others) | T-28 (include-others) [U-031] | ACCEPT-WITH-CHANGES | P1 | M | E-05, E-01; do not merge with U-030 |
| **U-032** | `ConstantKind` (include-core) | T-29 (include-core) [U-032] | ACCEPT-WITH-CHANGES | P2 | S | — |
| **U-033** | Factory-only, kind-variant `Pattern` (include-others) | T-29 (include-others) [U-033] | NEEDS-TEST-FIRST | P1 | L | prove `MatchResult::bind` duplicate behaviour first |
| **U-034** | `ValidatedIndex` (include-core) | T-30 (include-core) [U-034] | ACCEPT-WITH-CHANGES | P2 | S | — |
| **U-035** | One unified `Callback` (include-others) | T-30 (include-others) [U-035] | ACCEPT-WITH-CHANGES | P1 | L | U-047, U-044 (header/engine scope) |
| **U-036** | `ComponentwiseResult<T>` (include-others) | T-31 (include-others) [U-036] | ACCEPT-WITH-CHANGES | P1 | M | T-06, E-05; `src/calculus` §§3,4,11,23 |
| **U-037** | `SealedLimbs` (include-core) | T-33 (include-core) [U-037] | ACCEPT-WITH-CHANGES | P2 | M | U-041 (pow budget), T-12 |
| **U-038** | Definite-integration gate pipeline as state machine (calculus) | S-06 (calculus) [U-038] | ACCEPT-WITH-CHANGES | P1 | L | T-06, S-02, S-03; pin gate order first |
| **U-039** | Checked `IdentifierGenerator` counter (core) | S-06 (core) [U-039] | ACCEPT-WITH-CHANGES | P2 | S | —; header half `include-core` §15 |
| **U-040** | Classification as decision value (solver) | S-06 (solver) [U-040] | ACCEPT-WITH-CHANGES | P1 | M | — |
| **U-041** | Explicit mutable-global / single-thread contract (core) | S-07 (core) [U-041] | ACCEPT-WITH-CHANGES | P2 | M | T-12; two effort tracks (§16/§18) |
| **U-042** | Delete dead shadow header `src/core/identifier.hpp` (core) | S-08 (core) [U-042] | ACCEPT-WITH-CHANGES | P2 | S | — |
| **U-044** | Single iteration core (engine) — loop de-duplication | S-09 (engine) [U-044] | NEEDS-TEST-FIRST | P1 | L | U-012, U-076; do not merge into U-045 |
| **U-045** | `CanonBudget` sub-allocation / `BudgetLease` + `exhaustion_kind()` | S-09 (internal) [U-045]; S-09 (algebra) [U-043] | ACCEPT-WITH-CHANGES | P0 | L | U-013, U-069; algebra `BudgetLedger` dropped (see §2) |
| **U-046** | `GroebnerComputation` RAII owner (algebra) | S-10 (algebra) [U-046] | NEEDS-TEST-FIRST | P1 | L | U-018, U-020; pin oracle + header half first |
| **U-047** | `ResourceLimits` as passed value / `LimitsScope` (engine) | S-10 (engine) [U-047] | ACCEPT-WITH-CHANGES | P2 | M | T-12; not both with T-12 |
| **U-048** | `LinalgOptions` honesty: thread or narrow (linalg) | S-11 (linalg) [U-048] | ACCEPT-WITH-CHANGES | P1 | M | E-01, E-05, T-12; narrow first |
| **U-049** | `QuadratureAttempt` (numeric) | S-11 (numeric) [U-049] | ACCEPT-WITH-CHANGES | P1 | M | E-04, E-01, U-070; severity-rank merge |
| **U-050** | Projection contract (`*_of`/`*_value` → `optional`/`Result`) (include-core) | S-12 (include-core) [U-050] | NEEDS-TEST-FIRST | P1 | L | U-006, S-04, U-074; pin X-06 first |
| **U-051** | Compatibility-`Assumptions` honesty (include-others) | S-12 (include-others) [U-051] | ACCEPT-WITH-CHANGES | P1 | S | E-01, U-080; do not merge with U-050 |
| **U-052** | `ApiSurfaceMarker` (include-core) | S-13 (include-core) [U-052] | ACCEPT-WITH-CHANGES | P2 | S | U-080 |
| **U-053** | Umbrella completeness (`symmath.hpp`) (include-others) | S-13 (include-others) [U-053] | ACCEPT-WITH-CHANGES | P1 | S | U-080; umbrella demoted to index |
| **U-054** | Single payload-dispatch table `NodeIdentityInfo` (core) | C-05 (core) [U-054] | ACCEPT-WITH-CHANGES | P1 | L | U-074, U-006; header halves `include-core` §§22,25–36 |
| **U-055** | Single residual-zero oracle `prove_zero` (solver) | C-05 (solver) [U-055] | NEEDS-TEST-FIRST | P1 | M | T-06, U-013, E-01; golden matrix first |
| **U-056** | Total presentation tables (core) | C-06 (core) [U-056] | ACCEPT-WITH-CHANGES | P1 | S | U-080 (totality check) |
| **U-057** | Dispatch-table pattern (per-module tables) — unified C-07 | C-07 (algebra) [U-057]; C-07 (engine) [U-058]; C-07 (internal) [U-059] | ACCEPT-WITH-CHANGES | P1 | M | U-054 (consult, not replace), U-076 |
| **U-060** | Single monomial-content / distinct-atom owner (algebra) | C-08 (algebra) [U-060] | ACCEPT-WITH-CHANGES | P1 | M | T-03, U-014, U-015 |
| **U-061** | Single `LinalgFold` owner (linalg) | C-09 (linalg) [U-061] | ACCEPT-WITH-CHANGES | P1 | M | T-10, X-01; pick one semantics first |
| **U-063** | `EquivalenceVerdict` (core) | P-04 (core) [U-063] | ACCEPT-WITH-CHANGES | P1 | M | U-013, U-045, T-09 |
| **U-064** | Parity proof (`GateReport`-backed `ParityReport`) (algebra) | P-05 (algebra) [U-064] | ACCEPT-WITH-CHANGES | P1 | S | T-06, P-03; header half `include-others` §5 |
| **U-065** | `RewriteProof` / `AppliedRule` trail (engine) | P-05 (engine) [U-065] | NEEDS-TEST-FIRST | P1 | M | U-012, T-06; expose gate evidence first |
| **U-066** | `PolynomialZeroVerdict` / `EqualityVerdict` (internal) | P-05 (internal) [U-066] | ACCEPT-WITH-CHANGES | P1 | L | U-013, U-045, E-01; `AtomKeyScheme` rejected |
| **U-067** | `SignPremise` publication (inequalities) | P-06 (inequalities) [U-067] | ACCEPT-WITH-CHANGES | P1 | M | U-022, E-02, E-03 |
| **U-068** | Numeric convergence proof family (per-face) (numeric) | P-06 (numeric) [U-068] | ACCEPT-WITH-CHANGES | P1 | M | T-06, U-024, U-070; one base, per-face proofs |
| **U-069** | `CanonRefusal` (internal) | E-06 (internal) [U-069] | ACCEPT-WITH-CHANGES | P0 | L | U-013 |
| **U-070** | `SingularityEncountered` (numeric) | E-07 (numeric) [U-070] | NEEDS-TEST-FIRST | P1 | M | E-01, U-049, U-068; pole vs stagnation split first |
| **U-071** | `FailureMatrix` validation (include-core) | E-08 (include-core) [U-071] | ACCEPT-WITH-CHANGES | P1 | M | E-01, U-080 |
| **U-072** | Trap (`reject`) vs `FailureKind::InvalidArgument` (include-others) | E-08 (include-others) [U-072] | ACCEPT-WITH-CHANGES | P1 | M | U-031, S-04 |
| **U-073** | Pole / oracle property matrix (calculus) | X-06 (calculus) [U-073] | NEEDS-TEST-FIRST | P1 | M | X-01, S-03, T-06; define oracle/generator first |
| **U-074** | `NodeIdentity` conformance property test (core) | X-06 (core) [U-074] | ACCEPT-WITH-CHANGES | P1 | M | U-054; §22 gap only (see §5) |
| **U-075** | Dispatch-order / completeness property tests (solver) | X-06 (solver) [U-075] | REJECT | — | — | S-03, T-02; write a body first (see §5) |
| **U-076** | Property-test harness, three domain matrices (algebra/internal/engine) | X-07 (algebra) [U-076]; X-07 (engine) [U-077]; X-07 (internal) [U-078] | ACCEPT-WITH-CHANGES | P1 | M | X-01; shared harness, separate matrices |
| **U-079** | Numeric oracle matrix (numeric) | X-08 (numeric) [U-079] | NEEDS-TEST-FIRST | — | — | X-01, X-02, U-024, U-068; define cells first |
| **U-080** | Name-totality + header contract programme (incl. C-10 discipline) | X-09 (include-core) [U-080]; X-09 (include-others) [U-081]; C-10 (include-others) [U-062] | ACCEPT-WITH-CHANGES | P1 | S | U-052, U-053, U-071 |

## Verification

- Registry: 34 baseline + 81 new `(ID, module)` pairs (U-001…U-081), each appearing exactly once in §1. Unified total: **107** (81 − 8 merged-away = 73 new-unified, + 34 baseline). Tally: 2 ACCEPT, 87 ACCEPT-WITH-CHANGES, 17 NEEDS-TEST-FIRST, 1 REJECT.

- Merged groups (5, §2): U-057 (3 sources), U-045 (2), U-076 (3), U-080 (3), U-022 (2) — each supported by a named review unification candidate. No other merge is claimed.

- Documentation only: only `docs/critical-analysis/UNIFIED_PROPOSALS.md` was created. `git status --short` after writing should show only this new file added to the pre-existing untracked entries.

