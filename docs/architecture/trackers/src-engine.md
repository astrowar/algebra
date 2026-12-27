# Tracker: `src/engine/` (per-file architectural analysis)

Source of truth for this fragment: `docs/architecture/modules/engine.md`.
One row per file from `find src/engine -type f | sort` (9 files, 3,128 LOC).
A row is `- [x]` only after the file was read completely (large files in
200-line chunks). No production or test code was modified. Pre-existing
working-tree modifications were preserved untouched.

New proposal IDs registered here and in `modules/engine.md`: **T-18,
S-09, S-10, C-07, P-05, X-07**. All other IDs are reused from
`TYPES_AND_STATES.md` (T-/S-/C-/P-), `ERROR_TAXONOMY.md` (E-) and
`TEST_STRATEGY.md` (X-).

| # | File | LOC | Read | Specific concern | Proposal ID(s) / no-proposal reason | Priority | Effort | Anchor |
|---|---|---|---|---|---|---|---|---|
| 1 | `src/engine/composition.cpp` | 672 | - [x] | Parallel stop tuple: cycle is `converged=false` with `failure=None` (`:147-149`) while ceilings are `ResourceLimit` (`:153-165`); pure `nest`/`nest_list` (`:398-412`) duplicate the budgeted cores unbounded | T-18 (new), S-09 (new); E-01, E-02, T-06, T-12 reused | P1 | L | [§1](../modules/engine.md#1-srcenginecompositioncpp) |
| 2 | `src/engine/definitions.cpp` | 302 | - [x] | `subject_of` exhaustive family/subtype switch (`:26-120`) for three live cases; every stop in `run_rewrites` (`:200-220`) is `ResourceLimit` including cycles; `applied` is a bare `vector<RuleId>` (`:15-19`) | C-07 (new), P-05 (new); E-01, T-06, T-18 reused | P1 | M | [§2](../modules/engine.md#2-srcenginedefinitionscpp) |
| 3 | `src/engine/limits.cpp` | 52 | - [x] | Unsynchronized mutable global `g_default_limits` (`:11`, `:25-27`); three memory predicates with duplicated safety-factor logic (`:39-51`); `recursion_depth`/`time_budget` never read; `LimitExceeded` only named, never produced | S-10 (new); T-12, E-01 reused | P2 | M | [§3](../modules/engine.md#3-srcenginelimitscpp) |
| 4 | `src/engine/patterns.cpp` | 765 | - [x] | `rewrite_to_stable` (`:605-648`) traps via `reject_overflow` on budget instead of reporting, unlike `rewrite()`; `detect_cycles` hard-wired false (`:619`); `match_node` falls through to `return false` (`:518`); sequence backtracking unbounded | T-18 (new), E-03 reused; X-07 (new) | P1 | M | [§4](../modules/engine.md#4-srcenginepatternscpp) |
| 5 | `src/engine/rules.cpp` | 698 | - [x] | `folded_constant_value` exhaustive switch (`:100-198`) with three live cases; `PassState::applied` bare `RuleId` list (`:498-501`); `StopReason::RecursionLimit`/`TimeBudget` never produced (`:617-629` vs `:647-695`); cycle maps to `ResourceLimit` (`:683-685`) | P-05 (new), T-18 (new); C-07, E-01, T-09 reused | P1 | M | [§5](../modules/engine.md#5-srcenginerulescpp) |
| 6 | `src/engine/status.cpp` | 297 | - [x] | `operation_is_stub` `default: return false` (`:291-294`) defeats the forced-decision comment; four hand-synced views of the 95-operation catalogue (`:49-90`, `:66-161`, `:170-296`); `kNames` assert checks count only (`:163`) | T-08 reused (registry pattern) | P1 | S | [§6](../modules/engine.md#6-srcenginestatuscpp) |
| 7 | `src/engine/term_apply.cpp` | 272 | - [x] | `beta_reduce` (`:241-243`) discards `capped`/`converged_done` from `beta_run`; `kBetaRounds = 64` magic constant (`:193`) not in `ResourceLimits`; held terms report `converged = true` (`:262-264`) | T-18 (new); E-01, T-12, X-01 reused | P1 | M | [§7](../modules/engine.md#7-srcengineterm_applycpp) |
| 8 | `src/engine/term_apply.hpp` | 55 | - [x] | `TermApplyOutcome` (`:36-44`) has only `converged` bool and `rounds_used`: no `FailureKind`, reason or stop cause, so `composition.cpp:339-350` invents the `ResourceLimit` mapping; no round-budget parameter | T-18 (new) header part; E-02, T-12 reused | P1 | S | [§8](../modules/engine.md#8-srcengineterm_applyhpp) |
| 9 | `src/engine/traversal.cpp` | 15 | - [x] | No proposal: single pure total function `level_spec_equal` (`:6-8`); factories enforce valid `LevelSpec` in the header and address interpretation belongs to `internal/walk.hpp` | No proposal for this file alone (see §9 justification in modules/engine.md) | n/a (no proposal) | n/a (no proposal) | [§9](../modules/engine.md#9-srcenginetraversalcpp) |

## Verification

- Files found by `find src/engine -type f | sort`: **9**.
- Table rows (one per file): **9**, every one with a checked box in the
  Read column. Verify by counting rows between the header separator
  and the Verification heading, and by `grep -c '| - \[x\]'` on this file.
- Rows with a missing/empty concern: **none**. The single no-proposal
  row (§9) carries a code-grounded justification in its Proposal
  column and a full justification in `modules/engine.md` §9; its
  Priority/Effort entries read "n/a (no proposal)".
- New proposal IDs registered here and in `modules/engine.md`: T-18,
  S-09, S-10, C-07, P-05, X-07. Reused: T-06, T-08, T-09, T-12, E-01,
  E-02, E-03, X-01, X-03.
- Files left unread: **none**.
- Only `docs/architecture/modules/engine.md` and this tracker were
  written; no other `docs/architecture/` file (including
  `FILE_TRACKER.md`) was edited, and no production or test code was
  modified.
</atem:parameter>
<atem:parameter name="path">docs/architecture/trackers/src-engine.md