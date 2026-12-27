# Critical review — module `inequalities` only

Review of `docs/architecture/modules/inequalities.md` and
`docs/architecture/trackers/src-inequalities.md` against the actual
source in `src/inequalities/`. Documentation only: no production,
test, or existing `docs/architecture/` file was modified. This file,
`docs/critical-analysis/reviews/inequalities.md`, is the only output.

## 1. Scope and method

Method: `docs/critical-analysis/PROMPT.md` (read first). Evidence
with `file:line` for every claim below; no claim is made about a
file whose cited code was not read. The prompt's tracker-writing
step was **not** performed: the task constrains the only output to
this review file, so `docs/architecture/trackers/src-inequalities.md`
was read and checked, not edited. `git status --short` was run first:
no tracked modifications (only pre-existing untracked
`coverage-asan/`, `docs/critical-analysis/reviews/`, and two
`tools/mutation/repl_results_*.json`); those were preserved. The
module doc's preamble claim of a pre-existing modification of
`src/inequalities/analysis.cpp` is not visible in the current
`git status` (no `M` entries) — noted, not relied on.

Inventory re-derived, not taken from the module doc:

| Done | File | LOC (`wc -l`) | Read fully? |
|---|---|---|---|
| - [x] | `src/inequalities/analysis.cpp` | 900 | yes, in chunks |
| - [x] | `src/inequalities/inequality.cpp` | 190 | yes, full text |
| - [x] | `src/inequalities/inequality_solve.cpp` | 1,087 | yes, in chunks |
| - [x] | `src/inequalities/transformations.cpp` | 530 | yes, in chunks |

Total 4 files / 2,707 LOC — the module doc's inventory (§§1–4, LOC
table) is correct. Also read in full or in the cited ranges:
`include/symmath/inequalities/{analysis,inequality,inequality_solve,
transformations}.hpp`, `include/symmath/core/{assumptions,failure,
interval}.hpp`, `include/symmath/solver/root_isolation.hpp` (lines
60–80), `docs/architecture/{TYPES_AND_STATES,ERROR_TAXONOMY,
TEST_STRATEGY,ADDENDUM_PER_FILE}.md`, `include-others.md` §§26–29,
`internal.md` T-21 (§§1–2, §38–39), and the SignAnalysis segment of
`tests/inequalities_test.cpp` (lines 130–200). Other modules were
cross-checked by targeted `grep` for the IDs below, not read end to
end; where a cross-module claim rests only on a grep hit, it is
labelled as such. The tracker was checked line by line: 4 rows,
all `- [x]`, LOC correct, but it repeats two factual errors from the
module doc (§4 retry-clear lines, "next-free" registry claim) — see
§4 below.

Proposal bodies reviewed: **8** (§1 A, §1 B, §2 A, §3 A, §3 B,
§4 A, §4 B, §4 C), covering the 4 claimed-new IDs (T-24, T-25, T-26,
P-06) and the reused IDs in the registry table.

## 2. Per-proposal verdicts

| # | Proposal (module section) | Verdict |
|---|---|---|
| 1 | §1 A — **T-24** `SignAlgebra` / proof-carrying `SignVerdict` | **ACCEPT-WITH-CHANGES** |
| 2 | §1 B — **C-07** dispatch tables + **E-02** witness refusal + **T-12** named budget | **ACCEPT-WITH-CHANGES** |
| 3 | §2 A — **T-25** validated constraint construction + total `Relation` tables | **ACCEPT-WITH-CHANGES** |
| 4 | §3 A — **P-06** `SignPremise` publication + `nonnegative(...)` | **ACCEPT-WITH-CHANGES** |
| 5 | §3 B — **E-02** typed refusals + **E-01** kinds + **E-03/S-02** publish pipeline | **ACCEPT-WITH-CHANGES** |
| 6 | §4 A — **E-02** typed `InequalityRefusal` + **E-03** attempt shape (+ S-03, E-01) | **ACCEPT-WITH-CHANGES** |
| 7 | §4 B — **T-26** `RootCertificate` / certified critical boundary | **NEEDS-TEST-FIRST** |
| 8 | §4 C — **E-03** tri-state interval intersection + **P-02** proven emptiness | **ACCEPT-WITH-CHANGES** |

Counts: **ACCEPT 0 · ACCEPT-WITH-CHANGES 6 · REJECT 0 ·
NEEDS-TEST-FIRST 1.** No proposal is outright wrong in direction —
every one targets a defect that exists in the code — but none is
acceptable as written: all four new IDs collide or are mis-registered,
three sketches contain non-compilable or wrong-shaped code, and two
proposals depend on types (`GateReport`, the new `FailureKind`
values) that do not exist yet. No file lacks a section: all 4 files
have §§1–4 with concerns and either a proposal or a grounded
"no proposal" (§2, remaining design). The generic/unproven concerns
are listed in §3.3, not hidden.

### 1. §1 A — T-24 `SignAlgebra` + `SignVerdict` — ACCEPT-WITH-CHANGES

Verified. `combine_product` (`analysis.cpp:449-472`) does lump
`NonNegative`/`NonPositive`/`NonZero` into `all_nonzero = false`
(lines 456–458) and then returns strict `Positive`/`Negative`
whenever `any_strict` is set (lines 471–472): `Positive ×
NonPositive` and `Positive × NonNegative` both return `Positive`
(product can be ≤ 0 / can be 0), and `Negative × NonNegative`
returns `Negative` (product can be 0). `combine_sum`
(`analysis.cpp:418-447`) is sound by inspection (early `Unknown`
for `Unknown`/`NonZero`, family test before strictness), so the
module's "defect survives because the shape looks proved" reading
is right. `Pow` defects verified: `1/2` returns `NonNegative` with
no base check (`:649`); non-integer arm decides by numerator
parity only (`:665`); zero-exponent arm returns `Positive` for a
merely-`Unknown` base (`:655-656`). `sign_of` is the bare
projection `return classify(...)` (`:801-803`), and `kMaxPower`
(`:40`, used at `:111`, `:669`) is a local constant.

Changes required before implementation:

- **Renumber.** T-24 is not next-free: it is used for
  `SimplexTableau` in `linalg.md` §3 and `TrackedValue` in
  `numeric.md` §§6, 10 (`ADDENDUM_PER_FILE.md:32,308-338`).
  The registry's "highest allocated IDs are T-23, S-10, C-08,
  P-05, E-06, X-07" is false against the combined snapshot
  (highest are T-31, S-13, C-10, P-06, E-08, X-09;
  `ADDENDUM_PER_FILE.md:13,40`).
- **The Pow sub-claims are contested by pinned tests, not proven
  bugs.** `tests/inequalities_test.cpp:153` pins
  `sign_of(pow(X(), 0)) == Sign::Positive` for a free symbol, and
  `:143,149` pin `sqrt(2)` / `0^(1/2)` as `NonNegative`. The
  module never mentions these. Changing `x^0`/`(-4)^(1/2)` rows
  is a convention decision (formal real power vs. domain
  existence), not a table-generation exercise; the pinned tests
  must be adjudicated first.
- **Missed defect in the same file.** The `Abs` arm
  (`analysis.cpp:683-687`) returns `Positive` for every argument
  sign except `Zero`/`Unknown` — including `NonNegative` /
  `NonPositive`, where `|x|` can be 0. T-24's tables will not
  fix this; the `Abs` arm needs a `NonNegative` row.
- **T-09 is not drop-in.** The canonical `PowerClass`
  (`TYPES_AND_STATES.md:196-213`) has kinds
  `ZeroBase…/Generic/Unknown` from (base, exponent) expressions;
  it carries no numerator/denominator parity or domain flag, so
  `classify_power(PowerClass, SignVerdict)` as sketched cannot
  decide the `1/2`/denominator-parity cases the proposal cites.
  T-09 must be extended first.
- **Prerequisites absent.** `GateReport` is a sketch only
  (`TYPES_AND_STATES.md:138-158`); no `GateReport`, `GateId`, or
  `BudgetExhausted` exists in `include/` (grep: `BudgetExhausted`
  occurs nowhere in `include/symmath/core/failure.hpp:38-43`,
  which has exactly 4 values). `SignVerdict` must wait for T-06/E-01.
- **Tables not specified.** The sketch gives one product example
  (`Positive × NonPositive → NonPositive`) and no fold/identity
  or empty-input rule for the binary tables replacing the
  n-ary `combine_*` functions (sum identity `Zero`, product
  identity `Positive`/`NonZero`, empty sum currently `Zero`
  at `:435`, empty product `Unknown` at `:470`). Publish all
  49 entries with derivation before coding.

### 2. §1 B — C-07 dispatch + E-02 witness + T-12 budget — ACCEPT-WITH-CHANGES

Verified. Four exhaustive family/subtype switches at
`analysis.cpp:81, 290, 528, 621`; the leaf pass returns only for
`Rational`/`Approximate`/`Constant(π,e)` and falls into
`contains_complex` (`:618`); the compound pass re-enumerates the
same families. The `kStdlib` precedent is real:
`static_assert(... == 40)` at `:316-318`. The double
`Relation` × order table is real: `decide_by_order` at
`:398-412` vs. the inline switch at `:870-877`, and the
structural-equality shortcut does set `exact = true` leaving
`lhs`/`rhs` at `0.0` (`:846-853`). The four witness literals
(`:819, 824, 880, 885`) match the proposed enum.

Changes required:

- **C-07 provenance is false.** There is no C-07 in
  `TYPES_AND_STATES.md`. It was minted independently as
  `AlgebraHead` (`algebra.md` §1), a kind-visitor
  (`internal.md` §4) and a subject dispatch (`engine.md` §2)
  (`ADDENDUM_PER_FILE.md:52,700-730`); inequalities would be a
  fourth meaning. The *pattern* (one table + completeness
  check) can be unified; the table must stay inequalities-local.
- **Sketch is non-compilable.** `HeadKind` has 6 values but
  `static_assert(head_dispatch.size() == kNodeTypeCount)`
  invents `kNodeTypeCount` (no such constant in `include/`) and
  no 6-entry table can cover every family/subtype the four
  switches enumerate. `HeadKind` also lumps `Rational` /
  `Approximate` / `Constant` / `Symbol` into `Scalar`, while the
  handlers still need subtype/FnKind/constant-name checks —
  say so: two-level dispatch, not a single table.
- **T-12 field invented.** The canonical `ResourceBudget`
  (`TYPES_AND_STATES.md:252-274`) has `nodes` / `iterations` /
  `depth`; `.max_integer_power = 64` is not in it. Add the field
  to the registry amendment (other modules already extend the
  fields informally, e.g. `solver.md` §15 `k_max_power_exponent`).
- **Shape conflict with `include-others.md` §26** (see §3.4):
  it proposes `RelationWitness` as a `variant<Rational, Approx>`
  + `GateReport`, inequalities proposes an enum + kept `reason`
  projection. Pick one witness shape.

### 3. §2 A — T-25 validated construction + total `Relation` tables — ACCEPT-WITH-CHANGES

Verified. `make_constraint` copies with no check
(`inequality.cpp:86-92`); `is_valid_constraint` is the separate
predicate (`:82-84`); `transformations.cpp` re-checks it at
`:92, 111, 139, 196, 212, 259, …`. `relation_reverse`
(`:67`) and `relation_negate` (`:79`) fall through to
`return Relation::Equal;` while `relation_symbol` returns `"?"`
(`:18`) and `relation_to_expression` returns `nullopt`
(`:23, 32`). The header already *documents* the `Equal` default
(`inequality.hpp:95-112`), so this is a documented-dangerous
default, not a hidden guess.

Changes required:

- **Renumber.** T-25 is also `BindingSet` in `numeric.md` §3
  (`ADDENDUM_PER_FILE.md:33-35,352-360`).
- **Sketch shape is wrong.** `std::array<std::array<Relation,
  6>, 6> kReverseTable` is a 6×6 binary table; reverse/negate
  are unary functions — `std::array<Relation, 6>` indexed by
  ordinal. Same error propagated into `ADDENDUM_PER_FILE.md:346`.
- **Call-site count understated.** The module says "~15
  internal call sites"; the real count is 23 in
  `src/inequalities/` alone (22 in `transformations.cpp` +
  `inequality.cpp:102`), before tests. Effort is M, not
  "factory S + mechanical migration".
- **Scope gap.** `try_make_constraint` as sketched checks only
  null sides, mirroring `is_valid_constraint`; a forged
  `Relation` value is still representable. Either say so
  explicitly or validate the ordinal.
- **Shape conflict with `include-others.md` §27**: it proposes
  turning `InequalityConstraint` into a `class` with
  `try_make` and making `relation_reverse`/`relation_negate`
  return `std::optional<Relation>` directly (breaking), plus a
  validated `InequalitySystem` factory. Inequalities §2
  explicitly declines the system redesign; the unifier must
  choose struct+factory vs. class (see §5, U-I4).

### 4. §3 A — P-06 `SignPremise` publication — ACCEPT-WITH-CHANGES

Verified. No `nonnegative(...)` predicate exists:
`PredicateKind` ends at `FunctionOf` (`assumptions.hpp:22-40`),
and only `positive(...)` / `nonzero(...)` factories exist
(`assumptions.hpp:213, 218`). `combine_multiplicative` publishes
only strict-`Positive` premises (`transformations.cpp:234-238`);
`power_even_exponent` likewise (`:416-421`); the `=`/`!=` branch
of `absolute_value_expansion` checks `NonNegative` (`:510`) but
publishes no conditions (`:522-525`). `normalize_linear`
publishes discharged (internally decided) signs as conditions
(`:299-309, 336-341`) and `scale_both_sides` never sets
`sign_basis` (`:143-169` vs. `:371`). The `Origin` distinction
is real but the two lambdas at `:319-330` cover only
`Positive` and `Less < 0`, missing `Greater > 0`, `Equal 0`,
and `Nonzero` paths in `sign_from_hypotheses`
(`analysis.cpp:480-497`).

Changes required:

- **Renumber.** P-06 is also `NumericConvergenceProof` in
  `numeric.md` §§1, 5, 6, 8, 9 (`ADDENDUM_PER_FILE.md:58,
  826-834`).
- **Specification gap: what becomes `conditions`?** The sketch
  derives `conditions` from `premises`, but `normalize_linear`
  currently publishes *discharged* premises as conditions.
  If `accepted_premised` republishes discharged premises, the
  provenance bug is renamed, not fixed. State the rule:
  conditions carry `Hypothesis`-origin premises only, or
  conditions keep the current behaviour and premises are
  purely additive provenance.
- **Over-broad short-term claim.** `absolute_value_expansion`
  `<, <=, >, >=` is unconditional for every real radius
  (`transformations.cpp:480-504`); adding a `NonNegative`
  premise there would be wrong. Only `=`/`!=` need it.
- **Impact missing.** Appending `PredicateKind::NonNegative`
  hits `-Wswitch` in `predicate_kind_name`
  (`src/core/assumptions.cpp:13-34`) and every exhaustive
  `PredicateKind` switch (64 `PredicateKind::` uses outside the
  `assumptions` files by grep). The module mentions golden
  tests, not this audit.
- **Alternatives incomplete.** Publishing via existing
  `greater(x, number(0))` / `less(number(0), x)` is correctly
  rejected implicitly (strict), but the module should state
  that no `GreaterEqual` kind exists either — the enum has no
  `GreaterEqual`/`LessEqual` at all.

### 5. §3 B — E-02 typed refusals + E-01 + E-03/S-02 — ACCEPT-WITH-CHANGES

Verified. `refused()` takes `const char*` (`:28-37`); 37
`refused(` call sites (38 grep hits including the definition).
The kind-looseness examples check out: `NotSupported` for
`sign_premise_missing` (`:223`), `multiplier_sign_unknown`
(`:348`), `power_even_requires_nonnegative` (`:400, 411`),
`reciprocal_sign_premise_missing` (`:434, 442`);
`InvalidArgument` for `zero_multiplier_collapse` (`:158`),
`coefficient_vanishes` (`:277, 295, 333`), `exponent_not_odd`
(`:382`). The three hand-built `absolute_value_expansion`
outcomes bypass the helpers (`:489-491, 502-504, 523-525`).

Changes required:

- **The kind mapping is not a free decision.** These literals
  are already pinned in `include/symmath/core/failure_matrix.hpp:297-347`
  with exactly these kinds (`InvalidArgument` for
  `zero_multiplier_collapse`, `NotSupported` for
  `multiplier_sign_unknown`, etc.), and the header of
  `failure.hpp:63-67` makes the matrix the normative owner of
  literals. Moving premises to `NotProven` (E-01) requires a
  matrix batch update first — the module mentions
  `failure_matrix.hpp` only to reject an alternative.
- **Over-claimed S-02/E-03.** The sketch keeps
  `refused(..., echo)` — the failure still echoes the input
  into `result`, which the header documents as deliberate
  D14/FrontierReport precedence (`transformations.hpp:14-25`).
  Routing `absolute_value_expansion` through helpers is not
  the `Propose → Verify → Publish` pipeline (`TYPES_AND_STATES.md:281-288`)
  and no `GateReport` is produced. Rename the claim or do
  the pipeline.
- **Shape conflict with `include-others.md` §29**: it proposes
  `std::optional<InequalitySystem> result` (no echo) +
  `GateReport` + `SignVerdict sign_basis`, and publishing the
  *missing* premise in `conditions` as a retry goal. Pick one
  failure representation (§5, U-I5).
- **"~35" is fine; "every literal needs a kind decision" is
  understated** — the decision is already tabulated; the work
  is E-01 migration of the matrix, not per-site invention.

### 6. §4 A — E-02 typed `InequalityRefusal` + E-03 attempt shape — ACCEPT-WITH-CHANGES

Verified. `collect_critical_boundaries` returns
`std::optional<const char*>` with a `vector*` out-param
(`inequality_solve.cpp:204-206`); the boundary/constant
helpers return `std::optional<std::variant<…, const char*>>`
(`:459, 534, 577`); `inequality_solve_impl` returns a bare
`variant` (`:613`). `failure_kind_for_reason` (`:814-827`)
maps 4 literals to `InvalidArgument`, 2 to `ResourceLimit`,
and everything else — including `critical_root_not_verified`
and `critical_points_not_complete` — plus `nullptr` to
`NotSupported`. The Radicals retry does clear `critical` /
`algebraic_irrational` (`:307-308`, not `:320-321` as cited),
`collect` always returns `true` (`:296`), and `expand(poly)`
is recomputed inside the candidate loop (`:283`).

Changes required:

- **Sketch enumeration is half the literals.** The proposed
  `InequalityRefusal` lists 8 values with a `/* … */`; the
  file has 16 `return "…"` sites plus 3 `std::variant` string
  returns — about 22 distinct literals
  (`inequality_roots_absent`, `critical_isolation_incomplete`,
  `critical_isol_count_mismatch`, `critical_value_not_digitizable`,
  `relation_form_lost`, `variable_not_in_relation`,
  `sample_sign_not_decidable`, …). The "~10 internal return
  sites" in the risk section understates the migration.
- **Invented type.** `AttemptRecord` / `strategies` vector
  appears nowhere in E-03 (`ERROR_TAXONOMY.md:110-128`:
  `AttemptResult<T> { optional<T>, GateReport, FailureKind }`)
  or S-03. Use `AttemptResult` + a defined record, or define
  `AttemptRecord` in the registry first.
- **Dual-channel survives in the sketch.** `ReductionAttempt`
  has both `std::optional<InequalityReductionResult> value`
  and an enum `refusal` "meaningful iff `!value`" — the same
  read-two-fields problem as `RuleOutcome`. Give `refusal` a
  `None` sentinel or use `std::variant`.
- **Budget threading missing.** The first `solve()` uses
  default `SolveOptions()` (`:216-217`, including default
  `ResourceLimits`, `solve.hpp:97-105`); the re-run only
  changes `closed_form` (`:309-313`). The proposal never says
  who owns the limits, so a budget cut still surfaces only
  as `inequality_roots_absent` (`:219`).
- **Shape conflict with `include-others.md` §28** (public
  `variant` outcome + `GateReport` vs. internal enum +
  public `reason` projection; see §5, U-I6).

### 7. §4 B — T-26 `RootCertificate` — NEEDS-TEST-FIRST

The problem is verified: `CriticalBoundary`
(`inequality_solve.cpp:176-182`) is two independent bools;
dedup by `(sort_lo, sort_hi)` is done twice (`:385-395` and
`:685-698`, the second OR-ing `discontinuity`); Sturm-leaf
matching probes with an unrigorous `double` from `n_evaluate`
(`:355-359`), converts with a `const char**` overflow
out-param (`:137-148, 364-367`), and indexes with
`std::size_t(-1)` / `SIZE_MAX` sentinels (`:352-353, 360, 370`).

The fix, however, is **unproven**, which is why this is
test-first rather than accept-with-changes:

- **Rigorous matching is asserted, not shown.** The module
  claims `match_leaf` via `numv_eval`'s error bound will yield
  a named refusal "instead of a possibly wrong pairing by
  unrigorous `double`" — but `numv_eval` is used elsewhere on
  `diff` expressions (`:583, 864`), never shown to bound a
  radical candidate, and no evidence is given that an error
  interval always falls inside exactly one disjoint
  `RationalInterval` leaf. A probe straddling a leaf boundary
  needs a defined outcome; the sketch has none.
- **Existing owners ignored.** `RationalInterval` already
  exists (`include/symmath/core/interval.hpp:32`, validated
  `build()` at `:44`), and `IsolatedRealRoot` already carries
  `RationalInterval interval` + `point_exact`
  (`include/symmath/solver/root_isolation.hpp:64-67`). The
  sketch invents a `Location` variant without citing either.
- **`DistinctSet<CanonicalKey>` is the wrong key type as
  sketched.** `CanonicalKey` is `{hash, structural string}`
  (`TYPES_AND_STATES.md:74-93`) for expression identity;
  boundary dedup is numeric interval equality. Two distinct
  roots sharing an interval, or one root from numerator and
  denominator, need an explicit rule.
- **Prerequisites:** `GateReport` (T-06) does not exist.
  T-26 itself is the only new ID with a single meaning
  (`ADDENDUM_PER_FILE.md:34,362-372`) — keep the number, but
  land the matching experiment first: generate close root
  pairs, show `numv_eval` separates them or refuses, then
  write the certificate type.

### 8. §4 C — tri-state intersection + P-02 proven emptiness — ACCEPT-WITH-CHANGES

Verified — this is the cleanest proposal in the module.
`intersect_intervals` (`inequality_solve.cpp:944-980`)
returns `nullopt` for undecidable comparisons (`:949, 962,
974`) *and* for proven emptiness (`:975, 977`);
`reduce_inequality_system` sets `empty_proven = true` on
`next.empty()` (`:1058-1060`) — so one undecidable pair
empties `next` and publishes a proof of emptiness that was
never proved. The `±∞` claim also checks out: `atom_bound`
returns `false` for extended bounds (`:896`), so
`flatten_pieces` (`:910-935`) rejects full-line pieces, while
`PieceBound.present = false` (`:841-843`) is produced only by
the initial `PieceInterval{}` (`:1024`).

Changes required:

- **"Only when every outcome is ProvenEmpty" needs a precise
  quantifier.** Emptiness of the system requires *every*
  `(current × flat)` pair proven empty; the sketch should
  say that, and define behaviour when `flats_all` is empty
  (currently impossible by construction, but the new code
  must not re-introduce an empty-accumulator proof).
- **`GateId undecidable_gate` is undefined** — no `GateId`
  type exists in `include/`; T-06's sketch names it without
  defining it (`TYPES_AND_STATES.md:138-158`).
- **Mislabelled reuse.** The sketch is a tri-state outcome,
  not E-03's `AttemptResult` (`ERROR_TAXONOMY.md:119-124`).
  Cite E-03 only if the `Intersection` record carries
  `GateReport` + `FailureKind`.
- **Impact missing:** `rebuild_piece` already emits `±∞`
  atoms for no-bounds intervals (`:988-993`); the
  `flatten_pieces` fix must round-trip those, including
  strictness (irrelevant at `±∞`, but state it).

## 3. Problems found

### 3.1 Factually wrong / mis-cited

1. **"Globally next-free" registry claim** (module doc
   registry preamble; tracker preamble): false. T-24 ×3,
   T-25 ×2, P-06 ×2 (`ADDENDUM_PER_FILE.md:32-34, 58`);
   T-26 is the only unique new ID. The stated maxima
   (T-23, S-10, C-08, P-05, E-06, X-07) ignore T-31, S-13,
   C-10, P-06, E-08, X-09 (`ADDENDUM_PER_FILE.md:13, 39-65`).
2. **"All other IDs are reused from the canonical
   catalogues"**: C-07 is in none of them; it is a fourth
   independent mint (§2 above). E-02/E-03/P-03/T-06/S-02/S-03/
   T-03/P-02/X-01/X-02/T-09/T-12 do check out against
   `TYPES_AND_STATES.md`, `ERROR_TAXONOMY.md`,
   `TEST_STRATEGY.md` — except that T-12's canonical sketch
   lacks the `.max_integer_power` field the module proposes.
3. **Retry clear cited as `:320-321`** in §4 concern 2,
   cross-cutting #4, and the tracker: actual `critical.clear()`
   / `algebraic_irrational.clear()` at
   `inequality_solve.cpp:307-308` (`:320-321` is the
   `critical_root_not_verified` return).
4. **Cross-cutting #5 cites `canon_rat_expr` at
   `analysis.cpp:843` / `transformations.cpp:288`**: actual
   `analysis.cpp:838` and `transformations.cpp:283, 367, 475`.
5. **§2 cites `system_from_expression` `:128-154`,
   `collect_constraints` `:117-126`, `system_to_expression`
   `:157-177`**: actual `inequality.cpp:140-160, 123-136,
   162-180` (systematically −12). §4 concern 4 cites
   `flatten_pieces` `:910-941`: actual `:910-935`.
6. **Sketch code that cannot compile / is wrong-shaped**:
   `kNodeTypeCount` (`§1 B`), 6×6 `kReverseTable` / `kNegateTable`
   (`§2 A`), `RationalInterval` used without citing the
   existing `core/interval.hpp:32`, `GateId` / `AttemptRecord`
   used without definition (`§4 A, C`). The module's own
   `ADDENDUM_PER_FILE.md` entry for T-25 repeats the 6×6 error.
7. **Understated migrations**: `§2 A` "~15 call sites" (23 in
   `src/inequalities/`); `§4 A` "~10 return sites" (~22
   literals); `§4 A` refusal enum lists 8 of ~22 literals.

### 3.2 Unproven / unvalidated assertions

1. **Pow domain convention.** §1 treats `(-4)^(1/2) → NonNegative`,
   `(-8)^(3/2) → Negative`, `x^0 → Positive` as soundness bugs.
   They contradict the code's own comments (`analysis.cpp:648,
   652-654`) but are *pinned* by `tests/inequalities_test.cpp:143,
   149, 153` — the module never mentions the tests, so the
   "bug" is unadjudicated. The non-integer arm's domain
   premise (real value exists iff denominator odd or base ≥ 0)
   is implicit in the code, not stated in the module.
2. **Unbounded recursion (§1 concern 6).** `eval_exact` /
   `eval_double` / `classify` / `contains_complex` do recurse
   with no local depth cap (`analysis.cpp:81, 290, 505-513, 528`),
   but the module gives no evidence a deep tree can be
   constructed through the public `Expression` factories
   (depth is enforced at construction elsewhere, S-04). Flag
   as an open question, not a finding.
3. **Kind reclassification (§3 B).** `NotSupported → NotProven`
   for sign premises is asserted as "the distinction E-01
   draws" without checking `failure_matrix.hpp:297-347`, which
   pins the current kinds deliberately, or REPL-corpus
   stability. Test-first gate, not a proven defect.
4. **Rigorous matching (§4 B)** — see §2.7; no experiment.
5. **`combine_sum` soundness** is asserted ("happens to be
   sound"); verified by inspection in this review
   (`analysis.cpp:418-447`), so this one is now proven — the
   module should cite the check, not the appearance.
6. **Cross-cutting #3** ("no typed interval, sign or boundary
   type until the proposal types") is a synthesis claim with
   no `file:line`; `RationalInterval` and `IsolatedRealRoot`
   already exist (§2.7), so as written it is false for
   intervals. Cross-cutting #4's "no mutable globals" was
   verified (`analysis.cpp:217, 227-235` are function-local
   `static const`; `kStdlib` is `static constexpr` at `:309`).
7. **§1 B "two to six heads"**: verified (4, 4, 3, 4) — keep.
   **§3 concern 4** "`simplify` only when `try_rational`
   succeeds" misstates the code: `simplify(coefficient)
   .try_rational()` calls `simplify` unconditionally
   (`transformations.cpp:282`); only the `canon_rat_expr`
   assignment is conditional.

### 3.3 Over-engineering / missing alternatives and impacts

1. **§1 B `HeadKind`** lumps distinct subtypes and still needs
   subtype dispatch inside handlers; the proposal does not say
   what `Other` does in `eval_exact` (currently `nullopt`) vs.
   `classify` (currently `Unknown`) — two different fallbacks.
2. **§4 A `ReductionAttempt`** wraps a value in
   `std::optional` *and* a refusal enum *and* a strategies
   vector for a file whose current shape is a 2-variant;
   alternatives considered do not include the cheaper
   `AttemptResult<InequalityReductionResult>` from E-03.
3. **§4 B `GateReport` inside `RootCertificate`** for an
   internal record: the module does not show which gates
   (rootness? isolation? disjointness?) a certificate needs
   beyond the existing `iso.complete` + substitution proof
   (`inequality_solve.cpp:336-345, 284-289`).
4. **§1 A `SignVerdict::budget_exhausted()`** duplicates the
   `GateReport` it carries; pick one channel.
5. **§3 A alternatives** miss "publish `NonNegative` premises
   only as a new `Assumption` factory without extending
   `PredicateKind` switches first" — i.e. the ordering with
   the `assumptions.cpp` audit.
6. Missing impacts throughout: `failure_matrix.hpp`
   extension for E-01 (§3 B, §4 A), `predicate_kind_name`
   switch fallout (§3 A), pinned-test changes (§1 A), and
   `ResourceLimits` threading (`inequality_solve.cpp:216-217`)
   are absent from the relevant impact sections.

### 3.4 Duplicated / conflicting proposals in other modules

- **IDs**: T-24 ↔ `linalg.md` §3 (`SimplexTableau`), `numeric.md`
  §§6, 10 (`TrackedValue`); T-25 ↔ `numeric.md` §3
  (`BindingSet`); P-06 ↔ `numeric.md` §§1, 5, 6, 8, 9
  (`NumericConvergenceProof`). T-26 unique.
- **C-07**: `algebra.md` §1, `internal.md` §4, `engine.md` §2
  (pattern only; fourth table here).
- **Sign carriers**: T-24 `SignVerdict` (7-value `Sign` +
  `GateReport`, internal) ↔ `include-others.md` §26
  `SignVerdict` (P-03, `sign_of` returns it, public) ↔
  `internal.md` T-21 `RealSignVerdict` (3-state
  ProvenZero/Negative/Positive/Unknown, no weak signs,
  `internal.md:74-91`) ↔ P-03 `TYPES_AND_STATES.md:363-369`.
  `include-others.md` §26 also proposes a different
  `RelationWitness` (`variant<Rational, Approx>` + `GateReport`)
  than §1 B's enum.
- **Constraint face**: T-25 (struct + `try_make_constraint`)
  ↔ `include-others.md` §27 (class + `try_make` +
  `std::optional<Relation>` reverse/negate + C-10).
- **Transformation result**: P-06 `SignPremise` + §3 B
  echo-keeping typed refusals ↔ `include-others.md` §29
  (`optional<InequalitySystem>`, `GateReport`, `SignVerdict
  sign_basis`, publish missing premise as goal).
- **Reduction result**: §4 A internal `InequalityRefusal` +
  `reason` projection + §4 C tri-state `Intersection` ↔
  `include-others.md` §28 T-05 `variant<…, ProvenEmpty>` +
  `GateReport` + `resolved()` requiring `proof.all_proven()`.
  §28's claim that the header does not say whether `==`/`!=`
  are `InvalidArgument`/`NotSupported` is partly answered by
  `failure_kind_for_reason` (`inequality_solve.cpp:816-826`:
  equation → `InvalidArgument`, `!=` → catch-all
  `NotSupported`) — the module should cite that.
- **Roots**: T-26 `RootCertificate` ↔ T-01 `ClosedFormRoot`
  (`TYPES_AND_STATES.md:29-58`, form only) ↔ existing
  `IsolatedRealRoot` / `RationalInterval` (above).
- **Budget**: T-12 `max_integer_power` ↔ `solver.md` §15
  `k_max_power_exponent = 64` (third 64-cap owner);
  E-02/E-03 pattern is shared with algebra/internal/engine
  (pattern merge, per-face enums — not a defect).

## 4. Unification candidates

| # | Candidate | Modules + IDs to merge |
|---|---|---|
| U-I1 | **Renumber the 4 new IDs into one global registry.** T-24 → keep for exactly one of {linalg `SimplexTableau`, inequalities `SignAlgebra`, numeric `TrackedValue`}; T-25 → one of {inequalities, numeric `BindingSet`}; P-06 → one of {inequalities `SignPremise`, numeric `NumericConvergenceProof`}; T-26 is unique but renumber with the batch if the registry is rebuilt (start from the unused T-32, `ADDENDUM_PER_FILE.md:40`). No inequalities proposal should be implemented under a bare colliding ID. | inequalities T-24/T-25/T-26/P-06; linalg T-24; numeric T-24/T-25/P-06 |
| U-I2 | **One sign-proof carrier.** Full 7-value `Sign` + `GateReport` (T-24 / P-03); `include-others.md` §26 adopts it as the public face; `internal.md` T-21 `RealSignVerdict` becomes a 3-state projection for finite-real callers, not a second carrier. | inequalities §1 A (T-24); include-others §26 (P-03/T-06); internal T-21; TYPES_AND_STATES P-03 |
| U-I3 | **C-07 pattern, local tables.** One shared rule (single dispatch table + completeness `static_assert`/property test, X-01/X-07); four separate tables. | algebra C-07 (§1), internal C-07 (§4), engine C-07 (§2), inequalities §1 B |
| U-I4 | **One constraint-construction shape.** Choose struct + `try_make_constraint` (inequalities T-25, additive) *or* class + `try_make` (include-others §27, breaking); keep `InequalitySystem` un-redesigned per inequalities §2's no-proposal justification. | inequalities §2 (T-25); include-others §27 (T-04/C-10) |
| U-I5 | **One `RuleOutcome` failure representation.** Echo-input (current, D14/FrontierReport precedent, §3 B) *or* `optional` result (include-others §29); one premise carrier: `SignPremise` vector (P-06) *or* `GateReport` (T-06) — not both. | inequalities §3 A (P-06), §3 B (E-02/E-03); include-others §29 (P-03/T-06/E-02) |
| U-I6 | **One reduction-result shape.** Internal `InequalityRefusal` (inequalities §4 A) + public `reason` projection *or* public `variant` outcome (include-others §28, T-05); one emptiness rule: tri-state `Intersection` (§4 C) *or* `ProvenEmpty` variant case. Decide `==`/`!=` kinds once against `failure_kind_for_reason`. | inequalities §4 A, §4 C; include-others §28 (T-05/E-01/E-02) |
| U-I7 | **Reuse `IsolatedRealRoot` / `RationalInterval`.** T-26 adds `published` Expression + `discontinuity` + proof on top of the existing interval certificate; do not invent `Location`. Dedup key = interval equality, not `CanonicalKey` hash. | inequalities §4 B (T-26); solver `root_isolation.hpp:64-67`; `core/interval.hpp:32`; T-01 `ClosedFormRoot` |
| U-I8 | **One attempt shape + one matrix-first rule.** `AttemptResult<T>` (E-03) with a single defined attempt-record; all E-01/E-02 migrations go through `failure_matrix.hpp` first (already pinned for transformations, `failure_matrix.hpp:297-347`). | inequalities §4 A (E-03/S-03), §3 B; algebra/internal/engine E-02/E-03 users |
| U-I9 | **`PredicateKind::NonNegative` is inequalities-unique** (no other module proposes it) but its `assumptions.cpp` switch audit is global. Land it as a core change with the switch audit, not inside a module proposal. | inequalities §3 A (P-06); core `assumptions.hpp:22-40` |
| U-I10 | **One `ResourceBudget` field set.** Amend `TYPES_AND_STATES.md:252-274` once with `max_integer_power` (inequalities §1 B) and the solver's `k_max_power_exponent` (§15), rather than per-module fields. | inequalities §1 B (T-12); solver §15 (T-12) |

## 5. Open items

1. Global renumbering decision (U-I1) — blocker for all four
   new IDs; do not implement under bare IDs.
2. T-06 `GateReport` / `GateId` definition and E-01
   `FailureKind` append (`BudgetExhausted`, `NotProven`,
   `Incomplete`) — blocker for T-24, P-06, §4 A/B/C.
3. Pow convention adjudication: `x^0` / `(-4)^(1/2)` /
   `(-8)^(3/2)` vs. pinned tests `tests/inequalities_test.cpp:143,
   149, 153`; and the missed `Abs` weak-sign row
   (`analysis.cpp:683-687`).
4. Full 49-entry `sign_product` / `sign_sum` tables with
   fold/identity rules; T-09 extension for numerator/
   denominator parity.
5. T-26 matching experiment: can `numv_eval` bound a radical
   candidate inside exactly one `RationalInterval` leaf?
   (NEEDS-TEST-FIRST, §2.7.)
6. `failure_matrix.hpp` migration plan for E-01 kind changes
   (§3 B, §4 A); `PredicateKind` switch audit for P-06.
7. `ResourceLimits` threading through
   `collect_critical_boundaries` (`inequality_solve.cpp:216-217`);
   depth-budget reachability question for §1 concern 6.
8. Unify shapes per U-I2–U-I6 before any header change:
   `RelationWitness`, `InequalityConstraint`, `RuleOutcome`,
   `InequalityReductionResult`.

## 6. Verification note

`git status --short` / `git diff` after writing: only
`docs/critical-analysis/reviews/inequalities.md` was created
by this review; the pre-existing untracked entries
(`coverage-asan/`, other agents' reviews, two
`tools/mutation/repl_results_*.json`) were preserved and no
tracked file was modified. Line numbers above were spot-checked
against the cited code after drafting (e.g. `analysis.cpp:449-472,
649, 655-656, 801-803`; `inequality_solve.cpp:307-308, 814-827,
944-980, 1058-1060`; `transformations.cpp:234-238, 416-421`).
