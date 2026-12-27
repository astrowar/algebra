# Module: `src/engine/` (per-file architectural analysis)

Inventory: `find src/engine -type f | sort` returns **9 files, 3,128 LOC**
(verified with `wc -l`). Every file below was read completely in
200-line chunks. Headers under `include/symmath/engine/` were read as
context for boundary signatures only; the per-file sections cover the
9 files found under `src/engine/`.

No production or test code was modified. Pre-existing working-tree
modifications captured by `git status --short` before this work were
preserved untouched; only this module doc and
`docs/architecture/trackers/src-engine.md` were written.

## Proposal registry for this module

IDs below are **globally next-free** in the current
`docs/architecture/` snapshot (no other module doc or tracker uses
T-18, S-09, S-10, C-07, P-05 or X-07), so they do not collide with the
locally reused T-13..T-17 / S-06..S-08 / X-06 numbers used by other
modules. All other IDs are reused from the canonical catalogues:
`docs/architecture/TYPES_AND_STATES.md` (T-/S-/C-/P-),
`docs/architecture/ERROR_TAXONOMY.md` (E-) and
`docs/architecture/TEST_STRATEGY.md` (X-).

| ID | Proposal | First section |
|---|---|---|
| **T-18** (new) | `StopRecord` / `IterationStop`: one typed stop cause for every iterative engine route, replacing parallel `converged` / `stabilized` / `StopReason` / `FailureKind` / `reason` tuples | §1 composition.cpp |
| **S-09** (new) | Single iteration core: pure faces project `._expression` from the same `*_core` as their `*_report` siblings instead of duplicating loops | §1 composition.cpp |
| **S-10** (new) | `ResourceLimits` as a passed value / `LimitsScope`: remove the unsynchronized mutable global, and make `recursion_depth` / `time_budget` real or reserved | §3 limits.cpp |
| **C-07** (new) | Single dispatch table for engine family/subtype consumers: derive `subject_of` and constant-fold classification from one table instead of exhaustive hand-written switches | §2 definitions.cpp |
| **P-05** (new) | `RewriteProof` / `AppliedRule` trail: record rule id, iteration and gate evidence per firing, instead of a bare `vector<RuleId>` | §2 definitions.cpp |
| **X-07** (new) | Engine property matrix: fixed-point / cycle / budget-stop / matcher-backtracking / beta capture-avoidance properties | §4 patterns.cpp |
| T-06 (reused) | `GateReport` / `ProofReport`: proof as a derived report, not an asserted flag | §§1, 2, 5 |
| T-08 (reused) | Registry (single source) pattern, as used for `FnKind` | §6 status.cpp |
| T-09 (reused) | `PowerClass`: total base-by-exponent classification | §5 rules.cpp |
| T-12 (reused) | `ResourceBudget` (typed caps); caps as named fields, not scattered constants | §§1, 3, 7 |
| E-01 (reused) | Split `ResourceLimit` into `BudgetExhausted` / `NotProven` / `Incomplete` (append-only) | §§1, 2, 3, 4, 5, 7 |
| E-02 (reused) | Typed refusal reasons, not `const char*` | §§1, 4, 8 |
| E-03 (reused) | One attempt-failure shape (`AttemptResult`) for internal strategy chains | §4 patterns.cpp |
| X-01 (reused) | Property tests for pure kernels | §§4, 7 |
| X-03 (reused) | Mutation testing of the seams that fixed bugs live in | §§1, 4 |

## Cross-cutting findings (evidence in the per-file sections)

1. **Three parallel stop vocabularies.** `CompositionOutcome` carries
   `converged` + `FailureKind` + `const char* reason`
   (`include/symmath/engine/composition.hpp:168-186`);
   `TransformResult` carries `StopReason` + `FailureKind` + a derived
   `converged()` (`include/symmath/engine/rules.hpp:192-209`);
   `RewriteOutcome` carries `stabilized` + `FailureKind`
   (`include/symmath/engine/definitions.hpp:165-180`); and
   `TermApplyOutcome` carries only `converged` + `rounds_used`
   (`src/engine/term_apply.hpp:36-44`). A cycle is `converged == false`
   with `failure == None` in `composition.cpp:147-149`, `stabilized ==
   false` with `ResourceLimit` in `definitions.cpp:216-217`, and
   `StopReason::CycleDetected` with `ResourceLimit` in
   `rules.cpp:683-685`. Same event, three encodings, none of them a
   single typed cause (T-18).
2. **Budget options duplicate `ResourceLimits`.**
   `TransformOptions` (`include/symmath/engine/rules.hpp:158-166`) and
   `RewriteOptions` (`include/symmath/engine/definitions.hpp:147-153`)
   each re-declare `max_iterations` / `max_nodes` /
   `memory_budget_bytes` with the same defaults (32 / 1024 / 256 KB)
   instead of embedding a `ResourceLimits` or a `ResourceBudget` view
   (T-12). Meanwhile `ResourceLimits::recursion_depth` and
   `time_budget` (`include/symmath/engine/limits.hpp:37-40`) are never
   read anywhere in `src/engine/` (verified by grep).
3. **Exhaustive family/subtype switches are duplicated.**
   `subject_of` in `definitions.cpp:26-120` and
   `folded_constant_value` in `rules.cpp:100-198` both enumerate every
   family and every subtype, even though only three subtypes act in
   each. Adding a node subtype silently requires editing both, and the
   `break` arms give no signal that a new subtype was missed (C-07).
4. **Proof is a bare id list.** `RewriteState::applied` and
   `PassState::applied` are both `std::vector<RuleId>` (definitions.cpp:15-19,
   rules.cpp:498-501). `RewriteOutcome::applied` /
   `TransformResult::applied` therefore record *which* rules fired but
   never *when*, on *what* gate, or under *which* assumptions, so
   `ProofOrigin::RewritingProved` cannot be derived from them (P-05,
   P-01).

---

## 1. `src/engine/composition.cpp` (672 LOC)

**What it does.** Implements the functional composition operations
(`map`, `nest`, `nest_list`, `nest_while`, `fold_left`, `compose`,
`fixed_point`, `select_subexpressions`, `map_thread`, `map_list`,
`apply_term`) over the shared `internal/walk.hpp` walker and the
private beta-reduction unit. Each iterative route has a `*_core`
that fills a `CompositionOutcome`, and `*_report` faces expose that
core while the pure faces project only `.expression` from it. The
non-iterative routes (`compose`, `nest_list`, `fold_left`) got
`_report` siblings later, reusing the same `CompositionOutcome`.

**Architectural concerns.**

- **Stop is a tuple, and the tuple disagrees with itself.**
  `fixed_point_core` (`composition.cpp:131-167`) maps a structural
  cycle to `converged = false` but leaves `failure` at `None`
  (`:147-149`), while node / memory / iteration ceilings all map to
  `FailureKind::ResourceLimit` (`:153-165`). Callers must combine
  `!converged || is_failure(failure)` (`composition.hpp:181-183`)
  and then parse `reason` to tell a cycle from a budget cut. The
  same `ResourceLimit` value also covers the beta ceiling in
  `apply_term_report` (`composition.cpp:345-347`), a genuine budget
  event, and functor-absence is encoded as `InvalidArgument`
  (`:150-152`, `:247-254`) although it is not an argument error.
  This is exactly the E-01 four-jobs confusion inside one file.
- **Pure faces duplicate the budgeted cores.** `nest` and
  `nest_list` (`composition.cpp:398-412`) run their own unbounded
  loops with no iteration or memory budget, while
  `nest_list_core` (`:275-322`) checks `times > limits.iterations`
  and memory before every adoption. `nest()` on a large `times`
  therefore diverges in behaviour from `nest_list_report()` on the
  same input, and the header only documents this as "use the report
  for the named stop" (`composition.hpp:111-116`). `positive_count`
  (`:37-41`) rejects negative counts with `reject()` (abort under
  `SYMMATH_NO_EXCEPTIONS`) on the pure face, while the report face
  names the same condition as `InvalidArgument` (`:281-285`).
- **Reason is a free string.** Every stop sets `outcome.reason` to a
  hand-written ASCII literal (`:145`, `:151`, `:155`, ...). There is
  no enum, no single table, and no test that two cores use the same
  literal for the same cause; E-02.
- **Unbounded recursion in the selection helpers.**
  `collect_matching` (`:60-68`) recurses over the whole AST with no
  depth budget, and `zip_positions` (`:219-230`) trusts the caller's
  length. Testability: the pure kernels are property-testable
  (fixed-point idempotence, `nest_list` history shape), but only via
  the report faces, because the pure faces hide the stop.

**Proposal T-18 (`StopRecord`) + S-09 (single iteration core) (reused: E-01, E-02, T-06, T-12; tested by X-07).**

Before (`composition.cpp:131-167`, abridged):

```cpp
CompositionOutcome fixed_point_core(const Expression& expression, const ExprFunction& function) {
  ...
  switch (result.status) {
    case internal::IterateStatus::FixedPoint: outcome.converged = true; break;
    case internal::IterateStatus::Cycle:
      outcome.reason = "fixed_point_structural_cycle";  // failure stays None
      break;
    case internal::IterateStatus::NullStep:
      outcome.failure = FailureKind::InvalidArgument; outcome.reason = "fixed_point_functor_returns_absence";
      break;
    case internal::IterateStatus::NodeCeiling:
      outcome.failure = FailureKind::ResourceLimit; ...
```

After (sketch; additive, existing fields kept and derived):

```cpp
enum class StopCause { FixedPoint, PredicateFalse, Cycle, IterationCeiling,
                       NodeCeiling, MemoryCeiling, NullStep, InvalidInput };
struct StopRecord { StopCause cause; std::optional<BudgetId> budget; long long steps_used; };
struct CompositionOutcome {
  Expression expression;
  StopRecord stop;                       // single source of truth
  bool converged() const { return stop.cause == StopCause::FixedPoint
                                 || stop.cause == StopCause::PredicateFalse; }  // derived, not stored
  FailureKind failure() const {          // derived: E-01 kinds only
    switch (stop.cause) {
      case StopCause::Cycle: return FailureKind::Incomplete;      // stopped, not proven complete
      case StopCause::IterationCeiling: case StopCause::NodeCeiling:
      case StopCause::MemoryCeiling: return FailureKind::BudgetExhausted;
      case StopCause::NullStep: case StopCause::InvalidInput: return FailureKind::InvalidArgument;
      default: return FailureKind::None;
    } }
};
Expression nest(...) { return nest_list_core(...).expression; }  // S-09: pure face = projection
```

- **Short-term impact.** `*_core` functions become pure projections
  over one `StopRecord`; the five switch arms collapse to one
  `StopCause` construction per core. Behaviour below budget is
  unchanged; `converged` / `failure` / `reason` remain as derived
  accessors so existing callers and goldens keep compiling.
- **Long-term impact.** "Why did this stop?" becomes a typed
  question shared by `transform`, `rewrite` and beta reduction
  (T-18 is the common vocabulary), and E-01 migration at these 30
  sites is mechanical instead of per-site judgment.
- **Alternatives considered.** Keeping `converged` + `FailureKind` +
  `reason` and documenting the cycle case: rejected, it is the
  current state and the defect is the tuple itself. A `std::map`
  of gates (T-06 only): deferred, `StopRecord` is the minimal honest
  shape for iteration; `GateReport` is layered on top later.
- **Risk.** Medium: `nest` / `nest_list` pure faces gaining a budget
  changes observable behaviour for very large `times` (previously
  unbounded). Mitigate by keeping the pure projection but routing
  through the core, and pin the new budget behaviour with X-07
  tests before changing any golden.
- **Priority / effort.** P1 / L (five cores, two pure faces, header
  change; the largest engine file).

## 2. `src/engine/definitions.cpp` (302 LOC)

**What it does.** Implements symbol-directed rewriting: a
`RewriteTable` maps `Identifier` subjects to ordered `RewriteRule`s,
`subject_of` dispatches a node to its subject, `run_pass` walks the
tree at the given `LevelSpec`, and `run_rewrites` iterates passes
until a fixed point, a cycle, or a budget ceiling, recording
`RewriteOutcome::applied` (rule ids) and `stabilized` / `failure`.
It also owns the `rule_immediate` / `rule_delayed` factories and
`RewriteTable::with_rule` / `rules_for`.

**Architectural concerns.**

- **`subject_of` is a 95-line exhaustive switch for three cases.**
  `definitions.cpp:26-120` enumerates every family and every subtype;
  only `Symbol` / `Constant` (`:33-35`), user-identity `Fn`
  (`:44-47`) and the fall-through `return std::nullopt` (`:119`)
  do anything. Adding a subtype requires touching this switch, and
  a missed `break` arm is indistinguishable from an intentional
  non-dispatch. This is the same shape as `folded_constant_value`
  in `rules.cpp:100-198` (C-07).
- **Every stop is `ResourceLimit`.** `run_rewrites` (`:190-221`)
  maps zero budget (`:200`), pre-pass memory (`:209`), node ceiling
  (`:212`), adoption memory (`:214`), structural cycle (`:216-217`)
  and iteration ceiling (`:220`) all to `FailureKind::ResourceLimit`.
  A cycle is not a budget event; E-01. `stabilized` is the only
  signal distinguishing a cycle from a budget cut, and
  `RewriteOutcome::failed()` (`definitions.hpp:176-178`) ignores it.
- **`Sequential` runs every matching rule, not the first.**
  `apply_definitions` (`:122-146`) loops over all rules for the
  subject, rewriting `current` after each match and only breaking
  when `stop_on_first_match` is set. The header describes
  `Sequential` / `LeftmostOutermost` as differing strategies
  (`definitions.hpp:17-19`) but `run_pass` (`:149-161`) uses the
  same pre-order walker for both and the difference is entirely
  inside `apply_definitions`. Strategy semantics are therefore
  implicit in a loop, not a state.
- **Proof is a bare id list.** `RewriteState::applied`
  (`:15-19`) accumulates `RuleId`s only; `commit` (`:173-178`)
  copies them into the outcome with no iteration, node count or
  condition evidence (P-05).
- **Cycle detection is a linear history scan.**
  `form_seen(state.seen, current)` (`:216`) is O(n) per pass over
  every prior form; no `CanonicalKey` (T-03) is used, so the
  anti-cycle policy is as expensive as the passes it guards.

**Proposal C-07 (dispatch table) + P-05 (`RewriteProof` trail) (reused: E-01, T-06, T-18; T-03 for cycle keys).**

Before (`definitions.cpp:26-35` and `:122-146`, abridged):

```cpp
std::optional<Identifier> subject_of(const Expression& node) {
  switch (node.type().family) {            // 95 lines: only Symbol/Constant/Fn act
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(node.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: return node.symbol_identity();
        case AtomicNodeType::Count: break;
      } break; ...
std::optional<Expression> apply_definitions(...) {
  for (const RewriteRule& rule : table.rules_for(*subject)) {
    ... if (!match.matched()) continue;
    current = rule.right(match); state.applied.push_back(rule.id); ...
```

After (sketch):

```cpp
// C-07: one table, built once; subject_of is a lookup, not a switch.
const std::optional<Identifier> subject_of(const Expression& node) {
  return dispatch_table().lookup(node.type());   // Symbol|Constant -> symbol_identity(),
                                                 // Fn with non-empty identity -> that identity
}
// P-05: the trail carries gate evidence, not just ids.
struct AppliedRule { RuleId id; long long iteration; std::size_t nodes; bool assumptions_used; };
struct RewriteProof { std::vector<AppliedRule> applied; StopRecord stop; };  // T-18
RewriteOutcome::proof = RewriteProof{...};   // ProofOrigin::RewritingProved derived from it (P-01)
```

- **Short-term impact.** `subject_of` shrinks to a lookup and its
  correctness becomes a table test (X-07); `RewriteOutcome` gains
  `proof` additively while `applied` / `stabilized` stay for
  compatibility. Cycle stops move to `StopCause::Cycle` (T-18)
  instead of `ResourceLimit`.
- **Long-term impact.** A new node subtype is one table row, and
  the same table serves `rules.cpp` constant folding; a rewrite
  result can answer "which rules fired, under which assumptions?"
  instead of only "which ids".
- **Alternatives considered.** Keeping the switch with a
  `static_assert` on family counts: rejected, it still requires
  editing both switches and says nothing about dispatch semantics.
  Recording only iteration numbers in `applied`: rejected, that
  still cannot distinguish a rule fired under a `Nonzero`
  assumption from one fired unconditionally.
- **Risk.** Low-medium: `subject_of` is internal and pure; the risk
  is missing a dispatch case the switch currently handles by
  accident. Mitigate with an exhaustive per-subtype test over the
  table before deleting the switch.
- **Priority / effort.** P1 / M (C-07 is S, P-05 is M; combined M).

## 3. `src/engine/limits.cpp` (52 LOC)

**What it does.** Holds the process-wide default `ResourceLimits`
and the budget predicates: `limit_exceeded_name`,
`default_limits` / `set_default_limits`, and the methods
`ResourceLimits::exceeds` / `exceeds_memory` /
`exceeds_memory_estimate`, plus the free function
`over_memory_estimate` used by `composition.cpp`, `rules.cpp` and
`definitions.cpp` for pre-allocation memory charging.

**Architectural concerns.**

- **Mutable global, no synchronization.** `g_default_limits`
  (`limits.cpp:11`) is a function-scope global in an anonymous
  namespace; `default_limits()` returns a copy (`:25`) and
  `set_default_limits` replaces the whole struct (`:27`). The
  file header documents a "single-thread contract" (`:3-5`), but
  nothing enforces it, and every caller in §1, §2 and §5 reads the
  global at call time, so a test that sets limits leaks state into
  the next test. This is a state-lifetime defect, not a missing
  feature.
- **Two memory predicates, same factor, different entry points.**
  `ResourceLimits::exceeds_memory` (`:39-41`) compares raw bytes;
  `exceeds_memory_estimate` (`:42-45`) applies
  `kFootprintSafetyFactor`; the free `over_memory_estimate`
  (`:47-51`) re-implements the factor comparison over an
  `Expression` instead of calling the method. Callers pick between
  three spellings, and `composition.cpp:135-139` passes both
  `over_memory_estimate` lambdas and `limits.exceeds(...)` into the
  same iterate call with no shared contract.
- **Two budget fields are dead.** `recursion_depth` (256) and
  `time_budget` (0) are declared in `limits.hpp:37-40` and never
  read by any `src/engine/` file (grep-verified). `LimitExceeded`
  (`limits.hpp:46`) is also never produced here: this file only
  names it (`:13-23`), so every consumer invents its own
  `FailureKind` mapping for the same ceilings (E-01). `StopReason`
  and `LimitExceeded` overlap (`MemoryBudget` appears in both)
  with no mapping table between them.

**Proposal S-10 (`ResourceLimits` as a passed value / `LimitsScope`) (reused: T-12, E-01).**

Before (`limits.cpp:11-27`):

```cpp
namespace { ResourceLimits g_default_limits{}; }  // single value, no mutex
ResourceLimits default_limits() { return g_default_limits; }
void set_default_limits(const ResourceLimits& limits) { g_default_limits = limits; }
```

After (sketch; additive, global kept as a legacy fallback):

```cpp
// Callers resolve the budget once, at the boundary, and thread it through.
struct BudgetVerdict { LimitExceeded exceeded; };  // None | RecursionDepth | Iterations | NodeBudget | MemoryBudget
BudgetVerdict check(ResourceLimits budget, std::size_t nodes, std::size_t footprint_bytes);
class LimitsScope {                      // RAII: set, restore on destruction
  explicit LimitsScope(ResourceLimits); ~LimitsScope();
};
ResourceLimits default_limits() const;   // unchanged signature; S-10 makes it a value, not a global
// recursion_depth / time_budget: either wired into check() or marked reserved in limits.hpp.
```

- **Short-term impact.** `*_core` functions that currently call
  `default_limits()` per pass (§1, §4) resolve the budget once
  into a local; `LimitsScope` gives tests a leak-free way to set
  budgets. `check()` becomes the single place that maps a ceiling
  to `LimitExceeded`, and `FailureKind` mapping follows E-01
  (`BudgetExhausted`, not `ResourceLimit`).
- **Long-term impact.** Budgets become data that travels with the
  call instead of ambient state; T-12's `ResourceBudget` can be
  introduced as the view that `TransformOptions` / `RewriteOptions`
  embed, ending the duplicated option fields.
- **Alternatives considered.** Adding a mutex around
  `g_default_limits`: rejected as the primary fix, it makes the
  global thread-safe without fixing test leakage or the
  dead-field problem. Deleting `recursion_depth` / `time_budget`:
  rejected, that breaks the published header; they must be wired
  or explicitly marked reserved.
- **Risk.** Medium: many call sites read `default_limits()`
  implicitly; changing resolution timing could change which budget
  a long-running call sees. Mitigate by resolving once at entry
  (as `fixed_point_core` already does at `composition.cpp:132`)
  and pinning current behaviour with X-01 tests first.
- **Priority / effort.** P2 / M (documented single-thread
  contract, but the dead fields and triple memory predicates are
  active confusion sources).

## 4. `src/engine/patterns.cpp` (765 LOC)

**What it does.** The real pattern-matching engine: factory
functions for all 13 `PatternKind`s, structural `pattern_equal` /
`pattern_equality`, recursive `match_node` with backtracking
sequence matching and consistent bindings, and rewriting via the
shared walker (`replace_all`, `replace_at_levels`,
`apply_at_levels`, `replace_part`). It is the matcher that
`definitions.cpp` and `composition.cpp` reuse.

**Architectural concerns.**

- **Budget stops abort instead of reporting.**
  `rewrite_to_stable` (`patterns.cpp:605-648`) calls
  `reject_overflow` for memory (`:624-627`), node (`:629-632`) and
  iteration (`:643-646`) ceilings. The same iteration core used by
  `composition.cpp:135` reports `ResourceLimit` through
  `CompositionOutcome`, and `definitions.cpp:209-220` reports it
  through `RewriteOutcome`. A caller of `replace_all` therefore
  cannot observe a budget stop at all under `SYMMATH_NO_EXCEPTIONS`
  (the process traps), while a caller of `rewrite()` can. The
  file header documents this as "rejection of overflow" (`:599-603`)
  but that is a policy choice made in one face, not a shared
  boundary. `detect_cycles` is also hard-wired `false` (`:619`)
  here while `definitions.cpp:216` detects cycles, so the two
  rewrite faces differ in termination policy without saying so.
- **Proof-as-bool at the match boundary.**
  `match()` and `match_q()` (`:554-559`) both discard bindings and
  return a bare `bool`; only `match_with_bindings` returns the
  `MatchResult`. `MatchResult::bind` (`:519-522`) sets
  `matched_ = true` as a side effect of adding a binding, and
  `made_from` (`:539-548`) relies on that to mark a match, so
  "matched" is an emergent side effect rather than a construction
  invariant. `match_node` falls through to `return false` at
  `:512` after an exhaustive-looking switch; adding a
  `PatternKind` compiles silently as a non-match.
- **Equality is split into two truths.**
  `pattern_equal` (`:189-202`) ignores predicates entirely
  (`test` / `predicate_id`), while `pattern_equality` (`:203-216`)
  returns `Indeterminate` when a predicate is anonymous. A caller
  using `pattern_equal` as a cache key can collide two patterns
  that differ only by predicate; the file header documents this
  split, but the safe function is the less convenient one.
- **Backtracking without a bound.** `match_sequence_part`
  (`:370-417`) tries counts from `lo` to `hi`, copying `Bindings`
  per trial, and `match_parts` recurses with the same trial-copy
  pattern. There is no memoization and no budget on match attempts,
  so a pathological `Sequence` pattern against a large `List` is
  exponential in the number of sequence parts. `first_rewrite`
  (`:569-582`) silently skips rules whose right-hand side produces
  a null expression, with no record of which rules were skipped.
- **Duplicated head lookup.** `head_identifier`
  (`:240-256`) re-implements the symbol / custom-function / `Fn`
  identity logic that `definitions.cpp:26-120` also encodes, with
  different fallbacks (canonical `fn_kind_name` here vs empty
  identity there).

**Proposal T-18 + E-03 (report face for `rewrite_to_stable`, single attempt shape) with X-07 (matcher property matrix) (reused: T-06, X-01, X-03).**

Before (`patterns.cpp:605-648`, abridged):

```cpp
Expression rewrite_to_stable(const Expression& root, const std::vector<RewriteRule>& rules,
                             const LevelSpec& levels) {
  const ResourceLimits limits = default_limits();
  const auto result = internal::iterate_until_stable(root, limits.iterations, ...,
      /*detect_cycles=*/false, /*null_is_failure=*/false);
  switch (result.status) {
    case internal::IterateStatus::FixedPoint: return result.value;
    case internal::IterateStatus::PreStepBudget:
      reject_overflow("replace_all/replace_at_levels: memory_budget_exceeded ..."); break;
    ...
```

After (sketch; additive, pure face kept):

```cpp
struct RewritePassOutcome { Expression expression; StopRecord stop; std::vector<RuleId> skipped_null; };
RewritePassOutcome rewrite_to_stable_report(const Expression& root,
                                            const std::vector<RewriteRule>& rules, LevelSpec levels);
Expression rewrite_to_stable(...) { return rewrite_to_stable_report(...).expression; }  // legacy trap kept, documented
// E-03: first_rewrite returns AttemptResult<Expression> (value / GateReport / kind),
// so a null-produced rule is a recorded skip, not silence.
```

- **Short-term impact.** `replace_all` / `replace_at_levels` gain
  an observable stop channel without changing their signatures;
  cycle detection becomes a parameter instead of a hard-wired
  `false`. X-07 pins current match behaviour (sequence counts,
  `longest` order, `Except` trial isolation) before any change.
- **Long-term impact.** All four rewrite faces (`transform`,
  `rewrite`, `replace_all`, `fixed_point`) report stops in the
  same `StopRecord` vocabulary (T-18), and matcher behaviour is
  specified by properties instead of by reading `match_node`.
- **Alternatives considered.** Making the pure face return
  `std::optional` or `Result`: rejected for now, it breaks the
  published signature and the existing trap contract; the
  additive report face follows the `*_report` precedent used
  throughout `composition.hpp`. Adding a match-attempt budget
  only: rejected as the whole fix, it would bound the exponential
  case without fixing the unobservable budget stop.
- **Risk.** Medium: `reject_overflow` paths may be load-bearing
  for embedded callers that rely on trapping. Keep the pure face
  trapping by default and gate the report face as opt-in; do not
  change the trap until a caller migrates.
- **Priority / effort.** P1 / M (new report face + attempt shape;
  X-07 matrix is M on its own).

## 5. `src/engine/rules.cpp` (698 LOC)

**What it does.** The rule-transformation engine: fold-aware
constant evaluation (`folded_constant_value`), atomic predicates
(`is_zero`, `contains_negative_power`, `proven_nonzero_base`),
the predefined rule factories (`algebraic_rules`, `polynomial_rules`,
`rational_rules`, `trigonometric_rules`, `complex_rules`,
`special_function_rules`), `RuleSet` union by id, and the
iterative `transform` loop with `StopReason` / `FailureKind`
reporting.

**Architectural concerns.**

- **Constant folding is an exhaustive switch with three live
  cases.** `folded_constant_value` (`rules.cpp:100-198`) enumerates
  every family and subtype; only `Add` / `Mul` (`:108-111`) and
  `Pow` (`:112-123`) act, and every other arm `break`s to
  `return std::nullopt` (`:197`). It duplicates the dispatch shape
  of `definitions.cpp:26-120` (C-07). `fold_rational_power`
  (`:84-98`) also re-implements `0^0` refusal and integer-exponent
  checks inline rather than using a `PowerClass` (T-09), and
  `contains_negative_power` (`:217-237`) checks literal exponents
  first and folded exponents second, a two-path check that a
  `PowerClass` would collapse.
- **Proof is a bare id list, again.** `PassState::applied`
  (`:498-501`) and `step_node` (`:513-522`) record only `RuleId`s.
  `TransformResult::applied` therefore cannot say whether
  `pow_zero_rule` fired because the base was a nonzero literal or
  because of a caller-supplied `Nonzero` assumption (`:426-434`,
  `proven_nonzero_base` at `:263-269`). That distinction is exactly
  what P-05 needs to record.
- **Two `StopReason` values are never produced.**
  `stop_reason_name` (`:617-629`) names `RecursionLimit` and
  `TimeBudget`, but `transform` (`:647-695`) only ever emits
  `FixedPoint`, `MaxIterations`, `NodeLimit`, `MemoryBudget`,
  `NoRules` and `CycleDetected`. The name table promises a
  vocabulary the engine cannot produce, and `CycleDetected` is
  mapped to `ResourceLimit` (`:683-685`), conflating a cycle
  (not proven, not a budget event) with a ceiling (E-01).
  `TransformResult::stop_reason` defaults to `NoRules`
  (`rules.hpp:196`) even before the engine runs, so a
  default-constructed result looks like a legitimate empty run.
- **Rule identity is an opaque integer with silent collision.**
  `union_of` (`:590-606`) deduplicates by `RuleId` only, keeping
  the first closure and dropping a second, different closure
  registered under the same id. The comment documents this as a
  design decision (`:590-592`), but `RuleId` is a bare `unsigned`
  (`rules.hpp:20`), so there is no type-level signal that two
  closures with the same id are "the same rule".
- **Unbounded recursion in the guards.** `contains_negative_power`
  and `contains_extended_value` (`:217-255`) recurse over the
  whole tree with no depth budget, and `run_pass` (`:533-549`)
  rebuilds a `TransformContext` per pass but keeps `PassState`
  across passes by reference; state lifetime is correct here, but
  only by convention (contrast T-07's attempt-scoping lesson).

**Proposal P-05 (`AppliedRule` trail) + T-18 stop mapping (reused: C-07, E-01, T-09, T-06).**

Before (`rules.cpp:498-522` and `:683-685`):

```cpp
struct PassState {
  std::vector<RuleId> applied;
  std::vector<Expression> seen;  // forms already visited (cycle detection)
};
std::optional<Expression> step_node(const Expression& node, const RuleSet& rules,
                                    const TransformContext& ctx, PassState& state) {
  for (const Rule& rule : rules.rules()) {
    const RuleResult result = rule.apply ? rule.apply(node, ctx) : RuleResult::not_applicable();
    if (!result.applied) continue;
    state.applied.push_back(rule.id);   // id only: no iteration, no gate evidence
    return result.expression;
  } ...
      finish(out, StopReason::CycleDetected, FailureKind::ResourceLimit);
```

After (sketch):

```cpp
struct AppliedRule { RuleId id; long long iteration; std::size_t nodes;
                     bool used_assumption; };          // P-05
struct PassState { std::vector<AppliedRule> applied; std::vector<CanonicalKey> seen; };  // T-03
// step_node records {id, ctx.iteration, ctx.nodes, ctx.used_assumption}
// transform: finish(out, StopRecord{StopCause::Cycle, ...}) -> derived StopReason + E-01 kind
// folded_constant_value delegates to the C-07 dispatch table; PowerClass (T-09) replaces
// the literal-then-folded checks in fold_rational_power / contains_negative_power.
```

- **Short-term impact.** `TransformResult::applied` gains a
  parallel `proof` field; `stop_reason` / `failure` stay derived
  from `StopRecord` for compatibility. `RecursionLimit` /
  `TimeBudget` either get producers (via `ResourceLimits` fields
  wired in S-10) or are marked reserved in the name table.
- **Long-term impact.** Every rule firing carries its gate
  evidence, so `ProofOrigin::RewritingProved` becomes derivable
  (P-01) and `transform` joins `rewrite` in one stop vocabulary
  (T-18).
- **Alternatives considered.** Storing `iteration` alongside each
  id in a parallel vector: rejected, two vectors drift (the
  `basis` / `proofs` pattern). Deriving `used_assumption` by
  re-inspecting the rule: rejected, the evidence only exists at
  firing time in `proven_nonzero_base`.
- **Risk.** Low-medium: `PassState` is internal; the risk is in
  `RuleId` collisions becoming visible once `used_assumption` is
  recorded. Mitigate by keeping `union_of` first-wins behaviour
  and documenting it, not by changing dedup semantics in this
  change.
- **Priority / effort.** P1 / M (P-05 trail is M; C-07 / T-09
  extraction is S each, folded into the same pass).

## 6. `src/engine/status.cpp` (297 LOC)

**What it does.** Build diagnostics: the version string,
`is_debug_stub_build`, `declared_operations` (the 95-operation
catalogue), `operation_name` (an indexed name table), and
`operation_is_stub` (the measured stub list: `ExpToTrig`,
`FunctionExpand`, `ComplexExpand`, `LimitMultivariate`,
`IntegrateOverRegion`).

**Architectural concerns.**

- **The stub decision is not forced.** `operation_is_stub`
  (`status.cpp:170-296`) lists most operations explicitly under a
  comment claiming a new `Operation` should force a decision
  (`:187-189`), but ends with `default: return false;` (`:291-294`).
  A newly added enumerator therefore silently reports as
  implemented. The `static_assert` on `kNames` (`:163`) checks only
  that the name table has 95 entries; it does not check that
  `declared_operations` (`:49-90`) contains the same 95 values, nor
  that `operation_is_stub` has a case for each.
- **Three hand-synced representations of one catalogue.**
  `Operation` (enum, `status.hpp:9-116`), `kNames`
  (`status.cpp:66-161`), `declared_operations` (`:49-90`) and the
  `operation_is_stub` switch are four views of the same set, kept
  in sync by hand and by a single count assertion. This is the
  T-08 defect in a different guise: `FnKind` had two hand-synced
  arrays and a missing `Erfi` was a silent runtime failure.
- **The version and stub-build probes are constants, not data.**
  `symmath_version()` returns the literal `"0.6.0"` (`:43`) and
  `is_debug_stub_build()` returns `false` (`:47`) unconditionally.
  Nothing ties either to the build, so a release cut cannot change
  them except by editing this file, and the comment history
  (`:4-37`) records five bumps that each required a manual edit.
- **`operation_name` hides out-of-range silently.**
  `operation_name` (`:163-168`) returns `"?"` for an index outside
  the table, which is honest, but `operation_is_stub`'s `default:
  return false` is not: one of the two diagnostic functions fails
  closed and the other fails open, with no shared contract.

**Proposal T-08 registry pattern applied to `Operation` (reused: T-08; E-05 for the default).**

Before (`status.cpp:49-90` and `:291-294`, abridged):

```cpp
std::vector<Operation> declared_operations() {
  return { Operation::Expand, Operation::ExpandAll, ... /* 95 hand-listed */ };
}
...
    default:
      return false;   // new Operation silently reports "implemented"
```

After (sketch; additive, enum ordinals unchanged):

```cpp
struct OperationEntry { Operation operation; const char* name; bool stub; };
constexpr std::array<OperationEntry, 95> OPERATION_REGISTRY{{
  {Operation::Expand, "expand", false}, ..., {Operation::ExpToTrig, "exp_to_trig", true}, ... }};
static_assert(OPERATION_REGISTRY.size() == <enum count>);  // derived, not hand-counted
std::vector<Operation> declared_operations() { /* from OPERATION_REGISTRY, in order */ }
const char* operation_name(Operation op) { /* lookup; "?" only for an unregistered value */ }
bool operation_is_stub(Operation op) { /* lookup; default is "unknown", never false */ }
```

- **Short-term impact.** One table generates all three views;
  adding an operation is one row plus a compile error if a view
  is missed. `operation_is_stub` for an unregistered value becomes
  a visible "unknown" instead of a silent `false`.
- **Long-term impact.** The catalogue becomes data that tests can
  enumerate exhaustively (X-01 round-trip: every registered
  operation has a name, a stub flag, and appears in
  `declared_operations`), instead of a count assertion that only
  catches a missing name.
- **Alternatives considered.** Keeping the switch and adding a
  `default: return true` (fail closed): rejected as the whole fix,
  it changes the meaning of every future addition and still leaves
  three hand-synced views. Deriving `declared_operations` from
  `kNames` indices only: rejected, it would lose the stub flag
  and reintroduce the hand-sync between name and stub tables.
- **Risk.** Low: diagnostics only, no mathematical behaviour
  changes. The risk is enum-count bookkeeping for the
  `static_assert`; mitigate by deriving the count from a sentinel
  enumerator, not a literal 95.
- **Priority / effort.** P1 / S (one table, no call-site changes).

## 7. `src/engine/term_apply.cpp` (272 LOC)

**What it does.** Capture-avoiding beta reduction: `substitution`
with `SubstituteCtx` (bindings, free values, shadow list, fresh
round counter), `beta_once` (single reduction of an `Apply` whose
head is a `Lambda` of exact arity), `beta_run` (iterate up to
`kBetaRounds` with a boundary confirmation), and the three faces
`beta_reduce`, `term_apply` and `term_apply_outcome`.

**Architectural concerns.**

- **Three faces of one run, three truths.**
  `beta_run` (`term_apply.cpp:203-236`) computes `form`, `capped`
  and `converged_done`, but `beta_reduce` (`:241-243`) returns
  only `.form`, silently discarding the cap signal, so a capped
  reduction is indistinguishable from a stabilized one through
  this face. `term_apply` (`:245-255`) answers `nullopt` on
  `capped`, and `term_apply_outcome` (`:257-271`) answers
  `converged = !run.capped` with no `FailureKind` and no reason.
  `composition.cpp:345-347` then invents the `ResourceLimit` /
  reason mapping for the cap, one layer away from where it was
  observed.
- **The budget is a magic constant, not a `ResourceLimits`
  field.** `constexpr long long kBetaRounds = 64;` (`:193`) is
  documented as a ceiling against pathological redex chains, but
  it is not reachable from `ResourceLimits` (T-12), so a caller
  that sets `iterations` cannot affect beta reduction, and there
  is no named budget to report when the cap fires (E-01).
- **`converged` conflates "did not evaluate" with "stabilized".**
  `term_apply_outcome` sets `converged = true` for `Hold` /
  `Inactive` terms (`:262-264`) without reducing anything, and
  returns the default-constructed outcome (`:258`) for a null
  term, which is identical to the capped outcome except for
  `rounds_used`. A caller cannot tell "held by design" from
  "reduced to a fixed point" from `converged` alone.
- **Fresh-name uniqueness is per-substitution, not per run.**
  `substitution` (`:177-183`) constructs a fresh `SubstituteCtx`
  for every parameter, so `fresh_round` resets to 0 per parameter
  and `alpha_rename` (`:45-51`) relies on the base name differing
  between parameters for uniqueness. Within one substitution the
  counter increments (`:47`), but across `beta_once` rounds the
  same fresh token can be regenerated. This is not a proven bug,
  but the uniqueness argument is local and untestable as written;
  X-07 should pin it.
- **Partial application is a silent no-op.**
  `beta_once` (`:188-200`) returns the application unchanged when
  the argument count differs from the parameter count, and the
  header documents this as a registered gap (`term_apply.hpp:6-8`).
  Callers see an unreduced `Apply` and cannot distinguish
  "partial application, by design" from "reduction failed".

**Proposal T-18 stop record for beta reduction (reused: E-01, T-12, X-01, X-07).**

Before (`term_apply.cpp:241-271`, abridged):

```cpp
Expression beta_reduce(const Expression& application) {
  return beta_run(application).form;          // capped / converged_done discarded
}
TermApplyOutcome term_apply_outcome(const Expression& function_term, const Expression& argument) {
  TermApplyOutcome outcome;
  if (function_term.is_null()) return outcome;         // default: converged == false, no reason
  ...
  if (is_held(function_term) || is_inactive(function_term)) {
    outcome.expression = applied; outcome.converged = true; return outcome;  // held == "converged"
  }
  outcome.converged = !run.capped;
```

After (sketch; additive, `converged` kept as a derived accessor):

```cpp
enum class BetaStop { Stabilized, RoundCeiling, Held, Inactive, NullTerm, PartialApplication };
struct BetaOutcome { Expression form; BetaStop stop; long long rounds_used; };
BetaOutcome beta_run_outcome(const Expression& application, long long round_budget);  // budget, not magic 64
// TermApplyOutcome gains: BetaStop stop; FailureKind failure; const char* reason;
// converged() derived: stop == Stabilized only (Held/Inactive are distinct stops).
```

- **Short-term impact.** `beta_reduce` keeps its signature and
  return value (callers that only need the form are unaffected);
  `term_apply_outcome` gains a typed stop so `composition.cpp`
  stops inventing the `ResourceLimit` mapping, and the cap maps
  to `BudgetExhausted` under E-01. `kBetaRounds` becomes the
  default of a `round_budget` parameter, reachable from a
  `ResourceLimits` field once S-10 lands.
- **Long-term impact.** Beta reduction joins the other iterative
  routes in the T-18 vocabulary, and capture-avoidance becomes
  testable as a property (X-07) instead of by reading
  `SubstituteCtx` internals.
- **Alternatives considered.** Making `beta_reduce` return
  `std::optional` on cap: rejected, it changes a published
  signature and `term_apply` already provides the honest-absence
  face; the missing piece is the typed stop, not a second
  absence channel. Threading `fresh_round` through `beta_once`:
  deferred, it is a correctness question the X-07 property test
  must settle before the counter is moved.
- **Risk.** Medium: changing what `converged` means for
  `Hold` / `Inactive` could affect `composition.cpp:345-347`
  callers that treat `converged == true` as success. Mitigate by
  keeping `converged` derived from `stop` and pinning held /
  inactive behaviour with tests first.
- **Priority / effort.** P1 / M (new stop type and outcome face;
  substitution itself untouched).

## 8. `src/engine/term_apply.hpp` (55 LOC)

**What it does.** The private (non-public) header for the beta
reduction unit, consumed only by `src/engine/composition.cpp`.
It declares `beta_reduce`, `term_apply` and `term_apply_outcome`,
and defines `TermApplyOutcome` (`expression`, `converged`,
`rounds_used`). Its header comment documents the capture-avoiding
substitution semantics, the partial-application gap, and the
`Hold` / `Inactive` non-evaluation contract.

**Architectural concerns.**

- **The outcome type has no failure channel at all.**
  `TermApplyOutcome` (`term_apply.hpp:36-44`) carries only a
  `bool converged` and a `rounds_used` count. There is no
  `FailureKind`, no reason, and no stop cause, so the one consumer
  (`composition.cpp:339-350`) must invent the `ResourceLimit`
  mapping and a reason string when translating
  `TermApplyOutcome` into `CompositionOutcome`. This is the
  header-level half of the §7 defect: the type cannot express
  "capped", "held" or "null term" except as `converged == false`.
- **The docs promise a signal the type does not have.**
  The header comment (`:21-25`) says the outcome channel was
  added because "callers could not distinguish 'reduced' from
  'stopped at the internal ceiling'", but `converged` alone still
  cannot distinguish capped from a null term (both default to
  `converged == false`, `rounds_used == 0`). The named-exceedance
  motivation is documented; the type only half-delivers it.
- **No budget parameter.** `term_apply_outcome` takes no round
  budget, so the `kBetaRounds` constant in the `.cpp` is the only
  policy, and it is invisible to this header's contract. A caller
  that wants a different ceiling cannot ask for one (T-12).

**Proposal T-18 header part: typed stop on `TermApplyOutcome` (reused: E-02, T-12).**

Before (`term_apply.hpp:36-44`):

```cpp
struct TermApplyOutcome {
  Expression expression;        // last observable form
  bool converged = false;       // true <=> reduction stabilized before the internal ceiling
  long long rounds_used = 0;
};
```

After (sketch; additive, `converged` kept as a derived accessor):

```cpp
enum class BetaStop { Stabilized, RoundCeiling, Held, Inactive, NullTerm, PartialApplication };
struct TermApplyOutcome {
  Expression expression;
  BetaStop stop = BetaStop::NullTerm;          // single source of truth (T-18)
  FailureKind failure = FailureKind::None;     // derived from stop (E-01)
  const char* reason = nullptr;                // diagnostic only (E-02)
  long long rounds_used = 0;
  bool converged() const { return stop == BetaStop::Stabilized; }
};
TermApplyOutcome term_apply_outcome(const Expression& function_term, const Expression& argument,
                                    long long round_budget = kBetaRounds);  // default preserves behaviour
```

- **Short-term impact.** Private header only, one consumer
  (`composition.cpp:339-350`): the mapping there becomes a
  `StopCause` translation instead of a `ResourceLimit` guess, and
  existing `converged` reads keep working through the derived
  accessor.
- **Long-term impact.** The beta outcome becomes the first
  `StopRecord`-shaped type in the module and the template for
  the `CompositionOutcome` / `TransformResult` migration (T-18);
  the round budget becomes a visible parameter instead of a
  hidden constant.
- **Alternatives considered.** Returning `CompositionOutcome`
  from `term_apply_outcome` directly: rejected, it would couple
  the private unit to the public composition header and erase the
  beta-specific stop causes (`Held`, `PartialApplication`).
  Adding only a `reason` string: rejected, that is the E-02
  anti-pattern this header should stop.
- **Risk.** Low: private header, single consumer, additive
  fields. The only risk is a caller depending on
  `converged == true` for held terms; the derived accessor
  preserves that reading until §7's stop mapping lands, and the
  change is sequenced after it.
- **Priority / effort.** P1 / S (header change plus the
  `composition.cpp` translation; the `.cpp` work is §7).

## 9. `src/engine/traversal.cpp` (15 LOC)

**What it does.** The whole file is one pure function,
`level_spec_equal` (`traversal.cpp:6-8`), which compares two
`LevelSpec` values structurally on `depth` and `include_self`.
The file header states the design intent: `LevelSpec` is the
single source of "where to apply", consumed via
`internal/walk.hpp` by `replace_all`, `replace_at_levels`,
composition and definitions, and out-of-range addresses are
simply not visited, with no error channel.

**No proposal for this file.**

Justification, grounded in the code as read: the file contains
exactly one total, pure, side-effect-free function with no state,
no `FailureKind`, no budget, and no duplication. The
`depth == -1` sentinel semantics and the `include_self` flag are
documented and enforced by the factory functions in
`include/symmath/engine/traversal.hpp:9-30` (`every_level`,
`including_root`, `at_depth`, `first_level`), which are the only
places that construct valid specs; any validation of an invalid
spec (for example a negative depth other than -1) belongs to the
walker consumer in `internal/walk.hpp`, which is where the
address is actually interpreted, not to this equality predicate.
Adding a validator, a `FailureKind` or a registry here would
duplicate the walker's interpretation and give this 15-line
translation unit a boundary it does not have. If a validated
`LevelSpec` type is wanted, that is the S-09 / C-07 work in
§§1, 2 and 4, which is where `LevelSpec` is consumed, not a
change to `level_spec_equal` itself.

---

## Verification

- Files found by `find src/engine -type f | sort`: **9**.
- Files read completely (200-line chunks for files over 200
  lines): **9 / 9**. No file was left unread.
- Tracker rows in `docs/architecture/trackers/src-engine.md`: **9**,
  every one checked `- [x]`; no row has a placeholder concern.
- New proposal IDs registered here and in the tracker: **T-18,
  S-09, S-10, C-07, P-05, X-07**. Reused: T-06, T-08, T-09, T-12,
  E-01, E-02, E-03, X-01, X-03.
- Only `docs/architecture/modules/engine.md` and
  `docs/architecture/trackers/src-engine.md` were written. No
  other `docs/architecture/` file (including `FILE_TRACKER.md`)
  was edited, and no production or test code was modified.
</atem:parameter>
<atem:parameter name="path">docs/architecture/modules/engine.md