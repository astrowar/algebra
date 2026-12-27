# Critical review — `include-symmath` (umbrella / batch overview)

## Scope, method, and honesty limits

- **Reviewed document:** `docs/architecture/modules/include-symmath.md`
  (111 lines). **Covered source:** `include/symmath/` — re-derived
  inventory: **95 files, 13,803 LOC** (`find include/symmath -type f | sort`;
  `wc -l`). The module doc's header claims **95 files, 13,825 LOC** — file
  count correct, LOC **wrong by 22**.
- **Method:** `docs/critical-analysis/PROMPT.md` read first and followed
  as far as the user's single-output constraint permits. `git status
  --short` run first: pre-existing untracked `coverage-asan/`,
  `docs/critical-analysis/reviews/`, `tools/mutation/repl_results_*.json`
  — preserved; only this file was created.
- **Deviation from PROMPT §1:** the user mandated *only*
  `docs/critical-analysis/reviews/include-symmath.md` as output, so no
  tracker fragment was created. Note the module doc itself says
  "(95 files, 13825 LOC — see tracker for exact per-file LOC)" but
  `docs/architecture/trackers/include-symmath.md` **does not exist**
  (trackers present: `include-core.md`, `include-others.md`, `src-*`).
- **What was actually read:** `include/symmath/symmath.hpp` (whole, 83
  lines); `include/symmath/core/failure.hpp` and
  `include/symmath/core/proof_origin.hpp` (whole); `include/symmath/
  solver/ode_exact.hpp` (whole); `include/symmath/solver/solve.hpp`
  lines 1–170 and 240–318; `include/symmath/core/expression.hpp`
  lines 100–210; `include/symmath/core/identifier_generator.hpp`
  (whole); `include/symmath/engine/status.hpp` (whole);
  `src/core/serialization.cpp` lines 1–70; targeted ranges of
  `calculus/{series,limit,integrate}.hpp`, `algebra/parity.hpp`,
  `inequalities/analysis.hpp`, `numeric/result.hpp`, `linalg/eigen.hpp`,
  `solver/numeric.hpp`; plus `grep`/`awk` scans over `include/`, `src/`,
  `esp32/`, and the baseline catalogues
  `docs/architecture/TYPES_AND_STATES.md` and `ERROR_TAXONOMY.md`.
  **I did not read all 95 headers in full.** Per-file-table verdicts
  below therefore assess the *delegation claim and spot-checked
  citations*, not a file-by-file audit — that audit is the job of
  `include-core.md` / `include-others.md` (see U-S1). No claim below
  rests on a file I did not read or grep for the cited line.
- **Proposal enumeration:** this module doc has no numbered per-file
  proposals. It is a thematic batch overview. I enumerate **25
  checkable assertions/proposals** (UMB-01…UMB-25) from §§(a)–(e),
  the per-file table, the Before/After sketch, and the
  Impacts/Alternatives/Effort paragraph. All nine IDs it uses
  (T-05, T-06, E-01, E-02, T-08, T-10, C-03, T-12, S-05) are
  **reused baseline IDs** defined in `TYPES_AND_STATES.md` /
  `ERROR_TAXONOMY.md` — the doc defines none of them locally. That
  is not itself a collision, but it means most verdicts below are
  "correct direction, wrong restatement of the baseline definition"
  rather than "new proposal accepted."

## Verdict counts

| Verdict | Count | IDs |
|---|---|---|
| ACCEPT | **0** | — (no proposal survives verbatim) |
| ACCEPT-WITH-CHANGES | **19** | UMB-01–08, 10–12, 15–18, 20–22, 25 |
| REJECT | **2** | UMB-09, UMB-23 |
| NEEDS-TEST-FIRST | **4** | UMB-13, UMB-14, UMB-19, UMB-24 |

**Problems found: 15 material** (P-1…P-15 in §3). **Unification
candidates: 12** (U-S1…U-S12 in §4).

## 1. Per-proposal verdicts

### §(a) Data model

| ID | Proposal (as written) | Verdict | Evidence |
|---|---|---|---|
| UMB-01 | Result struct with `FailureKind` + `bool` flags (`solve.hpp` `SolutionSet`/`ReductionResult`, `ode_exact.hpp`, `series.hpp`, `limit.hpp`, `eigen.hpp`, `numeric/result.hpp`) → T-05/T-06 | **ACCEPT-WITH-CHANGES** | Real proof-bool exemplars: `ode_exact.hpp:172` `residual_verified`, `algebra/parity.hpp:42` `verified`. But `SolutionSet` (`solve.hpp:151`) and `ReductionResult` (`solve.hpp:110`) have **no bool proof flag** — only `FailureKind`/`ProofOrigin`/`resolved()`. Defaults are not uniform either: `limit.hpp:76`, `numeric/result.hpp:63` default `failure` to `None`, not the pattern implied. And **T-05 in `TYPES_AND_STATES.md:115-136` is `PublishResult<T>` for internal `publish_*` functions**, not a public-result-struct migration — the doc conflates the two. Fix scope to the actual bool-carriers and map T-05 to its baseline meaning. |
| UMB-02 | `failure` default `NotSupported` (`eigen.hpp:31`, `numeric/*`, `solver/numeric.hpp:36,81`, `series.hpp:136,190`) → distinguish via **E-01** (`NotProven` vs `NotSupported`) | **ACCEPT-WITH-CHANGES** | Cited lines all verify (`eigen.hpp:31`, `solver/numeric.hpp:36,81`, `series.hpp:136,190`). But "numeric/*" is false as a blanket: `numeric/result.hpp:63` defaults to `None`; the doc also misses the larger population (`linalg/solve.hpp:58,78,90,101,158,175`, `numeric/ode_advanced.hpp:99,151,180,204`, `numeric/{integrate:33,ode:95,optimize:31,sum:40,roots:37,69}`, `algebra/{factor:60,polynomial:207}`, `calculus/sum_product.hpp:160,200,230`). **Attribution is wrong:** E-01 (`ERROR_TAXONOMY.md:63-88`) splits `ResourceLimit` into `BudgetExhausted`/`NotProven`/`Incomplete`; it does not change `NotSupported` defaults — that is **E-05** (`ERROR_TAXONOMY.md:138-145`), which the doc never mentions. |
| UMB-03 | `solver/ode_exact.hpp:144` (`OdeClassificationResult`) `ok`+`reason` enum is the good pattern → extend via E-02 instead of `const char* reason` | **ACCEPT-WITH-CHANGES** | Citation exact (`ode_exact.hpp:144-148`: `bool ok`, `OdeClassificationReason reason`). But the "instead of `const char*`" framing overstates the gap: typed refusals already exist elsewhere — `IntegrationRefusal` (`calculus/integrate.hpp:112`), `SolveRefusal` (`solver/solve.hpp:70`), `definite_refusal_name()` etc. E-02 rule (3) (`ERROR_TAXONOMY.md:110-112`) explicitly keeps `const char* reason` on `FrontierReport` and *adds* a report channel; the doc should say which faces still use bare strings, with lines. |
| UMB-04 | Append-only refusal enums (`solver/solve.hpp:52` `SolveRefusal`, `integrate.hpp` `IntegrationRefusal`, `proof_origin.hpp`) → E-01/E-02 | **ACCEPT-WITH-CHANGES** | Substantively right; `proof_origin.hpp:13-29` append-only rules verify. **Citation wrong:** `solve.hpp:52` is the start of a comment block; the enum is at `solve.hpp:70`. `IntegrationRefusal` is at `integrate.hpp:112` (doc gives no line). |
| UMB-05 | `*_report` provenance: `solve.hpp:255-285` (`SolveProvenance`), `core/failure.hpp:71` (`FrontierReport`) good, but lossy `solve_values`/`find_instance` first → T-05 | **ACCEPT-WITH-CHANGES** | Order claim true (`solve_values` declared before `solve_values_report`; `find_instance` before `find_instance_report`). **Both citations off:** `SolveProvenance` is `solve.hpp:246-250` (255–285 is `solve_values` + `solve_values_report` declarations); `FrontierReport` is `failure.hpp:74`, not 71. T-05 mapping wrong as in UMB-01 — provenance out-params are not `PublishResult`. Note `failure.hpp:11-18` already canonizes `*_report` as the house channel; the doc presents it as merely "good." |
| UMB-06 | `Operation`/`OdeClass`/`SpecialFunction` registries are single-source name tables (good); `FnKind` in `core/expression.hpp` "lacks the same discipline" → T-08 | **ACCEPT-WITH-CHANGES** | **Locus misdiagnosed.** `FnKind` *does* have the name discipline: `fn_kind_name`/`fn_kind_of`/`catalog_fn_names` declared at `expression.hpp:179-190`, implemented as one derived switch in `src/core/expression.cpp:139-195` (single source of truth). The real defect is in `src/core/serialization.cpp:21,34` — two hand-synced `std::array<FnKind, 29>` tables, exactly as baseline T-08 states (`TYPES_AND_STATES.md:178-188`). A header-level fix would miss it. Restate against `serialization.cpp`. |

### §(b) State

| ID | Proposal | Verdict | Evidence |
|---|---|---|---|
| UMB-07 | "No header-level mutable state. `SYMMATH_API` declarations only. `identifier_generator.hpp` is explicitly stateless." | **ACCEPT-WITH-CHANGES** | Grep: no `mutable` anywhere in `include/symmath/`; only `static constexpr` constants and static factories. Substance true. Wording imprecise: `IdentifierGenerator` holds `base_`/`counter_` (`identifier_generator.hpp:58-59`) with `const generate()`/`advance()` (`:48,54`) — *no global/mutable state*, not "explicitly stateless" (header comment says "sem estado global", line 7). No proposal needed; fix the adjective. |

### §(c) Boundaries

| ID | Proposal | Verdict | Evidence |
|---|---|---|---|
| UMB-08 | Additive-only public headers (house rule, "repeated in `failure.hpp` and `proof_origin.hpp`"); all proposals respect it | **ACCEPT-WITH-CHANGES** | `proof_origin.hpp:13-29` and `symmath.hpp:73,79` (DEC-35) verify; `failure.hpp:62` says "Additive-only" only for the `FrontierReport` section, not as a general header rule. More importantly, the doc's own Before/After (UMB-24) **removes** `residual_verified` instead of adding beside it — contradicting the claim that all proposals respect it. |
| UMB-09 | "`symmath.hpp` (83 LOC umbrella) includes everything — no modular inclusion discipline, but that is a build/embedded concern (gc-sections), not a type-safety one. The esp32 build uses `slim_stubs.cpp` instead." | **REJECT** | **Factually false.** `symmath.hpp` has **58 direct `#include`s** for **94 other headers**: 36 missing, including **14 non-core** (`algebra/parity.hpp`, `calculus/{continuity,rational_shape,vector_ops}.hpp`, all four `inequalities/*.hpp`, `linalg/vector_geometry.hpp`, `numeric/result.hpp`, `solver/{algebraic,ode_exact,recurrence,root_isolation}.hpp`) — confirmed by scripted diff. `symmath.hpp:3` claims "Ponto unico de entrada"; a consumer including only it cannot reach `parity()`, `reduce_inequality()`, `isolate_real_roots()` directly (only `ode_exact` and `inequality` leak in transitively via `ode_families.hpp` / `transformations.hpp`/`analysis.hpp`). The "build concern only" dismissal is unproven: no `gc-sections` evidence is cited, and `docs/architecture/modules/include-others.md:1808-1810` (§51) already makes this a P1/S completeness proposal (S-13/X-09). `slim_stubs.cpp` (48 lines) stubs *removed faces* (`ode_solve_exact` → default `SymbolicOdeResult`, `slim_stubs.cpp:18-21`); it is not "instead" of the umbrella. Rewrite or delete; do not leave a "—". |
| UMB-10 | esp32 mirror (`esp32/repl_cardputer_slim/src/lib/inc/symmath/`) is a divergent fork, not a generated mirror: "of 130 `src/` files that have a mirror, only **6 are byte-identical**"; `esp32`'s `solve.cpp` uses `NodeType::Symbol`/`FnKind::EvEqual` vs host `identity_of(AtomicNodeType::Symbol)`/`relation_kind_of` → S-05 | **ACCEPT-WITH-CHANGES** | **Verified exactly** — counting *all* files under `src/` (host 184, esp32 `lib/src` 131, common 130, identical 6: `core/identifier.hpp`, `core/identifier_generator.cpp`, `core/index.cpp`, `core/numeric_value.cpp`, `core/proof_origin.cpp`, `engine/traversal.cpp`). The `solve.cpp` example verifies (`esp32/.../solver/solve.cpp:67,76` vs `src/solver/solve.cpp:80,93`). Qualify the counting universe (for `.cpp` alone: 93 common, 5 identical) and add the unmeasured header divergence (74/95 headers common, only 1 byte-identical: `core/api.hpp`). S-05 (baseline, `TYPES_AND_STATES.md:308-316`, L/P2) matches. |

### §(d) Proof / validation contracts

| ID | Proposal | Verdict | Evidence |
|---|---|---|---|
| UMB-11 | `ProofOrigin` (7 values, default `Unverified`) is the vocabulary; `residual_verified` bools are the de-facto channel; move bool → `GateReport` (T-06) | **ACCEPT-WITH-CHANGES** | 7 values + `Unverified` default verify at `proof_origin.hpp:29-41`. Direction matches T-06/P-01 (`TYPES_AND_STATES.md:138-152, 347-349`). But `GateReport` **exists nowhere in `include/`, `src/`, or `tests/`** (grep: zero hits) — the doc proposes migrating to an undefined type. "De-facto channel" overstates: many results use derived predicates (`LimitResult::resolved()` `limit.hpp:83`, `NumericalResult::converged()` `numeric/result.hpp:71-73`) rather than proof bools. And the Before/After sketch keeps `origin` as an independent default instead of deriving it from the report (P-01). |
| UMB-12 | `series.hpp:136` comment "`FailureKind::NotSupported` — motivo nominal da recusa/ausência" — header acknowledges the kind is nominal; "E-01 fixes the vocabulary" | **ACCEPT-WITH-CHANGES** | Comment verifies verbatim at `series.hpp:136`. But E-01 adds kinds; it does not by itself make `SeriesSumOutcome` diagnostic — that struct already has a distinguishing `status` field (`series.hpp:135`) and needs a `GateReport`/reason channel (T-06/E-02), not just E-01. Say "E-01 + T-06", not "E-01 fixes it." |

### §(e) Testability

| ID | Proposal | Verdict | Evidence |
|---|---|---|---|
| UMB-13 | Headers testable via `contract_*` binaries; every proposed type ships a contract test (e.g. "`RootSet` cannot construct with `multiplicity == 0`; `VerifiedFamily` cannot construct without a `GateReport`") | **NEEDS-TEST-FIRST** | `contract_*` infrastructure exists (`tests/runner_contract_tests.cpp`, `CMakeLists.txt:348-385` `contract_core`; `tests/ode_*_contract_test.cpp`). But `VerifiedFamily` **exists nowhere** (grep: zero hits in `include/`/`src/`/`tests/`), and `RootSet` in baseline T-02 (`TYPES_AND_STATES.md:49-71`) is a `std::map<CanonicalKey, RootOccurrence>` sketch with **no `multiplicity == 0` invariant stated**. The examples are invented invariants for undefined types — test-first is impossible until the types are defined. |
| UMB-14 | "The `FnKind` registry `static_assert` (T-08) is a compile-time test that runs on every build" | **NEEDS-TEST-FIRST** | No such `static_assert` exists in `expression.hpp` or anywhere in `include/` (only unrelated ones at `expression.hpp:326`). Baseline T-08's sketch references `kFnKindCount` (`TYPES_AND_STATES.md:186`), which **does not exist** — `FnKind` has no `Count` sentinel (29 values, `expression.hpp:114-172`). A `static_assert` can only be written after deriving a count source (e.g. last enumerator). Present tense is false; the proposal needs the missing constant first. |

### Per-file table (delegation rows)

| ID | Row | Verdict | Evidence |
|---|---|---|---|
| UMB-15 | `core/` (44) — "`see core.md`" → E-01, T-08, T-06, T-10 | **ACCEPT-WITH-CHANGES** | Count and `expression.hpp` 1,441 LOC verify. **Wrong pointer:** `docs/architecture/modules/core.md` is `src/core/` (31 files); the header analysis is `include-core.md` (44 files, 5,392 LOC). T-10 (`VerifiedExpression`/`MatrixIndex`, `TYPES_AND_STATES.md:216-231`) is not justified by any listed core file. |
| UMB-16 | `solver/` (7) — "`SymbolicOdeResult` bool proof; `NotSupported` defaults" → T-05, T-06, E-01 | **ACCEPT-WITH-CHANGES** | Count 7 verifies; `ode_exact.hpp:172` bool proof verifies; `solver/numeric.hpp:36,81` defaults verify. But most solver headers default `failure` to `None` (`solve.hpp:118,156`; `ode_exact.hpp:171,194`), so "NotSupported defaults" is a `numeric.hpp`-only fact. Duplicates `include-others.md` §§44–50 (e.g. `include-others.md:1672` proposes the same `SymbolicOdeResult` `GateReport`). |
| UMB-17 | `calculus/` (8) — "`IntegrationResult` is the template; others lag" → T-05, T-06, E-01 | **ACCEPT-WITH-CHANGES** | Count 8 verifies. `IntegrationResult` (`integrate.hpp:164-186`: typed `IntegrationRefusal` + `ProofOrigin`) does support "template" for typed refusals — but it still has `bool has_free_constant` and a value-only `resolved()` (`integrate.hpp:193`), so it is not a T-06 exemplar either. Duplicates `include-others.md` §§11–18. |
| UMB-18 | `algebra/` (10) — "proof bools; no gate report" → T-06, C-03 | **ACCEPT-WITH-CHANGES** | Count 10 verifies; `parity.hpp:42` `verified` bool verifies. **C-03 is misattached:** baseline C-03 is the zero/absorption policy (`ZeroPolicy {Pointwise \| RationalFunction}`, `TYPES_AND_STATES.md:332-335`), not a proof gate. Only one of the ten files was spot-checked for a proof bool; the rest of the row is unsubstantiated as written. Duplicates `include-others.md` §§5–10. |
| UMB-19 | `engine/` (7) — "two-field success tests" → T-06, T-12 | **NEEDS-TEST-FIRST** | Count 7 verifies, but "two-field success tests" is **undefined and uncited**: no file:line, no named struct. Spot evidence is ambiguous (`RuleResult` has `applied`+`expression` at `rules.hpp:35-36`; `RewriteOutcome::converged()` at `rules.hpp:203`). T-12 is not evidenced by any cited header. Define the shape with a `file:line` before proposing. |
| UMB-20 | `linalg/` (5) — "`NotSupported` default; `ProofOrigin` asserted, not gate-derived" → T-06, E-01 | **ACCEPT-WITH-CHANGES** | Count 5 verifies; `eigen.hpp:31` default verifies. "Asserted, not gate-derived" is plausible from the header comment (`eigen.hpp:32`) but the wiring is in `src/` (not read here) — mark as header-inferred, and note E-01 is the wrong ID for the default (E-05, as in UMB-02). Duplicates `include-others.md` §§30–34. |
| UMB-21 | `numeric/` (9) — "three-field success; `NotSupported` defaults" → T-06, E-01 | **ACCEPT-WITH-CHANGES** | Count 9 verifies; `NotSupported` defaults verify for 8 structs (`integrate:33`, `ode:95`, `optimize:31`, `sum:40`, `roots:37,69`, `ode_advanced:99,151,180,204`) but **not** `numeric/result.hpp:63` (`None`). "Three-field success" is undefined/uncited — generic concern. Duplicates `include-others.md` §§35–43. |
| UMB-22 | `inequalities/` (4) — "`resolved()` hides completeness; `reason` string" → T-06, E-02 | **ACCEPT-WITH-CHANGES** | Count 4 verifies; `const char* reason` verifies at `inequalities/analysis.hpp:75` (`RelationWitness`). But no `resolved()` was located in the spot-checked inequalities headers, and "Sign good" (table) refers to a `Sign` enum whose header was not read in full. Cite the actual `resolved()` or drop the clause. Duplicates `include-others.md` §§26–29. |
| UMB-23 | `symmath.hpp` (1) — "no modular discipline (build concern only)" → `—` (no proposal) | **REJECT** | Same false premise as UMB-09 plus a blank proposal field, which PROMPT §2 forbids ("never leave the field blank, `—` or 'see module doc'"). The correct content is `include-others.md` §51 (S-13 + X-09): make the umbrella complete and measurable. A "no proposal" verdict cannot stand on a false factual premise. |

### Before/After, impacts, alternatives, effort

| ID | Proposal | Verdict | Evidence |
|---|---|---|---|
| UMB-24 | Before/After: `ode_exact.hpp:164-176` `SymbolicOdeResult` — drop `residual_verified`, add `GateReport proof`, keep `origin = Unverified` (T-05/T-06 sketch) | **NEEDS-TEST-FIRST** | Range verifies (`ode_exact.hpp:164-176`; the Before snippet omits `singular`/`status`/`conditions`/`failure` lines). The After is **non-compilable and non-additive**: `GateReport`, `GateId`, `GateResult` are undefined (grep: zero hits); gates named "residual, basis_count, domain" have no mapping to current fields (`basis_count` would be `constants.size()`? `domain` would be `conditions`?) and no derivation of `residual_verified`; keeping `origin = Unverified` contradicts P-01 derivation. Define `GateReport` first (from `TYPES_AND_STATES.md:138-152`), then re-sketch additively. |
| UMB-25 | Impacts (additive, sequenced, one struct at a time); Alternatives (renumber `FailureKind` rejected — DEC-35; change `SolutionSet` rejected — "pinned by goldens"; parallel "v2" API rejected); Effort/priority: T-08 S/P0, T-06 M/P1, E-01 L/P1, S-05 L/P2 | **ACCEPT-WITH-CHANGES** | Effort/priority all match the baselines (T-08 S/P0, T-06 M/P1, E-01 L/P1 in `ERROR_TAXONOMY.md:155`, S-05 L/P2). DEC-35 append-only is real (`symmath.hpp:73,79`; `proof_origin.hpp:13-16`). **Unproven:** "SolutionSet pinned by goldens" — no golden cited. **Missing:** E-05 is never given an alternative or impact (see P-3), and the sequencing claim ("add `GateReport`/`PublishResult`/`RootSet` first") cites no definition site for `GateReport` in this doc. Add evidence or soften. |

## 2. Problems found

### Factually wrong

- **P-1. Umbrella completeness (UMB-09/23).** "Includes everything" — false: 58/94 direct includes, 36 missing, 14 non-core (scripted diff, §1 UMB-09).
- **P-2. Citation errors (material).** `solve.hpp:52` for `SolveRefusal` (actual `:70`); `solve.hpp:255-285` for `SolveProvenance` (actual `:246-250`); `failure.hpp:71` for `FrontierReport` (actual `:74`).
- **P-3. E-01/E-05 conflation (UMB-02, 20).** `NotSupported` defaults are E-05's subject, not E-01's. The doc's central (a)-row-2 argument and its omission of E-05 propagate into the Impacts paragraph (UMB-25).
- **P-4. `FnKind` locus (UMB-06, 14).** Header already has single-source names; the duplication is `src/core/serialization.cpp:21,34`. The proposed `static_assert(... == kFnKindCount)` references a constant that does not exist.
- **P-5. Wrong delegation pointer (UMB-15).** "see `core.md`" points at `src/core/`; header analysis is `include-core.md`. The doc's own "see tracker" points at a nonexistent `trackers/include-symmath.md`.
- **P-6. Header LOC (line 1).** 13,825 claimed vs 13,803 measured (`wc -l`).

### Unproven / unvalidated assertions

- **P-7. `GateReport` / `VerifiedFamily` / `PublishResult` / `RootSet` as header types.** `GateReport` and `VerifiedFamily` exist nowhere in `include/`/`src/`/`tests/`; the doc's Before/After and §(e) examples presuppose them. Baseline sketches for `GateReport`/`PublishResult`/`RootSet` exist in `TYPES_AND_STATES.md` but the umbrella never cites them, so its reader cannot tell what `proof` field would contain.
- **P-8. "SolutionSet pinned by goldens"** (UMB-25) — no golden file cited.
- **P-9. "gc-sections / build concern only"** (UMB-09) — no build evidence cited.
- **P-10. Generic shape labels without evidence:** engine "two-field success tests" (UMB-19), numeric "three-field success" (UMB-21), algebra "proof bools" for 9 unlisted files (UMB-18), inequalities "`resolved()` hides completeness" (UMB-22, no `resolved()` found). These violate the PROMPT's `file:line` discipline.
- **P-11. `ProofOrigin` "de-facto channel"** (UMB-11) — overgeneralized; many results use derived predicates, not proof bools.

### Duplicated / conflicting with other modules

- **P-12. Per-file table (UMB-15…22) duplicates `include-core.md` (44 header files) and `include-others.md` (51 files)** — including the exact `SymbolicOdeResult` `GateReport` proposal at `include-others.md:1672`. `docs/architecture/FILE_TRACKER.md:442` already records this doc as "superseded for the 51 `include/symmath/*` files outside `core/` by `modules/include-others.md`." Every subdirectory row is a second, weaker copy.
- **P-13. Umbrella completeness (UMB-09/23) duplicates `include-others.md` §51 / S-13 + X-09** — with the opposite conclusion (the other doc is right, this one is wrong).
- **P-14. T-08 / S-05 / T-06 restatements conflict with their baseline definitions** where they diverge (UMB-06, UMB-14, UMB-24): the umbrella's T-08 is header-level (baseline is `serialization.cpp`), its T-06 sketch drops `GateId`/`GateResult`/`all_proven()`, and its S-05 re-measures without citing the baseline owner decision.
- **P-15. C-03 misattachment (UMB-18)** conflicts with baseline C-03 (zero/absorption policy) and with `algebra.md`'s use of it.

### Files with no analysis or only a generic concern

- **All 95 files are covered only by the 9-row table**; 44 `core/` files are delegated to the wrong document (UMB-15), and the other 51 rows are one-line generic concerns ("proof bools; no gate report", "two-field success tests", "three-field success") with no per-file `file:line` evidence. `symmath.hpp` gets a blank proposal (UMB-23). By PROMPT §2 this module doc is a batch overview, not a per-file analysis — acceptable as an index *only* if it says so and defers correctly, which it does not.

## 3. Unification candidates (for the unifier)

| ID | Merge | Evidence |
|---|---|---|
| U-S1 | Demote this doc to an **index**; per-file ownership is `include-core.md` (44) + `include-others.md` (51). Delete or mark superseded the §(a)–(e) + table restatements. | `FILE_TRACKER.md:442` already says superseded; UMB-15 pointer is wrong. |
| U-S2 | **One `GateReport` definition** — baseline `TYPES_AND_STATES.md:138-152` only; umbrella, `include-others.md` (~25 uses), `include-core.md:1208`, `calculus.md`, `engine.md` must all cite it, not restate a shape. | `GateReport` grep: zero in code; five+ divergent sketches in docs. |
| U-S3 | **Split E-01 vs E-05:** `ResourceLimit` split → E-01 (`ERROR_TAXONOMY.md:63-88`); `NotSupported` defaults → E-05 (`ERROR_TAXONOMY.md:138-145`). Umbrella UMB-02/20 must be re-attributed. | UMB-02 evidence above. |
| U-S4 | **T-05 = `PublishResult<T>`** (internal publish) vs **`SolveProvenance` out-param** (public projection) — two mechanisms, one umbrella label. Unify terminology with `solver.md` / `include-others.md`. | `TYPES_AND_STATES.md:115-136` vs `solve.hpp:246-250`. |
| U-S5 | Umbrella completeness → **`include-others.md` §51, S-13 + X-09** only. Drop UMB-09/23; note S-13/X-09 also collide with `include-core.md`'s new IDs (flagged by the other reviews) — the unifier owns renumbering. | `include-others.md:1808-1832`; §1 UMB-09 diff. |
| U-S6 | **T-08 → `core.md` §28 / `internal.md` §17 / `TYPES_AND_STATES.md:178-188`:** single registry in `src/core/serialization.cpp:21,34`; define the count source before any `static_assert`. | UMB-06/14. |
| U-S7 | **S-05 esp32 → single owner decision** in `TYPES_AND_STATES.md:308-316` (+ `internal.md` esp32 sections); umbrella may cite the measurement but not re-decide per type. | UMB-10 verified measurement; baseline L/P2. |
| U-S8 | **`SymbolicOdeResult` Before/After → one sketch** in `include-others.md:1672` (or `solver.md`); delete the umbrella's non-additive version (UMB-24). | UMB-24 vs `include-others.md:1672`. |
| U-S9 | **C-03 → `algebra.md` / `TYPES_AND_STATES.md:332-335`** (zero policy). Remove from the algebra proof-bool row. | UMB-18. |
| U-S10 | **T-10 branded types → `include-core.md`** (`VerifiedExpression`/`MatrixIndex`); the core/ row (UMB-15) should not list it without a file. | `TYPES_AND_STATES.md:216-231`. |
| U-S11 | **T-12 `ResourceBudget` → one budget discipline** across `engine.md` / `calculus.md` / `include-others.md`; the umbrella's engine row (UMB-19) adds nothing until "two-field" is defined. | UMB-19 NEEDS-TEST-FIRST. |
| U-S12 | **E-02 typed refusals → single per-face registry** (`IntegrationRefusal`, `SolveRefusal`, `OdeClassificationReason` are exemplars); umbrella UMB-03/04 should enumerate faces still using bare `const char*` with lines, not assert a general gap. | UMB-03/04. |

## 4. Open items

1. Define (or cite) the single `GateReport`/`GateResult`/`GateId` shape and its `all_proven()` derivation of `ProofOrigin` — prerequisite for UMB-11/13/24.
2. Derive a `FnKind` count source (last enumerator or explicit `Count` sentinel) before any T-08 `static_assert` (UMB-14).
3. Evidence or withdraw: "SolutionSet pinned by goldens" (UMB-25); "`gc-sections` makes umbrella incompleteness a build-only concern" (UMB-09).
4. Define "two-field success tests" (engine) and "three-field success" (numeric) with `file:line`, or delete both rows (UMB-19, UMB-21).
5. Locate the inequalities `resolved()` claimed to hide completeness, or drop the clause (UMB-22).
6. Decide the umbrella's role: index-only (U-S1) or reinstated per-file analysis with a real tracker (`docs/architecture/trackers/include-symmath.md`).
7. esp32 header divergence (74/95 common, 1 byte-identical) — owner decision under S-05; the 130/6 `src/` measurement alone does not cover headers.
8. E-05's per-struct default migration (which of the ~25 `NotSupported` defaults become `NotProven` vs `Incomplete`) — unaddressed by this doc.
