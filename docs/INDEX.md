# SymMath planning docs — INDEX (start here)

Single entry point for humans and AI agents. Read this file before touching any other register.

## Language policy — OFFICIAL LANGUAGE OF THE REPOSITORY IS ENGLISH
The binding specification is the owner's **Language and Communication Guidelines**, recorded verbatim at the end of `docs/mission_rules.md`. Summary of binding requirements:
- All repository communication and artifacts (source, documentation, comments, commit messages, agent output, technical discussion) are written in **English**. Other languages appear only when a specific task explicitly requires them (for example, verbatim archival records already published).
- Professional, formal, precise English: no slang, no vague constructions, no unnecessary abbreviations, terminologically consistent, explicit about uncertainty (facts vs hypotheses vs unverified claims), descriptive naming for all code elements.
- Historical documents (`docs/TODO_old.md`, past audit reports under tmp/, older decision records) remain as published history and are marked HISTORICAL; they are revised into English only when actively touched, and never rewritten in place beyond correction. Active registers (INDEX / TODO / BUGS / BLOCKING / mesa_decisoes) comply now.

## File map

| File | Purpose | Consult when |
|---|---|---|
| `docs/TODO.md` | The ACTIVE QUEUE only: work that can start now or is running | You want to know what is being done or what to pick up next |
| `docs/BUGS.md` | Confirmed defects (measured, reproducible) + owner triage dispositions | You need the list of known soundness problems and their agreed direction |
| `docs/BLOCKING.md` | Everything that cannot progress, and exactly why (pending decision, missing hardware, dormant trigger) | You are tempted to "just implement" something — check here first |
| `docs/mesa_decisoes.md` | OPEN arbitration questions for the owner, with checkboxes and pros/cons (items labeled **mesa D1–D17**) | You want to see which decisions await the owner, or the owner wants to answer |
| `docs/decisoes_dono_2026-12-16.md` | RECORD of owner decisions: answered questionnaire (**owner D1–D7** + bonus) + eight binding directives | You need to know what the owner already decided and which rules now bind all work |
| `docs/mission_rules.md` | House rules + owner addendum (the seven directives) | Before writing any brief, fix, or test |
| `docs/TODO_old.md` | Full historical register (all legacy cards, fixed-bug history, answered decisions). NEVER edit; reference only | You need history, old line-number references, or a legacy ID lookup |
| `docs/API.md` | Public API reference (Appendices D/E are script-regenerated — never hand-edit those sections) | Signature/semantics questions |
| `tmp/briefs/state/shc_state.json`, `tmp/briefs/reports/` | Audit mission state machine + per-cycle mirrors (reports `shc_cycle_NNN_*.md`, cases `.tsv`) | Auditor or orchestrator bookkeeping |
| `tmp/orch-integration/throughput_log.md` | Orchestrator running log (every gate, verdict, dispatch, cleanup) | Forensics of what happened when |

## ID legend (do not mix series)

| Prefix | Meaning | Defined in |
|---|---|---|
| `SHC-nnn` | Audit finding / fix card (legacy numbering space; 001–187 consumed) | TODO_old + report mirrors |
| `B-nn` | Bug register entry (current open/fixed defect list) | `docs/BUGS.md` |
| `DEC-n` | Recorded project decision (arbitrated) | TODO_old §3 |
| `DIR-n` (1–8) | Owner directives (binding rules; #8 = bug triage: real limitations stay "unsupported") | `docs/decisoes_dono_2026-12-16.md` |
| **owner D1–D7** + bonus | Solver/embedded questionnaire items — ANSWERED by the owner 2026-12-16 | `docs/decisoes_dono_2026-12-16.md` |
| **mesa D1–D17** | Open arbitration questions for the owner — STILL OPEN, DISTINCT series from owner D1–D7 | `docs/mesa_decisoes.md` |
| `Qn` (SZ/INT/SLD/MAT/EDO/CPL/DES/NUM/LIM/ROAD/GAP…) | Legacy family prefixes, preserved as-is from TODO_old | TODO_old |

**WARNING — two "D" series exist.** "owner D6" (move `exact_sqrt`) ≠ "mesa D6" (substitution bridge).
Always qualify: write "owner D#" or "mesa D#". Documents below follow this rule.

## Lifecycle states (house protocol)

> **OPERATIONAL OVERRIDE (owner Round-3 directives, 2026-12-16, binding):** ONE task active at a time (serialization); every docs commit paired with a code commit; full QA cycles only when accumulated NON-TEST src/include code reaches ≥300 lines since the last QA cycle (Tier-1 mechanical verification below threshold). Details: docs/mission_rules.md §"Owner Operational Directives — Round 3".

1. Executor delivers a **PACKAGE** (commit + fragment + evidence).
2. Orchestrator runs the **merged gate** — TWO-TIER per the owner Test Execution Efficiency directive (docs/mission_rules.md): TIER-1 (per package, cheap): targeted module suites via `ctest -R <family>` on pristine extraction + function_length rc=0 + API appendix checks (canonical order D-first, E-last) + scope hygiene (`git show --stat`). TIER-2 (periodic, every 2–3 hours by timestamp tracked in the throughput log; entry `FULL-GATE`): full build both profiles + complete ctest. Regression clause: a Tier-2 red attributable to a Tier-1-green change triggers immediate fix-forward plus registered incident.
3. **QA routing by risk AND batching (owner directive 2026-12-16, recorded in docs/mission_rules.md):** production or classification changes → adversarial QA with early validation preserved (critical logic, mathematical correctness, public interfaces never wait for a batch); tests/docs/comment-only low-risk → mechanical gate suffices, and such trivial deltas are BATCHED two-to-three per coherent implementation cycle instead of triggering the full pipeline per edit; do not accumulate indefinitely — a completed meaningful batch gets its consolidated gate+QA.
4. Verdict APPROVED → **permanent**; RETURNED → fix-forward loop; S1 in core path → stop, report, wait (owner).
5. Index registers the permanence. History never rewritten; corrections are new commits.

## Snapshot — 2026-12-16 (end of orchestrator turn N+114)

- Mainline `v2` green. Today: ~30 validated landings (see throughput log), including three soundness fixes in the numeric layer (witness position, pole-flip refusal, quadrature mass guard), the honest truncation channel pair, positional `replace_part`, the complete rational-root theorem + its performance fix-forward, capacity diagnostics in the UI parser, and the format scale-guard (gate green, QA in review).
- **Active right now:** SR-14 reciprocal-routing flip (merged gate GREEN; adversarial QA running; design-doc English translation ordered as docs-only follow-up) · CLUSTER-harm indeterminate harmonization (executor) · SHC-186 scale guard PERMANENT (qa-s186 APPROVED-WITH-NOTES; hardening findings queued as HARDEN-s186) · audit cycle 37 running (internal support utilities) · recurring auditor every 90 min scheduled.
- **Queued next (no owner input needed):** cases-c36 regression conversion · CLUSTER-harm indeterminate-refusal harmonization (posture closed by DIR-8) · owner-queue actionable items (Wave S measure-with-LTO first, pure `exact_sqrt` move, `factor()` doc + anti-accident pin, CI job with `SYMMATH_LTO=ON`, F3–F5 gate cost analysis).
- **Owner action available (highest leverage):** answer `docs/mesa_decisoes.md` — 17 open arbitrations, seven already have ready-to-flip pins (implementation becomes a flag flip, no discovery phase). Mesa D1 (definedade cluster) posture is already directed by DIR-8; its execution is queued as CLUSTER-harm.

## How agents must use these docs

- Before starting work: check TODO queue → confirm the zone has no active front → check BLOCKING (never decide a blocked item; refusals-over-guess is a hard house rule) → follow `mission_rules.md` + directives.
- Function bodies ≤ 30 lines; zero exceptions in lib (reject/nullopt); NO_EXCEPTIONS profile compiles warning-free; goldens and reference data are never edited or regenerated by executors; appendices D/E regenerate only via scripts.
- After work: deliver the PACKAGE to the orchestrator channel. Executors never run switch/checkout/branch/reset on the shared tree; staging is explicit per own paths only.