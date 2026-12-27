# Critical review — `include-others` only

**Scope (self-contained).** `docs/architecture/modules/include-others.md` (51 sections, §§1–51) and
`docs/architecture/trackers/include-others.md`, against the actual source in
`include/symmath/` **excluding** `include/symmath/core/`. Cross-checked against
`docs/architecture/ADDENDUM_PER_FILE.md`, `TYPES_AND_STATES.md`, `ERROR_TAXONOMY.md` and
`TEST_STRATEGY.md`, and against sibling module docs (`include-core.md`, `algebra.md`,
`calculus.md`, `engine.md`) only where a duplication/conflict is claimed.

**Method.** The prompt in `docs/critical-analysis/PROMPT.md` was read first and followed as the
review method: inventory first, no claim without `file:line` evidence, before/after, impacts and
alternatives are required of the reviewed proposals, and nothing is claimed as checked that was
not read. `git status --short` was run before starting (pre-existing untracked
`coverage-asan/`, `docs/critical-analysis/reviews/`, `tools/mutation/repl_results_*.json` —
preserved untouched). Documentation only: no production/test code and no existing
`docs/architecture/` file was modified; this file is the only output.

**Inventory re-derived (not trusted from the module doc).**
`find include/symmath -type f -not -path '*/core/*' | sort` = **51 files, 8,411 LOC** — matches
the module doc's inventory claim. Tracker: `grep -c '| - \[x\]'` = 51 rows, all checked.

**Evidence honesty.** All 51 headers were read (full text for the small headers; full text in
200-line chunks plus targeted re-reads of the cited ranges for the >200-line headers:
`groebner.hpp`, `differentiate.hpp`, `integrate.hpp`, `limit.hpp`, `series.hpp`,
`sum_product.hpp`, `vector_ops.hpp`, `composition.hpp`, `patterns.hpp`, `matrix.hpp`,
`solve.hpp`, `rules.hpp`, `ode_exact.hpp`, `ode_families.hpp`, `solver/solve.hpp`).
`src/*` implementations were **not** read. Therefore every claim in the module doc that depends
on runtime behaviour (what `with_rule`, `MatchResult::bind`, `*_name()` out-of-range, or
`default_limits()` actually do) is marked **header-unproven** below, and the affected proposals
are `NEEDS-TEST-FIRST` rather than accepted on header evidence alone.

**Verdict vocabulary.** `ACCEPT` = sound as written (renumbering note aside). `ACCEPT-WITH-CHANGES`
= direction right, but a factual error, missing prerequisite, or unsafe sketch must be fixed
first. `NEEDS-TEST-FIRST` = a load-bearing claim cannot be settled from the header alone.
`REJECT` = the proposal as stated is wrong or incoherent; do not implement it in that form.

---

## Headline findings

1. **The "next-free" ID claim is false.** The module doc (§registry, tracker header) claims the
   highest IDs already allocated were T-26/S-11/C-09/P-06/E-07/X-08 and that it therefore
   starts at T-27/S-12/C-10/E-08/X-09. Against the combined snapshot in
   `ADDENDUM_PER_FILE.md:13-65`, **8 of the 10 new IDs collide** with `include-core.md`:
   T-27 (`ValidatedHead` vs `Variable`), T-28 (`AttributeSet` vs `QueryResult<T>`),
   T-29 (`ConstantKind` vs factory-only `Pattern`), T-30 (`ValidatedIndex` vs unified
   `Callback`), S-12 (projection contract vs `Assumptions`-honesty), S-13 (`ApiSurfaceMarker`
   vs umbrella completeness), E-08 (`FailureMatrix` validation vs trap-vs-`InvalidArgument`),
   X-09 (name-totality test vs header-contract tests). Only **T-31** and **C-10** are unique.
   Parallel minting produced T-33 as well, so "start above all previously allocated IDs" is
   untenable. **No new ID in this module may be implemented until renumbered in a single
   global registry** (per `ADDENDUM_PER_FILE.md:23`). This alone forces
   `ACCEPT-WITH-CHANGES` (at minimum renumber) on every proposal that cites a collided ID.
2. **`GateReport` does not exist.** `grep -rn GateReport include/symmath/` returns nothing.
   T-06 (`TYPES_AND_STATES.md:138`) is a *proposal*, not a type. Yet §§5, 11, 13, 15, 16, 17,
   18, 26, 27, 29, 30, 33, 36–41, 46–50 all sketch `GateReport proof` fields as if the type
   existed. The same applies to the proposed `FrontierReport` additions
   (`assumptions_consulted`, `completeness` — `include/symmath/core/failure.hpp:74-83` has
   exactly `expression`/`failure`/`reason`) and to `FailureKind::BudgetExhausted` /
   `NotProven` / `Incomplete` (`include/symmath/core/failure.hpp:38-43` has exactly four
   values: `None`, `NotSupported`, `InvalidArgument`, `ResourceLimit`). Every such proposal
   silently depends on core work (E-01, T-06) that is out of scope here and not yet done.
   Sequencing must be stated, not assumed.
3. **The `NotSupported`-default pattern is real and correctly counted** — but the module doc
   overstates several of its instances (see F-7, F-8) and §36/§39 propose fixes that would
   break the deliberate discipline of those headers (see §36, §39 verdicts).
4. **Line citations are mostly right, with ~10 material errors** (F-1–F-6 below). The
   tracker repeats several of them, so the tracker cannot be used as independent confirmation.

---

## Per-proposal verdicts (51 sections)

| § | File / proposal | Verdict | Basis (evidence) |
|---|---|---|---|
| 1 | `algebra/complex.hpp` — S-12, E-02, T-28 | ACCEPT-WITH-CHANGES | Claims verified (`complex.hpp:22-25` compatibility doc; `:39-44` `nullopt` vs report). Fix: S-12/T-28 IDs collide; `FrontierReport.assumptions_consulted` is a core change — state sequencing. |
| 2 | `algebra/expand.hpp` — E-01, T-05, S-12 | ACCEPT-WITH-CHANGES | Budget→structural descent with `failure == None` verified (`expand.hpp:9-14`); `piecewise_expand` has no `_report` sibling (verified, `:86`). Fix: `ExpansionCompleteness`/`Incomplete` presupposes E-01; no impact analysis for callers that learned descent-under-`None`. |
| 3 | `algebra/factor.hpp` — E-05, T-04, E-01 | ACCEPT-WITH-CHANGES | `FactorListReport.failure = NotSupported` default verified (`factor.hpp:60`); `FactorEntry` aggregate verified (`:40-43`). Fix: §3 says "E-01 (new vocabulary)" — E-01 is a baseline catalogue ID, not new; `factor_report` partial-publication claim is header-unproven (only doc text at `:108-116`). |
| 4 | `algebra/groebner.hpp` — T-04, T-05, P-01, E-01 | NEEDS-TEST-FIRST | `InternalError` defaults verified for `GroebnerResult`/`GroebnerReductionResult`/`GroebnerExpressionResult` (status lines in header); `GroebnerVerification` has 11 verdicts (`groebner.hpp:335-347`), `valid()` collapses them (`:355-362`). But line citations are off (F-2), `GroebnerDomain` primality claim is header-doc only (`:44-45`, `:55-58`), and the sketch's `GroebnerResult` default-`Ok` note contradicts itself — implement the `Undecided` append-only value only after pinning `GroebnerStatus` goldens. |
| 5 | `algebra/parity.hpp` — P-03, T-06, T-10 | ACCEPT-WITH-CHANGES | `verified` bool, `failure = None` with `kind = Unknown` verified (`parity.hpp:41-45`); `parity_assumption` `nullopt` conflation verified (`:52-53` doc). Fix: duplicates `algebra.md` P-05 `ParityProof` (§9) — merge (U-1); `GateReport` does not exist. |
| 6 | `algebra/polynomial.hpp` — T-28, E-05 | ACCEPT-WITH-CHANGES | Four absence encodings verified; `SquareFreeResult.resolved()` requires non-empty `parts` (`polynomial.hpp:207-216`). Fix: T-28 ID collides; `DegreeResult` cited at `:193-198` is actually at `:102-107` (F-1); header comment at `:8` still says coefficient absence is "Expression nulo" while the code returns `std::optional<Expression>` (`:77-88`) — the module doc quotes the code correctly but does not flag the stale header comment. |
| 7 | `algebra/rational.hpp` — T-04, E-01, T-12 | ACCEPT-WITH-CHANGES | `GuardedExpression` aggregate verified (`rational.hpp:57-60`); `cancel_with_domain` default-on-null verified (`:68-71` doc); caps `\|k\| ≤ 64` etc. verified (`:128-131`). Fix: "validate every `Nonzero` premise is a denominator term" is an implementation claim, not header evidence; `BudgetExhausted` presupposes E-01. |
| 8 | `algebra/simplify.hpp` — T-30, E-01, T-05 | NEEDS-TEST-FIRST | Two callback models verified (`simplify.hpp:53-60` `RewriteFunctor` vs `:66-70` `ExprFunction`); `SimplifyOptions` fallback rule is comment-only (`:103-107`). But whether `default_rewrite_functors(scope)` is honoured when both `scope` and `transformations` are set is a runtime question — the module doc presents it as settled. T-30 ID collides. |
| 9 | `algebra/structural.hpp` — T-28, E-08, S-12 | ACCEPT-WITH-CHANGES | `part()` returns `Result<Expression>` while `numerator`/`denominator` return null `Expression` (`structural.hpp:29-49`); `Replacement` defaults both fields to null (`:62-65`); `n_evaluate` compatibility doc verified (`:145-148`). Fix: E-08/T-28 IDs collide; "stop trapping on malformed input" is header-unproven (no trap call is visible in the header — only the top comment `:4-6`). |
| 10 | `algebra/trigonometric.hpp` — S-12, E-01 | ACCEPT-WITH-CHANGES | `allow_conditional` doc verified (`trigonometric.hpp:78-83`) — but the module doc misstates it as "both branches do the same guards": `true` delegates to `power_tree` with empty `Assumptions`, `false` returns identity (F-3). Fix the description; S-12 ID collides. |
| 11 | `calculus/continuity.hpp` — T-31, T-06 | ACCEPT-WITH-CHANGES | `classify_from_sides` takes raw `Expression`s (`continuity.hpp:28-31`); `ContinuityReport` has three failure channels (`:43-53`). T-31 is the only unique new ID — but the proposal (change the pure function to `LimitResult` inputs) duplicates `calculus.md` §3's `classify_from_sides` work; merge (U-3). |
| 12 | `calculus/differentiate.hpp` — T-31, E-08, E-02 | ACCEPT-WITH-CHANGES | `const char** reason` out-param verified (`differentiate.hpp:83-87`); `DerivativeVectorResult` prefix/`blocked_at` verified (`:107-130`); `derivative_orders` numerator-taking verified (`:186-190` doc); `total_order` trap doc verified (`:213-225`). Fix: E-08 ID collides; header comment `:13` ("negative order lança `std::domain_error`") is stale relative to the `Result` overload (`:92-96`) — module doc flags this correctly. |
| 13 | `calculus/integrate.hpp` — T-06, T-27 | ACCEPT-WITH-CHANGES | `resolved()` is `!value.is_null()` (`integrate.hpp:190`); `principal_value` three-outcome doc verified (`:122-130`). Fix: T-27 ID collides; concern (d) is wrong — the header *does* state `IntegrationResult` remains an aggregate (`:201-214` comment), so the "no guidance" claim is false. `DuplicateRangeVariable` already exists (`:165-170`), which undercuts the §14 novelty claim (U-4). |
| 14 | `calculus/limit.hpp` — S-12, T-31, T-27 | ACCEPT-WITH-CHANGES | `assumptions` not consulted verified (`limit.hpp:110-115`); `resolved()` value-only verified (`:83`); `LimitVectorResult` second prefix copy verified (`:148-161`). Fix: S-12/T-27 collide; duplicate-variable validation is already modelled in `integrate.hpp` (`DuplicateRangeVariable`) — cite it instead of inventing `LimitRefusal::DuplicateVariable` (U-4). |
| 15 | `calculus/rational_shape.hpp` — T-06, E-05, E-01 | ACCEPT-WITH-CHANGES | `resolved()` checks only `verdict == Analyzed` (`rational_shape.hpp:124-126`); default verdict `NotARationalRatio` verified (`:110`). Duplicates `calculus.md` §19-ish `RationalShapeReport` `GateReport` proposal — merge (U-5). |
| 16 | `calculus/series.hpp` — E-05, T-06, E-01, T-27 | NEEDS-TEST-FIRST | `SeriesSumOutcome`/`RadiusOfConvergenceResult` `NotSupported` defaults verified (`series.hpp:136, 190`); `ConvergedConditional + NotSupported` mapping verified (`:160-170`). But concern (a) overstates: `SeriesData` *does* distinguish order-0 legitimacy via `failure == None` (`:30-35` comment), so "indistinguishable from a refusal" is not established from the header. T-27 collides. |
| 17 | `calculus/sum_product.hpp` — T-05, T-06, E-05 | ACCEPT-WITH-CHANGES | `SumOutcome`/`ProductOutcome`/`ConvergenceOutcome` defaults verified (`sum_product.hpp:160, 200, 230`); `value` three-meanings verified (`:155-168`); `proven()` checks only verdict + failure (`:237`). Fix: `ConvergenceOutcome.conditions` already travels with the verdict (`:234`) — the "no proof that the test applies" claim is overstated; the real gap is gate *premises*, not conditions. |
| 18 | `calculus/vector_ops.hpp` — T-31, E-08, T-06 | ACCEPT-WITH-CHANGES | Four hand-copied prefix/`blocked_at` shapes verified (`vector_ops.hpp:56-84, 96-118, 148-168, 190-205`); `complete()` definitions differ (`JacobianResult` checks `blocked_row`, `VectorFieldOutcome` checks `!value.empty()`); `CriticalPointReport.reason` permanently `nullptr` verified (`:236-247`). Fix: E-08 collides; duplicates `calculus.md` §23 `vector_ops` work — merge (U-3). |
| 19 | `engine/composition.hpp` — T-30, T-12, E-03 | ACCEPT-WITH-CHANGES | Four `std::function` aliases verified (`composition.hpp:31-39`); `CompositionOutcome::failed() = !converged \|\| is_failure(failure)` verified (`:160-175`); `nest_while` "no own cap beyond the default budget" verified (`:90-100`). Fix: T-30 collides; `try_*` bool + out-param faces verified (`:200-260`), but the claim that they should become `CompositionOutcome` ignores that `*_report` faces already reuse `CompositionOutcome` (`:301-303`). Duplicates `engine.md` §§1, 4 — merge (U-6). |
| 20 | `engine/definitions.hpp` — T-04, T-12, T-30 | NEEDS-TEST-FIRST | `RewriteOptions` literals `32`/`1024` verified (`definitions.hpp:146-157`); `RewriteOutcome` D14 echo verified (`:160-170`). **Factually wrong:** `EvaluationStrategy` *does* have a name function — `evaluation_strategy_name` at `definitions.hpp:38` (F-4), so the C-10 concern is false. `with_rule` null-builder claim is header-unproven: `RewriteRule.right` is a `std::function` (`patterns.hpp:336`), `with_rule` is declared at `definitions.hpp:110` with no visible validation. |
| 21 | `engine/limits.hpp` — T-12, S-12 | ACCEPT-WITH-CHANGES | `default_limits()`/`set_default_limits()` global verified (`limits.hpp:83-90`); `0` = "no budget" for time and memory verified (`:31-46`). Fix: the claim "no other header's `ResourceLimits` default refers to this global" is header-unproven (needs `src/` grep); `LimitExceeded` has no `FailureKind` mapping in the header — correct, but the module doc does not note `limit_exceeded_name` already exists (`:72-80`). Duplicates `engine.md` §3 (S-10) — merge (U-6). |
| 22 | `engine/patterns.hpp` — T-29, T-28, T-30 | NEEDS-TEST-FIRST | `Pattern` is a public aggregate (`patterns.hpp:63-79`); `pattern_equal` ignores predicates while `pattern_equality` is tri-state (`:201-227`); `replace_all` returns bare `Expression` (`:340-345`). But the field count is **10, not 11** (F-5), the `RewriteRule` citation `:60-77` is wrong (actual `:334-341`), and `MatchResult::bind` duplicate-detection is header-unproven (`bind` is private, `:288-293`). T-29/T-28/T-30 all collide. |
| 23 | `engine/rules.hpp` — T-30, T-12, T-05 | ACCEPT-WITH-CHANGES | `RuleFunction` `std::function` verified (`rules.hpp:56`); `TransformOptions` literals verified (`:158-166`); `failed()` checks only `failure` while `converged()` checks both (`:203-208`). Duplicates `engine.md` §§1, 2, 5 — merge (U-6). T-30 collides. |
| 24 | `engine/status.hpp` — S-13, C-10 | NEEDS-TEST-FIRST | Enum is hand-maintained (verified, `:10-137`); `operation_is_stub()` doc gives no provenance (`:145-148`). But `operation_name()`'s out-of-range return is **header-unproven** — the header only declares it (`:140`); the `"?"` claim needs `src/engine/status.cpp`. The proposed `static_assert(declared_operations().size() == kOperationCount)` is **impossible** — `declared_operations()` is a runtime function (F-6). S-13 collides. |
| 25 | `engine/traversal.hpp` — T-04, C-10 | ACCEPT | `LevelSpec{-1, include_self}` sentinel verified (`traversal.hpp:13-17`); `level_spec_equal` exists because there is no `operator==` (`:36-45`); `at_depth` sets `include_self = (depth == 0)` (`:33-35`). Small, factual, low-risk. |
| 26 | `inequalities/analysis.hpp` — P-03, T-06 | ACCEPT-WITH-CHANGES | `RelationWitness` `exact` bool + doubles verified (`analysis.hpp:70-78`); `sign_of` returns bare `Sign` (`:42-45`). Duplicates `inequalities.md` §1 `SignVerdict` (T-24) and `algebra.md` P-05 pattern — merge (U-7). |
| 27 | `inequalities/inequality.hpp` — T-04, C-10 | ACCEPT-WITH-CHANGES | `relation_reverse`/`relation_negate` return `Equal` out-of-enum (verified docs `:69-76`); `make_constraint` does not validate (verified `:113-115`). Duplicates `inequalities.md` §2 validated-constraint proposal (T-25) — merge (U-7). |
| 28 | `inequalities/inequality_solve.hpp` — T-05, E-02, E-01 | ACCEPT-WITH-CHANGES | `resolved()` is `failure == None` only (`inequality_solve.hpp:40-53`); `==`/`!=` refusal kind is unstated (header says only "reason nomeado", `:61`). Correct as written; `GateReport` prerequisite applies. |
| 29 | `inequalities/transformations.hpp` — P-03, T-06, E-02 | ACCEPT-WITH-CHANGES | `RuleOutcome` carries three `const char*` literals and echoes input on failure (verified `:16-35`); `combine_multiplicative` refusal is `"sign_premise_missing"` (verified `:91-95`). Duplicates `inequalities.md` §3 `SignPremise` (P-06) — merge (U-7). |
| 30 | `linalg/eigen.hpp` — E-05, T-06, P-01 | ACCEPT-WITH-CHANGES | `EigenResult.failure = NotSupported` verified (`eigen.hpp:31`); `eigenspace_basis` empty = "absence" verified (`:21-25`). Duplicates `linalg.md` §1 `EigenResult` work — merge (U-8). |
| 31 | `linalg/linear_programming.hpp` — T-04, E-05 | ACCEPT-WITH-CHANGES | `LpResult.failure = NotSupported` verified (`linear_programming.hpp:55`); `LinearProgram` arity invariants are comment-only (`:40-50`). Duplicates `linalg.md` §3 `SimplexTableau` (T-24) — merge (U-8). |
| 32 | `linalg/matrix.hpp` — T-28, T-04 | ACCEPT-WITH-CHANGES | `at()` returns `Result<Expression>`, `try_at()` returns `optional` conflating out-of-range with null entry (verified `:97-105`); `try_matrix` bare `optional` vs `try_matrix_report` (verified `:152-176`); `diagonal()` is a non-`Result` factory (verified `:73`). T-28 collides. |
| 33 | `linalg/solve.hpp` — E-05, T-06, S-12 | ACCEPT-WITH-CHANGES | Six `NotSupported` defaults verified (`solve.hpp:58, 78, 90, 101, 158, 175` — `grep -c` = 6, matching the module doc); `LinalgOptions` consumption contract is unstated (verified `:37-40`). Duplicates `linalg.md` §§4–6 (S-11) — merge (U-8). |
| 34 | `linalg/vector_geometry.hpp` — E-02, S-12 | ACCEPT | `angle_cos` takes no options while `project_onto` uses `LinalgOptions`/`ZeroTest` (verified `vector_geometry.hpp:65-86`); `AngleCosResult`/`ProjectionResult` use bare `const char* reason` (verified `:54-76`). Sound; E-02/S-12 collision is an ID issue, not a content issue. |
| 35 | `numeric/integrate.hpp` — E-05, E-04 | ACCEPT-WITH-CHANGES | `NIntegrationResult.failure = NotSupported` verified (`integrate.hpp:33`); `n_integrate_contour` documented as always returning an empty `ComplexApproximation` (verified `:77-82`). Duplicates `numeric.md` §1 — merge (U-9). |
| 36 | `numeric/ode_advanced.hpp` — T-05, E-05, T-06 | REJECT | **As stated.** The module doc itself admits the four `NotSupported` defaults are *correct* for a declared-but-unimplemented header (`ode_advanced.hpp:99, 151, 180, 204` — verified), yet proposes changing them to `Undecided` + `failure = None`. That would make unimplemented faces look decided and break the `ode_advanced_available()` registry discipline the header deliberately maintains. The `GateReport`/completeness-gate part is sound; the default-change part is not. Split and re-submit the gate part only. |
| 37 | `numeric/ode.hpp` — E-05, T-04, T-06 | ACCEPT-WITH-CHANGES | `OdeSolution.failure = NotSupported` verified (`ode.hpp:95`); `error_witness = 0.0` means "not measured" (verified `:102-106`); `Interpolant` aggregate with silent linear fallback doc verified (`:79-88`). Duplicates `numeric.md` §5 — merge (U-9). |
| 38 | `numeric/optimize.hpp` — E-05, T-06, E-02 | ACCEPT-WITH-CHANGES | `OptimizationResult.failure = NotSupported` and `scope = Local` default verified (`optimize.hpp:29-31`); constraint refusal kind unstated (verified `:57-92`). Duplicates `numeric.md` §4 — merge (U-9). |
| 39 | `numeric/result.hpp` — E-05, T-06 | REJECT | **As stated.** The sketch replaces `failure = None` with "a dedicated Undecided default … (a status value, not a `FailureKind`)" — but `NumericalResult` already has `status = NotConverged` (`result.hpp:60-71`), and `converged()` requires `value && status == Converged && failure == None` (`:71`). The proposed "not yet decided" state has no carrier and the sketch does not define one. The factual premise is also overstated: the default is falsy under `converged()`, so "reads as no failure" applies only to a caller reading `failure` alone. Redesign: keep E-05's direction, define the carrier explicitly (e.g. append-only `NumericStatus::Undecided`) and pin `result_from_n_sum`'s bool-to-warning conversion separately. |
| 40 | `numeric/roots.hpp` — T-06, T-04, E-05 | ACCEPT-WITH-CHANGES | `RootsResult.complete` bool verified (`roots.hpp:35`); both defaults `NotSupported` verified (`:37, 69`); `StartPoint` aggregate verified (`:59-63`). Duplicates `numeric.md` §6 — merge (U-9). |
| 41 | `numeric/sum.hpp` — T-06, E-05, E-01 | ACCEPT-WITH-CHANGES | `convergence_verified` bool verified (`sum.hpp:35-40`); `verify_convergence` request flag verified (`:25-30`). Duplicates `numeric.md` §8 — merge (U-9). |
| 42 | `numeric/transcendent.hpp` — T-04, T-05 | NEEDS-TEST-FIRST | `TranscendentDigits`/`NumvEvaluated` are public aggregates and `is_complex` + `machine(0)` marker convention is verified (`transcendent.hpp:38-64, 118-155`); `numv_eval` raw `const std::vector<Replacement>*` verified (`:152-159`). But field counts are wrong: `TranscendentDigits` has **14 fields, not 12** (F-8), and the proposed `std::variant<RealValue, ComplexValue>` needs `src/` evidence that the `machine(0)` marker is never load-bearing. |
| 43 | `numeric/value.hpp` — T-04, T-12 | ACCEPT-WITH-CHANGES | `Approximation` is a public aggregate; `trustworthy()` checks only `bound != Unknown` (verified `value.hpp:78-92`); `NumericLimits.max_recursion = 256` aligned by hand with `ResourceLimits` (verified `:111-126`). The module doc's concern (a) reasoning is muddled (it self-corrects mid-sentence about `exact()`), but the conclusion stands. |
| 44 | `solver/algebraic.hpp` — T-04, T-28, E-05 | ACCEPT-WITH-CHANGES | Public default constructor verified (`algebraic.hpp:48`); `equals()` requires same polynomial *and* same isolation witness (verified doc `:72-76`); `AlgebraicFromExpression.refusal` defaults to `NaoRadicalPuro` (verified `:105`). Fix: `AlgebraicComparisonStatus` gains no `InvalidInput` in the sketch — it already has only `Decided`/`BudgetExhausted` (`:116`), so the "witness-less input" refusal needs a new append-only value, stated explicitly. T-28 collides. |
| 45 | `solver/numeric.hpp` — T-04, E-05 | ACCEPT-WITH-CHANGES | `BoundedValue` carries `midpoint`/`lower`/`upper` with no ordering invariant (verified `numeric.hpp:28-38`); `failure` defaults to `NotSupported` (`:36`); `approximation_of` degrades to `Unknown` bound (verified `:95-101`). Duplicates `solver.md` §1 — merge (U-10). |
| 46 | `solver/ode_exact.hpp` — T-06, P-01, P-02, T-04 | ACCEPT-WITH-CHANGES | `ResourceLimit` defined as "não provei dentro do orçamento" verified (`ode_exact.hpp:12`); `residual_verified` bool verified (`:163-176`); `OdeSpec` is a public aggregate with per-class ignored fields (verified `:66-98`). Fix: field count is **15, not 14** (F-8); `SymbolicIvResult` `determined`/`inconsistent`/`failure` three-channel claim is correct but the sketch's `GateReport` presupposes T-06. Duplicates `solver.md` §§2–3 — merge (U-10). |
| 47 | `solver/ode_families.hpp` — T-06, P-01, T-04 | ACCEPT-WITH-CHANGES | `OdeFamily` and `OdeClass` are two enums for one classification with `ode_family_of_class` translation (verified `ode_families.hpp:44-58, 112-118`); `ode_support_status` derives `Solved` from the §46 bool (verified doc). Fix: `OdeFamily` has **16 values, not 17** (F-8). Duplicates `solver.md` §§4–5 — merge (U-10). |
| 48 | `solver/recurrence.hpp` — T-06, P-02, E-02, T-04 | ACCEPT-WITH-CHANGES | `rule_verified` bool with `terms_checked` scope verified (`recurrence.hpp:71-85`); `initial_values` size invariant is solve-time only (verified `:45-52`). Duplicates `solver.md` §8 — merge (U-10). |
| 49 | `solver/root_isolation.hpp` — T-06, T-04, E-01 | ACCEPT-WITH-CHANGES | `ok()` checks only `refusal` (verified `root_isolation.hpp:84`); `point_exact` duplicates `interval.lo == hi` (verified `:63-66`); `RootIsolationOptions` caps are unvalidated (verified `:40-47`). Duplicates `solver.md` §11 — merge (U-10). |
| 50 | `solver/solve.hpp` — T-05, T-06, P-02 | ACCEPT-WITH-CHANGES | `SolutionSet::empty()` does not distinguish proven absence (verified `solver/solve.hpp:165-195`); `ReductionResult::resolved()` is `!statement.is_null()` (verified `:110-121`); `solve_values`/`find_instance` carry provenance via `SolveProvenance&` out-param (verified `:230-265`). Duplicates `solver.md` §14 — merge (U-10). |
| 51 | `symmath.hpp` — S-13, X-09 | ACCEPT | Umbrella omits **14** of the 51 in-scope files (verified by enumerating `symmath.hpp`: `parity`, `continuity`, `rational_shape`, `vector_ops`, all 4 `inequalities/*`, `vector_geometry`, `numeric/result`, `algebraic`, `ode_exact`, `recurrence`, `root_isolation`); append-only additions after `engine/status.hpp` verified (`:69-83`). S-13/X-09 IDs collide with `include-core` — renumber, content is sound. |

**Verdict counts (51 sections): ACCEPT 2 (§§25, 51) · ACCEPT-WITH-CHANGES 40 · NEEDS-TEST-FIRST 7 (§§4, 8, 16, 20, 22, 24, 42) · REJECT 2 (§§36, 39).**

**New-ID verdicts (separate from section counts):** T-27, T-28, T-29, T-30, S-12, S-13,
E-08, X-09 — `ACCEPT-WITH-CHANGES` (content largely sound; **renumber before any use** — each
already means something different in `include-core.md`). T-31, C-10 — `ACCEPT-WITH-CHANGES`
(unique IDs, but T-31's applications duplicate `calculus.md` work and C-10's `*_name()`
out-of-range claims are header-unproven; see U-3/U-11).

---

## Problems found

### Factually wrong

- **F-1 — Line-number errors (material).** `polynomial.hpp` `DegreeResult` cited at
  `:193-198`, actual `:102-107`. `groebner.hpp` `GroebnerDomain` cited at `:53-56`, actual
  `:46-49`; `GroebnerLimits` cited at `:68-80`, actual `:62-73`; third result struct cited at
  `:133-143`, actual `GroebnerExpressionResult` at `:293-301`. `patterns.hpp` `RewriteRule`
  cited at `:60-77`, actual `:334-341`. `polynomial.hpp` `SquareFreeResult` cited at
  `:207-216` is right, but the `DegreeResult` error makes the tracker's row 6 internally
  inconsistent. The tracker repeats these errors, so it is not independent confirmation.
- **F-2 — §20 `EvaluationStrategy` name function does not exist — false.** `evaluation_strategy_name`
  is declared at `definitions.hpp:38`. The C-10 concern built on it is void; the real C-10
  issue in this file is that `RewriteOutcome`/`RewriteOptions` have no completeness check
  against `ResourceLimits`, not missing name functions.
- **F-3 — §10 "both branches do the same guards" — false.** `power_expand(..., true)` delegates
  to `power_tree` with empty `Assumptions`; `false` returns the input intact
  (`trigonometric.hpp:78-83`). What is true is only that `allow_conditional` enables no
  *conditional* expansion.
- **F-4 — §13 concern (d) — false.** The header explicitly states `IntegrationResult` remains
  an aggregate despite out-of-line special members (`integrate.hpp:201-214`).
- **F-5 — §22 field count — false.** `Pattern` has 10 fields, not 11 (`patterns.hpp:63-79`).
- **F-6 — §24 `static_assert(declared_operations().size() == kOperationCount)` — impossible.**
  `declared_operations()` is a runtime function; a compile-time assertion on its size cannot
  be written as sketched. The contract test must be runtime, or the count must be a
  compile-time enumeration of the enum itself.
- **F-7 — §16 concern (a) overstates.** `SeriesData` order-0 legitimacy is distinguished from
  refusal by `failure == None` (`series.hpp:30-35`); the header even documents it. The real
  gap is that `resolved()` conflates "expression present" with "series decided", not that
  order-0 is indistinguishable.
- **F-8 — Counts wrong.** `TranscendentDigits` has 14 fields, not 12 (`transcendent.hpp:40-56`);
  `OdeSpec` has 15 fields, not 14 (`ode_exact.hpp:66-98`); `OdeFamily` has 16 values, not 17
  (`ode_families.hpp:44-58`). `Operation` is described as "~80 values"; a grep of the enum
  body gives ~85 entries — close enough to be an approximation, but the §24 proposal's
  completeness check must use the exact count.
- **F-9 — Registry claim "E-01 (new vocabulary)" in §3 / tracker row 3.** E-01 is a baseline
  catalogue ID (`ERROR_TAXONOMY.md:51`), not new vocabulary minted here. The module doc's
  registry correctly lists E-01 as reused; §3's parenthetical contradicts it.
- **F-10 — §9 "numerator/denominator stop trapping on malformed input" — unproven from the
  header.** The header only *says* invalid coordinates follow the `reject()` policy in its
  top comment (`structural.hpp:4-6`); no trap call is visible in the declarations. The claim
  that `numerator`/`denominator` actually trap must be verified in `src/algebra/structural.cpp`
  before E-08 is scoped.

### Unproven / unvalidated assertions

- **U-evidence-1 — `GateReport` / `FrontierReport` field additions / `FailureKind` extensions**
  presuppose core work (T-06, E-01) that does not exist in `include/` (see Headline 2).
  Every `GateReport proof` sketch is a *dependency*, not a local change. The module doc
  never states this sequencing.
- **U-evidence-2 — `*_name()` out-of-range behaviour.** `operation_name` (§24), `sign_name`
  (§26), `groebner_status_name` (§4), `pattern_kind_name` (§22) and ~30 other name functions
  are only *declared* in the headers. Whether they return `"?"`, `"unknown"`, or fall through
  to a real value (the C-10 premise) can only be settled in `src/`. C-10 is therefore
  `NEEDS-TEST-FIRST` as a whole.
- **U-evidence-3 — `with_rule` null-builder (§20) and `MatchResult::bind` duplicate
  detection (§22)** are private/runtime behaviours; the headers show declarations only.
- **U-evidence-4 — "No other header's `ResourceLimits` default refers to `default_limits()`"
  (§21)** needs a `src/` grep; it is asserted as fact.
- **U-evidence-5 — §7 "validate every `Nonzero` premise is a denominator term"** and
  §3 "`factor_report` publishes a partial factorisation" are implementation claims with no
  header evidence either way.
- **U-evidence-6 — §5 `parity_assumption` "returns `nullopt` for concrete subject *and* for
  parity not proven"** — the header doc says exactly that (`parity.hpp:52-53`), but whether
  the implementation distinguishes them internally is unproven; the proposal is sound
  regardless, so this is a note, not a verdict driver.

### Duplicated (same header, same defect, proposed twice)

See Unification candidates below — this module re-proposes, header by header, work already
proposed in the `src/`-side module docs (`calculus.md`, `engine.md`, `inequalities.md`,
`linalg.md`, `numeric.md`, `solver.md`, `algebra.md`). The header doc and the implementation
doc are the two halves of one change; they must be merged, not implemented in parallel.

### Conflicting

- **C-1 — §36 vs the header's own discipline.** Changing the four `NotSupported` defaults
  contradicts `ode_advanced.hpp`'s declared-absence contract (Headline 3). REJECT.
- **C-2 — §39 vs `result.hpp`'s own `converged()`.** The "Undecided status" sketch has no
  carrier given `status`/`failure` already exist. REJECT as stated.
- **C-3 — §4 sketch self-contradiction.** The `AFTER` sketch first shows
  `GroebnerStatus status = GroebnerStatus::Ok` then notes "do NOT default status to Ok" —
  the sketch as printed is incoherent; only the `Undecided` append-only reading is usable.
- **C-4 — §2 vs `expand.hpp`'s own B4 criterion.** The header argues structural descent is a
  legitimate class-L identity (`expand.hpp:9-14`); the proposal wants `None` replaced by a
  completeness flag. Both can be true (identity *and* truncation), but the module doc does
  not reconcile them — it treats `None` as the bug rather than the missing completeness
  channel.
- **C-5 — §14 vs §13.** §14 proposes inventing `LimitRefusal::DuplicateVariable` while
  `integrate.hpp` already has `IntegrationRefusal::DuplicateRangeVariable` (`:165-170`).
  Two names for one concept.
- **C-6 — §1/§2/§7 `FrontierReport` extensions vs core scope.** The module doc says `core/`
  is "analysed separately" but proposes changing `FrontierReport` (core) in §§1, 2, 7, 51
  without cross-referencing `include-core.md`'s `FrontierReport` handling. The unifier must
  decide whether these are one core change or three.

---

## Unification candidates (for the unifier)

| # | Merge these | Rationale |
|---|---|---|
| U-1 | `include-others` §5 `ProvenParity` ↔ `algebra.md` §9 **P-05 `ParityProof`** | Same header (`algebra/parity.hpp`), same `verified` bool, same `GateReport` fix. One definition; the header doc supplies the `parity_assumption` branding, the `src/` doc supplies the gate names (`CrossProductEven`/`Odd`). |
| U-2 | Renumber all 8 collided new IDs (T-27, T-28, T-29, T-30, S-12, S-13, E-08, X-09) | Each collides with `include-core.md`. Allocate fresh numbers (T-32 is the only gap in `ADDENDUM_PER_FILE.md:42`; T-33 is already taken by `include-core`) and cite as `ID (module)` everywhere. |
| U-3 | `include-others` §§11, 12, 14, 18 (T-31 `ComponentwiseResult`) ↔ `calculus.md` §§3, 4, 11, 23 | Same headers (`continuity`, `differentiate`, `limit`, `vector_ops`), same prefix/`blocked_at` shape, same `complete()` disagreement. One `ComponentwiseResult<T>`; the `src/` doc already proposes `classify_component_block` deletion and `GateReport`-backed blocks. |
| U-4 | `include-others` §14 duplicate-variable refusal ↔ `integrate.hpp` `DuplicateRangeVariable` | One refusal name for duplicated range/binding variables across `integrate` and `limit_*`. |
| U-5 | `include-others` §15 (`RationalShapeReport` gates) ↔ `calculus.md` `RationalShapeReport` `GateReport` proposal | Same header, same `resolved()` defect. |
| U-6 | `include-others` §§19–25 (T-30 callback, T-12 budgets, `LevelSpec`, `default_limits`) ↔ `engine.md` §§1–4 (S-09/S-10, `CompositionOutcome`, `LevelSpec`, `default_limits` global) | Same engine headers; `engine.md` §3 already proposes making `default_limits()` a passed value (S-10) and §4 proposes the `LevelSpec` work. One budget/callback unification, not two. |
| U-7 | `include-others` §§26–29 (sign/parity proof, constraint validation, `SignPremise`) ↔ `inequalities.md` §§1–3 (T-24 `SignVerdict`, T-25 validated constraint, P-06 `SignPremise`) | Same four headers, same three defects. |
| U-8 | `include-others` §§30–34 ↔ `linalg.md` §§1, 3, 4–6 (T-24 `SimplexTableau`, S-11 `LinalgOptions` honesty) | Same headers; `linalg.md` already proposes the `LinalgOptions` consumption contract and `NotSupported`-default migration. |
| U-9 | `include-others` §§35–43 ↔ `numeric.md` §§1, 4–6, 8 (E-07 stop causes, P-06 `NumericConvergenceProof`, T-24 `TrackedValue`) | Same headers; `numeric.md` proposes the `Halt`→`(NumericStatus, FailureKind)` mapping and the shared convergence proof that §§36–41 need. |
| U-10 | `include-others` §§44–50 ↔ `solver.md` §§1–3, 8, 11, 14 | Same headers; `solver.md` already proposes the `OdeBasis`/residual-proof and `SolveProvenance` work. |
| U-11 | C-10 (this module, unique) ↔ `include-core.md` X-09 name-totality test | Same `*_name()` totality goal; `include-core`'s X-09 already enumerates every `*_name()`. One test, one agreed out-of-range literal, applied to both halves. |
| U-12 | `include-others` §32/§6 T-28 `QueryResult<T>` ↔ `include-core` T-28 `AttributeSet` | Not a merge — a **renumber** (U-2). The two proposals are unrelated; only the number collides. Flag explicitly so the unifier does not "merge" them by accident. |

---

## Generic concerns / missing analysis

- **No file lacks a section** — all 51 headers have a section and a tracker row, and every
  row names a code-grounded concern. That part of the module doc is honest.
- **Generic (not file-specific) concerns flagged:** §21(b) "`0` means no budget for both time
  and memory" is a generic sentinel complaint repeated from §4/§25 — true, but the §21
  proposal (optional caps everywhere) is the same proposal as §4's and §23's; it should be
  one budget proposal (U-6), not three. §24(c) "no `OperationFamily` type" is a presentation
  nicety with no evidence of a caller needing family queries — weakest concern in the doc.
  §43(d) `record_trace` side-effect flag is a design smell but the module doc gives no
  evidence it is actually misused; downgrade to an open question.
- **Missing impact/alternatives analysis:** §§1, 2, 7, 51 propose changing core types
  (`FrontierReport`, `FailureKind`) with no statement of the core module's position or of
  golden/test impact. §4's `GroebnerStatus` append-only discipline is stated, but no
  proposal states the cost of migrating `GroebnerResult` consumers. §19's callback
  representation change has no measured allocation evidence in the header doc (it leans on
  `simplify.hpp`'s comment).
- **Over-engineering flags:** §6's `QueryResult<T>` variant (`Absent`/`NotInDomain`/`T` plus
  `FailureKind` plus `reason`) re-encodes three channels that `Result<Expression>` already
  provides in `structural.hpp` — the module doc does not argue why a new type beats reusing
  `Result`. §42's `std::variant<RealValue, ComplexValue>` for `NumvEvaluated` is a large
  change for a header whose `is_complex` marker is documented as intentional; test-first.
  §29's `SignVerdict` + `GateReport` + `InequalityRefusal` triple for `RuleOutcome` should
  be reduced to the `inequalities.md` P-06 `SignPremise` shape (U-7).

---

## Open items

1. Renumber the 8 collided new IDs into a single global registry before any implementation
   (U-2). Do not implement any proposal citing a bare T-27/T-28/T-29/T-30/S-12/S-13/E-08/X-09.
2. Land or schedule the core prerequisites explicitly: T-06 `GateReport` and E-01
   (`BudgetExhausted`/`NotProven`/`Incomplete`) — every `GateReport proof` sketch depends
   on them. State the sequencing in each affected proposal.
3. Verify in `src/` (header-unproven): `with_rule` null-builder behaviour (§20),
   `MatchResult::bind` duplicate handling (§22), `*_name()` out-of-range returns (C-10,
   §24), `default_limits()` consumers (§21), `numerator`/`denominator` trapping (§9).
4. Fix the factual errors F-1–F-8 in the module doc and tracker (line numbers, counts,
   `EvaluationStrategy` name function, `power_expand` branch description, `IntegrationResult`
   aggregate statement, §24 `static_assert` sketch).
5. Split §36 (reject the default change; keep the gate part) and redesign §39 (define the
   "not yet decided" carrier explicitly).
6. Merge the duplicated header/`src/` proposals per U-1, U-3–U-11; do not implement the
   same header twice from two module docs.

*End of review. Only `docs/critical-analysis/reviews/include-others.md` was created; no
production/test code and no existing `docs/architecture/` file was modified.*
