# Critical review — module `linalg` ONLY

## Scope / method

- **Only output of this review:** `docs/critical-analysis/reviews/linalg.md`.
  No production/test code and no existing `docs/architecture/` file was
  modified. `git status --short` was run first; pre-existing untracked
  entries (`coverage-asan/`, `tools/mutation/repl_results_*.json`) were
  preserved. `git diff --stat` at review time showed no tracked changes.
- **Method:** `docs/critical-analysis/PROMPT.md` was read first and its
  rules followed as far as a *review* permits (evidence, before/after,
  impacts, alternatives, no claim without `file:line`, checkbox
  discipline). The tracker-creation step of the original prompt was
  **not** re-done: the existing
  `docs/architecture/trackers/src-linalg.md` was reviewed as-is.
- **Inventories re-derived:** `find src/linalg -type f | sort` = 7 files,
  4,380 LOC — matches `docs/architecture/modules/linalg.md` and its
  tracker. The 5 headers in `include/symmath/linalg/` total 722 LOC
  (matches the module doc's context claim).
- **Read in full:** all 7 files in `src/linalg/` (chunked, ≤200 lines
  per read), and all 5 headers in `include/symmath/linalg/`. Cross-checks
  were against `docs/architecture/TYPES_AND_STATES.md`,
  `ERROR_TAXONOMY.md`, `TEST_STRATEGY.md`, `ADDENDUM_PER_FILE.md`, and
  grep-level inspection of the other module docs (`include-others.md`,
  `numeric.md`, `inequalities.md`).
- **Not read in full (honesty):** no test files; `src/internal/poly_canon.cpp`
  and `src/internal/rat_detail.cpp` only at the cited snippets
  (`canon_budget_spend`, `canon_rat_div`, `rat_determinant`); no
  `src/solver/*` deflation/Cardano code. Claims depending on those are
  flagged as unproven rather than asserted.

## Verdicts

Verdicts are given per per-file proposal (§§1–7 of
`docs/architecture/modules/linalg.md`) plus per new-ID registry entry.
A proposal is judged on its *content*; an ID is judged separately on
whether the number is actually free.

| # | Proposal | Verdict | One-line basis |
|---|---|---|---|
| §1 | `eigen.cpp` — T-06 `GateReport` + P-01, E-01/E-05, T-02/T-12 | **ACCEPT-WITH-CHANGES** | Defect real; sketch invents a non-T-06 gate shape (P-1, P-2). |
| §2 | `linear_programming.cpp` — E-02 typed refusal + E-01, S-11 | **ACCEPT-WITH-CHANGES** | Dropped reason real; sketch defaults to a `FailureKind` that does not exist yet, and counts 8 causes as 9 (P-3, P-4). |
| §3 | `lp_detail.cpp` — T-24 `SimplexTableau` wrapper + `PivotDecision` | **ACCEPT-WITH-CHANGES** | Invariant/sentinel concerns real; the claimed hang is unreachable today (P-5). |
| §4 | `lp_detail.hpp` — header half of T-24 | **ACCEPT-WITH-CHANGES** | True header concerns, but not an independent proposal; `build()` signature disagrees with §3 (P-6). |
| §5 | `matrix.cpp` — C-09 single `LinalgFold` owner, T-10 increment | **ACCEPT-WITH-CHANGES** | Duplication real; the two fold helpers have different semantics and §5/§7 sketches define the shared owner differently (P-7). |
| §6 | `solve.cpp` — S-11 `LinalgOptions` honesty, E-05/E-01 | **ACCEPT-WITH-CHANGES** | Ignored options real; option A (thread `zero_test`) is unproven, option B (narrow) should land first; several citations wrong (P-8). |
| §7 | `vector_geometry.cpp` — C-01 single canonical entry, T-03/T-12/S-11 | **NEEDS-TEST-FIRST** | Deleting the 166-line evaluator for a `canon_polynomial` sketch is unproven equivalence (P-9). |
| — | New ID **T-24** | **REJECT** (as numbered) | Three distinct meanings; see `ADDENDUM_PER_FILE.md:32,308-340`. Content §3/§4 survives under a renumbered ID. |
| — | New ID **C-09** | **ACCEPT** (as numbered) | The only unique new ID in the module (`ADDENDUM_PER_FILE.md:54,744`). Content still needs §5/§7 unification. |
| — | New ID **S-11** | **REJECT** (as numbered) | Two distinct meanings (`ADDENDUM_PER_FILE.md:47,598-618`). Content §6/§2 survives under a renumbered ID. |

**Verdict counts (10 verdicts): ACCEPT 1 · ACCEPT-WITH-CHANGES 6 ·
REJECT 2 · NEEDS-TEST-FIRST 1.**

## Problems found

### P-1 — §1 sketch does not use the T-06 shape it cites

`docs/architecture/modules/linalg.md` §1 invents
`struct EigenGate { enum Kind {...}; enum Outcome {...}; }`,
`GateResult<EigenProof> verify_pair(...)` and
`EigenProof::all_proven()`. `TYPES_AND_STATES.md:138-158` defines
`GateResult { GateId id; GateStatus status; FailureKind kind; }` and
`GateReport { std::vector<GateResult> gates; bool all_proven(); }`.
The sketch is therefore neither compilable as written nor mergeable
with the header-side T-06 work in `include-others.md` §30, which uses
the catalogue `GateReport`. Fix the sketch to `GateReport` with named
gate IDs, or §1 will mint a third gate type.

### P-2 — §1 citation drift (material, not cosmetic)

- `finished` lambda: doc says `eigen.cpp:1004-1009`; actual
  `eigen.cpp:992-995`.
- Rational 1×1/2×2 publication: doc says `eigen.cpp:1012-1020`;
  actual `eigen.cpp:1011-1019` (1×1 at :1011-1015, 2×2 at :1017-1019).
  The defect itself is real: both paths set `failure = None` and return
  `finished(result)` with no `verify_pair`/`assemble_pairs` call, while
  the parametric and higher-degree paths do gate.
- `charpoly_dense`: doc says `eigen.cpp:628-640`; actual `:632-643`.
- `two_by_two_pairs`: doc says `:127-135`; actual `:127-141`.
- `reduce_modulo_square`: doc says `:360-367`; the loop runs
  `:360-371` and the fall-through `return false` is at `:371` (257
  iterations, `step <= 256`, not "256 steps").
- `residual_proven_zero`/`vector_proven`: the doc's three-cause list
  (proved non-zero / denominator not constant / cap) conflates two
  functions: the denominator check is in `residual_proven_zero`
  (`:378-380`), the cap is in `reduce_modulo_square` (`:371`). The
  bare-`bool` concern stands; the cause inventory should be split.
- `deflate_rationals` retry: doc says `:667-679`; actual `:670-679`,
  and the retry is guarded by `if (tried.empty() || found.empty())
  return ...` at `:670`, which the doc omits. The "locally safe"
  claim is supported by `deflate_by_root` failing closed at `:675-676`.

### P-3 — §2 sketch defaults to `FailureKind::NotProven`, which does not exist

`include/symmath/core/failure.hpp:37-44` defines exactly
`None, NotSupported, InvalidArgument, ResourceLimit`.
`BudgetExhausted` and `NotProven` exist only as the *proposed*
append-only values in `ERROR_TAXONOMY.md:51-63` (E-01). The §2 After
sketch writes `FailureKind failure = FailureKind::NotProven;` and
§6's sketch uses `BudgetExhausted | NotProven`, with no sequencing
statement that E-01 must land first. The same applies to
`LpOutcome::BudgetExhausted` (§3/§4): a new enum value, not a
reclassification. All three proposals must be sequenced E-01-first.

### P-4 — §2 cause count and budget-exhaustion claim

`unsupported()` has **9 call sites**: `linear_programming.cpp:361,433,
560,565,568,576,580,620,622` — verified. But §2.1 enumerates only
eight (it omits the `:361` read-solution fiction, which is only
recovered in §2.4), while claiming "Nine distinct causes". The
`(void)reason` at `:82` and the `NotSupported` mapping are real.
The further claim that "budget exhaustion inside `CanonBudget`
parsing is indistinguishable" is *plausible* — `parse_entry`
(`:128-135`) returns `false` on `!poly`, and `canon_budget_spend`
(`src/internal/poly_canon.cpp:29-32`) does return `false` on cap
exhaustion — but the doc never traced `canon_polynomial`'s failure
modes, so the specific attribution is **unproven** in this review.
The `parsed.cost` zeroing at `:169` is real and is indeed only used
on the `fully_rational` path (`:624-627`), as the doc claims.

### P-5 — §3 hang is unreachable with the current callers (reachability unproven)

`pivot()` early-returns at `lp_detail.cpp:104` only when
`canon_rat_div(Rational{1}, pivot_line[entering])` is `nullopt`.
`canon_rat_div` (`src/internal/poly_canon.cpp:1042-1044`) returns
`nullopt` **iff the divisor is zero**. `choose_leaving`
(`lp_detail.cpp:77-96`) only selects strictly positive coefficients,
and the other `pivot()` caller, `remove_artificials` via
`find_exit_column` (`:150-157`), only selects non-zero entries. So
the silent no-op, and hence the `while (true)` hang at `:189-196`,
cannot be triggered through either current caller; it is a defensive
guard, not a demonstrated failure mode. The same applies to
`build_standard_form`'s unchecked `a[row]/rhs[row]/senses[row]`
(`:162-186`): its only caller is the LP driver
(`linear_programming.cpp:427,524`), which validates arity at
`:613-617` and builds `expansion.matrix/rhs/senses` in lockstep
(`:297-326`). The invariant-wrapper proposal is still sound, but its
risk/benefit framing ("runtime hang or out-of-bounds read") overstates
reachability; a test that reaches the guard must be written before
claiming the hang.

### P-6 — §3 and §4 `SimplexTableau::build` signatures disagree

§3 After: `static SimplexTableau build(const RatGrid&, const RatVec&,
const std::vector<ConstraintSense>&);` — a value return, no failure
channel. §4 After: the same function with the comment
"size mismatch -> nullopt" — i.e. an `std::optional<SimplexTableau>`
return. Both cannot be the sketch. §4 is otherwise accurate:
invariants live only in comments at `lp_detail.hpp:28-36`, members are
public, and `read_solution` (`lp_detail.hpp:60-64` /
`lp_detail.cpp:218-225`) always returns a value. `evaluate_objective`'s
dead `!solution` branch is at `lp_detail.cpp:228`, not `:227-232` as
cited in §3.4 (minor).

### P-7 — §5/§7 define the shared fold owner incompatibly

`matrix.cpp`'s `fold_product` (`:30-46`) folds only literal rationals
via `exact_rational` (`:21-27`). `vector_geometry.cpp`'s
`fold_product` (`:202-270`) folds via `rational_tree_value`
(`:23-189`, full Pow/POW-POW/root evaluation) plus POW-combine
(`:233-245`). §5's After sketch proposes
`rational_value_of` as "literal Rational only"; §7's After sketch
proposes `rational_value_of(expr, CanonBudget&)` via
`canon_polynomial` with `poly.size() == 1 && first.empty()`. These
are different functions under one name, and neither is shown to
preserve the other file's behaviour. The duplication itself is real
(`matvec` `:303-318` and `dot` `:321-330` use raw `*`/`+` while
`matmul` `:293-297` folds — the doc's citation `:323-338` actually
starts inside `dot` and ends inside `trace`, so it misstates the
range). Also: `entry_or_null` is at `matrix.cpp:68-70`, not `:58-60`;
`build_function` at `:97-114`, not `:95-104`; `minor` dereferences
`*matrix.try_at(r, c)` at `solve.cpp:1294` (inside `:1283-1299`), not
`:1295-1310`, and `columnspace` repeats the pattern at `:1384`,
which §5 omits. §5.3 overstates `map_pair`: after the shape check,
an empty+empty pair is genuinely 0×0, so no shape is lost there; the
real loss is only `matrix_scale`/`matrix_negate` collapsing any
`empty()` matrix (0×N or M×0) to `Matrix{}` at `:445,453`.

### P-8 — §6 errors: wrong budget citation, dead `determinant` branch, misattributed cap

- `CanonBudget{4096}` cited at `solve.cpp:359` is wrong: `:359` is
  `CanonBudget budget{kMat03Budget}`. The only literal `4096` is at
  `:1182` (`coefficient_arrays`).
- `determinant` setting `InvalidArgument` when `rat_determinant`
  returns `nullopt` (`:1264`) is effectively dead code:
  `rat_determinant` (`src/internal/rat_detail.cpp:427-429`) returns
  `nullopt` only for non-square input, and `determinant()` already
  rejects non-square input at `:1245-1248`. The `lu_factor` singular
  case at `:1146` is the real one.
- `kMat03MaxDim` is **not** "applied to `mat03_det`": `mat03_det`
  (`:417-428`) has no cap. The cap lives in `mat03_canonicalize`
  (`:368`), `parametric_lu_factor` (`:1002`) and
  `symbolic_determinant` (`:1223`). The doc misses the real
  inconsistency there: `parametric_inverse`'s comment says "ordem
  <= 3" (`:484`) but `mat03_canonicalize` allows up to 7.
- `rational_inverse` is at `solve.cpp:311-330`, not `:300-330`.
- §6.1 is correct that no face reads `zero_test` (grep: `zero_test`
  appears only at `:1062` `default_zero_test` and in
  `vector_geometry.cpp:381,382,401`), but it omits that
  `adjugate` marks `options` `[[maybe_unused]]` (`:1314`) and that
  `columnspace`/`rowspace` call `row_reduce(matrix)` *without*
  forwarding options at all (`:1378,1391`). Option A (threading
  `zero_test` into parametric gates that use structural
  `canon_rat_form_is_zero`) has no identified hook and is
  **NEEDS-TEST-FIRST**; option B (narrow/drop the parameter) is the
  safe first step and should be stated as the default.

### P-9 — §7 deletion of `rational_tree_value` is unproven equivalence

`rational_tree_value` (`vector_geometry.cpp:23-189`, doc says
`:24-189`) handles POW-POW collapse (`:69-83`), b-th roots
(`:84-108`) and exponent caps of 64 (`:88-91,109-112`). The §7 sketch
replaces it with `canon_polynomial` + `constant_part` checking
(`linear_programming.cpp:139-145`), which is only shown to work for
already-polynomializável entries. Whether `canon_polynomial`
reproduces the POW-POW collapse, the `b <= 64` / `a <= 64` root caps
and the negative-base handling is **not demonstrated** in the doc
or verified here. Citation drift: `angle_cos` is `:372-390` (doc:
`:372-385`), `project_onto` is `:393-417` (doc: `:393-404`).
`norm` recomputing through `rational_tree_value` (`:358-370`) is
real. The `AngleCosResult`/`ProjectionResult` citations
(`vector_geometry.hpp:60-72,79-91`) are wrong: the structs are at
`:54-58` and `:72-76`, with `FailureKind::None` defaults at `:56,75`
— the *point* (None default + `const char* reason`, vs
`NotSupported` defaults elsewhere) is correct.

### P-10 — Registry claims that do not survive the cross-check

- The module doc's claim that T-24, C-09 and S-11 were allocated
  "only from the next free numbers" is **false** for two of the
  three: `ADDENDUM_PER_FILE.md:32,47` shows T-24 with three meanings
  and S-11 with two. Only C-09 is unique (`:54,744`). The doc's
  own statement that T-13…T-23, C-05…C-08, S-09/S-10, P-04/P-05,
  X-06/X-07 are taken is correct.
- **E-03 is phantom reuse**: listed in the registry
  (`linalg.md:15`, tracker row 2) but no §2 body, before/after,
  impact or alternative mentions it. `X-01`/`X-02` appear only in
  risk paragraphs, never as proposal content. The tracker is
  otherwise accurate (7 rows, all `- [x]`, LOC correct; verified by
  `grep -c`).
- The cross-cutting note's header citations are wrong:
  `solve.hpp:67,84,98,112,186` should be `solve.hpp:58,78,90,101,
  158,175` (six `NotSupported` defaults, not five), and
  `linear_programming.hpp:54` should be `:55`. The claim that all
  5 headers were read completely cannot be verified from the doc;
  only the cited lines were checked here.

### P-11 — Files with no analysis / generic concerns

None. Every one of the 7 files has a section with code-grounded
concerns and a proposal; there are no blank, `—`, or
"see module doc" cells, and no file is a no-proposal file. The
closest to generic: §4 (header half only — its concerns duplicate
§3's and it adds no independent proposal), and §6.4's
`mat03_`/`sld05_`/`mat04_` naming paragraph, which the doc itself
deferrs as cosmetic. The review therefore finds no unanalysed file,
but §4 should be merged into §3 rather than counted as a separate
proposal.

## Duplicates and conflicts with other modules

| linalg proposal | Duplicate / conflict | Location |
|---|---|---|
| §1 T-06/P-01, E-05 (eigen gate, `origin` derivation) | Same defect, same header: E-05 + T-06/P-01 with a `GateReport` field | `include-others.md` §30 (`eigen.hpp`) |
| §1 / §6 E-05 defaults | Six `NotSupported` defaults, `GateReport` for `LinearSolution`, options contract — overlaps §6 wholesale | `include-others.md` §33 (`solve.hpp`) |
| §2 E-02 typed refusal, `LpResult` default | T-04 + E-05, `LpStatus` gains `Undecided` as neutral default — conflicts with §2's sketch, which keeps `Unknown` | `include-others.md` §31 (`linear_programming.hpp`) |
| §2/§6 S-11 (options honesty) | Different meaning: `QuadratureAttempt` (RAII halt/accumulator owner) | `numeric.md` §1 (S-11) |
| §2/§6 S-11 (options honesty) | Same theme as §33's S-12 consumption contract; also `include-core.md` §8 S-12 | `include-others.md` §33; `include-core.md` §8 |
| §3/§4 T-24 (`SimplexTableau`) | Different meaning: `SignAlgebra` + `SignVerdict` | `inequalities.md` §1 (T-24) |
| §3/§4 T-24 (`SimplexTableau`) | Different meaning: `TrackedValue` / `ErrorBound` | `numeric.md` §§6, 10 (T-24) |
| §7 C-01 + S-11 (`angle_cos`/`project_onto`) | Same defect: E-02 + S-12, one options contract, `NormRefusal` | `include-others.md` §34 (`vector_geometry.hpp`) |
| §5 T-10 `MatrixIndex` increment | Not a duplicate: T-10 and `MatrixIndex` are already defined in `TYPES_AND_STATES.md:216-250` (citing `matrix.cpp:69`); §5 must reuse, not redefine | `TYPES_AND_STATES.md` T-10 |
| §2/§3/§6 `BudgetExhausted` / `NotProven` | Proposed E-01 values, not yet in `failure.hpp` — all linalg proposals depend on `ERROR_TAXONOMY.md` E-01 landing first | `ERROR_TAXONOMY.md:51-63` |

## Unification candidates (for the unifier)

- **U-L1 — Renumber T-24 (linalg).** Keep the `SimplexTableau` /
  `PivotDecision` content, allocate a fresh global ID; do not merge
  with `inequalities` T-24 (`SignAlgebra`) or `numeric` T-24
  (`TrackedValue`) — they are unrelated types.
- **U-L2 — Merge S-11 (linalg) into one `LinalgOptions` consumption
  contract.** One owner: either renumber linalg's S-11 to the next
  free ID or fold it into `include-others.md` §33's S-12 contract,
  and renumber `numeric.md` §1's `QuadratureAttempt` S-11. State per
  face which field (`zero_test`, `limits`) is consulted, or drop the
  parameter.
- **U-L3 — One `GateReport`.** `TYPES_AND_STATES.md` T-06 is the
  single definition; §1's `EigenGate`/`GateResult<EigenProof>` and
  §30/§33's `GateReport` fields must be the same type. `EigenResult`
  gets `GateReport proof`, `origin` derived by P-01.
- **U-L4 — Sequence E-01 before any `NotProven`/`BudgetExhausted`
  use.** Linalg §§2, 3, 4, 6 all depend on the `ERROR_TAXONOMY.md`
  E-01 append-only extension; the unifier should order the E-01
  migration first, then the per-struct E-05 default neutralisation
  (one batch for §§30–34 of `include-others.md`).
- **U-L5 — One `rational_value_of` / `LinalgFold`.** §5's
  literal-only version and §7's `canon_polynomial` version cannot
  both be the shared owner. Pick one semantics, prove it against
  `vector_geometry.cpp:69-113` (POW-POW, roots, caps) with property
  tests (X-01) before deleting `rational_tree_value`.
- **U-L6 — One `LpResult` refusal shape.** §2's `LpRefusal` +
  `NotProven` default vs `include-others.md` §31's T-04 validated
  `LinearProgram` + `LpStatus::Undecided` + `failure -> None`.
  Merge into one: validated construction + typed refusal + neutral
  default; decide `LpStatus`'s neutral value once.
- **U-L7 — One `LUFactors` singular shape.** §6's
  `FactorizationStatus { Factored, Singular, Undecided }` vs
  `include-others.md` §33's `const char* reason` (E-02). Prefer the
  status enum (a kind, not a string); drop the reason-string variant.
- **U-L8 — Merge §4 into §3.** The header half is not a separate
  proposal; one T-24 entry with a single `build()` signature
  (decide `std::optional<SimplexTableau>` vs value return once).

## Open items

1. **E-01 sequencing:** confirm `BudgetExhausted`/`NotProven` land in
   `include/symmath/core/failure.hpp` before §§2/3/4/6 sketches are
   implemented; until then the §2/§6 sketches do not compile.
2. **§7 equivalence proof:** property tests showing
   `canon_polynomial`-based `rational_value_of` matches
   `rational_tree_value` on POW-POW, b-th-root, negative-base and
   `|exponent| > 64` cases — required before deletion (NEEDS-TEST-FIRST).
3. **§3 reachability:** a test (or a proof) that the `pivot()` guard
   at `lp_detail.cpp:104` and the `build_standard_form` size checks
   are reachable; if not reachable, downgrade the hang/OOB framing to
   "defensive invariant".
4. **§6 option A vs B:** decision needed — narrow the signatures
   (B, safe) or thread `zero_test` with a named hook (A, unproven).
   Also decide whether `adjugate`/`columnspace`/`rowspace` take
   options at all.
5. **Renumbering:** T-24 and S-11 must be renumbered globally
   (U-L1/U-L2); C-09 is the only linalg new ID that can stay.
6. **Tracker honesty:** remove the phantom E-03 reuse from
   `trackers/src-linalg.md` row 2 and the module registry, or add
   the missing E-03 content to §2.
7. **Header halves:** confirm whether `include-others.md` §§30–34
   are to be implemented as the header halves of linalg §§1, 2, 6, 7
   (they duplicate the same defects), and record the single owner
   per result struct.
