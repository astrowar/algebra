# Critical review — module `calculus` only

- **Reviewed:** `docs/architecture/modules/calculus.md` and
  `docs/architecture/trackers/src-calculus.md`, against the actual
  source in `src/calculus/`.
- **Cross-checked against:** `docs/architecture/ADDENDUM_PER_FILE.md`,
  `docs/architecture/TYPES_AND_STATES.md`, `docs/architecture/ERROR_TAXONOMY.md`,
  `docs/architecture/TEST_STRATEGY.md`, and the other module docs
  named under “Unification candidates”.
- **Method:** the prompt in `docs/critical-analysis/PROMPT.md` was
  read first and used verbatim as the method (evidence with
  `file:line`, before/after, impacts, alternatives, no claim without
  a cited line, checkbox discipline). This review is documentation
  only: the only file created is this one.
- **Initial state:** `git status --short` before any work showed only
  pre-existing untracked items (`coverage-asan/`,
  `tools/mutation/repl_results_adapter_ops.json`,
  `tools/mutation/repl_results_catalog.json`); they were preserved.
  No production/test code and no existing architecture doc was modified.
- **Inventory (re-derived, not taken from the module doc):**
  `find src/calculus -type f | sort` → **23 files**; `wc -l` →
  **18,720 LOC**. Both numbers match the module doc header and the
  tracker. Every tracker row is marked `- [x]` (23/23).
- **How this review was checked (honest scope):** small files
  (`calc_detail.hpp`, `continuity.cpp`, `diff_detail.hpp`,
  `integ_closure.hpp`, `integ_radical.hpp`, `integ_trigpow.hpp`,
  `limit_detail.hpp`, `calc_detail.cpp`, `integ_closure.cpp`,
  `limit.cpp`, `rational_shape.cpp`, `differentiate.cpp`,
  `integ_radical.cpp`, `integ_trigpow.cpp`, `series_extensions.cpp`,
  `vector_ops.cpp`) were read in full. For the five large files
  (`diff_detail.cpp`, `integ_detail.cpp`, `integrate.cpp`,
  `limit_detail.cpp`, `series.cpp`, `sum_product.cpp`) every
  `file:line` cited in this review was read in a surrounding range
  or verified with `grep -n`. The module doc’s claim that “all 23
  files [were] read completely” is **not** independently re-proved
  here line-by-line for the 5,167-line `integrate.cpp`; what is
  proved below is that the cited sites exist and say what the
  review claims they say. No file is claimed checked below unless
  its cited code was read.
- **Verdict unit:** the three “New proposals” plus the 23 per-file
  proposal blocks = **26 proposal units**. Each gets one verdict:
  `ACCEPT` / `ACCEPT-WITH-CHANGES` / `REJECT` / `NEEDS-TEST-FIRST`.
  Bundle blocks (e.g. `§2 C-01/T-03 + T-06 + T-09`) receive one
  verdict for the block; sub-ID defects are called out inside.

## Verdict counts

| Verdict | Count | Proposal units |
|---|---|---|
| ACCEPT | 2 | §7 `integ_closure.hpp`; §13 `integ_trigpow.hpp` |
| ACCEPT-WITH-CHANGES | 19 | T-13, S-06, §1, §2, §3, §4, §6, §8, §9, §11, §12, §14, §16, §17, §19, §20, §21, §22, §23 |
| NEEDS-TEST-FIRST | 5 | X-06, §5, §10, §15, §18 |
| REJECT | 0 | — (no proposal is wrong in direction; several are wrong in detail — see § Problems) |

## Per-proposal verdicts

### New proposals

#### T-13 (calculus) — `PathScopedTrail` — **ACCEPT-WITH-CHANGES**

Evidence verified: `IntegrationTrail` is
`std::vector<Expression>` at `src/calculus/integ_detail.hpp:28`;
`on_trail` is a linear `expr_equal` scan at
`src/calculus/integ_detail.cpp:1176-1179`; `row_parts` copies the
trail by value and pushes both `e` and `rest_expr`
(`src/calculus/integrate.cpp:1657-1678`), and the
`arcsin(x)·cosh(x)` spin is recorded at
`src/calculus/integrate.cpp:1665-1668`. Defects requiring changes
before implementation:

1. **ID collision.** `T-13` already means `AssumptionVerdict`
   (core, `docs/architecture/modules/core.md` §2) and
   `AlgebraicWitness` (solver, `docs/architecture/modules/solver.md`
   §1); `docs/architecture/ADDENDUM_PER_FILE.md:21` lists three
   meanings. The calculus doc’s claim of a “genuinely new” ID with
   no collision does not hold globally. Renumber in the global
   registry (see U-1).
2. **Sketch omits the second push.** The doc’s after-sketch shows
   one `TrailGuard` push; `row_parts` pushes `e` *and* the derived
   `rest_expr` (`integrate.cpp:1671-1678`), and `ibp_alone_row`
   pushes `e` and `rest_expr` (`integrate.cpp:1754-1757`). A
   one-push guard does not cut the measured cycle.
3. **`CanonicalKey` (T-03) does not exist yet** — it is a sketch
   in `docs/architecture/TYPES_AND_STATES.md:74-94`, with no
   `CanonicalKey`/`canonical_key` in `include/` or `src/`
   (grep-verified). Sequencing: T-03 first, or the guard must keep
   `expr_equal` semantics and say so. The “no behaviour change”
   claim is unproven until the key’s equality is pinned against
   `expr_equal`.

#### S-06 (calculus) — definite-integration gate state machine — **ACCEPT-WITH-CHANGES**

Evidence verified: `integrate_definite` is at
`src/calculus/integrate.cpp:4719`; `pole_gate_publication`
(including the `bool& inconclusive` out-parameter) is at
`src/calculus/integrate.cpp:4087-4091`; the caller reads
`algebraic_inconclusive` at `integrate.cpp:4764-4767`. Defects:

1. **The before-sketch misplaces the inconclusive check.** The doc
   presents `if (algebraic_inconclusive) return missing(...)`
   immediately after the pole gate. In the code the check is at
   `integrate.cpp:4787`, **after** `abs_split_definite` and after
   `verified_primitive` / `improper_upper_limit`. A sequential
   state machine that returns at the gate changes observable
   behaviour (it would suppress a primitive/improper result that
   today is attempted first). The gate list in the doc also omits
   the `improper_upper_limit` step between `Primitive` and `FTC`.
2. **“Gate order preserved byte-for-byte” is asserted, not shown.**
   `pole_gate_publication` has three distinct exits
   (published / `nullopt` with `inconclusive=false` / `nullopt`
   with `inconclusive=widened.inconclusive`,
   `integrate.cpp:4087-4145`); the sketch’s single
   `Clear | ProvenPole | Inconclusive` does not model the deferred
   inconclusive case. Pin the gate order with tests before
   extraction.
3. **ID collision:** `S-06` also means the checked
   `IdentifierGenerator` counter (core) and classification as a
   decision value (solver) — `ADDENDUM_PER_FILE.md:42,488-518`.
   Renumber (U-2).

#### X-06 (calculus) — pole / oracle property matrix — **NEEDS-TEST-FIRST**

Evidence verified: the named examples exist
(`tests/calculus_pole_audit_test.cpp:119,137,152,168` `shc248_*`).
The after-sketch is not yet implementable as written:

1. “`differentiate∘integrate` identity where `Closed`” conflates
   faces: `IntegrationStatus::Closed` is a *definite* FTC value
   (`include/symmath/calculus/integrate.hpp:66`), not a primitive;
   the identity only makes sense for the indefinite face
   (`integrate.cpp:3418` + `verified_primitive`,
   `integrate.cpp:3097-3130`). Which face, which oracle
   (`confirms_antiderivative`, `src/calculus/calc_detail.cpp:244`),
   and what “transcendental lattice” generator produces what
   integrand are undefined.
2. “`NotSupported` (E-01 kinds) otherwise” mixes vocabularies:
   `E-01` (`docs/architecture/ERROR_TAXONOMY.md:51-64`) appends
   `BudgetExhausted`, `NotProven`, `Incomplete` — not `Divergent`
   and not `NotSupported` as a new kind. The assertion must be
   stated per-face in status vs. `FailureKind` terms.
3. **ID collision** with core X-06 (`NodeIdentity` conformance)
   and solver X-06 (registry-only) — `ADDENDUM_PER_FILE.md:62,886-920`.
   Define the oracle and the generator first, then renumber (U-3).

### Per-file proposals

#### §1 `calc_detail.hpp` — T-06 + E-03 — **ACCEPT-WITH-CHANGES**

Verified: `confirms_antiderivative` returns `bool`
(`src/calculus/calc_detail.hpp:66-67`); `affine_shape` returns
`std::optional<AffineShape>` (`:80`); the five oracle legs are
`expr_equal`, `equivalent`, `canon_rat_functions_equal`,
`radical_forms_equal`, `power_basis_equal`
(`src/calculus/calc_detail.cpp:256-276`). Changes: the
log-scan threshold is said to live at `integrate.cpp:289`,
`limit.cpp:204`, `series.cpp:440`; the actual thresholds are
`integrate.cpp:297` (`occurrences >= 2`), `limit.cpp:176`,
`series.cpp:463`. The claim that `affine_shape`’s `nullopt`
conflates “budget exhausted” is plausible (budget
`CanonBudget{512}` at `calc_detail.cpp:280`) but not demonstrated
— no cited case shows `canon_polynomial` failing on budget here.
`VerificationReport`/`AttemptResult` (T-06/E-03) are catalogue
sketches, not existing types; sequencing is unstated.

#### §2 `calc_detail.cpp` — C-01/T-03 + T-06 + T-09 — **ACCEPT-WITH-CHANGES**

Verified: `sort_add_children` sorts by `format(a) < format(b)`
(`src/calculus/calc_detail.cpp:237`); the oracle is a bool
short-circuit chain (`:244-276`). Changes:

1. `pow_domain_real` is at `calc_detail.cpp:317`, not `:295`, and
   `closed_form_node` follows it (`:322-348`), not `:295-348`.
   `CanonBudget{512}` is at `:280` and `:374`, not `:270`.
2. The “0^k matrix re-implemented in `limit_detail.cpp:122` and
   `integrate.cpp:247`” claim flattens three distinct decisions:
   `pow_domain_real` (closed-form *domain*, `:317-322`),
   `eval_pow` (evaluation, `src/calculus/limit_detail.cpp:110-136`),
   and the narrow row guards `carries_div_zero_atom` /
   `collapses_to_zero_base` (`src/calculus/integrate.cpp:247-280`,
   only `0^{-k}` and `0^0`). Unification into one `PowerClass`
   is the baseline T-09 direction
   (`docs/architecture/TYPES_AND_STATES.md:196-214`), but the
   consumers must keep their different decisions (domain vs.
   evaluation vs. row refusal).
3. Changing a proof-side sort to a not-yet-existing
   `CanonicalKey` can change provability; pin oracle goldens
   before the swap. The `format` sort is the only place in this
   file that uses presentation as identity — that part is sound.

#### §3 `continuity.cpp` — T-05/T-06 + E-02 — **ACCEPT-WITH-CHANGES**

Verified: `classify_from_sides` at
`src/calculus/continuity.cpp:47-50`; `continuity_class_name` at
`:35`; `Oscillatory` is reserved/never emitted (`:43`);
`report.failure` is copied from a side result at `:85,89`.
Changes: cited lines are off by 3-7 (`:50` → 47, `:42` → 35,
`:92-98` → 85/89). The proposal understates that
`classify_continuity_at` already encodes a missing side as a null
publication (`continuity.cpp:100-106`) and that the early-return
failure path (`:84-90`) never reaches `classify_from_sides` —
the `GateReport` must model that path too, not only the
three-expression classification.

#### §4 `diff_detail.hpp` — E-03 + T-06 — **ACCEPT-WITH-CHANGES**

Verified: `classify_component_block` takes only
`(expression, variable)` and its diagnostic internal passes
`Assumptions{}` (`src/calculus/diff_detail.hpp:33-35`;
`src/calculus/diff_detail.cpp:743-747`); the `k+1` overflow
`nullopt` is at `diff_detail.cpp:438` (ZetaDeriv guard).
**Scope error:** “Short-term: one signature change, `vector_ops`
passes its assumptions” is false — no public face in
`include/symmath/calculus/vector_ops.hpp` takes `Assumptions`
at all (grep-verified), and `vector_ops.cpp` calls
`classify_component_block(expression, entry.variable)`
(`src/calculus/vector_ops.cpp:86`) with nothing to pass.
Fixing this is a public-API change (new overloads threaded
through `gradient_impl`/`jacobian_impl`/`hessian_impl`), not
`P1 / S`. The diagnosis (empty-hypothesis diagnosis) is correct.

#### §5 `diff_detail.cpp` — T-06/E-03 — **NEEDS-TEST-FIRST**

Verified: `diff_core` is optional-only
(`src/calculus/diff_detail.cpp:561-618`);
`classify_node` is a second pre-order dispatch
(`:627-740`); `catalog_derivative` returns `nullopt` for
`DerivShape::None` (`:462-464`). Unproven: the proposal to
*delete* `classify_component_block` in favour of reading a
report. `classify_node` only diagnoses `Fn`/`Abs`/sign cases
(`:627-680`); `diff_core` can also fail in `diff_power`
(`:176-197`), the FTC/Leibniz branch (`diff_fn`, `:401-460`),
`diff_derivative_atom` (`:510-560`) and child recursion. No
evidence is given that a first-failure report from `diff_core`
equals `classify_node`’s first blocking node on the existing
corpus. Prove that equivalence on tests first; also the doc’s
“only shared piece is `rational_slope_of`” is wrong —
`classify_node` also reuses `internal::fn_spec` and the
`DerivShape` check (`:652-656`).

#### §6 `differentiate.cpp` — E-02 + E-03 — **ACCEPT-WITH-CHANGES**

Verified: `Error{NotSupported, "differentiate: fora das regras…"}`
at `src/calculus/differentiate.cpp:190-191`; `FailureKind&`
out-parameters in `try_derivative_orders` / `try_mixed_partial`
(`:278-328, 326-372`); `count_nodes(*next) > 32` at `:59`.
**Factual error:** “the `const char*` is the only diagnostic and
is not a stable literal table” — `component_block_cause_name`
is a stable table (`differentiate.cpp:170-179`) and
`derivative_gap_reason` returns literals documented as from the
failure matrix (`:116-121`). The proposal must unify with the
existing `ComponentBlockCause` vocabulary instead of minting a
parallel `DifferentiateRefusal` enum. The `apply_order`
threshold (`:59`) is a real magic cap (T-12), but the doc
cites it as `:60` and the function starts at `:44`, not `:48`.

#### §7 `integ_closure.hpp` — E-03 + S-03 — **ACCEPT**

Verified: the sole failure channel is
`std::optional<Expression>` (`src/calculus/integ_closure.hpp:22-24`);
the single caller is `integrate_mul_row`
(`src/calculus/integrate.cpp:2606`, cited as `:2593` — 13 lines
off, immaterial). An `AttemptResult` with strategy/gates fits
E-03/S-03 as written and is the lowest-risk block in the doc.
(Still depends on the baseline `AttemptResult`/`GateReport`
sketches landing first; that dependency is shared by every
block and is listed in Open items, not a defect of this block.)

#### §8 `integ_closure.cpp` — C-01/T-03 + T-12 + T-06 — **ACCEPT-WITH-CHANGES**

Verified: `Coord` is `flat_ordered_map<std::string, Rational>`
(`src/calculus/integ_closure.cpp:28`), keyed by `format(atom)`
(`:118`); `kOrbitCap = 8` / `kElementNodeCap = 300` (`:30-31`);
exhaustion returns bare `nullopt` (`:188-200`).
**Factual error:** “`split_term` drops all but the first rational
factor (`:90`)” — it does not drop them: a second rational factor
falls into `rest` and becomes part of the atom
(`integ_closure.cpp:86-104`). The real defect is that the atom
then silently carries a rational factor, which the doc should
state. The key change to a not-yet-existing `CanonicalKey` needs
the T-03 sequencing note from §2.

#### §9 `integ_detail.hpp` — T-10 + T-06 + E-01 — **ACCEPT-WITH-CHANGES**

Verified: `ProperPlan` carries both `bool quadratic` and
`quad_pieces` (`src/calculus/integ_detail.hpp:80-85`);
`liate_rank` returns `std::optional<int>` (`:116`);
`PvRouteOutcome` is verdict + value only (`:214-218`);
`budget_hit` is a `bool` (`:269`). Changes:

1. **T-10 is the wrong baseline ID.** In
   `docs/architecture/TYPES_AND_STATES.md:216-230`, T-10 is
   branded types (`VerifiedExpression`, `MatrixIndex`), not
   “drop a flag, derive from the vector”. The principle belongs
   to T-06/P-01 (derived, not asserted).
2. The derived-`quadratic` proposal is safe only because both
   setters set flag and pieces together
   (`src/calculus/integ_detail.cpp:327-328, 336-337`); the doc
   does not cite this invariant. Cite it and pin it.
3. Mapping `RationalRootDeflation::budget_hit` to
   `FailureKind::BudgetExhausted | None` loses the header
   contract that the residual “may still have a root” (header
   `:261-268`); the consumer needs the residual, not a bare kind.

#### §10 `integ_detail.cpp` — E-03 + T-06 + T-12 — **NEEDS-TEST-FIRST**

Verified: caps `kCanonBudget = 4096`, `kMaxRootProbes = 1024`,
`kMaxPoleConditions = 16` (`src/calculus/integ_detail.cpp:40-42`);
`RootProbe` at `:160-162`; `solve_linear_exact` returns
`nullopt` on `rank < cols` (`:593-625`); `generic_quartic_pieces`
reuses `kMaxRootProbes` (`:634`); `collect_poles` at `:1150`,
`node_has_interior_pole` at `:1481`, `audit_poles` at `:1624`.
**Citation errors (large):** `next_rational_root` is `:170`, not
`:162`; `pv_term_contribution` is `:1903`, not `:2050`;
`read_poly` is `:844`, not `:1250`; `kPiLo`/`kPiHi` are
`:2207-2212`, not `:2450`. Unproven: (a) the “three parallel
tree walks” duplication claim — `collect_poles` (pole
*conditions*), `node_has_interior_pole` (FTC gate) and
`audit_poles` (PV audit) have different contracts, and the doc
gives no shared-code evidence beyond `all_rational_roots`;
(b) `solve_linear_exact` also never checks consistency of
non-pivot rows, so “underdetermined vs inconsistent” is only
half the story. Migrate per family with tests first, as the
doc’s own risk note says.

#### §11 `integ_radical.hpp` — T-06 — **ACCEPT-WITH-CHANGES**

Verified: `radical_forms_equal` returns `bool` with
`CanonBudget&` (`src/calculus/integ_radical.hpp:33-34`); `var`
is documented as unused (`:32`). Changes: the cited line is
`:33`, not `:28`. The “`CanonBudget&` … shared, caller-managed
budget lifetime” concern is overstated for the only caller:
`confirms_antiderivative` gives each oracle leg a fresh
`CanonBudget{4096}` (`src/calculus/calc_detail.cpp:264,270,275`).
Taking the budget by value here is safe precisely because it is
not shared across legs — the doc should say that, not imply a
shared-budget defect. Dropping `var` is sound (the body does
`(void)var`, `src/calculus/integ_radical.cpp:368`).

#### §12 `integ_radical.cpp` — T-06 + E-01 — **ACCEPT-WITH-CHANGES**

Verified: `kMaxDenominator = 6` (`src/calculus/integ_radical.cpp:35`);
the final chain of `return false` is at `:380-395`;
`absorb_scaled_bases` is at `:330`. **Factual error:** the
claim that `reduce_step`’s “termination relies on the budget
spend, not a progress invariant” is the opposite of the code:
each step strictly decreases the sum of `S`-degrees
(`:211-262`, documented in the comment at `:248-252`), and the
budget only bounds cost. The `absorb_scaled_bases` `nullopt`
fallback is also documented (“when it does not apply, the
originals continue”, `:366-369`), not silent. The `bool` → report
proposal itself is sound.

#### §13 `integ_trigpow.hpp` — T-06 — **ACCEPT**

Verified: `power_basis_equal` returns `bool` with
`CanonBudget&` (`src/calculus/integ_trigpow.hpp:41`);
`power_basis_normalize` / `hyperbolic_definition_pass` return
bare `Expression` (`:25, 32`). A `GateResult` naming the
attempt that proved it fits T-06 and is a one-caller migration
(`src/calculus/calc_detail.cpp:276`). No factual correction
needed beyond the doc citing `:38` for a declaration at `:41`.

#### §14 `integ_trigpow.cpp` — C-02 + T-06 — **ACCEPT-WITH-CHANGES**

Verified: the Pythagorean rule is duplicated — here in
`pythagorean_node` (`src/calculus/integ_trigpow.cpp:40-97`) and
in `src/internal/trig_identities.cpp:76-95` (`k_pythagorean_table`,
`pythagorean_rule`); the attempt order is A (pure), C (mirrored),
then B (hyperbolic definition) (`integ_trigpow.cpp:421-441`);
`mirrored_basis_self_rule` must not share a sweep with the
original (`:250-260`); `hyperbolic_definition_pass` calls
`expand` on rebuild with no budget (`:335-355`).
**ID error:** C-02 in `docs/architecture/TYPES_AND_STATES.md:324-330`
is *radical key normalization*, extracted from
`cardano_residual_is_zero` — the solver module uses it for
exactly that (`docs/architecture/modules/solver.md:51,451,544`).
The Pythagorean twin belongs under C-01 (single canonical entry)
and the extraction should reuse the internal data table, not
invent a second rule function. Relabel before implementation.

#### §15 `integrate.cpp` — S-03 + E-03 + T-13 + S-06 + T-06 — **NEEDS-TEST-FIRST**

Verified: `row_*` functions return `std::optional<Expression>`
(e.g. `src/calculus/integrate.cpp:321, 362, 386`);
`verified_primitive` has three fallback legs
(`:3097-3130`); `kMaxDepth = 16` (`:81`); `missing(NotSupported)`
without a refusal at `:3512, 3517, 4127, 4426`; `expand_power_of_sum`
caps at `n > 8` (`:1422`) and `row_gauss_moment` at `n > 20`
(`:2128`). Unproven / wrong in detail:

1. “Record attempts in the existing `TRACE_STEP` sites” is not a
   result channel: `TRACE_STEP` is compiled out unless
   `SYMMATH_TRACE` is set (`src/internal/trace.hpp:15,77-82`).
2. “Half-line and `±∞` split duplicate the primitive-first
   sequence three times (`:4413, 4484, 4490`)” overstates it:
   the two unilateral gates already share `half_line_via_primitive`
   (`integrate.cpp:4413`); only the `±∞` split at `:4505-4520`
   re-derives the primitive. Two sites, one already unified.
3. The `resolved` origin assertion is at `:182`, not `:178`.
   The block bundles T-13 and S-06 (see their verdicts) and is
   the largest, load-bearing cascade; pin row order and goldens
   before any `AttemptResult` migration.

#### §16 `limit.cpp` — T-06 + E-01/E-02 — **ACCEPT-WITH-CHANGES**

Verified: `from_point` stamps `ProofOrigin::ExactComputation`
when `status == Exists && failure == None`
(`src/calculus/limit.cpp:56-57`); `blocking_kind` invents
`NotSupported` when a component has no failure (`:128-130`);
`limit_multivariate` returns bare `NotSupported` (`:245-250`).
Changes: the duplicate-log threshold is at `limit.cpp:176`, not
`:204`; a new `LimitRefusal` enum is proposed but not registered
in any baseline catalogue — register it append-only with a
`limit_refusal_name()` table like `IntegrationRefusal`
(`include/symmath/calculus/integrate.hpp:112-…`) or it becomes
another free-text channel.

#### §17 `limit_detail.hpp` — E-05 + T-06 — **ACCEPT-WITH-CHANGES**

Verified: `PointResult` defaults `status = Unknown`,
`failure = None`, `used_cancellation = false`
(`src/calculus/limit_detail.hpp:58-62`); the entry points take
`CanonBudget&` (`:59, 70-72, 104-106`).
**Two errors:** (1) E-05
(`docs/architecture/ERROR_TAXONOMY.md:141-151`) targets defaults
of `NotSupported`; `PointResult::failure` defaults to `None`,
which is the opposite problem (default looks like “no failure”).
(2) “`CanonBudget` by value” would reset the budget on every
recursive call — `finite_limit`/`lhopital_rational` thread the
same `CanonBudget&` through recursion
(`src/calculus/limit_detail.cpp:1419-1445, 1530-1544`). A
by-value change is a semantics change, not a header-only
migration. State the intended budget scope first.

#### §18 `limit_detail.cpp` — T-09 + T-06 + S-03 + T-12 — **NEEDS-TEST-FIRST**

Verified: `eval_pow` handles the `0^k` cases
(`src/calculus/limit_detail.cpp:110-136`); `publishable_value`
is a `bool` gate (`:1346`); caps `kMaxCancellationRounds = 32`,
`kMaxPoleMultiplicity = 64`, `kMaxSeriesOrder = 8`
(`:572, 573, 1188`); `infinite_limit` is a long cascade
(`:2481-2800`, 65 `if` statements in the range).
The `PowerClass` sub-proposal alone is a sound baseline T-09
application (priority P0/S in the catalogue). The bundled
`publishable_value` → `GateReport` and tail-cascade →
strategy-chain migration is unproven at this size and the doc
acknowledges “many goldens”. Test-first per tail, starting
with `PowerClass`.

#### §19 `rational_shape.cpp` — T-06 + P-02 — **ACCEPT-WITH-CHANGES**

Verified: `report.origin = ExactComputation` for every
`Analyzed` result (`src/calculus/rational_shape.cpp:184`);
`RealRootCompleteness` is decided from `scan.aborted` and
`residual.size()` (`:236-249`); `refused(...)` pairs
`NotARationalRatio` with both `InvalidArgument` (`:164, 167, 179`)
and `NotSupported` (`:173, 197` — both cited lines are the
`NotSupported` variant). Changes:

1. **False duplication claim:** “re-implements
   `dense_from_canon` / `expr_from_dense` … that
   `limit_detail`/`integ_detail` also carry” — grep shows those
   helpers exist only in `rational_shape.cpp:81, 106`; neither
   file carries them. Remove the C-01 claim.
2. `residual.size()` is `degree + 1` of a trimmed dense
   polynomial, not an arbitrary heuristic; the
   `size == 3` discriminant decision (`:243-248`) is constructive.
   A P-02-style “count” proposal must first state the
   invariant it would enforce (e.g. scan enumerated every
   rational root), not just replace `size()` with “degree + scan
   count”.

#### §20 `series.cpp` — E-01 + T-12 + T-05 — **ACCEPT-WITH-CHANGES**

Verified: `kMaxOrder = 64` (`src/calculus/series.cpp:42`);
`order > kMaxOrder` → `ResourceLimit` (`:664`) and
`order >= kMaxOrder` → `ResourceLimit` (`:913`);
`named_refusal` maps `RefusedDivergent` / `ConvergedConditional`
/ `RefusedOutOfFamily` to `NotSupported` at `:1262, 1280, 1413`;
the series log scan is an expansion-point variant
(`:428-464`). Changes:

1. `FailureKind::Divergent` does not exist: the enum has only
   `None, NotSupported, InvalidArgument, ResourceLimit`
   (`include/symmath/core/failure.hpp:38-43`) and E-01 appends
   only `BudgetExhausted, NotProven, Incomplete`. `Divergent`
   would be a new enum value requiring `failure_kind_name` and
   `failure_matrix.hpp` entries — and it conflicts with the
   integration face, where divergence is a *status* with
   `failure == None` (`src/calculus/integrate.cpp:3494, 3506`;
   `IntegrationResult::failure` defaults to `None`,
   `include/symmath/calculus/integrate.hpp:170`). Decide
   status-vs-failure before mapping.
2. The `>` vs `>=` pair is not one boundary checked twice:
   `:664` is `series()`, `:913` is `integrate_series()` (which
   re-checks an already-computed order). Whether that is a bug
   or an intentional guard is unproven.
3. `series_sum` is at `:1436`, not `:661, 1238` (`:1238` is
   `kSumIndexCap`). `SeriesData::failure` defaults to `None`
   (`include/symmath/calculus/series.hpp:31`), not
   `NotSupported` — the T-05/E-05 framing needs restating.

#### §21 `series_extensions.cpp` — E-01/E-05 + T-12 — **ACCEPT-WITH-CHANGES**

Verified: `order > 64` → `ResourceLimit`
(`src/calculus/series_extensions.cpp:30`); `radius_unknown()`
returns `NotSupported` (`:165-168`); `multivariate_series`
returns `NotSupported` for non-polynomial input (`:94`) and
`Fn` atoms (`:112`); `flatten_towers` is a recursive
`std::function` (`:45-68`). Changes: `kMaxOrder` is an
anonymous-namespace `constexpr` in `series.cpp:42` — it cannot
be “used via a shared `ResourceBudget`” and “`series.cpp`’s
`kMaxOrder`” in the same sentence; pick the shared-budget
route or export the constant. `radius_unknown()` → `NotProven`
needs a decision: E-01 defines `NotProven` as “a candidate
exists; a verification gate did not close”, while a radius
that was never tested is E-05’s “nothing was proven yet” —
the two catalogue definitions are not the same. The
`flatten_towers` no-proposal note is acceptable but its
“allocation is bounded” claim is unmeasured; treat it as a
generic style concern, not a proven non-defect.

#### §22 `sum_product.cpp` — E-01 + S-03 + C-01 — **ACCEPT-WITH-CHANGES**

Verified: `preserved()` / `evaluated()` / `divergent()` set
`failure` at `src/calculus/sum_product.cpp:82, 95, 106`;
`unknown()` returns `NotSupported` (`:1646`); `kDirectRangeCap
= 64` (`:12`); `infinite_sum` is a cascade (`:959-1020`).
Changes:

1. Same `FailureKind::Divergent` invention as §20 — register it
   or keep divergence as `SumStatus::Divergent` with a
   `NotProven`/`None` failure, consistently with
   `include/symmath/calculus/sum_product.hpp:155-167`.
2. The two geometric readers are similar in spirit, **not**
   near-identical: `series.cpp:1093` (`GeometricReading`) handles
   `Add` flattening, `scale_unproven` and scaled exponents via
   `read_scaled_exponent`; `sum_product.cpp:291` (`GeoRead`)
   handles `shift + scale·k` via `read_exponent` and folds the
   ratio by scale. Unification requires reconciling
   shift/scale/unproven semantics — the doc’s “two readers, one
   family” understates the work.

#### §23 `vector_ops.cpp` — T-06 + E-02 — **ACCEPT-WITH-CHANGES**

Verified: `DiffComponentOutcome` carries value + kind +
`const char* reason` + cause (`src/calculus/vector_ops.cpp:45-49`);
`diff_component` derives twice, the second time via
`differentiate_with_reason(..., Assumptions{}, ...)`
(`:68-86`); `hessian_impl` reduces Schwarz symmetry to a `bool`
and publishes `ReportedUnverified` with a string reason
(`:298-324`); `classify_critical_point_impl` returns
`Unverified` for both undecidable derivatives and non-rational
leading minors (`:445-470`); `normalized_vars` is an identity
function (`:28-30`). Changes: “delete the second derivation”
is under-specified — the three channels
(`differentiate`, `differentiate_with_reason`,
`classify_component_block`) produce different information
(reason literal vs. typed cause), and
`differentiate(expression, {entry})` returns a `Result` with
no reason at all. A single derivation must first decide which
of the three channels it subsumes. `normalized_vars` is a
generic dead-abstraction concern with no invariant stated;
it needs no proposal, but it should not be counted as an
architectural finding.

## Problems found

### Factually wrong (verified against the code)

1. **“Genuinely new” IDs.** `T-13`, `S-06`, `X-06` collide
   with core and solver proposals (`ADDENDUM_PER_FILE.md:21,
   42, 62`; core/solvers at `modules/core.md:27, 35, 38` and
   `modules/solver.md:69, 74-75`). The module doc’s scope claim
   that its three new IDs are collision-free is false globally.
2. **C-02 mislabelled** (§14): C-02 is radical key normalization
   (`TYPES_AND_STATES.md:324-330`), not Pythagorean duplication.
3. **`FailureKind::Divergent` invented** (§20, §22): absent from
   `failure.hpp:38-43` and from E-01’s append list
   (`ERROR_TAXONOMY.md:56-61`); it also conflicts with the
   status-only divergence model in `integrate.cpp`.
4. **S-06 before-sketch misplaces the inconclusive check**
   (`integrate.cpp:4787`, after primitive/improper, not after
   the pole gate) and omits the improper step.
5. **§4 scope claim false:** `vector_ops` has no `Assumptions`
   to pass (public API, grep-verified).
6. **§12 termination claim inverted:** `reduce_step` decreases
   the `S`-degree sum strictly; the budget is a cost bound.
7. **§8 `split_term` “drops” factors:** non-first rational
   factors become part of the atom, not dropped.
8. **§19 duplication claim false:** `dense_from_canon` /
   `expr_from_dense` exist only in `rational_shape.cpp`.
9. **§17 E-05/budget claims:** `PointResult::failure` defaults
   to `None` (not `NotSupported`), and `CanonBudget&` is
   deliberately threaded through recursion — by-value breaks it.
10. **§6 “only diagnostic / no stable table”:** false
    (`component_block_cause_name`, failure-matrix literals).
11. **§15(g) triplication overstated:** the unilateral half-line
    gates already share one helper; only the `±∞` split
    re-derives.
12. **§10 citation errors of 100+ lines** (`pv_term_contribution`
    1903, `read_poly` 844, `kPiLo` 2207, `next_rational_root` 170).
    A further dozen citations are off by 3-33 lines
    (e.g. §2 `pow_domain_real` 317 not 295; §16 duplicate-log
    threshold 176 not 204; §20 `series_sum` 1436 not 661/1238).
13. **Wrong baseline IDs:** §9 uses T-10 for a flag-derivation
    proposal (T-10 is branded types); §17 invokes E-05 for a
    `None` default; §14 invokes C-02 for a Pythagorean rule.

### Unproven assertions

- “No behaviour change” / “byte-for-byte” for T-13, S-06, §2
  (sort swap), §14 (rule extraction) and §18 (tail chain) —
  none is backed by a named pin or test in the module doc.
- §5: that a `diff_core` failure report equals
  `classify_node`’s first blocking node.
- §10: that `collect_poles` / `node_has_interior_pole` /
  `audit_poles` overlap enough to unify.
- §19: that a “count” invariant for rational-root completeness
  is strictly stronger than the current `aborted` + residual
  decision.
- §21: that `flatten_towers`’ allocation is bounded / a plain
  recursion changes nothing observable (unmeasured).
- X-06: that a generator over the stated axes can assert the
  stated identities (oracle and face undefined).
- Cross-cutting summary table overstates several mappings:
  e.g. T-03/C-01 is listed for `series` and `sum_product`, but
  §20’s proposal is E-01/T-12/T-05 (log-scan concern only) and
  §22’s C-01 is the geometric reader, not a canonical key;
  T-12 is listed for `integrate`, but §15’s proposal line does
  not include it (concern (e) only); T-05/E-05 is listed for
  `rational_shape`, but §19’s proposal is T-06 + P-02.

### Duplicated / already-proposed elsewhere

- **T-09 `PowerClass`** is a baseline ID already applied in
  algebra, core, engine, inequalities and internal
  (`modules/algebra.md:1300`, `modules/core.md:278-300`,
  `modules/engine.md:511-575`, `modules/inequalities.md:232-246`,
  `modules/internal.md:1050-1058`). The calculus blocks are
  legitimate *applications*, not new proposals — they must use
  one shared `PowerClass` definition (U-4), not local copies.
- **T-06 / S-03 / E-03** are baseline catalogue proposals
  applied in many modules; the calculus doc re-applies them
  per file. That is correct use, but the module doc does not
  state the dependency order (catalogue types first).
- **The log scan** is already shared: `calc_detail::
  count_literal_invalid_log_nodes` (`calc_detail.cpp:354-369`)
  serves integrate and limit; only the series variant differs
  (evaluation at the expansion point, `series.cpp:428-464`) —
  ROM-08 documents why. Do not “unify” it blindly (U-13).
- **Geometric readers** (`series.cpp:1093` vs
  `sum_product.cpp:291`) and the **Pythagorean rule**
  (`integ_trigpow.cpp` vs `internal/trig_identities.cpp`) are
  real duplications, but not identical enough for a mechanical
  merge (see §22, §14).

### Conflicting

- `FailureKind::Divergent` (§20, §22) vs. E-01’s append-only
  list and vs. divergence-as-status in `integrate.cpp`.
- C-02 (§14) vs. the catalogue definition and the solver’s use.
- T-10 (§9) vs. the catalogue definition.
- `CanonBudget` by value (§11, §17) vs. the recursive
  `CanonBudget&` threading in `limit_detail.cpp` (safe in §11’s
  single fresh-budget caller; unsafe as a general rule).
- §20’s `>` vs `>=` “boundary bug” vs. the two functions being
  different entry points (`series` vs `integrate_series`).

### Files with no analysis / generic concerns

No file lacks a section: all 23 files have a section and at
least one proposal ID, and the tracker is 23/23 `[x]`. The
generic or already-justified sub-concerns (not defects of
coverage) are:

- §21(d) `flatten_towers` `std::function` — style/allocation,
  no measured defect; the module doc’s no-proposal note is
  acceptable.
- §23(e) `normalized_vars` identity function — dead abstraction
  with no invariant; generic, no proposal needed.
- §8(d) `split_term` shape assumption — real shape assumption,
  but misdescribed as “drops” (see Problems).
- §10(d) “three parallel walks” — the walks have different
  contracts; duplication is asserted, not demonstrated.
- §14(d) `hyperbolic_definition_pass` ignores the budget —
  real, but a one-function generic cap issue, not a design
  finding by itself.

## Unification candidates (for the unifier)

| # | Candidate | Modules + IDs to merge |
|---|---|---|
| U-1 | Renumber `T-13` into one global registry | calculus `PathScopedTrail` vs. core `AssumptionVerdict` (`modules/core.md` §2) vs. solver `AlgebraicWitness` (`modules/solver.md` §1); `include-core.md` §2 is the core header half, not a fourth meaning |
| U-2 | Renumber `S-06` | calculus definite-gate machine vs. core checked counter (`modules/core.md` §13) vs. solver classification decision value (`modules/solver.md` §5) |
| U-3 | Renumber `X-06` | calculus pole/oracle matrix vs. core `NodeIdentity` conformance (`modules/core.md` §20) vs. solver dispatch-order tests (`modules/solver.md` §14, registry-only — `ADDENDUM_PER_FILE.md:900-904`) |
| U-4 | One `PowerClass` / `classify_power` | algebra (`modules/algebra.md:1300-1314`), core, engine §5, inequalities §1, internal §39, calculus `calc_detail` / `limit_detail` / `integrate` (T-09) |
| U-5 | One `AttemptResult` / strategy-chain shape | solver §14 (S-03), algebra, inequalities, calculus `integrate` / `limit_detail` / `sum_product` (S-03, E-03) |
| U-6 | One canonical-key entry (`format()` never an identity) | calculus `calc_detail` / `integ_closure` (C-01/T-03) vs. solver `ode_exact` `format()` keys cited in `TYPES_AND_STATES.md:318-322` |
| U-7 | One Pythagorean rule/table | calculus `integ_trigpow` vs. internal `trig_identities.cpp` (`k_pythagorean_table`) — relabel C-01, reuse the data table |
| U-8 | Radical-key extraction — **do not merge blindly** | solver C-02 (`cardano_residual_is_zero`) vs. calculus `integ_radical` quotient proof (`S^q = b`): different algorithms, same word “radical” |
| U-9 | `FailureKind` extension decision | calculus `series` / `sum_product` `Divergent` proposals vs. E-01 append list (`ERROR_TAXONOMY.md:51-64`) and `failure_matrix.hpp`; decide status-vs-failure for divergence |
| U-10 | One typed-refusal family | calculus `IntegrationRefusal` pattern vs. `differentiate` / `vector_ops` / `continuity` / `limit` refusals (E-02); include `series` / `sum_product` `NotSupported` mappings |
| U-11 | One seeded property harness | calculus X-06 vs. algebra X-07, engine X-07, internal X-07, solver X-06 — shared PRNG/harness, domain-specific generators |
| U-12 | One `GateReport` / `VerificationReport` | all modules applying T-06; calculus oracle legs (`calc_detail.cpp:244-276`) are one application |
| U-13 | Keep ROM-08 split as documented | `calc_detail` shared scan (integrate/limit) vs. series expansion-point variant (`series.cpp:428-464`) — different predicate, do not merge |
| U-14 | Geometric-reader unification, after reconciliation | `series.cpp:1093` `GeometricReading` vs. `sum_product.cpp:291` `GeoRead` (shift/scale/`scale_unproven`) |
| U-15 | `AttemptScope` / RAII lifetime | calculus T-13 `TrailGuard` as an application of baseline T-07 `AttemptScope` (`TYPES_AND_STATES.md:160-176`), not a new lifetime concept |

## Open items

1. **Global ID registry** before any implementation of
   T-13 / S-06 / X-06 (and any future calculus IDs); cite
   proposals as `ID (module)` until then.
2. **Define the baseline types first** — `CanonicalKey` (T-03),
   `GateReport`/`VerificationReport` (T-06), `AttemptResult`
   (E-03), `ResourceBudget` (T-12), `PowerClass` (T-09) — none
   exists in `include/` or `src/` yet; every calculus block
   that uses them is sequenced behind them.
3. **Decide `Divergent`**: new `FailureKind` (with
   `failure_kind_name` + `failure_matrix.hpp` registration) or
   status-only, consistently across `integrate`, `series` and
   `sum_product`.
4. **X-06 oracle**: indefinite vs. definite face, generator
   definition for the transcendental lattice / fractional
   orders, and the exact status-vs-`FailureKind` assertions.
5. **`vector_ops` assumptions**: public-API design for
   threading `Assumptions` into `gradient`/`jacobian`/`hessian`
   (append-only overloads) before §4 can be implemented.
6. **`diff_core` vs `classify_node` equivalence** (§5): prove
   on the corpus that a first-failure report reproduces
   `classify_node` before deleting the diagnostic dispatch.
7. **`solve_linear_exact` consistency check** (§10): non-pivot
   rows are never checked; add the check or document the
   assumption that callers re-prove the identity.
8. **`CanonBudget` scope** (§17): by-value vs. threaded `&`
   per recursion — state the intended exhaustion semantics.
9. **`RealRootCompleteness` invariant** (§19): state the
   constructive count that would replace the residual-size
   decision, if one is to be made.
10. **Gate-order and row-order pins** for §15 / §18 / S-06
    before extraction: named tests that would fail if a gate
    or row were reordered.
11. **Reconcile the cross-cutting summary table** in
    `docs/architecture/modules/calculus.md` with the per-file
    proposal lines (T-03/C-01, T-12, T-05/E-05 mappings above).
