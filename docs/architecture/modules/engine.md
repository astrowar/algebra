# Module: `src/engine/` — open proposals only

**HEAD `59689ed4`, 28/dez/2026, branch `v2`.** 15 still-open proposal blocks (15 IDs: T-18, S-09, S-10, C-07, P-05, X-07, T-06, T-08, T-09, T-12, E-01, E-02, E-03, X-01, X-03).
Implemented items were removed (commit `f9c40e04`: explicit `first_rewrite_attempt` null-RHS recording; per-call `ResourceLimits`; single `kOperationRegistry` with `static_assert`); only still-open residuals remain, each trimmed to file:line evidence, a condensed Before/After sketch, and priority/effort.

## 1. T-18 — `StopRecord` / `IterationStop` (P1, L)

- **Evidence:** `include/symmath/engine/composition.hpp:164-169` (`converged` + `FailureKind` + `const char* reason`); `include/symmath/engine/rules.hpp:189-198` (`stop_reason` + `failure`); `include/symmath/engine/definitions.hpp:159-164` (`stabilized` + `failure`); `src/engine/term_apply.hpp:41-45` (`converged` only). `src/engine/composition.cpp:145-165` maps a cycle to `converged = false` with `failure` left at `None` and ceilings to `FailureKind::ResourceLimit`; `src/engine/definitions.cpp:216-217` maps a structural cycle to `ResourceLimit`; `src/engine/rules.cpp:683-685` maps `StopReason::CycleDetected` to `ResourceLimit`; `src/engine/term_apply.cpp:257-271` reports `converged = !run.capped` with no `FailureKind` or reason.
- **Before:**
  ```cpp
  // composition.cpp:131-167 (fixed_point_core, abridged)
  case internal::IterateStatus::Cycle:
    outcome.reason = "fixed_point_structural_cycle";  // failure stays None
    break;
  case internal::IterateStatus::NodeCeiling:
    outcome.failure = FailureKind::ResourceLimit; ...
  ```
- **After:**
  ```cpp
  enum class StopCause { FixedPoint, PredicateFalse, Cycle, IterationCeiling,
                         NodeCeiling, MemoryCeiling, NullStep, InvalidInput };
  struct StopRecord { StopCause cause; std::optional<BudgetId> budget; long long steps_used; };
  struct CompositionOutcome {
    Expression expression;
    StopRecord stop;  // single source of truth
    bool converged() const { return stop.cause == StopCause::FixedPoint
                                  || stop.cause == StopCause::PredicateFalse; }
    FailureKind failure() const { /* derived from stop.cause: Cycle -> Incomplete,
                                     ceilings -> BudgetExhausted, NullStep/InvalidInput -> InvalidArgument */ }
  };
  ```
- **Priority / effort:** P1 / L

## 2. S-09 — Single iteration core (P1, L)

- **Evidence:** `src/engine/composition.cpp:398-411` (`nest` / `nest_list` run their own unbounded loops) vs. `src/engine/composition.cpp:275-322` (`nest_list_core` checks iteration and memory before every adoption).
- **Before:** `nest` / `nest_list` duplicate the budgeted core logic with no iteration or memory budget.
- **After:**
  ```cpp
  Expression nest(...) { return nest_list_core(...).expression; }  // pure face = projection
  // likewise nest_list, and every other pure face projects its *_core
  ```
- **Priority / effort:** P1 / L

## 3. S-10 — `ResourceLimits` as a passed value / `LimitsScope` (P2, M)

- **Evidence:** `src/engine/composition.cpp:132, 180, 277, 441` still resolve `default_limits()` per call; `src/engine/limits.cpp:13` keeps a single unsynchronized `g_default_limits`, accessed by copy at `src/engine/limits.cpp:28-30`; `include/symmath/engine/limits.hpp:113, 120` still expose `default_limits()` / `set_default_limits()` as the primary resolution path for the composition, rules, and definitions cores.
- **Before:**
  ```cpp
  // composition.cpp:132, and likewise :180, :277, :441
  const ResourceLimits limits = default_limits();  // ambient global, read per pass
  ```
- **After:** Callers resolve the budget once, at the boundary, and thread a `ResourceLimits` value through the composition, rules, and definitions `*_core` functions instead of reading the global per pass; the global remains only as a legacy fallback.
- **Priority / effort:** P2 / M

## 4. C-07 — Single dispatch table for engine family/subtype consumers (P1, S)

- **Evidence:** `src/engine/definitions.cpp:26-119` (`subject_of`, 95-line exhaustive switch; only `Symbol` / `Constant` at `:33-35` and user-identity `Fn` at `:44-47` act); `src/engine/rules.cpp:100-198` (`folded_constant_value`, only `Add` / `Mul` at `:108-111` and `Pow` at `:112-123` act); `src/engine/patterns.cpp:303-315` (`head_identifier` re-implements the same symbol / `Fn`-identity logic).
- **Before:**
  ```cpp
  // definitions.cpp:26-35 (abridged)
  std::optional<Identifier> subject_of(const Expression& node) {
    switch (node.type().family) {  // 95 lines: only Symbol/Constant/Fn act
      case NodeFamily::Atomic:
        switch (static_cast<AtomicNodeType>(node.type().subtype)) {
          case AtomicNodeType::Symbol:
          case AtomicNodeType::Constant: return node.symbol_identity();
          case AtomicNodeType::Count: break;
        } break; ...
  ```
- **After:**
  ```cpp
  // One table, built once; subject_of is a lookup, not a switch.
  std::optional<Identifier> subject_of(const Expression& node) {
    return dispatch_table().lookup(node.type());  // Symbol|Constant -> symbol_identity(),
                                                  // Fn with non-empty identity -> that identity
  }
  // folded_constant_value and head_identifier consume the same table.
  ```
- **Priority / effort:** P1 / S

## 5. P-05 — `RewriteProof` / `AppliedRule` trail (P1, M)

- **Evidence:** `src/engine/definitions.cpp:15-19` (`RewriteState::applied` is `std::vector<RuleId>`); `src/engine/definitions.cpp:173-178` (`commit` copies only ids into the outcome); `src/engine/rules.cpp:498-501` (`PassState::applied` is `std::vector<RuleId>`); `src/engine/rules.cpp:513-522` (`step_node` records only `rule.id`); `src/engine/rules.cpp:263-269` (`proven_nonzero_base` gate evidence is discarded at firing time).
- **Before:**
  ```cpp
  // rules.cpp:498-522 (abridged)
  struct PassState {
    std::vector<RuleId> applied;  // id only: no iteration, no gate evidence
    std::vector<Expression> seen;
  };
  // step_node: state.applied.push_back(rule.id);
  ```
- **After:**
  ```cpp
  struct AppliedRule { RuleId id; long long iteration; std::size_t nodes; bool assumptions_used; };
  struct RewriteProof { std::vector<AppliedRule> applied; StopRecord stop; };  // T-18
  struct PassState { std::vector<AppliedRule> applied; std::vector<CanonicalKey> seen; };
  // step_node records {id, ctx.iteration, ctx.nodes, ctx.used_assumption}
  ```
- **Priority / effort:** P1 / M

## 6. X-07 — Engine property matrix (P1, M)

- **Evidence:** No property matrix in the engine tests (`grep -i property tests/engine*` is empty); only example pins exist, e.g. `tests/engine_patterns_test.cpp:430` and `tests/engine_patterns_test.cpp:467` (budget behaviour of `match_impl`).
- **Before:** Matcher and iteration behaviour is pinned only by individual examples.
- **After:** Property matrix covering fixed-point / cycle / budget-stop, matcher backtracking, and beta capture-avoidance properties, pinning current behaviour before any core change.
- **Priority / effort:** P1 / M

## 7. T-06 — `GateReport` / `ProofReport` (P1, M)

- **Evidence:** No `GateReport` / `ProofReport` anywhere in the repo. Proof is an asserted flag plus a bare id list: `src/engine/definitions.cpp:15-19` and `src/engine/rules.cpp:498-501` (`std::vector<RuleId> applied`); `src/engine/rules.cpp:203` derives `converged()` from `stop_reason` / `failure` alone, so `ProofOrigin::RewritingProved` cannot be derived from the recorded state.
- **Before:** `RewriteOutcome::applied` / `TransformResult::applied` record *which* rules fired, never *when*, on *what* gate, or under *which* assumptions.
- **After:**
  ```cpp
  struct RewriteProof { std::vector<AppliedRule> applied; StopRecord stop; };  // P-05, T-18
  // ProofOrigin::RewritingProved derived from the proof, not asserted;
  // attempt faces return AttemptResult<Expression> carrying a GateReport.
  ```
- **Priority / effort:** P1 / M

## 8. T-08 — Registry (single source) pattern (P1, S)

- **Evidence:** `src/engine/status.cpp:30` (`symmath_version()` returns the literal `"0.5.0"`); `src/engine/status.cpp:36` (`is_debug_stub_build()` returns `false` unconditionally); `src/engine/status.cpp:176-179` (`operation_name()` returns `"?"` for an unregistered value, with no shared contract with the other diagnostic views).
- **Before:**
  ```cpp
  const char* symmath_version() { return "0.5.0"; }
  bool is_debug_stub_build() { return false; }
  ```
- **After:** `symmath_version()` / `is_debug_stub_build()` derived from the build configuration, not hard-coded literals edited by hand in `status.cpp`; `operation_name()` / `operation_is_stub()` / `declared_operations()` share one contract for unregistered values.
- **Priority / effort:** P1 / S

## 9. T-09 — `PowerClass`: total base-by-exponent classification (P1, S)

- **Evidence:** `src/engine/rules.cpp:72-98` (`fold_rational_power` re-implements the `0^0` refusal and integer-exponent checks inline); `src/engine/rules.cpp:225-237` (`contains_negative_power` checks literal exponents first and folded exponents second); `src/engine/rules.cpp:100-198` (`folded_constant_value` is the folded-exponent source for that two-path check).
- **Before:** `fold_rational_power` refuses `0^0` and non-integer exponents inline; `contains_negative_power` duplicates the literal-then-folded test.
- **After:** A total `PowerClass` classification replaces the literal-then-folded checks in `fold_rational_power` / `contains_negative_power`.
- **Priority / effort:** P1 / S

## 10. T-12 — `ResourceBudget` (typed caps) (P1, M)

- **Evidence:** `include/symmath/engine/rules.hpp:158-165` (`TransformOptions`: `max_iterations = 32`, `max_nodes = 1024`, `memory_budget_bytes`) and `include/symmath/engine/definitions.hpp:146-153` (`RewriteOptions`: same `32` / `1024` / `256 KB` defaults) duplicate the caps instead of embedding a `ResourceLimits` / `ResourceBudget` view; `src/engine/term_apply.cpp:193` (`kBetaRounds = 64`, unreachable from `ResourceLimits`).
- **Before:**
  ```cpp
  // rules.hpp:158-165 and definitions.hpp:146-153, independently:
  long long max_iterations = 32;
  std::size_t max_nodes = 1024;
  std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes;  // 256 KB
  constexpr long long kBetaRounds = 64;  // term_apply.cpp:193
  ```
- **After:**
  ```cpp
  // TransformOptions / RewriteOptions embed a ResourceBudget view instead of
  // re-declaring the caps; beta reduction takes a round budget:
  BetaOutcome beta_run_outcome(const Expression& application, long long round_budget);
  // kBetaRounds becomes the default of round_budget, reachable from ResourceLimits.
  ```
- **Priority / effort:** P1 / M

## 11. E-01 — Split `ResourceLimit` (P1, L)

- **Evidence:** `src/engine/definitions.cpp:200, 209, 212, 214, 216-217, 220` maps zero budget, memory, node, structural cycle, and iteration ceiling all to `FailureKind::ResourceLimit`; `src/engine/rules.cpp:683-685` maps `StopReason::CycleDetected` to `ResourceLimit`; `src/engine/composition.cpp:153-165` maps node / memory / iteration ceilings to `ResourceLimit`; `src/engine/composition.cpp:345-347` invents the `ResourceLimit` mapping for the beta cap.
- **Before:**
  ```cpp
  // definitions.cpp:216-217
  if (form_seen(state.seen, current))
    return commit(out, state, false, FailureKind::ResourceLimit);  // cycle is not a budget event
  ```
- **After:**
  ```cpp
  // Derived from StopRecord (T-18): Cycle -> FailureKind::Incomplete;
  // IterationCeiling / NodeCeiling / MemoryCeiling -> FailureKind::BudgetExhausted;
  // NullStep / InvalidInput -> FailureKind::InvalidArgument; default -> None.
  // NotProven / Incomplete are the append-only successors for non-budget stops.
  ```
- **Priority / effort:** P1 / L

## 12. E-02 — Typed refusal reasons, not `const char*` (P1, S)

- **Evidence:** `src/engine/composition.cpp:147, 151, 155, 160, 164` set `outcome.reason` to hand-written ASCII literals; `include/symmath/engine/composition.hpp:169` declares `const char* reason`; `src/engine/term_apply.hpp:41-45` has no reason or failure channel at all, so `src/engine/composition.cpp:345-347` invents both for the beta cap.
- **Before:**
  ```cpp
  outcome.reason = "fixed_point_structural_cycle";
  outcome.reason = "fixed_point_node_ceiling_exceeded";
  ```
- **After:**
  ```cpp
  enum class BetaStop { Stabilized, RoundCeiling, Held, Inactive, NullTerm, PartialApplication };
  struct TermApplyOutcome {
    Expression expression;
    BetaStop stop = BetaStop::NullTerm;      // single source of truth (T-18)
    FailureKind failure = FailureKind::None; // derived from stop (E-01)
    const char* reason = nullptr;            // diagnostic only (E-02)
    long long rounds_used = 0;
    bool converged() const { return stop == BetaStop::Stabilized; }
  };
  ```
- **Priority / effort:** P1 / S

## 13. E-03 — One attempt-failure shape (`AttemptResult`) (P1, M)

- **Evidence:** `src/engine/patterns.cpp:898-968` (`rewrite_to_stable` calls `reject_overflow` for memory at `:946`, node ceiling at `:950`, and iteration ceiling at `:964`, so a budget stop is unobservable through `replace_all` / `replace_at_levels`); `src/engine/patterns.cpp:936` (`detect_cycles` hard-wired `false`, unlike `src/engine/definitions.cpp:216`).
- **Before:**
  ```cpp
  // patterns.cpp:898-968 (abridged)
  case internal::IterateStatus::PreStepBudget:
    reject_overflow("replace_all/replace_at_levels: memory_budget_exceeded ..."); break;
  ```
- **After:**
  ```cpp
  struct RewritePassOutcome { Expression expression; StopRecord stop; std::vector<RuleId> skipped_null; };
  RewritePassOutcome rewrite_to_stable_report(const Expression& root,
                                              const std::vector<RewriteRule>& rules, LevelSpec levels);
  Expression rewrite_to_stable(...) { return rewrite_to_stable_report(...).expression; }
  // Strategy-chain attempts return AttemptResult<Expression> (value / GateReport / kind).
  ```
- **Priority / effort:** P1 / M

## 14. X-01 — Property tests for pure kernels (P1, M)

- **Evidence:** `tests/engine_patterns_test.cpp:430, 467` and `tests/engine_guards_test.cpp:64-69, 117-119` contain only example / name pins; no property tests cover the pure kernels in `src/engine/composition.cpp`, `src/engine/term_apply.cpp`, or `src/engine/patterns.cpp` (`grep -i property tests/engine*` is empty).
- **Before:** Pure-kernel behaviour is exercised only through report faces and individual examples.
- **After:** Property tests for the pure kernels: fixed-point idempotence, `nest_list` history shape, and beta capture-avoidance (fresh-name uniqueness across substitution rounds).
- **Priority / effort:** P1 / M

## 15. X-03 — Mutation testing of the seams (P1, M)

- **Evidence:** `tools/mutation_patterns.py` unchanged since `4788a06d` (pre-baseline) and covers only `src/engine/patterns.cpp`; no mutation harness covers the stop / proof seams in `src/engine/composition.cpp`, `src/engine/rules.cpp`, `src/engine/definitions.cpp`, or `src/engine/term_apply.cpp`.
- **Before:** Mutation testing exists only for the matcher.
- **After:** Mutation harness over the engine seams (iteration stop mapping, rule-firing proof trail, beta reduction), not only `patterns.cpp`.
- **Priority / effort:** P1 / M
