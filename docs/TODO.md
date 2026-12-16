# TODO — active queue only (rewritten 2026-12-16; read `docs/INDEX.md` first)

Only items that are queued or running live here. Full history and legacy cards: `docs/TODO_old.md`
(old references like "TODO.md:NNN" resolve against TODO_old). Known defects: `docs/BUGS.md`.
Stopped work and why: `docs/BLOCKING.md`. Owner decisions and directives: `docs/decisoes_dono_2026-12-16.md`.

Status legend: **IN PROGRESS** · **QUEUED** (dispatch when an executor slot frees) · **VERIFY FIRST** (staleness check against HEAD before dispatch).

---

## 1. Active fronts (do not double-dispatch)

| ID | Item | Zone | State |
|---|---|---|---|
| SR-14 | Route `Pow(base, −k)` through the generic reciprocal-split path as `1/base^k`, with an explicit base ≠ 0 hypothesis. Owner authorized this first in his queue. Required: mathematical justification (never "make the metric go from 79 to 80"), goldens D01/D04 byte-identical, anti-SOLV-003 neighbor tests. Instance 2.173-1 is already asserted in `tests/calculus_integral_series_test.cpp:1986-2000`; what remains is the generic routing. First use of the contract/characterization pin labeling (DIR-2). Details: owner doc, bonus section. | solver + engine reciprocal paths | IN PROGRESS (feat-pythag-oracle). On delivery: merged gate + adversarial QA. |
| SHC-186 | Scale guard for the exact-number text output (`format_fixed` / `Numeric::to_string(d)`): values above `floor(U64_MAX / 10^d)` used to collapse to zero silently (measured end-to-end: `evaluate_numeric(exp(35))` printed `~0.000000` instead of ~1.586e15). Fix committed `47ae900` (+75/−14 in `src/internal/text.cpp` + `tests/core_format_test.cpp`). Merged gate GREEN (31/31, function-length clean, include/ui untouched). Note: the executor's PACKAGE message never arrived (session dropped); facts reconstructed from the commit + `tmp/orch-integration/frag-s186.md`. Severity label (S1 vs S2) stays reserved to owner/QA per the auditor's explicit reservation. | src/internal/text.cpp | Gate GREEN; adversarial QA dispatched. |
| cases-c36 | Convert the cycle-36 TSV (96 measured cases, output/serialization layer) into permanent regression pins, following the established series convention (c27..c35): new additive test file, exclusions documented (cases owned by mesa items 179/180/O1/178/O5-stale/F1), dedup against existing pins. Source: `tmp/briefs/reports/shc_cycle_036_cases.tsv` + report. | tests/ | QUEUED (next free executor slot). |

## 2. Owner-approved queue, actionable now (his recommended order; details in `docs/decisoes_dono_2026-12-16.md`)

| ID | Item | Conditions the owner attached |
|---|---|---|
| SZ-P2a | Wave S deduplication: re-measure gains S1 and S2 **with LTO enabled** before committing anything. GCC `-fipa-icf` may already merge identical duplicates, so the no-LTO gain may shrink; if it shrinks, the cost-benefit changes. S3 folds into the arena mission (BLOCKING B). S4 is out of scope (it requires a canonical equivalence proof = a disguised whole mission). | Measure first; commit only if the gain survives LTO. |
| D6-move (owner series) | Move `exact_sqrt` (currently referenced from integ_detail, eigen, roots, cardano_detail) into shared internal code as a **pure move**: own commit, zero behavior change, goldens verified, done BEFORE any new rule. Refactor review stays separate from rule review. | Pure move; owner instruction prevails over the earlier timing-conditioned variant. |
| D7-pin (owner series) | Document inside `factor()` that `trig_factor_aggressive` does NOT collapse double angles, pointing users to simplify/trig_reduce. Add a test pin so nobody adds the collapse by accident. The feature stays rejected (a compile-time flag would be worse: it doubles the profile test matrix). | Docs in code + characterization pin. |
| CI-LTO | A CI job that compiles with `SYMMATH_LTO=ON` ("an opt-in option nobody compiles rots"). The repo has no CI infrastructure yet (.github/workflows absent), so create a minimal gate: a GNU-toolchain script plus a documented workflow that configures/builds the embedded profile with LTO on and runs the suite + goldens D01/D04. | Record the format decision in the fragment. |
| GATE-F3F5 | Solver-engine F3–F5 re-evaluation: produce the cost report (real per-family and pi costs exist after F2 execution) so the owner can decide F3–F5. Analysis only — the gate itself is a decision, not implementation. | Report, no code. |

## 3. Small clear-path tasks (no arbitration needed; dispatch when the zone frees)

| ID | Item | Notes |
|---|---|---|
| CLUSTER-harm | Harmonize indeterminate results into named refusals at every site (DIR-8 closed the posture question: refusal beats publication). Sites: `kMulZero` refuses Extended factors (rules.cpp:102-131); `fold_pow` guards pow(0,0) following the house pin "0⁰ refused everywhere"; simplify guards 0·x⁻¹ (the BUG-21 comment site); series/integrate/limits gate BEFORE the log(-1) − log(-1) fold cancellation; XDO-03 covers base −1 (today only literal zero collapses). RED first per site (exact cases from reports c16/c18/c24/c28), isolated drift-zero on legitimate faces, both compile profiles, EXISTING refusal channels only (do not invent channels; the central-vs-local wiring question stays with mesa D4 but each site works with a local named guard). Adversarial QA mandatory (multi-layer production). Flip-ready pins already landed serve as the current-state record migrating to contract after the land. | engine + algebra + calculus; coordinate with SR-14 (engine area); NEVER touch `integ_detail.cpp` (paused foreign WIP) — if a site lives inside it, report first and serialize behind the SHC-100 paused lot. QUEUED next executor slot. |
| BUG-null-subst | Make `substitute` refuse null substitutions upfront with a named refusal (its sister `replace_part` already refuses). Today: null inside the tree leaks a reject through the pure face and ABORTS the process (exit 127) under NO_EXCEPTIONS; null at top level is silent and indistinguishable from a result. Cards SHC-159/153 (BUGS B-04). RED first; both profiles; isolated drift-zero. | engine patterns/substitute face; coordinate with SR-14. |
| SHC-046 | Early return at rules.cpp:170 deprives later cancelable reciprocal pairs (~3 LOC fix; safe direction: refusal, never a wrong value; pure backlog, no pin collision since cycle 7). | engine/rules.cpp; coordinate with SR-14. |
| SLD-08c | Named refusal by ceiling: an index above limits.iterations currently falls into generic NotSupported without a named trace; the named-refusal family already exists. | solver. |
| NUM-01 | Wire the declared `record_trace` to the real bisection/nintegrate path (the old front died and its BLOCK-FRONT lapsed: the numeric front released with the PAR-176+177+F1 permanence). | numeric; zone free now. |
| ROAD-003 | `apply_at_levels` lambda arity: docs-first recommendation (current contract pinned; enforcement only upon a contrary owner decision — a docs task, not code). | docs/ui. |
| DES-10 / DES-11 | Solver-engine F0 prerequisite auxiliaries already queued by the plan: trig collapse at special points under hypothesis (sin(0)→0, cos(0)→1; psi(0)=B; the normalization integral does not close) and numeric evaluation/integration over the pi atom (n_value/nintegrate refuse to sample pi() at src/numeric/value.cpp:74). | coordinate with F0 / GATE-F3F5. |
| COB-02 | Integration-suite backlog PER MODULE PAIR (not run; full list in TODO_old §4) — coverage mission. | tests/. |
| DIR-2 sweep | Label every behavior-fixing test as `contract` (a promise to the user) or `characterization` (a portrait of current state, droppable by a soundness correction with justification). Mechanical across tests; start with today's lots that already use the labeling in fragments. | tests/. |
| DIR-6 infra | Per-profile size gate INCLUDING an LTO-on row + a global per-module budget register within the ~1 MiB denominator; every measurement declares artifact/target/toolchain/flags. | tools/ + CMakeLists (shared zone: orchestrator or explicit brief). |
| DIR-7 infra | Heap reports include live-bytes peak + largest free block, beyond allocs/op (on ESP32 the killers are fragmentation and peak). | tools/reporting. |
| DIR-5 docs | Every public recursive API documents minimum stack per depth level and per profile; the depth limit derives from the profile stack budget; exceeding returns a structured status (never a crash); the abort path uses minimum stack. Real xtensa frames already exist (7c424ce). | docs/API.md + src headers. |
| DIR-3 contracts | New public APIs distinguish "couldn't do it" from "correct result identical to input" (status or channel); legacy APIs are grandfathered with a written contract in docs/reference (start with the `apart` returning-input-intact case). | docs/reference/ + additive headers. |
| DOCS-hygiene | Verify whether API.md appendices D/E need regeneration (canonical scripts) after today's behavior-visible lands (reject_overflow class usage; format scale guard; witness-local fix): signatures unchanged, status semantics changed. | scripts only. |
| DOCS-lang | Translate remaining active documents to English per the official-language policy (INDEX): priority by usage — then legacy summaries in mission_rules as touched; TODO_old + historical reports stay tagged HISTORICAL and are NOT translated. | docs/. |
| MISSION upkeep | Recurring auditor every 90 min (schedule id ritmmcgg); keep `tmp/briefs/state/shc_state.json` (last audited hash, classified IDs, recorded gaps) + mirrors `shc_cycle_NNN.md/.tsv`. | tmp/briefs. |

## 4. VERIFY FIRST before dispatch (cards may have been superseded by recent lands)

| ID | Check |
|---|---|
| DEC-55 slice-i | SHC-078 slice-i was authorized (fail-closed guard for FTC crossing a function pole); slice-ii serialized behind it. Confirm at HEAD that slice-i has not landed and the guard exists before dispatching. |
| DEC-48 #1 | Matrix-arithmetic fusion was ratified with immediate dispatch (#1: additive/scalar + commutator, disjoint linalg zone). Confirm the land commit exists and close the card; otherwise dispatch. |
| TRG-03 | Pi non-opaque before special values was an owner condition on the executed F1+F2. Confirm it was honored in the sequence and recorded (report_fecho + prep_f2); if honored, mark confirmed. |
| SER-SUM-slice | The geometric series_sum slice once required a surface decision — but series_sum ALREADY EXISTS in production. Check whether the card is superseded; if yes, annotate TODO_old instead of implementing. |
| SHC-099 | Quadratic tails needing sqrt(d) not in Q refuse correctly but lack golden_absence pins. Stays in BLOCKING until the owner chooses between additive pins now vs waiting for the radicals policy. |
| EDO-009 slice-1 | Variation-of-order ≥ 3 was authorized by DEC-39 (removes gate ode_exact.cpp:924 + Wronskian via cofactors; zero new surface). Confirm the exact gate at HEAD, then dispatch the authorized slice (Bernoulli = slice-2 HOLD; systems/status HOLD). |

## 5. Recurring mission (running)

Family-shortcut auditor (`tmp/briefs/mission_shc_audit.md`, fit notes prevail): cycles 001–036 done;
cycle 37 running (internal support utilities: stack-budget enforcement vs DIR-5, eh shim honesty, trace
channels; text emission excluded — covered by c36 and in QA review for SHC-186). Cadence 90 min scheduled.
House protocol for everything arriving: PACKAGE → merged gate on pristine extraction → QA by risk →
permanence → index. Never edit goldens/reference data/task lists outside the designated channel.