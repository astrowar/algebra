# Rule Amendment Proposal — registry and orchestrator assessment (received 2026-12-16)

**Status: PROPOSAL, NOT IN EFFECT.** The document explicitly requires owner approval before any of it takes effect (its section 9 lists the five required decisions). Canonical text = the owner-channel message of 2026-12-16; this file is the navigable registry entry with the orchestrator's verification results, conflict flags, and recommendations. Nothing here has been applied to `docs/mission_rules.md` or to any protocol yet.

## What it proposes (one line per section)

| § | Change | Replaces/resolves |
|---|---|---|
| 2 | Git Operations Policy: executor works in a dedicated git worktree on a dedicated branch; commits immediately per atomic unit on its own branch; only a maintainer agent pushes/merges/integrates; anomalous states reported verbatim, never self-repaired | Hard rule 5 first sentence + "Golden Rule of Git" + Immediate Sub-Step Commit Policy (three mutually incompatible git rules); fallback without worktrees keeps points 3–9 on the shared tree with one-owner-per-shared-TU |
| 3 | Verification protocol: executors run targeted families + their own end-of-work gates (never the complete suite); full suite belongs to the periodic orchestrator cadence; timeouts 480 ordinary / 900 full | Contradiction between old whole-suite instruction and hard rule 6 / Test Execution Efficiency Directive |
| 4 | Byte measurement hygiene: dedicated measurement build directory per profile; cache-flag verification instead of directory deletion; measurement records must declare command/hash/tree-state/date/artifact/target/toolchain/flags or be labeled unverified | Contradiction between delete-before-report instructions and the no-clean-build ban |
| 5 | Atomic buildable unit rule: every sub-step commit leaves the tree building with runnable targeted tests; named pairs never split (header+pin test; source+manifest+CMake; test TU+registration; signature+consumers+appendix regen) | Conflict between immediate commits and the known atomic-pair incidents |
| 6 | Size anchor as a RATCHET: reductions always allowed; increases need declared bytes+reason+plan and orchestrator approval; anchor updates only at integration; goldens D01/D04 byte-frozen; per-module ceilings kept; global registry proposed | Zero-delta-per-commit anchor conflicting with size-reduction work |
| 7 | Smaller corrections: single owner per shared test TU; QA uses targeted corpora not full suites; isolated gate at integration points only; trace collector named as sanctioned global-state exception; truncated clause "exceto nada" fixed; obsolete text deleted; -j<N/3> everywhere; module budget --check required before package; exception-profile test split proposal; rules file translation to English | Minor contradictions and obsolete passages |
| 8 | Non-rule recommendations: split rules file into RULES/INCIDENTS/state; define "neighbors" via dependents map; bound build-directory count with shared compiler cache; persistent reference build; archive mutation evidence once; script measurement records; auto-included per-module registration files; bisection plan between full gates; glossary + rename mesa series to TBL-D# | Bottlenecks and ambiguities |

## Orchestrator verification of factual claims (measured 2026-12-16, repo state HEAD ca1a462+)

| Claim in proposal | Verification result |
|---|---|
| Truncated clause "exceto nada" exists in rule 3 | **CONFIRMED** — `docs/mission_rules.md:26` ("NUNCA lance exceções na library (exceto nada —") |
| Parallelism inconsistency (-j<N/3> vs -j6) | **CONFIRMED** — lines 34 and 54 of the same file |
| Undefined references (section 4.6 etc.) | **PARTIALLY CONFIRMED** — section 4.6 exists only inside an alignment note I appended; several referenced terms lack definitions |
| Anchor numbers 45,070 B vs 44,046 B (difference exactly 1,024 B) | **NOT LOCATED** in mission_rules.md by grep; likely lives in docs/size_ledger.md or TODO_old — must be stated where it actually is before adoption |
| "Golden Rule of Git" literal phrase | **NOT FOUND** literally in mission_rules.md (grep count 0); the no-rewrite/no-force-push principle exists in substance under other wording — the amendment should cite the actual passage |
| Rules file still partly Portuguese despite language directive | **CONFIRMED** — consistent with the queued DOCS-lang task |

## Conflicts and interactions flagged for the owner

1. **Worktree-per-front revives a previously rejected option.** The standing house decision (recorded early in this project) was "single mainline v2 + explicit staging; branches-per-executor REJECTED". Section 2 reinstates it in modified form. That precedent can legitimately be overturned by the owner — but it must be an explicit, recorded choice, and adoption mid-stream affects four active fronts (recommendation: adopt the FALLBACK now — shared tree, points 3–9, one owner per shared TU — and evaluate worktrees at a quiet boundary).
2. **Immediate Sub-Step Commit Policy was owner-approved roughly one hour before this proposal** and section 2 replaces it. Compatibility note: the proposal PRESERVES its intent (immediate commits per atomic unit) while relocating it to per-front worktrees; under the fallback path the policy stays verbatim. No contradiction if the fallback is chosen.
3. **Section 3 aligns cleanly** with the Test Execution Efficiency Directive already binding — good convergence, no conflict.
4. **Ratchet vs today's declarations**: current practice declares positive deltas per landing (+32 B solver-symbolic, +1816/+1460 B algebra batch, +1049/+476/+841 B engine-diag members...). Under a ratchet these would have needed approval statements. First ratchet cycle needs a baseline measurement session (owner decision on artifact/anchor).
5. **New role name "mantenedor-docs"** maps to the existing orchestrator-integrator role; suggest naming it consistently with the INDEX lifecycle vocabulary (integrator).

## The five owner decisions required (verbatim from the proposal, section 9)

1. Approval to amend the rules marked as non-negotiable (section 2) and the zero-delta anchor (section 6).
2. Whether to use a git worktree per front, or the fallback in section 2.
3. The numeric global flash limit and the location of the registry (section 6, item 6).
4. The relation between 44,046 B and 45,070 B (section 6).
5. The exception-profile test split (section 7, item 9).

## Orchestrator recommendation (advisory only — nothing adopted until owner answers)

Follow the proposal's own adoption order with one modification: adopt sections 3, 4, 5 and the fallback variant of 2 IMMEDIATELY (they remove live contradictions and match directives already given today); defer full worktree adoption to a quiet boundary after the current batches land; make the ratchet effective only after the baseline-measurement session settles decision 4; treat sections 7–8 as a cleanup wave scheduled after INFRA-TEST-SPEED (its CMake restructuring interacts with 8.7 and 8.3 directly).

*Registry maintained by the orchestrator. When the owner answers, the approved parts get folded into docs/mission_rules.md as new binding sections and this file gets a resolution header.*