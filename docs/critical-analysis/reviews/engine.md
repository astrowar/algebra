# Critical review — `src/engine/` only

**Output (only file created):** `docs/critical-analysis/reviews/engine.md`.
No production or test code and no existing `docs/architecture/` file was
modified. `git status --short` before work showed only pre-existing
untracked entries (`coverage-asan/`, `docs/critical-analysis/reviews/`,
`tools/mutation/repl_results_*.json`); those were preserved untouched.

## Scope and method

Method: `docs/critical-analysis/PROMPT.md` (its §1 inventory/tracker,
§2 per-file evidence/before-after/impact/alternatives, §3 ID discipline,
§4 verification). Documentation only.

Sources read in full (not grep alone):

- All 9 files under `src/engine/` (`find src/engine -type f | sort`;
  `wc -l` total **3,128 LOC**, tracker LOC per file matches `wc -l`):
  `composition.cpp` 672, `definitions.cpp` 302, `limits.cpp` 52,
  `patterns.cpp` 765, `rules.cpp` 698, `status.cpp` 297,
  `term_apply.cpp` 272, `term_apply.hpp` 55, `traversal.cpp` 15.
- Public/private boundary headers actually cited:
  `include/symmath/engine/{composition,definitions,limits,patterns,rules,
  status,traversal}.hpp`, `src/engine/term_apply.hpp`,
  `include/symmath/core/failure.hpp`, `include/symmath/core/trap.hpp`,
  `include/symmath/core/identifier_generator.hpp`,
  `include/symmath/core/proof_origin.hpp`, `src/internal/iterate.hpp`,
  `src/internal/walk.hpp` / `src/internal/walk.cpp` (for `form_seen`).
- Catalogues / cross-checks: `docs/architecture/modules/engine.md`
  (923 lines), `docs/architecture/trackers/src-engine.md`,
  `docs/architecture/ADDENDUM_PER_FILE.md`,
  `docs/architecture/TYPES_AND_STATES.md`,
  `docs/architecture/ERROR_TAXONOMY.md`,
  `docs/architecture/TEST_STRATEGY.md`,
  `docs/architecture/FILE_TRACKER.md`, and the proposal registries of
  the other module docs (`algebra`, `internal`, `inequalities`,
  `numeric`, `linalg`, `calculus`, `core`, `solver`).
- Targeted `grep`/`sed` spot-checks of every `file:line` claim below
  against the files above. Where a claim was about tests
  (`tests/memory_budget_test.cpp`, `tests/engine_guards_test.cpp`),
  the test file was grepped, not read in full — verdicts do not depend
  on ungrepped test internals.

**Verdict scale.** `ACCEPT` = premise verified and sketch implementable
as written. `ACCEPT-WITH-CHANGES` = problem real, direction sound, but
the sketch/ID/scope needs correction before implementation.
`NEEDS-TEST-FIRST` = the change would alter observable behaviour or
record evidence that current code does not expose; pin current
behaviour / build the missing channel first. `REJECT` = premise or
sketch is wrong enough that the proposal should not proceed in this
form. Verdicts are per **registry ID** (16 IDs in the engine doc),
not per occurrence; file-section notes follow in §4.

---

## 1. Verdict summary (16 proposal IDs)

| ID | Proposal (engine doc) | Verdict | One-line reason |
|---|---|---|---|
| T-18 | `StopRecord` / `StopCause` (§§1, 4, 5, 7, 8) | **NEEDS-TEST-FIRST** | Stop tuples are real, but cycle/held/cap mappings, `BudgetId`, and E-01 dependency are unpinned; `BetaStop` is defined twice. |
| S-09 | Single iteration core (§1) | **NEEDS-TEST-FIRST** | Pure faces differ from cores in null/history/budget semantics, not only in budget; pin those first. |
| S-10 | `ResourceLimits` as passed value / `LimitsScope` (§3) | **ACCEPT-WITH-CHANGES** | Global + dead fields verified; sketch has an invalid `const` free function and mis-scopes §§2/§5. |
| C-07 | Single dispatch table (§§2, 5) | **ACCEPT-WITH-CHANGES** | Exhaustive switches verified; one table cannot serve `subject_of` and `folded_constant_value` as sketched. |
| P-05 | `RewriteProof` / `AppliedRule` trail (§§2, 5) | **NEEDS-TEST-FIRST** | Bare `vector<RuleId>` verified, but the trail's gate evidence is not exposed by `RuleResult` or by `rewrite()`'s options. |
| X-07 | Engine property matrix (§§1, 4, 7) | **ACCEPT-WITH-CHANGES** | Needed before S-09/T-18, but the ID collides and the matrix/harness must be specified, not just named. |
| T-06 | `GateReport` / `ProofReport` (§§1, 2, 5) | **ACCEPT-WITH-CHANGES** | Correctly reused as a dependency, but §§2/§5 sketches replace gates with a `bool`. |
| T-08 | Registry pattern (§6) | **ACCEPT-WITH-CHANGES** | `Operation` catalogue defect is real; this is an *application* of the FnKind pattern, not the T-08 registry itself. |
| T-09 | `PowerClass` (§5) | **ACCEPT-WITH-CHANGES** | Catalogue reuse is legitimate; engine adapters for `Rational` folding and folded exponents are not sketched. |
| T-12 | `ResourceBudget` (§§1, 3, 7) | **ACCEPT-WITH-CHANGES** | Caps are real, but the catalogue sketch has no memory field and S-10 already proposes a competing mechanism. |
| E-01 | Split `ResourceLimit` (§§1–5, 7) | **ACCEPT-WITH-CHANGES** | Diagnosis verified (28 engine uses); `BudgetExhausted`/`NotProven`/`Incomplete` do not exist in `failure.hpp` yet. |
| E-02 | Typed refusal reasons (§§1, 4, 8) | **ACCEPT-WITH-CHANGES** | `const char*` reasons are everywhere; §§1/§8 sketches still keep or drop a string without a typed replacement. |
| E-03 | `AttemptResult` (§4) | **ACCEPT-WITH-CHANGES** | Fits `first_rewrite`, but the doc also invents a parallel `RewritePassOutcome`. |
| X-01 | Property tests for pure kernels (§§4, 7) | **ACCEPT-WITH-CHANGES** | Engine kernels are testable, but no engine-specific property list is given. |
| X-03 | Mutation testing (§§1, 4) | **ACCEPT-WITH-CHANGES** | Catalogue X-03 is solver-specific; engine mutants for composition/patterns must be listed. |

**Counts: ACCEPT 0, ACCEPT-WITH-CHANGES 13, NEEDS-TEST-FIRST 3, REJECT 0.**

No file lacks a section (9/9), and no proposal is REJECT at ID level:
every defect in the engine doc was reproduced in code. The three
NEEDS-TEST-FIRST verdicts are about *unpinned semantics / missing
evidence channels*, not about doubt that the code is messy.

---

## 2. Per-proposal verdicts with evidence

### T-18 — `StopRecord` / `StopCause` — NEEDS-TEST-FIRST

Problem is real. `CompositionOutcome` (`include/symmath/engine/composition.hpp:164-175`)
carries `converged` + `failure` + `reason`; `TransformResult`
(`include/symmath/engine/rules.hpp:189-209`) carries `StopReason` +
`FailureKind` + derived `converged()`; `RewriteOutcome`
(`include/symmath/engine/definitions.hpp:159-170`) carries
`stabilized` + `failure`; `TermApplyOutcome` (`src/engine/term_apply.hpp:41-45`)
carries only `converged` + `rounds_used`. The same cycle is
`converged=false`, `failure=None` in `fixed_point_core`
(`src/engine/composition.cpp:146-148`), `ResourceLimit` in
`run_rewrites` (`src/engine/definitions.cpp:216-217`), and
`CycleDetected` + `ResourceLimit` in `transform`
(`src/engine/rules.cpp:683-685`).

Why not ACCEPT-WITH-CHANGES:

1. **The derived mapping is unvalidated and partly wrong-headed.**
   The §1 sketch maps `Cycle → FailureKind::Incomplete`. E-01 defines
   `Incomplete` as "partial result published; completeness not
   established" (`docs/architecture/ERROR_TAXONOMY.md:51-83`), not as
   "iteration revisited a form". A cycle in `fixed_point` returns
   `result.value` (the revisited form, `src/internal/iterate.hpp`:
   `Cycle` returns `{next, …}`), which is arguably a partial result —
   but `transform` only detects cycles when
   `options.cycle_detection` is true (`src/engine/rules.cpp:683`,
   default `rules.hpp:161`), and `patterns.cpp` never detects them
   (`/*detect_cycles=*/false`, `src/engine/patterns.cpp:619`). One
   `StopCause::Cycle` therefore covers three different policies
   (detected / disabled / never attempted). Pin which policy each
   route claims before fixing the mapping.
2. **`BudgetId` is invented.** The sketch uses
   `std::optional<BudgetId>`; no `BudgetId` exists in
   `TYPES_AND_STATES.md`, `ERROR_TAXONOMY.md`, or the code. Either
   define it (a named cap from T-12/S-10) or drop the field — the
   unifier cannot merge an undefined type.
3. **`StopCause` conflates two cores.** `PredicateFalse` belongs to
   `nest_while_core` (`composition.cpp:180-207`); `fixed_point_core`
   has no such status (`src/internal/iterate.hpp:27-37`). The sketch
   defines one enum for both without a per-core translation table.
4. **Beta duplication.** §7 defines `BetaStop` inside `BetaOutcome`
   and §8 defines the same enum inside `TermApplyOutcome` (see §7/§8
   below). T-18 cannot land until there is one beta stop type or an
   explicit translation table.
5. **E-01 dependency.** `FailureKind` has exactly four values
   (`include/symmath/core/failure.hpp:38-44`); `BudgetExhausted`,
   `NotProven`, `Incomplete` do not exist. Every `failure()` sketch in
   the engine doc is a forward reference. The only `BudgetExhausted`
   in the tree is a different enum,
   `AlgebraicComparisonStatus` (`include/symmath/solver/algebraic.hpp:114`).

Also: the §1 "five switch arms" claim is a miscount — `fixed_point_core`
has six `case` branches covering seven `IterateStatus` values
(`composition.cpp:143-165`). The `nest` sketch
`nest(...) { return nest_list_core(...).expression; }` omits the
`std::vector<Expression>& history` out-parameter that
`nest_list_core` requires (`composition.cpp:275-323`) and silently
turns `nest` from unbounded into capped (the core returns the initial
form when `times > limits.iterations`, `composition.cpp:286-290`).

### S-09 — single iteration core — NEEDS-TEST-FIRST

The duplication is real for `nest_list` / `compose` / `fold_left`:
pure `nest_list` (`composition.cpp:405-411`) pushes every result,
including nulls, into history with no budget check, while
`nest_list_core` (`composition.cpp:275-323`) rejects nulls and
pre/post-charges memory. But the doc overstates the base case:

- **The intro claim is false as written.** §1 says "each iterative
  route has a `*_core` … and `*_report` faces expose that core while
  the pure faces project only `.expression` from it." That holds only
  for `fixed_point` (`composition.cpp:413-419` → `fixed_point_core`)
  and `nest_while` (`composition.cpp:413-415` → `nest_while_core`).
  `compose` pure (`composition.cpp:383-390`), `fold_left` pure
  (`composition.cpp:423-428`) and `nest` pure
  (`composition.cpp:398-403`) do **not** call their cores. `nest`
  has no core of its own at all; `nest_list_core` is a history
  builder, not a `nest` core.
- **Pure and core semantics differ beyond budget.** Pure `nest_list`
  includes null results in history; `nest_list_core` drops them
  (`composition.cpp:307-312`). Pure `compose` returns `std::nullopt`
  on the first null step; `compose_core` keeps the last valid form
  and marks `failure` (`composition.cpp:243-260`). Routing pure
  faces through cores therefore changes observable return values
  below budget, not just above it. The doc's risk section mentions
  only `nest`/`nest_list` gaining a budget; it must also pin
  null-handling and history-shape differences first.
- **Scope overreach.** `src/internal/iterate.hpp` is used by exactly
  two call sites: `composition.cpp:134` and `patterns.cpp:613`. The
  header explicitly states `rules::transform` does **not** use it
  (different check order, optional cycle detection) and
  `simplify_recursive` does not either. T-18 may unify *vocabulary*
  across `transform`/`rewrite`/beta, but S-09 cannot unify their
  *loops* without changing check order. The doc does not draw this
  line.

Test-first work: a property/example suite pinning, for each pure
face, null handling, history contents, and behaviour at
`times == iterations`, `times == iterations+1`, and over-memory
forms — before any face is re-routed.

### S-10 — `ResourceLimits` as passed value / `LimitsScope` — ACCEPT-WITH-CHANGES

Verified: `g_default_limits` (`src/engine/limits.cpp:11`),
`default_limits()` returning a copy (`:25`) and
`set_default_limits` replacing it (`:27`) with no lock; the header
documents a single-thread contract (`limits.cpp:3-5`). Repo-wide
grep: `recursion_depth` and `time_budget` (`include/symmath/engine/limits.hpp:37,40`)
have **no reader anywhere** in `src/`, `include/`, or `tests/` —
only the declarations and a comment in
`include/symmath/numeric/value.hpp:120`. `LimitExceeded` is produced
nowhere: the only uses are the five `case` labels in
`limit_exceeded_name` (`src/engine/limits.cpp:16-20`).

Required changes before implementation:

1. **Fix the sketch.** `ResourceLimits default_limits() const;`
   (free function, no `this`) is invalid C++. `check()`'s sketch
   (`BudgetVerdict check(ResourceLimits, std::size_t nodes, std::size_t footprint_bytes)`)
   does not say how it treats `iterations` / `recursion_depth` /
   `time_budget`, and `LimitExceeded` has no `Iterations` handling
   distinct from the existing `Iterations` value (it does:
   `limits.hpp:69`).
2. **Correct the caller scope.** The doc claims "every caller in
   §1, §2 and §5 reads the global at call time". False:
   `definitions.cpp` and `rules.cpp` use per-operation
   `memory_budget_bytes` (`definitions.hpp:153`,
   `rules.hpp:166`); only `composition.cpp` (four sites: `132`,
   `180`, `277`, `441`) and `patterns.cpp:607` call
   `default_limits()`. The proposal's blast radius is therefore
   smaller — and `tests/memory_budget_test.cpp:42-43,89-139` already
   restores the global via a `LimitsGuard` / save-restore pattern,
   which the doc should build on instead of presenting leakage as
   unmitigated.
3. **Decide the dead fields.** Wire `recursion_depth`/`time_budget`
   into `check()` or mark them reserved in `limits.hpp`. The doc
   correctly rejects both mutex-only and deletion, but leaves the
   decision open; it must be closed in the proposal, not deferred.
4. **Address `exceeds()` zero semantics** (missed by the doc):
   `ResourceLimits::exceeds` (`limits.cpp:36`) is `nodes > max_nodes`
   with **no** zero-means-unlimited guard, unlike
   `exceeds_memory` (`limits.cpp:38-40`) and unlike
   `over_node_budget` (`rules.cpp:562-564`) and the `max_nodes != 0`
   checks in `definitions.cpp:212`. Whether `max_nodes == 0` is
   "unlimited" (options) or "exceeds immediately" (`ResourceLimits`)
   must be unified by S-10, not left as two conventions.
5. The "three memory predicates re-implement the factor" framing is
   overstated: `exceeds_memory_estimate` (`limits.cpp:42-44`) *calls*
   `exceeds_memory(footprint * kFootprintSafetyFactor)`, while
   `over_memory_estimate` (`limits.cpp:47-50`) needs
   `estimate_footprint(form)` first. They are two entry points, not
   three copies; the real defect is that callers must know which
   entry point takes a footprint vs. bytes.

### C-07 — single dispatch table — ACCEPT-WITH-CHANGES

Verified: `subject_of` is an 87-line family/subtype switch
(`src/engine/definitions.cpp:26-112`, **not** 26-120 / 95 lines —
`definitions.cpp:120` is a doc-comment line for `apply_definitions`).
Only `Symbol`/`Constant` (`:33-36`) and `Fn` with non-empty identity
(`:43-46`) return a subject; everything else `break`s to
`return std::nullopt` (`:111`). `folded_constant_value`
(`src/engine/rules.cpp:100-192`) has the same shape: only
`Add`/`Mul` (`:108-111`) and `Pow` (`:112-120`) act, plus a
`try_rational()` fast path (`:102-104`) the doc omits.

Required changes:

1. **One table cannot serve both consumers as sketched.** `subject_of`
   returns `std::optional<Identifier>`; `folded_constant_value`
   returns `std::optional<Rational>`. A single "dispatch table"
   needs a handler-type design (two columns? a visitor? two tables
   over one key type?) that the doc never sketches. The claim
   "the same table serves `rules.cpp` constant folding" (§2) is
   unsubstantiated, and `ADDENDUM_PER_FILE.md` repeats it without
   evidence.
2. **`head_identifier` is not the same dispatch.**
   `patterns.cpp:235-246` additionally handles
   `is_custom_function` / `custom_function_name` (`:238`) and falls
   back to `fn_kind_name` (`:243`) — neither exists in
   `subject_of`. C-07 must state whether the table is
   `NodeIdentity → Identifier` only, or also covers custom functions.
3. Renumber (collision, §3 below) and add the exhaustive per-subtype
   test the doc already proposes — but for `folded_constant_value`
   too, not only `subject_of`.

### P-05 — `RewriteProof` / `AppliedRule` trail — NEEDS-TEST-FIRST

The bare-id problem is verified: `RewriteState::applied`
(`definitions.cpp:15-18`) and `PassState::applied`
(`rules.cpp:498-501`) are both `std::vector<RuleId>`, copied into
outcomes by `commit` (`definitions.cpp:173-179`) and
`out.applied = state.applied` (`rules.cpp:694`) with no iteration,
node count, or gate evidence.

The sketch cannot be built from current data:

1. **`assumptions_used` has no source in `definitions.cpp`.**
   `RewriteOptions` (`definitions.hpp:146-154`) has no `Assumptions`
   field, and `RewriteRule::right` is
   `std::function<Expression(const MatchResult&)>`
   (`definitions.hpp:36-37` — the `rule_delayed` builder). There is
   no assumption channel at firing time in `rewrite()`.
2. **In `rules.cpp`, `step_node` cannot record gate evidence.**
   `RuleResult` is only `{ bool applied; Expression expression; }`
   (`include/symmath/engine/rules.hpp:34-51`). `proven_nonzero_base`
   (`rules.cpp:265-269`) runs inside the rule closures
   (`pow_zero_rule` at `rules.cpp:399-409`,
   `reciprocal_cancel_rule` at `rules.cpp:426`) and never surfaces
   "literal vs. hypothesis" to `step_node` (`rules.cpp:513-522`).
   The doc's alternative — "re-inspecting the rule" — is correctly
   rejected, but the required fix (extend `RuleResult` with a
   `GateReport`/proof field, or have rules stamp their own evidence)
   is never sketched.
3. **`ProofOrigin::RewritingProved` derivation is unproven.**
   `ProofOrigin` exists (`include/symmath/core/proof_origin.hpp:37`),
   but no engine code sets it from `transform`/`rewrite`; the only
   setters found are in `src/calculus/integrate.cpp`
   (`:4297`, `:4366`, `:4405`, `:4873`). P-05 must first decide who
   consumes the trail and what gate makes `RewritingProved` valid.
4. `PassState::seen` → `std::vector<CanonicalKey>` (T-03) is
   unvalidated: T-03's `CanonicalKey` is a hash + structural string
   (`TYPES_AND_STATES.md:74-85`) with no implementation in the tree,
   and `form_seen` uses `Expression` equality
   (`src/internal/walk.cpp:186`). Changing cycle detection to keys
   needs an equivalence property first.

### X-07 — engine property matrix — ACCEPT-WITH-CHANGES

Needed: matcher behaviour is indeed specified by reading
`match_node` (`patterns.cpp:466-512`), and §4/§7 correctly identify
unpinned areas (sequence counts / `longest`, `Except` trial
isolation, beta capture-avoidance). But the proposal as written is
a label, not a matrix: no generators, oracles, or property list
beyond "sequence counts, `longest` order, `Except` trial
isolation" and "fixed-point / cycle / budget-stop / matcher-
backtracking / beta capture-avoidance". Required: (a) renumber
(collision, §3); (b) a concrete property table per property, with
the oracle for each (e.g. `match_with_bindings` vs. `match` for
the same input; `beta_reduce` then `beta_reduce` idempotence —
careful: `beta_reduce` discards `capped`, so idempotence alone
does not pin the cap); (c) decide what happens when a property
fails against current behaviour (fix code vs. pin the bug as a
named refusal — the doc never says). The fresh-name uniqueness
question in §7 must be a property *before* any `fresh_round`
threading (see §7 below).

### T-06 — `GateReport` / `ProofReport` — ACCEPT-WITH-CHANGES

Catalogue definition is sound (`TYPES_AND_STATES.md:138-158`).
Engine use is inconsistent: §1 defers T-06 ("`GateReport` is layered
on top later") — good — but §2's `AppliedRule` has
`bool assumptions_used` and §5's has `bool used_assumption` /
`bool assumptions_used`, i.e. gates reduced to a boolean, exactly
what T-06 exists to avoid. P-05 must embed `GateReport` (or
`GateResult` per firing) instead of a bool. Also, T-06 is used in
the registry for §§1, 2, 5 but no §1/§2/§5 sketch shows a
`GateResult`/`GateId`; the registry claim overstates the body.

### T-08 — registry pattern — ACCEPT-WITH-CHANGES

`status.cpp` defect verified: four hand-synced views — `Operation`
enum (`include/symmath/engine/status.hpp:11-116`), `kNames`
(`status.cpp:66-162`), `declared_operations()` (`status.cpp:34-61`,
95 entries — verified by count), and `operation_is_stub`
(`status.cpp:167-295`, 95 `case` labels + `default: return false`
at `:291-292`). The `static_assert` at `status.cpp:163` checks only
`kNames` length; `declared_operations` and `operation_is_stub`
completeness are unasserted. Adding a new enumerator is currently
caught by the `kNames` assert only if a name is forgotten; a
forgotten `operation_is_stub` case silently returns `false`.

Required changes: (1) This is an **application** of the T-08
pattern, not the T-08 (`FnKind`) registry itself — label it as such;
other modules do the same, but the engine registry entry should say
"pattern, new registry". (2) The sketch's
`static_assert(OPERATION_REGISTRY.size() == <enum count>)` is a
placeholder; the enum has no count sentinel — the doc's risk note
("derive from a sentinel enumerator") must become the sketch, not a
mitigation aside. (3) §6 cites `E-05` "for the default", but
`E-05` is about result structs defaulting `failure` to
`NotSupported` (`ERROR_TAXONOMY.md:141-149`), not about a switch
`default:` returning `false`. (4) The `symmath_version()` /
`is_debug_stub_build()` concerns (§6, `status.cpp:26` and `:32`)
are raised but **no proposal addresses them** — either add a
proposal or drop the concern. (5) The "measured" stub claim
(`status.cpp:168-170` comment) is not independently verified here
(the probe evidence was not read); the review should not repeat
"measured" as fact.

### T-09 — `PowerClass` — ACCEPT-WITH-CHANGES

Catalogue reuse is legitimate: `TYPES_AND_STATES.md:196-214`
defines a total `classify_power(base, exponent)` over
`Expression`s. The engine application needs adapters the doc does
not sketch: `fold_rational_power` works on already-folded
`Rational` children (`rules.cpp:72-92`), not on `Expression`s, and
`contains_negative_power` (`rules.cpp:225-242`) distinguishes
literal vs. folded exponents and requires `is_integer()` on the
folded exponent (`:235`) — so a non-integer negative folded
exponent (e.g. `x^(-1/2)` folded) is *not* flagged today. A
`PowerClass` replacement must preserve or deliberately change that
integer gate, with a test. Also, `fold_rational_power`'s `0^0`
refusal (`:77`) and integer-exponent check (`:76`) are about
`Rational` values, not the expression-level classification in the
catalogue. Verdict is ACCEPT-WITH-CHANGES, not ACCEPT, because the
adapter design is missing.

### T-12 — `ResourceBudget` — ACCEPT-WITH-CHANGES

Caps are real and scattered (`kBetaRounds = 64`,
`term_apply.cpp:193`; `max_iterations`/`max_nodes` duplicated in
`rules.hpp:158-168` and `definitions.hpp:146-154`, both
32 / 1024 / 256 KB). But: (1) the catalogue sketch
(`TYPES_AND_STATES.md:252-270`) has fields `nodes`, `iterations`,
`depth` and `on_exhaustion()` — **no memory field**, so embedding
a `ResourceBudget` in `TransformOptions`/`RewriteOptions` (which
carry `memory_budget_bytes`) requires extending the sketch; (2)
S-10 proposes a competing mechanism (`LimitsScope` / `check()`)
for the same duplication and the doc never says which wins;
(3) §1's claim that T-12 covers `composition.cpp`'s `ResourceLimits`
use is fine, but `ResourceLimits` itself already *is* a typed cap
struct — T-12's value here is naming/unifying, not introducing
caps. Pick one mechanism (S-10's `check()` vs. T-12 embedding) and
say so.

### E-01 — split `ResourceLimit` — ACCEPT-WITH-CHANGES

Diagnosis verified: 28 `ResourceLimit` sites in `src/engine/`
(grep count matches `ERROR_TAXONOMY.md:11`), including the
four-job conflation (cycle = budget in `definitions.cpp:216-217`
and `rules.cpp:683-685`; functor-absence as `InvalidArgument` in
`composition.cpp:149-152` and `compose_core` `composition.cpp:247-254`;
beta cap invented as `ResourceLimit` in `composition.cpp:345-347`).
Required changes: (1) Sequence after the `failure.hpp` append-only
extension (the kinds do not exist yet, §2/T-18 above); (2) decide
the cycle mapping (`Incomplete` vs. `NotProven` — see T-18) and
whether `patterns.cpp`'s unreachable `Cycle`/`AdoptionMemory`/
`NullStep` cases (grouped into the iteration-ceiling
`reject_overflow` at `patterns.cpp:640-646`, with the adoption
lambda hard-wired `[](...) { return false; }` at `:618`) get a
real mapping; (3) `nest_while`'s predicate-holds-at-ceiling
(`composition.cpp:203-206`) is a budget cut, but `FixedPoint` in
`iterate_until_stable` is not — the doc's mapping must not lump
them.

### E-02 — typed refusal reasons — ACCEPT-WITH-CHANGES

`const char* reason` is used throughout (`composition.cpp` sets
dozens of ASCII literals; `FrontierReport.reason` is
`const char*`, `failure.hpp:71-83`). The catalogue rule is clear:
typed `*_Refusal` enums, one canonical literal per value, `reason`
as diagnostic only (`ERROR_TAXONOMY.md:85-108`). Required changes:
§1's `StopRecord` sketch drops `reason` entirely without naming a
typed replacement, and §8's sketch **keeps**
`const char* reason` alongside `FailureKind failure` — i.e. it
retains the anti-pattern it claims to remove. Pick the typed
enum(s) per outcome type (`StopCause` / `BetaStop` / `LimitExceeded`)
and make `reason` derived or diagnostic-only, consistently.

### E-03 — `AttemptResult` — ACCEPT-WITH-CHANGES

`first_rewrite` (`patterns.cpp:572-581`) silently skips rules
whose `rule.right(found)` produces a null expression
(`:577-578`) and rules with an empty `rule.right` (`:576`) — the
"silent skip" claim is verified. E-03's shape
(`AttemptResult<T> { std::optional<T> value; GateReport gates;
FailureKind kind; }`, `ERROR_TAXONOMY.md:110-128`) fits this
internal function. Required change: the §4 sketch also invents
`RewritePassOutcome { Expression; StopRecord stop;
std::vector<RuleId> skipped_null; }` — a second, parallel attempt
shape. Use one: either `AttemptResult<Expression>` at the
`first_rewrite` level and `StopRecord` at the `rewrite_to_stable_report`
level, or drop `RewritePassOutcome` and return
`AttemptResult<Expression>` with a `StopRecord` inside its
`GateReport`. Do not introduce both.

### X-01 — property tests for pure kernels — ACCEPT-WITH-CHANGES

`match_node` / `beta_reduce` / `folded_constant_value` are pure
kernels and property-testable in principle. The catalogue X-01
table, however, enumerates specific kernels (`DensePoly`,
`CanonPoly`, `PowerClass`, `FnKind`, …) — no engine kernel is
listed. The engine doc cites X-01 for §§4 and 7 but gives no
property list. Required: an engine-specific property table
(matcher: `match` ≡ `match_with_bindings(...).matched()` on
generated patterns; beta: capture-avoidance / idempotence with the
cap caveat from T-18; folding: `folded_constant_value` agrees
with literal evaluation on generated constant trees). Until that
table exists, X-01 here is a placeholder, not a proposal.

### X-03 — mutation testing — ACCEPT-WITH-CHANGES

Catalogue X-03 is explicitly "Mutation testing **of the solver**"
(`TEST_STRATEGY.md:65-88`), with solver mutants (`tried` lifetime,
`DistinctSet`, `radical_counts`, taxonomy mutants). The engine doc
cites X-03 for §§1 and 4 ("mutation testing of the seams that
fixed bugs live in") without listing a single engine mutant.
Required: engine mutants — e.g. drop the `detect_cycles` flag in
`fixed_point_core`, swap `Cycle` → `FixedPoint` in the switch,
remove the pre-step memory charge in `nest_list_core`,
change `pattern_equal` to compare `predicate_id`, make
`term_apply_outcome` return `converged=true` on `capped`. Without
that list, the citation is decorative.

---

## 3. Problems found

### 3.1 The "globally next-free" ID claim is false for all six new IDs

The registry header (`modules/engine.md:12-19`) claims T-18, S-09,
S-10, C-07, P-05, X-07 are "globally next-free" and do not collide
with locally reused T-13..T-17 / S-06..S-08 / X-06. Against the
combined snapshot (`ADDENDUM_PER_FILE.md:26,45-46,52,57,63`):

| Engine ID | Engine meaning | Other module(s) with a different meaning |
|---|---|---|
| **T-18** | `StopRecord` (§1) | algebra §2 `PowerMergePolicy`; internal §35 `CanonOutcome` / `CanonResult<T>` |
| **S-09** | single iteration core (§1) | algebra §1 `BudgetLedger`; internal §35 `CanonBudget` sub-allocation / `BudgetLease` |
| **S-10** | `ResourceLimits` passed value (§3) | algebra §8 `GroebnerComputation` (RAII owner) |
| **C-07** | single dispatch table (§2) | algebra §1 `AlgebraHead` dispatch; internal §4 kind-dispatch visitor/table |
| **P-05** | `RewriteProof` / `AppliedRule` (§2) | algebra §9 `ParityProof`; internal §43 `PolynomialZeroVerdict` / `EqualityVerdict` |
| **X-07** | engine property matrix (§4) | algebra cross-cutting property/oracle matrix; internal §33 dispatch/table completeness |

`FILE_TRACKER.md:17` already records this as the main open item:
"Several agents claimed their IDs were 'globally next-free'; the
claims do not hold against the combined snapshot." All six engine
IDs must be renumbered in a single global registry before any
implementation. The engine doc's own registry is therefore not a
usable source of truth for these IDs; it is a fragment, as the
tracker says.

Orphan / misused IDs in the engine doc (not in its registry):
`E-05` (§6 — misapplied, see T-08), `P-01` (§§2, 5 — a real
dependency, but unregistered), `T-03` (§§2, 5 — unregistered),
`T-07` (§5 — cited as a contrast, unregistered). The reused IDs
(T-06, T-08, T-09, T-12, E-01, E-02, E-03, X-01, X-03) are
canonical in the catalogues and are not themselves collisions —
but see §2 for the cases where the engine stretches them
(T-08 → `Operation`, X-03 → engine, X-01 → engine).

### 3.2 Citation errors (claimed vs. actual)

Spot-checked against the files read. End-line slips of ±1 are
common and mostly harmless; the table lists material errors —
wrong function, wrong section, or >2 lines off. (Tracker rows
have the same class of slip: `trackers/src-engine.md` §4 cites
`match_node` fall-through as `:518`; actual `return false` is
`src/engine/patterns.cpp:512`.)

| Doc claim | Actual |
|---|---|
| `CompositionOutcome` `composition.hpp:168-186` (cross-cutting §1) | `composition.hpp:164-175` |
| `TransformResult` `rules.hpp:192-209` (cross-cutting §1) | `rules.hpp:189-209` |
| `RewriteOutcome` `definitions.hpp:165-180` (cross-cutting §1) | `definitions.hpp:159-170` |
| `TermApplyOutcome` `term_apply.hpp:36-44` (§§1, 8) | `term_apply.hpp:41-45` |
| `TransformOptions` `rules.hpp:158-166` (cross-cutting §2) | `rules.hpp:158-168` |
| `RewriteOptions` `definitions.hpp:147-153` (cross-cutting §2) | `definitions.hpp:146-154` |
| cycle `composition.cpp:147-149` (§1) | `composition.cpp:146-148` |
| functor-absence `composition.cpp:247-254` attributed to `fixed_point_core` (§1) | `247-254` is `compose_core`; `fixed_point_core` NullStep is `149-152` |
| `collect_matching` `composition.cpp:60-68` (§1) | `composition.cpp:56-62` |
| `zip_positions` `composition.cpp:219-230` (§1) | `composition.cpp:216-228` |
| "use the report for the named stop" `composition.hpp:111-116` (§1, about `nest`) | `111-116` is `nest_while`'s doc; `nest` doc is `98-107` |
| `subject_of` `definitions.cpp:26-120`, "95-line" (§2) | `definitions.cpp:26-112` (87 lines); `:120` is a doc comment |
| `exceeds_memory` `limits.cpp:39-41`, `exceeds_memory_estimate` `42-45` (§3) | `38-40` and `42-44` |
| `LimitExceeded` `limits.hpp:46` (§3) | `limits.hpp:69` |
| `match`/`match_q` `patterns.cpp:554-559` (§4) | `553-555` and `558-560` |
| `made_from` `patterns.cpp:539-548` (§4) | `patterns.cpp:540-545` |
| `match_sequence_part` `patterns.cpp:370-417` (§4) | `patterns.cpp:387-420` |
| `first_rewrite` `patterns.cpp:569-582` (§4) | `patterns.cpp:572-581` |
| `head_identifier` `patterns.cpp:240-256` (§4) | `patterns.cpp:235-246` |
| `fold_rational_power` `rules.cpp:84-98` (§5) | `rules.cpp:72-92` |
| `contains_negative_power` `rules.cpp:217-237` (§5) | `rules.cpp:225-242` |
| `pow_zero_rule` evidence `rules.cpp:426-434` (§5) | `399-409`; `:426` is `reciprocal_cancel_rule` |
| `union_of` `rules.cpp:590-606` (§5) | `rules.cpp:598-607` |
| `declared_operations` `status.cpp:49-90` (§6) | `status.cpp:34-61` |
| `symmath_version` `status.cpp:43`, `is_debug_stub_build` `:47` (§6) | `:26` and `:32` |
| `operation_name` `status.cpp:163-168` (§6) | `63-166`; `:163` is the `static_assert` inside it |
| `operation_is_stub` `status.cpp:170-296` (§6) | `167-295` |
| `substitution` `term_apply.cpp:177-183`, `beta_once` `188-200` (§7) | `165-171` and `179-191` |
| `beta_run` `term_apply.cpp:203-236` (§7) | struct at `201-206`; function `214-237` |
| §8 header comment `term_apply.hpp:21-25` | outcome-channel comment is `term_apply.hpp:35-40` |
| `traversal.hpp` factories `9-30` (§9) | struct `11-15`; factories `19-44` |

### 3.3 Substantive factual errors

1. **Pure faces are not projections of cores** (§1 intro) — see S-09.
   Only `fixed_point` and `nest_while` project. `nest` has no core.
2. **"Five switch arms"** (§1) — six branches / seven statuses.
3. **`Sequential` vs. `LeftmostOutermost` (§2).** The doc says the
   difference is "entirely inside `apply_definitions`". In fact
   `run_pass` (`definitions.cpp:149-161`) uses the *same* pre-order
   walker for both, and `apply_definitions` differs only by
   `stop_on_first_match` (`definitions.cpp:136`), which is an
   option independent of strategy. The two strategies are currently
   indistinguishable in both traversal and application. The header
   citation `definitions.hpp:17-19` for this claim points at a
   comment block about immediate/delayed rules, not strategies.
4. **§3 caller scope** — only `composition.cpp` and `patterns.cpp`
   read `default_limits()`; §§2/§5 use per-operation budgets.
5. **`made_from` relies on `bind`** (§4) — false. `made_from`
   sets `result.matched_ = true` explicitly at
   `patterns.cpp:542`, *then* calls `bind` (`:543`). `bind`
   (`:519-522`) also sets `matched_`, but `made_from` does not
   depend on that side effect.
6. **`pattern_equality` gloss (§4).** The doc says it returns
   `Indeterminate` when a predicate is anonymous. True only when
   the pattern *has* a `test` but an empty `predicate_id`
   (`patterns.cpp:204-206`); when one side has no `predicate_id`
   at all, it returns `Equal` even if the other side has a test
   (`:210-212`). `pattern_equal` ignores predicates entirely
   (`:189-202`), as stated.
7. **`head_identifier` duplication (§4)** — overstated; `subject_of`
   has no `is_custom_function` / `fn_kind_name` handling.
8. **§7 fresh-name claim.** "Within one substitution the counter
   increments" is wrong for `beta_once`: each parameter calls a
   fresh `substitution()` (`term_apply.cpp:165-171`, `188-189`),
   each creating a new `SubstituteCtx` with `fresh_round = 0`
   (`:24`). The counter increments only *within* one `subst_node`
   traversal (e.g. `subst_lambda`, `:113`). Cross-parameter
   uniqueness comes from the *base* (`IdentifierGenerator(param, …)`,
   `identifier_generator.hpp:30`), not from the counter. The doc
   hedges "not a proven bug" — good — but the mechanism it
   describes is backwards, and it omits the boundary-confirmation
   `beta_once` call at `term_apply.cpp:230-234`, which is what
   distinguishes `capped` from `converged_done`.
9. **§8 sketch is not compilable as written.** Defaulting
   `round_budget = kBetaRounds` in the header is impossible:
   `kBetaRounds` is defined in the anonymous namespace in
   `term_apply.cpp:193`, not visible in `term_apply.hpp`. And the
   sketch's `converged()` = `stop == Stabilized` contradicts §8's
   own risk note that the derived accessor "preserves that
   reading" — today `Hold`/`Inactive` return `converged = true`
   (`term_apply.cpp:261-264`), so the new derivation *changes*
   their meaning.
10. **§4 unreachable-case misattribution.** `rewrite_to_stable`'s
    switch groups `Cycle`, `AdoptionMemory`, `NullStep` and
    `IterationCeiling` into one `default` `reject_overflow` with an
    *iteration-ceiling* message (`patterns.cpp:640-646`); the
    adoption lambda is hard-wired `false` (`:618`). The doc's
    "Before" abridgement implies each ceiling has its own named
    trap; the code does not.
11. **`reject_overflow` scope (§§1, 4).** The doc frames trapping
    as a `SYMMATH_NO_EXCEPTIONS` behaviour. `trap.hpp` states the
    profile is exception-free since dez/2026 and `reject_overflow`
    is `[[noreturn]]` in all profiles — `replace_all` cannot
    observe a budget stop at all, not only under the no-exceptions
    profile.
12. **§2 `apply_definitions` "Sequential runs every matching rule"**
    is correct, but the doc misses that `run_rewrites` returns
    `ResourceLimit` for `max_iterations <= 0` *without* going
    through `commit` (`definitions.cpp:199-203`), so `applied` /
    `iterations` stay defaulted — an asymmetry worth pinning in
    T-18 tests.

### 3.4 Unproven / unvalidated assertions

- **Exponential backtracking** (§4): `match_sequence_part`
  (`patterns.cpp:387-420`) tries counts `lo..hi` with `Bindings`
  copies per trial. No measurement, no worst-case bound, and `hi`
  is bounded by remaining args (`:394-397`). "Exponential in the
  number of sequence parts" is plausible, not proven.
- **Unbounded recursion** (§§1, 5): `collect_matching`
  (`composition.cpp:56-62`) and `contains_negative_power` /
  `contains_extended_value` (`rules.cpp:225-256`) recurse over an
  already-materialized AST. No depth evidence or stack test is
  given; `zip_positions` (§1) is in fact guarded by
  `map_thread_classify`/`aligned_lengths` at its sole call site
  (`composition.cpp:577`, classify at `:568-575`) — the "trusts the
  caller's length" concern is generic, not demonstrated.
- **`operation_is_stub` "measured"** (§6): the comment claims a
  probe per operation; the probe evidence was not read here, so
  the review does not endorse "measured" as verified.
- **Beta fresh-name collision** (§7): hedged by the doc; remains
  unproven for the reasons in §3.3(8).
- **`ProofOrigin::RewritingProved` derivability** (§§2, 5) and
  **`CanonicalKey` cycle detection** (§§2, 5): no implementation
  or equivalence evidence (see P-05).
- **"Behaviour below budget is unchanged"** (§1 S-09) and
  **"byte-for-byte"** implications: contradicted by the null /
  history differences in §2/S-09.
- **§3 `check()` as "the single place that maps a ceiling to
  `LimitExceeded`"**: no caller mapping is sketched; `LimitExceeded`
  currently has no producer at all.

### 3.5 Duplicated or conflicting proposals in other modules

| Engine proposal | Duplicates / conflicts with |
|---|---|
| T-18 `StopRecord` | internal T-18 `CanonOutcome`/`CanonResult<T>` (different type, same ID); algebra T-18 `PowerMergePolicy`. E-01 (all modules) is a shared dependency, not a duplicate. |
| S-09 single iteration core | internal S-09 `CanonBudget`/`BudgetLease` (budget leasing, not loop unification); algebra S-09 `BudgetLedger`. The *idea* "one budget owner" overlaps; the mechanisms differ. |
| S-10 `ResourceLimits` passed value | algebra S-10 `GroebnerComputation` (RAII owner of clock/limits/stats — same ID, different domain); internal S-09 `BudgetLease` (passed budget). |
| C-07 dispatch table | algebra C-07 `AlgebraHead`; internal C-07 kind-dispatch; inequalities C-07 and numeric C-07 also cite the pattern. Engine's "one table for both consumers" conflicts with all of them in scope. |
| P-05 `RewriteProof` | internal P-05 verdicts; algebra P-05 `ParityProof`. All three are "proof as report" but with different gate vocabularies; T-06 is the shared shape they should converge on. |
| X-07 engine matrix | algebra X-07 oracle matrix; internal X-07 completeness tests. Same harness need, different property sets. |
| E-03 `AttemptResult` (§4) | algebra/internal E-03 uses — same catalogue shape; engine's extra `RewritePassOutcome` is an internal duplicate, not a cross-module one. |
| T-09 `PowerClass` (§5) | Shared catalogue proposal (used by algebra, calculus, inequalities, internal, solver) — legitimate reuse; engine's `Rational` adapter is the only engine-specific part. |
| T-12 / S-10 (§§1, 3, 7) | Internal S-09 `CanonBudget` leasing and algebra S-09 `BudgetLedger` — three budget mechanisms proposed in parallel; the unifier should pick one discipline. |

No engine proposal *contradicts* a catalogue definition outright,
except: §1's `Cycle → Incomplete` mapping (vs. E-01's definition
of `Incomplete`), §8's retention of `const char* reason` (vs. E-02),
and §2's single-table claim for two incompatible return types.

---

## 4. Per-file coverage

All 9 files have a section. No file lacks analysis. Generic or
under-evidenced concerns are flagged here; the rest are covered in
§2/§3.

| File | Section | Verdict (by governing proposal) | Flag |
|---|---|---|---|
| `composition.cpp` | §1 | T-18 / S-09: NEEDS-TEST-FIRST | Pure-face projection claim false; "five switch arms" miscount; `collect_matching`/`zip_positions` recursion/length concerns generic (§3.4). |
| `definitions.cpp` | §2 | C-07 / P-05: ACCEPT-WITH-CHANGES / NEEDS-TEST-FIRST | Strategy-difference misstatement (§3.3(3)); `assumptions_used` has no source. |
| `limits.cpp` | §3 | S-10: ACCEPT-WITH-CHANGES | Caller scope wrong; `exceeds()` zero-semantics missed; test `LimitsGuard` pattern not mentioned. |
| `patterns.cpp` | §4 | T-18 / E-03 / X-07: mixed | Exponential-backtracking and `head_identifier` duplication overclaimed; unreachable-case grouping missed. |
| `rules.cpp` | §5 | P-05 / T-18 / C-07 / T-09: mixed | `RuleResult` gate-channel gap (P-05 cannot be built); `cycle_detection` flag omitted; `run_pass` "state lifetime correct by convention" is a generic T-07 contrast — `PassState` persistence across passes is intentional audit accumulation, not an attempt leak. |
| `status.cpp` | §6 | T-08: ACCEPT-WITH-CHANGES | `declared_operations`/`operation_name` ranges wrong; version/stub concerns orphaned; "measured" unvalidated. |
| `term_apply.cpp` | §7 | T-18: NEEDS-TEST-FIRST | Fresh-round mechanism described backwards; boundary-confirmation round omitted. |
| `term_apply.hpp` | §8 | T-18: NEEDS-TEST-FIRST | Sketch not compilable (`kBetaRounds` in header); `converged` derivation contradicts its own risk note. |
| `traversal.cpp` | §9 | No proposal | **ACCEPT-WITH-CHANGES** (justification only). The file itself is a single pure total function (`level_spec_equal`, `traversal.cpp:6-8`) — no proposal needed. But the justification overstates enforcement: `at_depth` accepts any `long long` (`traversal.hpp:35-37`, including `-2`), so factories do not enforce validity, and LevelSpec validation is misattributed to S-09/C-07 (iteration-core / dispatch proposals, not level-spec validation). The walker's `qualifies` (`src/internal/walk.cpp`) is the right owner — the doc says this, then contradicts it by pointing at S-09/C-07. |

**Coverage gaps (not missing files, but unanalysed behaviour):**
`compose`/`fold_left` pure duplication is in S-09's scope but never
analysed as a §1 concern; `map_thread`/`map_list`/`map_term` /
`try_*` faces in `composition.cpp` get no analysis; `replace_part` /
`indexed_ord` and `apply_at_levels`/`head_swap` in `patterns.cpp`
get none; `definition_table`/`with_rule`/`rules_for` in
`definitions.cpp` get none; rule factories beyond `pow_zero_rule`
in `rules.cpp` get none. These are not defects of the files, but
the engine doc's "every file read completely" claim should not be
read as "every function analysed".

---

## 5. Unification candidates

For the unifier, in priority order:

- **U-E1 — Renumber all six new IDs** (T-18, S-09, S-10, C-07,
  P-05, X-07) into a single global registry, preserving the engine
  fragment IDs as source aliases only. No implementation of any
  of the six should start under the collided number.
- **U-E2 — One dispatch-table *pattern*, separate tables.**
  Merge the *pattern* of algebra C-07, internal C-07, inequalities
  C-07 and numeric C-07, but keep engine's `subject_of` /
  `folded_constant_value` as a separate, engine-local table(s)
  with an explicit handler-type design (§2/C-07). Do not merge
  the tables themselves.
- **U-E3 — One budget-passing discipline.** Choose between
  engine S-10 `check()`/`LimitsScope`, internal S-09
  `CanonBudget::lease`/`BudgetLease`, and algebra S-09
  `BudgetLedger`, and make T-12 `ResourceBudget` the shared typed
  view (extended with a memory field). Engine S-10 and T-12 must
  not both be implemented.
- **U-E4 — One outcome/refusal vocabulary, separate types.**
  Engine T-18 `StopRecord` and internal T-18 `CanonResult<T>`
  share only the E-01 `FailureKind` append (`BudgetExhausted` /
  `NotProven` / `Incomplete`) and a `GateReport` field; do not
  merge the types. Decide the cycle mapping once (U-E4 owner:
  E-01), then apply it in both.
- **U-E5 — One proof-trail shape.** Engine P-05 `AppliedRule`
  should embed a `GateReport` (T-06), not `bool assumptions_used`;
  internal P-05 verdicts and algebra P-05 `ParityProof` should
  use the same `GateResult` vocabulary. `ProofOrigin` derivation
  is a single shared rule, not per-module.
- **U-E6 — One property harness.** Engine X-07, algebra X-07 and
  internal X-07 should share the seeded PRNG / `tests/harness.hpp`
  conventions from X-01; property *sets* stay per module.
- **U-E7 — One beta stop type.** Merge §7's `BetaStop` (in
  `BetaOutcome`) and §8's `BetaStop` (in `TermApplyOutcome`) into
  one enum owned by `term_apply.hpp`, with a single translation
  to `StopCause` / `FailureKind` at the `composition.cpp:335-352`
  boundary. This also decides whether `Held`/`Inactive` count as
  `converged`.
- **U-E8 — One attempt shape.** Engine §4's `RewritePassOutcome`
  should be dropped in favour of E-03 `AttemptResult` (with
  `StopRecord` inside, if needed) — matching the algebra/internal
  E-03 uses.
- **U-E9 — One `PowerClass`.** Keep the single catalogue
  `classify_power`; engine adds `Rational`-value and
  folded-exponent adapters only.
- **U-E10 — Two registries, one pattern.** Engine T-08
  (`Operation` registry) and catalogue T-08 (`FnKind` registry)
  are separate registries; merge only the pattern and the
  completeness-test idiom (X-01/X-07).

---

## 6. Open items (decisions needed before implementation)

1. Cycle mapping: `Incomplete` vs. `NotProven` (E-01 + T-18).
   What about `transform` with `cycle_detection=false` and
   `patterns.cpp` with detection permanently off?
2. Pure-face budget policy (S-09): does capping pure `nest` /
   `nest_list` / `compose` / `fold_left` break published
   behaviour? Which pure-face null/history semantics are pinned
   first?
3. Single dispatch table (C-07): handler type(s)? Does the table
   cover `is_custom_function` / `fn_kind_name` fallbacks?
4. Proof trail (P-05): extend `RuleResult` with gate evidence, or
   stamp evidence inside rule closures? Where does `rewrite()`
   get `Assumptions` (new parameter) for `assumptions_used`?
5. `recursion_depth` / `time_budget` (S-10): wire into `check()`
   or mark reserved? And `ResourceLimits::exceeds` zero semantics:
   unlimited or immediate?
6. T-12 vs. S-10: which budget mechanism wins for
   `TransformOptions` / `RewriteOptions`?
7. `BetaStop` vs. `StopCause` (U-E7) and whether `Held` /
   `Inactive` remain `converged`.
8. `Operation` registry (T-08): sentinel enumerator for the count
   assert? What happens to `symmath_version()` /
   `is_debug_stub_build()` — proposal or drop?
9. X-07: concrete property table and oracle per property; what
   happens when a property fails against current behaviour?
10. LevelSpec validity (traversal §9): who owns validation of
    `depth < -1` — walker `qualifies`, factory, or a validated
    type? (Not S-09/C-07.)

## 7. Verification

- Inventory re-derived: `find src/engine -type f | sort` = 9 files,
  `wc -l` total 3,128; per-file LOC in `trackers/src-engine.md`
  match `wc -l` exactly.
- All 9 `src/engine/` files and the 8 boundary headers listed in
  §Scope/method were read; `file:line` claims in §2/§3 were
  spot-checked with `grep`/`sed`/`awk` against those files.
  The engine doc's own claim of "200-line chunks" could not be
  independently audited and is not endorsed here.
- Tracker: 9 rows, all `- [x]`, all LOC correct; one citation
  error found in the tracker itself (match_node fall-through
  `:518` vs. actual `patterns.cpp:512`).
- `git status --short` after writing this file shows only the new
  `docs/critical-analysis/reviews/engine.md` plus the
  pre-existing untracked entries. No production, test, or
  `docs/architecture/` file was modified.
