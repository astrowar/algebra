# Critical review — module `numeric` ONLY

**Scope.** `docs/architecture/modules/numeric.md` (1,280 lines) and its
tracker fragment `docs/architecture/trackers/src-numeric.md` (36 lines),
reviewed against the actual source in `src/numeric/` (11 files, 7,600 LOC,
re-derived with `find src/numeric -type f | sort` and `wc -l`). Cross-checked
against `docs/architecture/ADDENDUM_PER_FILE.md`, `TYPES_AND_STATES.md`,
`ERROR_TAXONOMY.md`, `TEST_STRATEGY.md`, and the cited public headers under
`include/symmath/numeric/` / `include/symmath/core/failure.hpp`.

**Method (verbatim from `docs/critical-analysis/PROMPT.md`).** Documentation
only; `git status --short` run first (pre-existing untracked entries
`coverage-asan/`, `docs/critical-analysis/reviews/`,
`tools/mutation/repl_results_*.json` preserved — this review is the only new
file). Evidence per claim with `file:line`, before/after, impacts,
alternatives, no claim without a cited line that was actually read. All 11
`src/numeric/` files were read completely in 200-line chunks with the `read`
tool (not grep alone). Public headers were spot-checked at the cited lines
only — this review does **not** claim a full header audit. The tracker
fragment claims all 11 rows `- [x]` and LOC totalling 7,600; that matches
`wc -l`. No production or test code, and no existing `docs/architecture/`
file, was modified.

**Verdict scale.** `ACCEPT` = evidence correct, sketch implementable as
written, impacts/alternatives adequate, no ID collision. `ACCEPT-WITH-CHANGES`
= core defect real, but sketch/citations/ID/dependency must be fixed before
implementation. `REJECT` = premise false or proposal worse than current code.
`NEEDS-TEST-FIRST` = a load-bearing mapping cannot be decided from reading
alone; pin behaviour with tests before choosing the shape.

## Per-proposal verdicts (13 units: §§1–11 bodies + 2 registry-only IDs)

| # | Proposal (module §) | Verdict | One-line basis |
|---|---|---|---|
| 1 | §1 S-11 `QuadratureAttempt` + E-04/E-07 halt split | **ACCEPT-WITH-CHANGES** | `status_to_halt` default and `InvalidArgument` poles are real (`integrate.cpp:747, 253, 258`); sketch's `merge_halt` first-wins contradicts the existing severity merge, and `QuadratureAttempt` omits `ladder`/`rep_exhausted`/`trace`. |
| 2 | §2 C-07 dispatch tables + single Bernoulli table | **ACCEPT-WITH-CHANGES** | Five Bernoulli copies are real and values check out; sketch is `...` ellipsis, no proof the `static_assert` makes a missing entry a compile error, and indexing convention is unstated. |
| 3 | §3 T-25 `BindingSet` | **ACCEPT-WITH-CHANGES** | First-match `expr_equal` scan is real (`num_detail.cpp:948-952`), but the sketch conflates three substitution mechanisms with different value types and claims duplicate rejection without proving duplicates are reachable. |
| 4 | §4 E-02 typed refusal enum for `ode_advanced` | **ACCEPT-WITH-CHANGES** | String reasons are real and the file is honest; sketch collapses four distinct capacity reasons into one `FaceNotImplemented` and changes a header default that every path already overwrites. |
| 5 | §5 P-06 `NumericConvergenceProof` + stop-cause table for ODE | **ACCEPT-WITH-CHANGES** | Bare-double `error_witness` and combined `InvalidArgument` are real; `prepare_walk` claim is wrong, and `StepFloor → E-07` is unvalidated. |
| 6 | §6 T-24 `TrackedValue`/`ErrorBound` for `optimize` | **ACCEPT-WITH-CHANGES** | Resolution radius published as `Estimated` error is real; the `ErrorBound` sketch contradicts §10's (Rational vs `double` magnitude, different `Origin` sets) and the proof cannot be derived from the `bool` as sketched. |
| 7 | §7 Bridge from proof, not status (`result.cpp`) | **ACCEPT-WITH-CHANGES** | Dropping all but `roots.front()` and inventing `precision_digits = 0` are real; changing `NumericalResult` field types breaks the additive-only rule, the duplicate-warning claim is unproven for internal producers, and no witness yet has a proof to bridge from. |
| 8 | §8 T-04 sparse polynomial + P-06 completeness proof (`roots`) | **ACCEPT-WITH-CHANGES** | Degree-by-`rbegin()` and duplicated Ruffini loops are real; labelling a sparse `std::map` template "T-04" contradicts the baseline dense `Polynomial`, and `EvaluationBudget` is invented. |
| 9 | §9 P-06 `SumProof` with measured gates | **ACCEPT-WITH-CHANGES** | `convergence_verified` stored from `options.verify_convergence` (default `true`) is real; sketch invents `GateResult::proven()`/`present()` and a `cross_check_gate` that production code does not implement. |
| 10 | §10 T-24 `TrackedValue` variant for `numv` | **ACCEPT-WITH-CHANGES** | Dual-track `NumvTrack` and `default:`-is-division are real, but the single-value variant sketch loses the dual exact+approx tracks `numv_combine` propagates, and `Frac` deletion is costed as one line. |
| 11 | §11 E-01/E-05 kind migration + typed refusal for `value` | **ACCEPT-WITH-CHANGES** | Lines are accurate and `digits` is indeed ignored, but `OutsideExactTrajectory → NotProven` vs keeping `Apply`/`Piecewise` as `NotSupported` is an unvalidated split for an exact-only face. |
| 12 | Registry-only **E-07** `SingularityEncountered` | **NEEDS-TEST-FIRST** | Unique bare ID, real defect — but no standalone proposal body (flagged ⚠ partial in `ADDENDUM_PER_FILE.md:850-856`), and `Diverged`/`StepFloor → SingularityEncountered` conflates stagnation and step-floor caps with poles. |
| 13 | Registry-only **X-08** numeric oracle matrix | **NEEDS-TEST-FIRST** | No before/after/impacts/alternatives, no priority/effort, no cell list — flagged ⚠ gap in `ADDENDUM_PER_FILE.md:952-961`. Not an implementable proposal yet. |

**Verdict counts: ACCEPT 0 · ACCEPT-WITH-CHANGES 9 · REJECT 0 ·
NEEDS-TEST-FIRST 2** (13 proposal units).

The defects are mostly real; almost nothing in the module doc is ready to
implement *as written*. The main blockers are ID collisions, two
incompatible definitions of the same new IDs, and sketches that invent
baseline types (`GateResult::proven()`, `EvaluationBudget`, `MethodId`)
instead of using the catalogues.

## Problems found

### A. Factually wrong

**A1 — The "next-free IDs" claim is false, and §2 contradicts it.**
`numeric.md` header claims new IDs "start past the ranges already allocated
by the algebra, internal, engine and other module analyses" and that
`C-07`/`C-08`/`S-09`/`S-10`/`P-05`/`X-07` "are not reused here". In fact,
against the combined snapshot (`ADDENDUM_PER_FILE.md:13, 32-33, 47, 58`):

- `T-24` — 3 meanings: `linalg.md` §3 `SimplexTableau`, `inequalities.md`
  §1 `SignAlgebra`, `numeric.md` §§6, 10 `TrackedValue`.
- `T-25` — 2: `inequalities.md` §2 `InequalityConstraint`,
  `numeric.md` §3 `BindingSet`.
- `P-06` — 2: `inequalities.md` §3 `SignPremise`, `numeric.md` §5.
- `S-11` — 2: `linalg.md` §6 `LinalgOptions` honesty,
  `numeric.md` §1 `QuadratureAttempt`.
- `C-07` — `numeric.md` §2 *does* reuse it (dispatch table), despite the
  header saying it is not reused; `ADDENDUM_PER_FILE.md:52, 700-731` lists
  only algebra/internal/engine, so the numeric application is a fourth use.
- Only `E-07` and `X-08` are unique bare IDs — and both lack a standalone
  body (see A9). Cite every proposal as `ID (module)` until renumbering.

**A2 — Systematic `file:line` drift.** Most ranges are ±3 lines; several
are off by 20–60. Correct lines (all re-checked):

- `integrate.cpp`: caps at `:83` (`EDGE_LEVEL_TOL`), `:86` (`STALL_LIMIT`),
  `:707` (`MAX_ITERATED_DIMS`), not `:76-80`/`:880`; mass guard at
  `:498-519`, not `:515-530` (that range is the `assemble_value` failure
  branch); `mark_failure` is `:160-163` (correct), but the guard it feeds is
  not the cited range.
- `num_detail.cpp`: Si `120` at `:27` not `:24`; Ei `400` at `:46` not
  `:51`; Lambert W `100` at `:112, 145` not `:130, 162`; `exact_power`
  bit cap at `:296` not `:330`; `integer_root` cap at `:318` not `:360`;
  harmonic cap at `:194` not `:190`; `FnDigitization::Status` at `:33-36`,
  not `:26-33`.
- `ode.cpp`: `WalkState` at `:325-347`, not `:330-333`; `append_slope` at
  `:304`, not `:301`; `linear_interpolation` at `:397`, not `:404`;
  `AdamsRun` at `:940-944`, not `:960-970`; `n_ode_solve` defaults at
  `:1075, 1081, 1083`, not `:1076-1090`.
- `roots.cpp`: `proved_complete` assignment at `:878-879`, not `:900-905`;
  `poly_value` at `:226`, not `:222`; `gauss_poly_value` at `:293`, not
  `:306` (that is `gauss_poly_value_rational`).
- `transcendent.cpp`: `NumvTrack` at `:293-310`, not `:260-285`;
  `numv_assemble` at `:518-530`, not `:500-515`; `fn_error_bound` at
  `:1036-1095`, not `:1020-1095`; `numv_fn_2arg_zeta_deriv_error` at
  `:1232`, not `:1290-1315`; `numv_fn_accumulation_floor` at `:1383-1430`,
  not `:1390-1445`.
- `ode.cpp:272` / `optimize.cpp:55` as `Expression()` sentinel examples:
  actual `sample_double(..., Expression(), ...)` calls are `ode.cpp:234`
  and `optimize.cpp:68`.

**A3 — `prepare_walk` does not set all `WalkState` fields unconditionally.**
§5 claims `prepare_walk` (`ode.cpp:419`) sets `tol_abs`/`tol_rel`/`witness`
unconditionally. It sets `step_ceiling` (`:437`); tolerances are set only by
`read_tolerance` (`:784-804`) and `witness` only by `advance_stepper`
(`:773-775`). The method-only-fields point survives, but as written it
misdescribes the code it proposes to change.

**A4 — `rational_of_double` does not "round twice".** `num_detail.cpp:1318-1321`
splits `trunc(value)` (exact) and rounds the fractional part once with
`llround`. The real unflagged risk is `std::pow(10.0, digits)` in double
plus `llround` overflow, not double rounding. The concern should be
re-stated, not deleted.

**A5 — §7's duplicate-warning claim is unproven for internal producers.**
`result_from_n_sum` (`result.cpp:110-118`) adds `ConvergenceNotVerified`
when `!witness.convergence_verified`, then appends `witness.warnings`.
But `estimated_result` (`sum.cpp:209-219`) — the only producer that can be
`Converged` with `verified == false` — pushes only `ExtrapolationUsed`,
never `ConvergenceNotVerified`; `uncalled_sum`/`absent_sum` push it but are
`NotSupported`, not `Converged`. No internal producer yields the duplicate
the §7 proposal is built on. (An external caller could construct such a
witness by hand; the doc does not say so.)

**A6 — §10 conflates the three `numv_combine` switches.** The complex
switch is `:547` (default at `:562`); the exact switch is `:588`
(default `numeric_div` at `:593`, no denominator guard); the real-approx
switch is `:612` with the near-zero guard at `:632`. §10 cites `:588` as
"the real switch" and attributes the guard to it. The defect (any other
`op` char divides) is real in all three; the evidence as cited is wrong.

**A7 — Cross-cutting undercounts and mis-numbers.** There are not "three
exhaustive switches": `fn_double_2arg` (`num_detail.cpp:638`), `fn_error_bound`
(`transcendent.cpp:1036`), `numv_evaluate_fn_2arg` (`:1270`) and the
`numv_leaf`/`numv_evaluate_node` switches (`:750`, `:1527`) are additional
traversals, and `gauss_lit` is not a traversal of the same tree as
`eval_node`/`sample_node` (it has a `Complex` fallback at `:1290-1297`).
`Approximation` is discussed in §§6 and 10, not "§11, §6" (cross-cutting
bullet 4); §11's `n_value` is exact-only and has no double track.

**A8 — Phantom reused IDs.** The header summary lists `T-10`, `C-04`,
`X-02`, `X-04` as reused; none appears in any proposal body. `T-06` and
`X-01` appear only in "See also" lines. A reader cannot tell which reused
IDs were actually applied. `E-03` appears only as a comment in §7's sketch.

### B. Unproven / unvalidated assertions

**B1 — `StepFloor → SingularityEncountered` (E-07, §5).** `shrink_after_pole`
(`ode.cpp:740-750`) fires on any non-finite sample, and `Stalled` also
fires when `|step| < min_step` (`decimal_unit(12)`) after controller
rejection — a budget/policy cap, not a proven pole. No test in the module
doc distinguishes pole-shrink from cap-shrink. Needs test-first.

**B2 — `Halt::Diverged → SingularityEncountered` (§1).** `Diverged` also
comes from `STALL_LIMIT` stagnation (`integrate.cpp:415`) and failed edge
signature (`:445`), neither of which is a pole. Mapping both `Diverged`
and `Singularity` to one new kind loses the distinction the current code
keeps (status `Diverged` vs `NonIntegrableSingularity`, `:251-258`).

**B3 — `GoalNotReached → NotProven` (§1 mass guard, §5).** The mass guard
(`:498-519`) is an "absence of shape evidence", not a failed verification
gate; `assemble_value` failure is a representation-island issue. Neither is
shown to fit `NotProven` as defined in `ERROR_TAXONOMY.md` ("a candidate
exists; a verification gate did not close").

**B4 — `n_value` outside-trajectory → `NotProven` (§11).** The face's
contract is exact-only (`value.cpp:4-8`); `NotSupported` for a form with no
exact trajectory is defensible. The doc asserts "supports the input in
principle" without a test or a header-contract citation. Keep `NotProven`
as a candidate pending a golden-impact check.

**B5 — Duplicate bindings are reachable (§3).** `n_integrate_ndim` already
rejects duplicate range variables (`integrate.cpp:1029-1034`), and
`sample_point` builds bindings from distinct ranges. No evidence duplicates
reach `bound_value_of`. The duplicate-rejection invariant may be solving a
non-existent input.

**B6 — Dispatch tables give a compile error on a missing entry (§2).**
The sketch is `constexpr auto kExactTable = ...;` with no size definition.
`Count` sentinels mean a new subtype added before `Count` still compiles
and falls to `return std::nullopt`. Whether a `static_assert` on
`sizeof(table)/sizeof(table[0])` vs summed subtype counts is even
expressible with the current enums is unproven. Also, the Bernoulli
convention is unstated: the tables index `B_{2m}` (`1/6, -1/30, …`), with
`trigamma` using `kBernoulli[m]` vs `m - 1` elsewhere — a single table
needs explicit indexing, not just a longer array.

**B7 — `Frac` → `Rational` + `canon_rat_*` (§10).** `int_to_double`,
`frac_to_double` and `rounded_double_from_positive_frac` are all
`Frac`-based; the proposal costs deleting `Frac` as "one line". No
equivalence/performance measurement is offered, and `canon_rat_div`
returns `std::optional` (division-by-zero) while `Frac` operations are
total. Needs a test-first equivalence check on pi/e digit pins before the
`NumvTrack` change is bundled with it.

**B8 — `SparsePoly` / `DistinctSet<CanonicalKey>` for roots (§8).**
`flat_ordered_map` already encapsulates missing-coefficient-as-zero via
`coeff_at`/`gauss_coeff_at`; the sketch switches to `std::map` without
reason. Keying `record_root` dedup by `CanonicalKey` (a structural
expression key) for plain `Rational` values is over-abstraction. The
`multiplicity_of` minimum-1 quirk (`roots.cpp:271`) and the
`gaussian_quadratic_roots` path (`:739-756`) are not addressed by the
sketch.

**B9 — `X-08` oracle availability.** No evidence `mpmath`/`SymPy` are
installed or used in this repo; `TEST_STRATEGY.md` states they are
test-oracles only. No tolerance source, no cell list, no baseline counts.

### C. Duplicated or conflicting proposals (for the unifier)

| Numeric proposal | Duplicates / conflicts with | Note |
|---|---|---|
| `T-24` `TrackedValue` (§§6, 10) | `linalg.md` §3 `T-24` `SimplexTableau`; `inequalities.md` §1 `T-24` `SignAlgebra` | Same bare ID, three unrelated types. Numeric's own two sketches also disagree (see D1). |
| `T-25` `BindingSet` (§3) | `inequalities.md` §2 `T-25` `InequalityConstraint` | Same bare ID, unrelated. Pattern (validated construction) is shared; types are not. |
| `P-06` (§§5, 8, 9) | `inequalities.md` §3 `P-06` `SignPremise` | Same bare ID, unrelated. Numeric internally has three incompatible shapes (see D2). |
| `S-11` `QuadratureAttempt` (§1) | `linalg.md` §6 `S-11` `LinalgOptions` honesty | Same bare ID, no semantic overlap. |
| `C-07` dispatch tables (§2) | `algebra.md` §1, `internal.md` §4, `engine.md` §2 `C-07` | Pattern only — each domain needs its own table. Do not merge into one global table. |
| `T-04` sparse polynomial (§8) | `TYPES_AND_STATES.md` T-04 — dense `Polynomial<Rational>` over `densepoly::Dense` | **Conflict**: baseline explicitly keeps dense storage; numeric proposes sparse template without acknowledging the decision. |
| `SumProof` `GateResult` (§9) | `TYPES_AND_STATES.md` T-06 — `GateResult { GateId, GateStatus, FailureKind }` | **Conflict**: sketch invents `.proven()` / `.present()` and window/q payloads not in the baseline type. |
| `EvaluationBudget` (§8) | `TYPES_AND_STATES.md` T-12 — `ResourceBudget { nodes, iterations, depth, on_exhaustion() }` | **Conflict**: new name for the same job; numeric should map onto T-12 fields. |
| E-07 / E-01 kind migration (§§1, 5, 11) | `include-core.md` §10 `E-08` (`failure_matrix.hpp`) | Numeric proposals never mention that new `FailureKind` values must land in the matrix and `failure_kind_name()` first. |
| `BindingSet` adapters (§3) | `ode.cpp` `subst_state`, `optimize.cpp` `subst_points`, `transcendent.cpp` `NumvContext::bindings` | Not one mechanism: `Identifier → Expression` (custom functions), `Expression → Expression` (`canon_rat_expr`), and `Replacement` for `numv`. §3 claims three; there are four. |
| §7 `NumericalResult` field types | Additive-only house rule (`TYPES_AND_STATES.md` preamble; `include-others.md` §51) | Changing `long long` → `std::optional<long long>` and `NumericalMethod` → `std::optional<...>` is a breaking header change, not an additive one. |

### D. Internal contradictions within `numeric.md`

**D1 — Two incompatible `T-24` definitions.** §6: `ErrorBound { Rational
magnitude; … Origin { Truncation, Rounding, Sampling, Resolution,
Extrapolation } }`, `TrackedValue { Rational value; ErrorBound bound; }`
(not a variant). §10: `ErrorBound { double magnitude; … Origin {
Truncation, Rounding, Sampling, Derivative, Extrapolation } }`,
`TrackedValue { std::variant<Rational, double, std::pair<double,double>>
value; … }`. One ID, two magnitudes, two origin sets, one variant and one
not. The §10 variant also cannot represent the dual exact+approx tracks
that `numv_combine` propagates (`transcendent.cpp:582-637`); a
single-value variant forces a choice the current code deliberately keeps
until `numv_assemble` (`:518-530`).

**D2 — Three incompatible `P-06` definitions.** §5: `NumericConvergenceProof`
with `OdeMethod`/tolerances/`max_scaled_local_error`. §9: `SumProof` with
`GateResult` gates and a derived `verified()`. §8: `RootFinding` with a
`complete()` method over `roots`/`multiplicities` and an undefined
`degree`. §1 and §6 mention `P-06` only in "See also" lines. These are
three proposals sharing a name, not one proposal with instantiations.

**D3 — §1 `merge_halt` contradicts the code it replaces.** The sketch says
"inner cause wins if it was recorded first"; the current code's comment at
`integrate.cpp:1004-1008` and `worse_halt`/`halt_rank` (`:713-727`) implement
severity-ranked sticky merge precisely because first-recorded can be a
spurious `Diverged` from a sample failure on an aborted point. The proposal
reintroduces the bug class it cites, under a new name.

### E. Over-engineering / missing impacts and alternatives

- **§10** bundles three changes (variant, `Op` enum, `Frac` deletion) into
  one P1/M proposal with no risk split; the `Frac` deletion alone touches
  pi/e digitization. Split it.
- **§8** proposes a template, a proof struct, a `DistinctSet` keying and a
  new budget lease in one P1/M body; `fill_multiplicities` dispatch is
  described as "on `root.im` bounds" but is actually on
  `im` zero/error/`Rigorous` then `re.error` (`roots.cpp:390-410`).
- **§9** proposes a `cross_check_gate` that production code does not
  implement (`alternating_publication` ignores `wynn` by design,
  `sum.cpp:343-347`), and maps `uncalled_sum` to `BudgetExhausted` for
  "window exhaustion" — there is no window-exhaustion path (`kWindowSamples`
  is fixed at 24; `sample_window` returns `nullopt` on non-exact/zero
  terms, not exhaustion).
- **§4** lists no golden impact for changing the default `failure` of four
  outcome structs, and the sketch's `reason` is "derived" from the enum but
  the current `bvp_shooting` path uses `.value_or(nullptr)` — unaddressed.
- **§5** gives no impact for `prepare_walk`/`read_tolerance` returning
  distinct causes (range bounds are also a `prepare_walk` failure,
  `ode.cpp:423-426`).
- **§11** sketches only `n_value`, not `n_value_complex`; registers no ID
  for the new `NValueRefusal` enum.
- **Missing sub-faces with no analysis or only a generic concern:** §1
  `n_integrate_contour` (`:1095-1100`, returns default
  `ComplexApproximation{}`) is named but not proposed on; §6 constraints
  (`find_minimum` rejects non-empty `constraints`, `optimize.cpp:206-212`)
  are unanalysed; §9 `n_product` shares the `double_accumulation`
  `convergence_verified = true` defect but is not mentioned; §8
  `find_root` (diagonal Newton, `:1027-1085`) and `multiple_root_deflation`
  have no concern/proposal; §3's other ~18 header declarations
  (`equation_as_function`, `free_symbol_ids`, `eval_gauss`, …) have no
  analysis; §10's `numv_leaf`/`numv_evaluate_node` switches are flagged in
  §2 as the 4th/5th traversal but §10 proposes no dispatch work for them.

## Unification candidates

- **U1 — Renumber first.** Assign fresh global IDs to numeric's `T-24`,
  `T-25`, `P-06`, `S-11` (keep `E-07`/`X-08` bare numbers only because
  they are currently unique). Cite as `ID (numeric)` until a single global
  registry exists (`ADDENDUM_PER_FILE.md:21`).
- **U2 — One `P-06` family, three per-face proofs.** Common base:
  stop-cause enum + `T-06` `GateReport`; per-face: `OdeProof`, `SumProof`,
  `RootFinding`. Do not force one struct across ODE/sums/roots.
- **U3 — One `T-24` definition.** Decide magnitude type (`double` with a
  `Rational` exact case, or dual), one `Origin` enum, and a dual-track
  representation (exact variant + approx variant, chosen at
  `numv_assemble` time). §6 and §10 must use it verbatim.
- **U4 — `C-07` as pattern, not a shared table.** One dispatch-table
  pattern (cf. core `C-05` `NodeIdentityInfo`); separate tables for
  `eval_node`, `sample_node`, `gauss_lit`, `numv_leaf`,
  `numv_evaluate_node`, `fn_error_bound`, `fn_double_2arg`. `static_assert`
  only after the count definition is proven expressible.
- **U5 — Sequence E-01 → E-07.** Land `BudgetExhausted` / `NotProven` /
  `Incomplete` + `failure_kind_name()` + `failure_matrix.hpp` (include-core
  `E-08`) first; then add `SingularityEncountered` with a tested
  `Diverged` (stagnation) vs pole split. All numeric proposals that cite
  these kinds depend on this.
- **U6 — One budget view (T-12).** Map Si/Ei/Lambert caps, `4096`/`64`,
  window/Wynn caps and `MAX_ITERATED_DIMS` onto named `ResourceBudget`
  fields; keep genuinely internal caps documented. Drop `EvaluationBudget`.
- **U7 — One rational-binding type, narrowly.** `BindingSet` only for
  `sample_double_with` (`Identifier → Rational`); leave ODE/optimize/
  `numv` substitution (Expression-valued) alone unless a proof shows their
  values are always rational.
- **U8 — E-02 pattern per face.** One `*_refusal_name()` per face
  (`ode_advanced`, `n_value`), preserving per-face capacity reasons; do
  not collapse `FaceNotImplemented`.
- **U9 — Roots completeness via T-02/T-03 discipline.** Keep the
  multiplicity-sum proof in `RootsResult`; §7's bridge carries it only
  after §8 lands. Do not key `Rational` roots by `CanonicalKey`.
- **U10 — X-08 on X-01/X-02.** Define cells (quadrature/ODE/roots/sums/
  `numv` × tolerance × refusal kind), tolerance source, and baseline
  counts first; mpmath/SymPy as test-oracles only (`TEST_STRATEGY.md`
  Limitations).

## Open items

1. **Test-first before choosing shapes:** `StepFloor` pole vs cap
   classification (§5/B1); `Diverged` stagnation vs pole (§1/B2);
   `n_value` `NotProven` vs `NotSupported` (§11/B4); duplicate-binding
   reachability (§3/B5); `Frac` → `Rational` equivalence on pi/e pins
   (§10/B7); `SumProof` gates for the finite `direct_result` case (§9).
2. **Missing proposal bodies:** `X-08` (standalone), `E-07` (standalone),
   §1's `P-06` proof field (the sketch's `finish()` returns only `Halt`),
   §10 dispatch work for `numv_leaf`/`numv_evaluate_node`, §3 header
   declarations beyond bindings/sentinel/digits.
3. **Header coordination:** §7's `NumericalResult` change needs
   `include-others.md` §51 (umbrella omits `numeric/result`) and the
   `E-01`/`E-08` `failure_matrix` batch; §4's default change needs a
   golden-impact list.
4. **Tracker hygiene:** all 11 rows are `- [x]` with correct LOC, but
   tracker rows for §§2 and 5 inherit the citation drift in A2; no
   tracker row exists for `X-08`/`E-07` as standalone proposals.

## Bottom line

Proposals reviewed: **13** (11 per-file bodies + registry-only `E-07`,
`X-08`). Verdict counts: **ACCEPT 0 · ACCEPT-WITH-CHANGES 9 · REJECT 0 ·
NEEDS-TEST-FIRST 2**. Problems found: **4 factual/registry errors (A1–A8,
with A1/A2 systemic)**, **9 unproven assertions (B1–B9)**, **6 internal
contradictions (D1–D3 + C-table conflicts)**, and **missing analysis for
at least 6 sub-faces**. Unification candidates: **U1–U10** above — the
unifier should renumber numeric's colliding IDs first, unify `P-06` and
`T-24` into single families, and sequence E-01 before E-07 before
implementing any of §§1, 5, 8, 11.
