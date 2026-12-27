# ADDENDUM — Per-file proposals: every new proposal ID from the module analyses

**Documentation only. No production or test code was modified.** This addendum consolidates, in one place, every proposal ID *introduced* by the 11 per-module analyses (module docs in `docs/architecture/modules/`, tracker fragments in `docs/architecture/trackers/`), as distinct from the IDs already defined in the baseline catalogues:

- `docs/architecture/TYPES_AND_STATES.md` — T-01…T-12, S-01…S-05, C-01…C-04, P-01…P-03
- `docs/architecture/ERROR_TAXONOMY.md` — E-01…E-05
- `docs/architecture/TEST_STRATEGY.md` — X-01…X-05

A proposal is counted as **new** here only if its originating module doc registers it as new (in its registry / "New proposals" section). Reused baseline IDs are not re-listed. Header halves that a header module (`include-core`) explicitly reuses from a `src/` module are **not** counted as new again — they are cross-referenced under the originating `src/` proposal (see "Header halves" below).

## The central warning: bare IDs collide

The 11 analyses were written in parallel. They minted **81 distinct proposals** but only **44 bare IDs** (T-13…T-31, T-33; C-05…C-10; S-06…S-13; P-04…P-06; E-06…E-08; X-06…X-09). The same bare ID often means **different things** in different modules. Several module docs claim their IDs were "globally next-free" or "start above all previously allocated IDs"; that claim does not hold against the combined snapshot. `T-32` was never minted by any module (a gap, not a proposal).

**Cite a proposal as `ID (module)`, never as a bare ID.** This addendum groups by bare ID precisely so the collisions are visible, and every entry below is one `(ID, originating module)` pair. **Do not implement any of these until the IDs are renumbered into a single global registry** — the collision groups are enumerated in the index below. Priorities and efforts are copied from the primary section of the originating module doc, not re-judged here.

## Index by bare ID

| Bare ID | Distinct meanings | Originating modules (primary sections) |
|---|---|---|
| T-13 | 3 | core (§2), solver (§1), calculus (New proposals) |
| T-14 | 2 | core (§1), solver (§4) |
| T-15 | 2 | core (§6), solver (§17) |
| T-16 | 2 | core (§23), solver (§12) |
| T-17 | 1 | core (§17) |
| T-18 | 3 | algebra (§2), internal (§35), engine (§1) |
| T-19 | 2 | algebra (§10, §14), internal (§3) |
| T-20 | 2 | algebra (§5), internal (§6) |
| T-21 | 2 | algebra (§8), internal (§1) |
| T-22 | 1 | algebra (§8) |
| T-23 | 1 | algebra (§17) |
| T-24 | 3 | linalg (§3), inequalities (§1), numeric (§6, §10) |
| T-25 | 2 | inequalities (§2), numeric (§3) |
| T-26 | 1 | inequalities (§4) |
| T-27 | 2 | include-core (§14), include-others (§13) |
| T-28 | 2 | include-core (§3), include-others (§6) |
| T-29 | 2 | include-core (§5), include-others (§22) |
| T-30 | 2 | include-core (§17), include-others (§19) |
| T-31 | 1 | include-others (§11, §12) |
| T-32 | 0 | *unused — no module minted it* |
| T-33 | 1 | include-core (§18) |
| S-06 | 3 | core (§13), solver (§5), calculus (New proposals) |
| S-07 | 1 | core (§16, §18) |
| S-08 | 1 | core (§14) |
| S-09 | 3 | algebra (§1), internal (§35), engine (§1) |
| S-10 | 2 | algebra (§8), engine (§3) |
| S-11 | 2 | linalg (§6), numeric (§1) |
| S-12 | 2 | include-core (§8), include-others (§1) |
| S-13 | 2 | include-core (§1), include-others (§51) |
| C-05 | 2 | core (§21), solver (§6) |
| C-06 | 1 | core (§31) |
| C-07 | 3 | algebra (§1), internal (§4), engine (§2) |
| C-08 | 1 | algebra (§14) |
| C-09 | 1 | linalg (§5) |
| C-10 | 1 | include-others (§24) |
| P-04 | 1 | core (§5) |
| P-05 | 3 | algebra (§9), internal (§43), engine (§2) |
| P-06 | 2 | inequalities (§3), numeric (§5) |
| E-06 | 1 | internal (§35) |
| E-07 | 1 | numeric (§1, §5) |
| E-08 | 2 | include-core (§10), include-others (§9) |
| X-06 | 3 | core (§20), solver (§14), calculus (New proposals) |
| X-07 | 3 | algebra (cross-cutting), internal (§33), engine (§4) |
| X-08 | 1 | numeric (§1) |
| X-09 | 2 | include-core (§1), include-others (§51) |
| **Total** | **81** | |

**Header halves (not new, not counted).** `modules/include-core.md` §2 (T-13), §4 (T-14), §6 (P-04), §8 (T-15/C-05), §15 (S-06), §16 (T-15), §19 (T-17), §20 (S-07), §22/§25/§26 (C-05), §38 (T-16), §41 (T-15), §43 (S-12) and §21 (X-06) are the header sides of the core module's proposals listed under their `src/core` entries below. `modules/include-others.md` likewise *applies* other modules' new IDs (e.g. T-27 in §13/§14, T-28 in §6/§9, S-12 in §1/§9/§10) — those applications are covered by the include-others entries for that ID, and the `src/` originals remain the definitions.

**Entries flagged ⚠ gap** have no complete before/after/impact/alternatives body in their source module doc; the entry says exactly what the source does contain instead of inventing detail. These are: X-06 (solver), X-08 (numeric), E-07 (numeric, partial), X-07 (internal, partial), T-27 (include-others, partial), C-10 (include-others, partial).

---

# T — types

## T-13 — three different proposals

### T-13 (core) — `AssumptionVerdict`

- **Source:** `modules/core.md` §2 (`src/core/assumptions.cpp`); header half `modules/include-core.md` §2.
- **Before:** `bool has_positive(x)` proves `x > 0` from a declaration or from a single `Greater` rule with a non-negative rational bound (`assumptions.cpp:61-69`), while `has_negative`/`has_nonzero` accept declarations only — the `bool` hides which rule fired and whether the failure is "no declaration" or "inference not applicable". Factories also split between `Result<Assumption>` and bare `Assumption` that accepts null subjects.
- **After:** `struct AssumptionVerdict { bool found; enum class Rule { DirectDeclaration, RationalLiteral, GreaterNonNegativeBound }; const Assumption* witness; }`; `positive_verdict(x)` with `has_positive(x) == .found` as a projection; `greater`/`less`/`equal` become validated `Result<Assumption>` like `injective()`.
- **Short-term:** One new query family; existing `has_*` bodies become one-line projections, behaviour pinned by existing tests first.
- **Long-term:** "Proven by declaration vs by inference" is a field; the `has_positive`/`has_negative` asymmetry becomes data instead of comment folklore, and null-subject factories stop being a per-factory convention.
- **Alternatives:** A `PredicateKind` index — rejected (changes storage, does not fix proof-hiding). Keep `bool` + free-text reason — rejected (E-02 anti-pattern).
- **Priority / effort:** P1 / M.

### T-13 (solver) — `AlgebraicWitness` separation

- **Source:** `modules/solver.md` §1 (`src/solver/algebraic.cpp`).
- **Before:** `AlgebraicNumber::equals` (`algebraic.cpp:129-133`) requires the same minimal polynomial **and** the same isolation interval `lower_ == other.lower_ && upper_ == other.upper_` — mathematical identity conflated with the witness.
- **After:** `struct AlgebraicWitness { Rational lower, upper; std::size_t depth; }` (refineable, replaceable); `operator==` compares the polynomial only; `algebraic_compare` builds fresh witness copies and never mutates the inputs' witnesses.
- **Short-term:** `equals` behaviour kept behind a compatibility wrapper during migration; `algebraic_compare` moves unchanged onto the new type.
- **Long-term:** "Same number" and "same proof" are different questions; tests assert identity on the polynomial alone and separation on witness width.
- **Alternatives:** Keep witness comparison + tolerance — rejected (intervals are exact rationals). Drop the witness type entirely — rejected (bisection state would still leak into the value type).
- **Priority / effort:** P1 / S.

### T-13 (calculus) — `PathScopedTrail`

- **Source:** `modules/calculus.md`, "New proposals" (primary application `modules/calculus.md` §15, `src/calculus/integrate.cpp`).
- **Before:** `calc_integ::IntegrationTrail` is a `std::vector<Expression>` with a linear `expr_equal` scan (`integ_detail.hpp:30`), copied by value on every recursive call (`integrate.cpp:1669,1676,1757`); path-scoping is hand-maintained at each `row_*` call site; `if (calc_integ::on_trail(trail, e)) return std::nullopt;` (`integrate.cpp:1659`).
- **After:** An RAII `TrailGuard` pushes a `CanonicalKey` (T-03) on entry and pops on destruction; `on_trail` becomes a membership query; depth/budget (T-12) live in the same scope.
- **Short-term:** No behaviour change; existing `row_parts` cycle tests pin the same refusals.
- **Long-term:** "Visited" is a type invariant, not a copied vector that can be forgotten.
- **Alternatives:** Keep vector + document — disproved by the `arcsin(x)·cosh(x)` spin recorded at `integrate.cpp:1665`. Global visited set — rejected (crosses independent calls, T-07 lifetime class).
- **Priority / effort:** P1 / M. Risk in source: medium (canonicalisation cost on hot rows).

## T-14 — two different proposals

### T-14 (core) — `CostVerdict` + `FootprintReport`

- **Source:** `modules/core.md` §1 (`src/core/complexity.cpp`); header `modules/include-core.md` §4.
- **Before:** `leaf_count_cost()` is an alias for `node_count_cost()` (not leaves); `evaluate_cost` returns `0` for an empty criterion, and `-1` is overloaded for rejection/overflow; `estimate_footprint` is recursive, unbounded, and undercounts most payloads.
- **After:** `struct CostVerdict { enum class Kind { Value, Rejected, Overflow, NoCriterion } kind; long long value; }` via `evaluate_cost_checked`; `leaf_count_cost` counts arity-0 nodes via the node-properties table; `FootprintReport { bytes, counted/uncounted payload nodes, ResourceBudget }` from an iterative worklist `estimate_footprint(..., ResourceBudget)`.
- **Short-term:** `simplify.cpp` gains a checked variant; existing `long long` callers keep working, but `leaf_count_cost` results change (they were wrong by definition).
- **Long-term:** Rejection, overflow and "no criterion" stop sharing sentinels; budgets become comparable because the report states what was counted and which budget cut it.
- **Alternatives:** `long long` + separate `bool cost_rejected()` — rejected (two queries drift). Count only `Numeric`/`Atomic` leaves — rejected as the primary fix (that is what the `HasChildren` property already encodes).
- **Priority / effort:** P1 / M.

### T-14 (solver) — `NumericProjection`

- **Source:** `modules/solver.md` §4 (`src/solver/numeric.cpp`).
- **Before:** `const bool purely_real = ...; if (!purely_real) continue;` (`numeric.cpp:153-155`) silently drops complex witnesses; first-failure aggregation; `NoBracket` mapped to `InvalidArgument`.
- **After:** `struct NumericProjection { std::vector<BoundedValue> real_roots; std::size_t complex_witnesses_dropped; std::vector<GateResult> gates; }`; pure `project_real_only(const RootsResult&)`. `NoBracket` gains a `BudgetExhausted` (E-01) mapping.
- **Short-term:** `bounded_roots_outcome` keeps its signature and fills the projection counters.
- **Long-term:** "Real-only projection" is a named, queryable operation; callers wanting complex roots call `n_roots` directly.
- **Alternatives:** Add an `im` slot to `BoundedValue` — rejected (real-only contract is deliberate). Keep first-failure aggregation + log — rejected (logging is not a queryable channel).
- **Priority / effort:** P1 / M.

## T-15 — two different proposals

### T-15 (core) — fallible payload accessors

- **Source:** `modules/core.md` §6 (`src/core/expression.cpp`), §11 (`head.cpp`); header halves `modules/include-core.md` §8, §16, §41.
- **Before:** Payload `*_ref()` accessors abort on wrong type (`expression.cpp:405-463`, e.g. `reject_wrong_payload`); non-`try` accessors default-mask wrong type; the payload-init switch is written three times.
- **After:** Additive `std::optional<...> try_numeric_value()`, `try_symbol_id()`, `try_fn_payload()` (copy-returning, not references); `std::optional<Head> try_head(...)` with `head()` kept as the aborting wrapper; construction/copy/move share one payload-init table keyed by `NodeIdentity` (C-05).
- **Short-term:** External consumers switch to `try_*` one call site at a time; no behaviour change for correctly-typed access.
- **Long-term:** Wrong-type access becomes a value, not an abort, so the deserializer and formatters can be made total without pre-validation gymnastics.
- **Alternatives:** Keep abort + document — rejected (leaves the deserializer's abort path in place, S-04). `std::variant` payload — rejected for this increment (layout/ABI change beyond the core module).
- **Priority / effort:** P1 / M.

### T-15 (solver) — `TrigCompleteness` proof carrier

- **Source:** `modules/solver.md` §17 (`src/solver/trig_solve.cpp`).
- **Before:** `gated_family` sets `result.status = value.type() == Rational ? Complete : BranchLimited` (`trig_solve.cpp:197-215`) — completeness derived from the rational *spelling* of the value, not from a proof.
- **After:** `struct TrigCompleteness { enum Kind { RangeProven, ZeroTheorem, HarmonicTheorem, BranchOnly } kind; GateReport gates; bool complete() const; }`; `publish_family(..., TrigCompleteness)` derives `Complete` from the proof kind + gates.
- **Short-term:** `gated_family` builds a `TrigCompleteness` from the existing `proved_out_of_range` / range checks; harmonic/zero folders pass `HarmonicTheorem`/`ZeroTheorem` explicitly.
- **Long-term:** Completeness claims are auditable values; adding a family requires naming its proof kind, and `Complete` can no longer be produced by a rational literal alone.
- **Alternatives:** Rational proxy + debug assert — rejected (debug-only). `std::pair<SolutionSet, CompletenessProof>` everywhere — rejected (proof should travel inside the published result's gate report).
- **Priority / effort:** P1 / M.

## T-16 — two different proposals

### T-16 (core) — typed scalar payloads

- **Source:** `modules/core.md` §23 (`src/core/nodes.cpp`); header half `modules/include-core.md` §38.
- **Before:** `HoldKind` is encoded as a `Rational` child (`nodes.cpp:24-32`, `numeric_value_ref() = NumericValue(static_cast<long long>(kind))`); `hold_kind_of`/`extended_kind_of`/`bool_value_of` default-mask malformed/absent.
- **After:** `std::optional<HoldKind> try_hold_kind(...)`; `Result<Expression> try_piecewise(...)` (odd pair count is a refusal, not a trap); the `Hold` child becomes a typed `HoldKind` payload field after the payload migration; `ExtendedKind`/`RelationKind`/bool accessors gain `try_*` forms.
- **Short-term:** `try_*` accessors land first; factories keep `reject` for invariant sites.
- **Long-term:** `HoldKind` stops being a `Rational` in disguise, and "malformed" stops sharing a value with "absent".
- **Alternatives:** Validate in every factory, keep aborting accessors — rejected (leaves default-masking accessors for existing callers).
- **Priority / effort:** P1 / M.

### T-16 (solver) — `QuadraticField<Q(√D)>`

- **Source:** `modules/solver.md` §12 (`src/solver/recurrence.cpp`).
- **Before:** `struct QuadElem { Rational u, v; }` with free functions `quad_mul(..., const Rational& d)`, `quad_div(..., const Rational& d)` threading the discriminant `d` through every operation.
- **After:** `class QuadraticField { Rational d_; /* invariant: d > 0, not a rational square */ static std::optional<QuadraticField> with_discriminant(Rational); struct Element { Rational u, v; }; add/mul/div/to_expression }` — elements cannot be mixed across fields.
- **Short-term:** `solve_quadratic_irrational` becomes field-local; the `d` parameter disappears inside it.
- **Long-term:** `Q(√D)` becomes reusable for other quadratic-irrational consumers (e.g. `cardano_detail` resolvents), and the verification fallback chain can be a `GateReport` instead of a bool.
- **Alternatives:** Keep free functions + debug assert — rejected (does not stop mixing). General `AlgebraicField` — rejected (premature; only the quadratic case exists).
- **Priority / effort:** P1 / M.

## T-17 — one proposal

### T-17 (core) — `IntervalResult`

- **Source:** `modules/core.md` §17 (`src/core/interval.cpp`); header `modules/include-core.md` §19.
- **Before:** One `std::nullopt` conflates negative exponent, the 1024 cap, zero divisor, imperfect root and empty intersection; `div` masks reciprocal failure with `value_or(Rational{})`. `IntervalRefusal` exists in the header but is never used.
- **After:** `struct IntervalResult { std::optional<RationalInterval> value; IntervalRefusal refusal; }` with `pow(long long, ResourceBudget)` (cap exhaustion maps to `BudgetExhausted`, E-01) and `div` propagating `ZeroInInterval` instead of `value_or(Rational{})`; bare-`optional` methods kept as projections.
- **Short-term:** Existing `optional` callers unchanged; `IntervalRefusal` becomes reachable.
- **Long-term:** "Empty intersection" and "budget cut" stop sharing a sentinel; the cap becomes a budget field, not a file-local constant.
- **Alternatives:** Parallel `last_refusal` global — rejected (mutable global, S-07). Keep `nullopt` + document — rejected (the enum already exists unused).
- **Priority / effort:** P1 / M.

## T-18 — three different proposals

### T-18 (algebra) — `PowerMergePolicy`

- **Source:** `modules/algebra.md` §2 (`src/algebra/arith_fold.hpp`).
- **Before:** `merge_power_factors(..., bool preserve_mul_base, bool absorb_unitary_fractions, bool fold_result)` — three positional bools encode caller identity; swapping two compiles and changes Riccati residual-prover behaviour.
- **After:** `struct PowerMergePolicy { enum MulBase { Fuse, Preserve }; enum UnitaryFractions { Absorb, Keep }; enum Result { FoldEach, Leave }; static fold_product(); static expand_postpass(); }` passed as one named value.
- **Short-term:** Mechanical rename at the four call sites; the two named factories capture the two real policies today.
- **Long-term:** A new caller states its policy by name; "did I pass the Riccati guard?" becomes a type question.
- **Alternatives:** Struct of bools with initialisers — rejected (still positional). Keep bools + assert — rejected (asserts don't help the next caller).
- **Priority / effort:** P1 / M.

### T-18 (internal) — `CanonOutcome` / `CanonResult<T>`

- **Source:** `modules/internal.md` §35 (`src/internal/poly_canon.cpp`), also §31 (`nonzero_canon.cpp`, P1 / M) and §36.
- **Before:** `std::optional<CanonPoly> canon_polynomial(...)` returns `nullopt` for domain, budget and depth failures alike (`poly_canon.cpp:660-672`); `exact_rational_exponent` calls unbounded `full_simplify` per exponent with no budget.
- **After:** `CanonResult<T> { std::optional<T> value; CanonRefusal refusal; }` with `CanonRefusal { None, NonPolynomializable, BudgetExhausted, DepthExceeded, ExponentCap, HypothesisMissing }` (E-06); `exact_rational_exponent` takes a `CanonBudget&` and returns `CanonResult<Rational, CanonRefusal>`; `nonzero_item` is removed in favour of `nonzero_canonical`.
- **Short-term:** `CanonResult` added beside the `optional` signatures, migrated one caller family at a time (equivalence first).
- **Long-term:** Every canonicalisation refusal is queryable; the private `rat_*` names are deleted in favour of `canon_rat_*`.
- **Alternatives:** `nullopt` + thread-local "last refusal" — rejected (hidden state, same class as the scratch buffers). Encode in `reason` strings — rejected (E-02).
- **Priority / effort:** P0 / L (§35); P1 / M (§31).

### T-18 (engine) — `StopRecord` / `IterationStop`

- **Source:** `modules/engine.md` §1 (`src/engine/composition.cpp`); header parts §7–§8.
- **Before:** Parallel stop tuples: cycle is `converged=false` with `failure=None` (`composition.cpp:147-149`) while ceilings are `ResourceLimit`; pure `nest`/`nest_list` duplicate the budgeted cores unbounded; `TermApplyOutcome` has only a `converged` bool and `rounds_used`.
- **After:** `enum class StopCause { FixedPoint, PredicateFalse, Cycle, IterationCeiling, NodeCeiling, MemoryCeiling, NullStep, InvalidInput }`; `struct StopRecord { StopCause cause; std::optional<BudgetId> budget; long long steps_used; }` with `converged()`/`failure()` **derived** from it (cycle → `Incomplete`, ceilings → `BudgetExhausted`); pure faces project `._expression` from `*_core` (S-09).
- **Short-term:** `*_core` functions become projections over one `StopRecord`; existing fields stay as derived accessors, goldens keep compiling.
- **Long-term:** "Why did this stop?" is a typed question shared by `transform`, `rewrite` and beta reduction, and E-01 migration at ~30 sites is mechanical.
- **Alternatives:** Keep `converged` + `FailureKind` + `reason`, document the cycle case — rejected (the tuple itself is the defect). A `std::map` of gates (T-06 only) — deferred (minimal honest shape first).
- **Priority / effort:** P1 / L.

## T-19 — two different proposals

### T-19 (algebra) — `RationalFunction`

- **Source:** `modules/algebra.md` §10 (`polynomial.cpp`), §14 (`simplify_detail.cpp`), §15 (header half).
- **Before:** Three bare representations: `KFrac { CanonPoly num, den; /* never zero — by comment */ }` and `PVoly` in `polynomial.cpp`, `RatFn` in `simplify_detail.hpp:96`, plus `RationalSlice`.
- **After:** One value type `RationalFunction` (template over coefficient type, `den != 0` invariant, `reduced()` as a recorded gate); `KFrac` → `RationalFunction<CanonPoly>`, `PVoly` → `UnivariatePolynomial<RationalFunction<CanonPoly>>`, `RationalSlice` → `UnivariatePolynomial<Rational>`; atom sets via C-08 `DistinctAtomSet`.
- **Short-term:** `KFrac` becomes a `RationalFunction` alias with the `den != 0` invariant checked in the factory; `pv_*` keeps its names.
- **Long-term:** Parametric gcd, `RatFn` and `RationalSlice` share one reduction/division implementation instead of three.
- **Alternatives:** Keep three representations + document boundaries — rejected (they already drift: `kf_den_is_one` vs `rf_den_is_one` vs `poly_is_unit`).
- **Priority / effort:** P1 / M (§10, §14); P1 / S (§15 header).

### T-19 (internal) — explicit `AtomRegistry`

- **Source:** `modules/internal.md` §3 (`src/internal/atom_intern.hpp`); also §35.
- **Before:** `AtomId atom_intern(std::string_view)` → `AtomInterner::global()` — a process-global function-local static interner, monotonic never-reused IDs, no eviction; `key_of` calls `reject()` on out-of-domain ID.
- **After:** `struct AtomRegistry { ... };` owned by the caller (typically a `CanonBudget` scope or a test fixture); free functions take `AtomRegistry&`. The global becomes a thin `process_registry()` shim for the embedder profile, deleted once callers migrate.
- **Short-term:** Registry is injectable into `poly_canon` tests (deterministic IDs, no cross-test contamination).
- **Long-term:** Interning is lexical state (T-07), not process state.
- **Alternatives:** Thread-local interner — rejected (hides the global, still not testable). Keep global + comment — rejected (current state).
- **Priority / effort:** P1 / L.

## T-20 — two different proposals

### T-20 (algebra) — `Factorization`

- **Source:** `modules/algebra.md` §5 (`src/algebra/expand_factor_detail.cpp`), header half §6, consumer §7.
- **Before:** `std::optional<FactorResult> factorize(const CanonPoly&, CanonBudget&, const char** abort_reason)`; callers recover the reason via `bool* truncated` + `const char* abort`; `FactorResult` has no completeness field; `factor.cpp` invents `FactorFail` to recover a lost distinction.
- **After:** `struct Factorization { Rational content; std::vector<FactorPiece> pieces; bool complete; FactorRefusal refusal; }` (invariant: pieces pairwise-distinct, primitive, `content · ∏ pieces^exp == input` when complete); `factorize(..., BudgetLedger&)` with no out-params; `FactorResult` kept as a projection.
- **Short-term:** `factorize` returns `Factorization` internally; `FactorFail` and the `bool*`/`const char**` threading disappear.
- **Long-term:** "Partially factored" is unrepresentable as success: `factor()`'s identity fallback is triggered by `!complete`, not by a reinterpreted `nullopt`.
- **Alternatives:** Keep `nullopt` + struct out-param — rejected (the current `FactorFail` pattern, one more invented kind per caller).
- **Priority / effort:** P1 / M (§5, §7); P1 / S (§6 header).

### T-20 (internal) — single `GaussianRational`

- **Source:** `modules/internal.md` §6 (`complex_rules.cpp`), §20–§22 (`gauss_detail.*`, `gauss_rat.hpp`).
- **Before:** Two divergent `Q(i)` arithmetics: `gauss_detail` (`struct Gauss { Rational re, im; }` with public mutable fields) and `gauss_rat` (a `std::pair` API, magic `depth >= 8` cap, `expr.args()` walks); `gauss_pow` returns an `optional` that can never be `nullopt`.
- **After:** One `GaussianRational` owner (private fields, factories `from_pair`/`from_rational`/`imaginary`, `pow(unsigned)` returning directly, `inv()` returning `CanonResult<...>` with `CanonRefusal::ZeroDivisor`); `Gauss`/`GaussRat`/`gauss_of` become forwarding wrappers, then are deleted; `GaussianRational::try_from_expression(expr, CanonBudget&)`.
- **Short-term:** `complex_rules.cpp` migrates first; `gauss_pow` callers drop dead `if (!result)` checks.
- **Long-term:** `Q(i)` has one representation and one depth policy (T-12).
- **Alternatives:** Keep both types — rejected (they already diverged: depth cap only in `gauss_rat`).
- **Priority / effort:** P1 / M.

## T-21 — two different proposals

### T-21 (algebra) — `FieldElement<F>`

- **Source:** `modules/algebra.md` §8 (`src/algebra/groebner.cpp`).
- **Before:** `struct Coeff { bool gf; long long prime; long long mod; Rational rat; }` — every operation re-derives "which field am I in?" from `a.gf`, with no prime-match check and `coeff_inv` assuming `a.mod != 0`.
- **After:** `template <class Field> struct FieldElement;` with `QQElem = FieldElement<QqField>` and `GfElem = FieldElement<GfField>` (prime in the `Field`, residue in `[0, p)`); coefficient operations are `FieldElement` methods, not free functions keyed on `bool gf`.
- **Short-term:** `Coeff` operations become methods; `Poly` gains a `check_order()` debug assert first, then becomes `OrderedPoly` (T-22).
- **Long-term:** Mixed-field arithmetic is a compile error.
- **Alternatives:** `assert(a.prime == b.prime)` — rejected (the current `bool gf` discipline with asserts).
- **Priority / effort:** P1 / L (bundled with T-22/S-10 in §8).

### T-21 (internal) — `RealSignVerdict`

- **Source:** `modules/internal.md` §1 (`ast_args.cpp`), §38 (`positivity.hpp`), §39.
- **Before:** Two-call precondition protocol: `finite_real_sign` is documented "Precondition: `is_finite_real_term`" but re-derives sign with its own rules and returns `nullopt` for `Add`/non-literal bases; `provably_positive_core` returns `bool`, conflating "unknown", "negative" and "not a proof by this rule", and diverges between callers (`limit_detail` adds `exp(u)`, `format` does not).
- **After:** `struct RealSignVerdict { enum Kind { ProvenZero, ProvenNegative, ProvenPositive, Unknown } kind; }`; total `real_sign(const Expression&)` with no precondition; `provably_positive(..., Assumptions&)` returns a `RealSignVerdict` with the `exp(u)` extension as an explicit `SignPolicy` parameter.
- **Short-term:** `power_rules.cpp` / `extended_product_value` call one function; the `bool` wrapper is retained.
- **Long-term:** Sign reasoning is a value, not a two-call protocol; positivity is one verdict with a policy.
- **Alternatives:** Keep the pair + document harder — rejected (the precondition is exactly what callers get wrong). A bare `Sign` enum — rejected (still cannot say *why* unknown).
- **Priority / effort:** P1 / M.

## T-22 — one proposal

### T-22 (algebra) — `OrderedSparsePoly`

- **Source:** `modules/algebra.md` §8 (`src/algebra/groebner.cpp`).
- **Before:** `using Poly = std::vector<Term>;` with the invariant ("sorted decreasing by the current order", `:176-178`) maintained by hand in `add_poly`/`mul_term`/`monic_poly` and never checked; the same `Poly` value is valid under one order and meaningless under another.
- **After:** `template <class Elem, MonomialOrder Order> class OrderedPoly` — construction asserts descending order; `front()` is the leading term by construction; `Ctx` becomes `GroebnerComputation` (S-10).
- **Short-term:** `check_order()` debug assert first, then the wrapper.
- **Long-term:** The leading term is a field of the value, not a convention about `front()`; the order invariant that `normal_form`/`s_polynomial` depend on is structural.
- **Alternatives:** Keep `Poly` + document harder — rejected (the invariant is load-bearing).
- **Priority / effort:** P1 / L (bundled with T-21/S-10 in §8).

## T-23 — one proposal

### T-23 (algebra) — `EulerForm`

- **Source:** `modules/algebra.md` §17 (`src/algebra/trigonometric.cpp`).
- **Before:** Loose `EulerShape` struct `{ coefficient, inverted_i, circular, alternating, angle, scale }`; `addition_formula` assembles the trig tree twice (`to_trig_tree` calls `assemble_trig` at `:826`).
- **After:** `class EulerForm` with `static std::optional<EulerForm> parse(...)` checking `coefficient == 1/2` and `inverted_i == (circular && alternating)` inside the factory; `to_trig()` needs no re-validation; parse once.
- **Short-term:** The double assembly dies; the `EulerShape` logic is local to this file.
- **Long-term:** An `EulerForm` is proof-carrying: `to_trig` cannot be called on an unvalidated shape.
- **Alternatives:** Keep struct + double call — rejected (the "validate by re-running" pattern P-01 forbids).
- **Priority / effort:** P1 / M.

## T-24 — three different proposals

### T-24 (linalg) — `SimplexTableau` invariant wrapper + `PivotDecision`

- **Source:** `modules/linalg.md` §3 (`src/linalg/lp_detail.cpp`), header half §4.
- **Before:** `pivot()` silently returns without touching `basis` on a failed inverse (`lp_detail.cpp:104-105`) inside `run_simplex`'s uncapped `while (true)` (`:189-197`) — a hang; `choose_entering`/`choose_leaving` use `-1` sentinels; `SimplexTableau` members are public, invariants live in comments.
- **After:** `class SimplexTableau` with `static build(...)` checking sizes, atomic `apply_pivot(...) -> PivotOutcome { Applied, ZeroPivot, RowWidthMismatch }`, `read_solution()` returning a plain value (invalid basis unrepresentable); `struct PivotDecision { std::optional<std::size_t> entering, leaving; }`; `run_simplex(..., SimplexBudget)` with exhaustion → `LpOutcome::BudgetExhausted` (E-01).
- **Short-term:** Local to the simplex kernel and its two callers; `build_standard_form` size checks turn out-of-bounds into refusals.
- **Long-term:** A malformed tableau is unrepresentable and a failed pivot is a typed outcome instead of a hang.
- **Alternatives:** Iteration counter only — rejected (bounds the hang, not the silent no-op). `optional` returns only — accepted as first increment, rejected as end state. `read_solution` returning `nullopt` on invalid basis — rejected (invents the failure mode the invariant removes).
- **Priority / effort:** P1 / S (wrapper + `PivotDecision`); P2 / S (budget parameter).

### T-24 (inequalities) — `SignAlgebra` + proof-carrying `SignVerdict`

- **Source:** `modules/inequalities.md` §1 (`src/inequalities/analysis.cpp`).
- **Before:** `combine_product` lumps `NonNegative`/`NonPositive`/`NonZero` into one flag and returns strict `Positive`/`Negative` ignoring weak factors (`analysis.cpp:449-472`); the `Pow` case returns `NonNegative` for `x^(1/2)` without checking the base and decides non-integer exponents by numerator parity only; `Unknown` conflates the `kMaxPower` budget, complex domain and missing hypothesis.
- **After:** Total generated 7×7 tables `sign_product`/`sign_sum` (exhaustively unit-tested); internal `SignVerdict { Sign sign; GateReport proof; bool budget_exhausted(); }` with `classify_power(PowerClass, SignVerdict)` (T-09); public `sign_of` unchanged as a projection.
- **Short-term:** No public-API break; `classify`'s `Pow` arm becomes a `PowerClass` lookup, so the `1/2`/denominator-parity/unknown-base cases become table rows.
- **Long-term:** Every sign consumer can ask *why*: `transformations.cpp` distinguishes "budget cut" from "no hypothesis" (P-06); strictness stops being a convention of one function.
- **Alternatives:** Fix the flags locally in `combine_product` — rejected (the same flag style lives in `combine_sum` and the `Pow` arm). Keep bare `Sign` + `const char*` reason — rejected (E-02). Make `Sign` itself carry the proof — rejected (it is a lattice key; the verdict wrapper keeps the lattice pure).
- **Priority / effort:** P0 / M.

### T-24 (numeric) — `TrackedValue` / `ErrorBound`

- **Source:** `modules/numeric.md` §6 (`src/numeric/optimize.cpp`, P1 / S), §10 (`src/numeric/transcendent.cpp`, P1 / M).
- **Before:** `Approximation` construction publishes `decimal_unit(digits)` as an `Estimated` bound indistinguishable from a proven half-width; `NumvTrack` is three states (exact/approx/complex) plus a `const char* method`, and `numv_combine`'s `default:` performs division for any other operator (`transcendent.cpp:588`).
- **After:** `struct ErrorBound { magnitude; BoundKind kind; enum Origin { Truncation, Rounding, Sampling, Resolution, Extrapolation } origin; }`; `struct TrackedValue { std::variant<Rational, double, std::pair<double,double>> value; ErrorBound bound; MethodId method; }` (exact = `Rigorous` bound of magnitude zero; complex = value with a modulus bound); `numv_combine(Op { Add, Sub, Mul, Div }, ...)`, no `default` division.
- **Short-term:** One face (`optimize`) first; `NumvTrack` is internal to its TU, so the public `NumvEvaluated` shape is unchanged.
- **Long-term:** "Estimated" stops being a free-form label — every estimated bound states what it estimates and why; track transitions (exact+exact stays exact) become type-level.
- **Alternatives:** Keep `Approximation` + comment distinguishing resolution from proof — rejected (the field already carries both). Use `BoundKind::Unknown` for the resolution radius — rejected (origin, not kind, is the fix). Keep `Frac` for speed — deferred (measure first).
- **Priority / effort:** P1 / S (§6); P1 / M (§10).

## T-25 — two different proposals

### T-25 (inequalities) — validated `InequalityConstraint` construction

- **Source:** `modules/inequalities.md` §2 (`src/inequalities/inequality.cpp`).
- **Before:** `make_constraint` builds `InequalityConstraint` with no validation, forcing every consumer to call `is_valid_constraint` separately; `relation_reverse`/`relation_negate` fall through to `return Relation::Equal` for out-of-enum input.
- **After:** Additive `std::optional<InequalityConstraint> try_make_constraint(...)` (null sides → `nullopt`); `constexpr std::array<std::array<Relation,6>,6> kReverseTable` / `kNegateTable` with `static_assert`s and `try_relation_reverse`/`try_relation_negate` table lookups — no guess default.
- **Short-term:** Internal callers migrate to the `try_` forms, deleting repeated `is_valid_constraint` guards; legacy faces remain, documented as total only on valid enum values.
- **Long-term:** An invalid constraint is unrepresentable at the construction site; the reverse/negate tables are exhaustive-testable (6 values, X-01).
- **Alternatives:** Make `make_constraint` return `optional` directly — rejected (published `SYMMATH_API` face; additive-only house rule). Validating constructor — rejected (aggregate-style struct used with default initialisation; a factory is least invasive). Keep `return Relation::Equal` + comment — rejected (that is the `sign_name` honesty problem, and the table removes the need for a default).
- **Priority / effort:** P1 / M (factory S; migrating ~15 call sites is the rest).

### T-25 (numeric) — `BindingSet`

- **Source:** `modules/numeric.md` §3 (`src/numeric/num_detail.hpp`).
- **Before:** Bindings are an untyped `std::vector<std::pair<Expression, Rational>>`; lookup scans with `expr_equal`, first match wins, duplicates silently tolerated (`num_detail.cpp:948`); three binding representations exist in the module.
- **After:** `class BindingSet { static std::optional<BindingSet> from(std::vector<std::pair<Identifier, Rational>>); std::optional<Rational> at(Identifier) const; }` — keyed by symbol identity, inserted once, built once per attempt; `sample_double_with(..., const BindingSet&)`; `ode.cpp`/`optimize.cpp` take a `BindingSet` adapter.
- **Short-term:** One header change plus three call sites; construction cost moves from per-sample to per-attempt.
- **Long-term:** Shadowing/duplicates become unrepresentable, and the "no variable" sentinel can be replaced by an explicit `std::optional<Identifier>`.
- **Alternatives:** Keep the vector + document first-wins — rejected (the documentation is the bug class). Key by `Expression`, sort/dedupe at lookup — rejected (still a scan, no invariant at construction).
- **Priority / effort:** P2 / S.

## T-26 — one proposal

### T-26 (inequalities) — `RootCertificate` / certified critical boundary

- **Source:** `modules/inequalities.md` §4 (`src/inequalities/inequality_solve.cpp`).
- **Before:** `CriticalBoundary` is two bools (`point_exact`, `discontinuity`) plus `sort_lo`/`sort_hi`; matching uses an unrigorous `double` probe with `std::size_t(-1)` sentinels (`:352-378`); dedup is done twice (`:385-395`, `:685-698`).
- **After:** `using Location = std::variant<Rational, RationalInterval>` (exact vs isolated, not a bool); `struct RootCertificate { Location location; Expression published; bool discontinuity; GateReport proof; }`; one `merge_boundaries` via `DistinctSet<CanonicalKey>`; `match_leaf` via `numv_eval` with an error bound.
- **Short-term:** The two dedup loops become one merge; a close pair of roots yields a named refusal instead of a possibly wrong pairing.
- **Long-term:** A boundary is a certificate, not a record: sampling, run-merging and discontinuity handling all read `location`/`discontinuity`/`proof`.
- **Alternatives:** Keep `CriticalBoundary` + comments — rejected (the bools are the representation that let two dedup loops disagree). Match by sorting `double` probes — rejected (the current ambiguity source). Reuse `ClosedFormRoot` (T-01) directly — rejected (a root *form* carries no isolation interval or discontinuity flag).
- **Priority / effort:** P1 / M.

## T-27 — two different proposals

### T-27 (include-core) — `ValidatedHead`

- **Source:** `modules/include-core.md` §14 (`include/symmath/core/head.hpp`).
- **Before:** Accessors fabricate sentinels — `structural_type()` returns a `Rational` identity for non-structural heads, `symbolic_name()` an empty `Identifier`, `functional_term()` a null `Expression` (`head.hpp:51-61`); state is four parallel fields discriminated only by `kind_`.
- **After:** `using Head = std::variant<StructuralHead, SymbolicHead, FunctionalHead>` — exactly one payload, exactly one kind, no sentinel defaults; `std::optional<NodeIdentity> structural_type(const Head&)`.
- **Short-term:** The three `HeadKind`-guarded factories stay; accessors become `optional`-returning free functions.
- **Long-term:** "What kind of head is this?" is a type question; the rule engine stops pattern-matching on fabricated `Rational` identities.
- **Alternatives:** Keep fields + document "check `kind()` first" — rejected (the sentinel defaults punish exactly that convention). Add a `bool is_structural()` per kind — rejected (three booleans still do not make the payload safe to read).
- **Priority / effort:** P1 / M.

### T-27 (include-others) — `Variable` branded type ⚠ partial

- **Source:** `modules/include-others.md` registry + §13 (`calculus/integrate.hpp`) and §14 (`calculus/limit.hpp`). There is no single standalone section defining `Variable`; the registry definition is the proposal, and §§13–14 show its two uses.
- **Before (as sketched in §13/§14):** `IteratedRange`/`LimitPoint` take a bare `Expression` as the iterated variable, so nothing says it must be a symbol, and duplicate range variables are only caught by runtime checks.
- **After (as sketched):** `IteratedRange { Variable variable; Expression lower, upper; }` and `LimitPoint { Variable variable; Expression target; Direction direction; }` — a variable is a symbol (or a declared function head), never a bare `Expression` callers must re-check for atom-ness; duplicate variables become an `InvalidArgument` + `LimitRefusal::DuplicateVariable` at validation.
- **Short-term:** `resolved()` semantics in §13/§14 change to gate-derived; `has_value()` carries the old value-only reading.
- **Long-term:** Range-variable validation is uniform instead of per-face; the duplicate-binding protection `integrate` learned is shared by nested/multivariate limits.
- **Alternatives:** Keep raw `Expression` inputs — rejected (header comments admit null is ambiguous). Keep the comment about ignored assumptions — rejected (S-12).
- **Priority / effort:** P1 / M (§13, §14). *No standalone before/after for the `Variable` type itself is given in the source — only its two application sketches.*

## T-28 — two different proposals

### T-28 (include-core) — `AttributeSet`

- **Source:** `modules/include-core.md` §3 (`include/symmath/core/attributes.hpp`).
- **Before:** `SymbolAttributes` stores a plain `std::vector<Attribute>` (`:89`) with duplicates and unspecified order; only `with()` dedupes, so constructor-built and `with()`-built sets have different invariants.
- **After:** A `std::uint32_t` bitmask over the append-only enum: `has`/`with`/`without` as bit tests, `attributes()` as a derived sorted projection.
- **Short-term:** `with`/`without`/`has` keep their signatures.
- **Long-term:** Attribute sets become a value with one invariant; dispatch tests bits instead of scanning vectors.
- **Alternatives:** Sort-and-unique in the constructor — rejected (preserves the vector's mutable-looking surface and still needs a canonical order). Keep the vector + document "no duplicates" — rejected (documentation is the failure mode that produced the split).
- **Priority / effort:** P2 / S.

### T-28 (include-others) — `QueryResult<T>`

- **Source:** `modules/include-others.md` §6 (`algebra/polynomial.hpp`), also §9, §22, §44.
- **Before:** Four absence encodings in one file — `optional` (`:77-88`), empty vector (`:90-109`), null `Expression` (`:164-179`), tri-state `DegreeResult` (`:193-198`); `SquareFreeResult` defaults `failure` to `NotSupported`.
- **After:** `template <class T> struct QueryResult { std::variant<std::monostate /*Absent*/, NotInDomain, T> value; FailureKind failure; const char* reason; bool found()/absent()/not_in_domain(); }`; `DegreeResult` becomes `std::variant<NotPolynomial, ZeroPolynomial, long long>`; `SquareFreeResult.failure` default → `None` (E-05).
- **Short-term:** Additive wrapper; pure faces keep signatures during migration (wrapper built from them).
- **Long-term:** Every query face can share T-28, ending the null/empty/optional/bool patchwork.
- **Alternatives:** Keep `DegreeResult` as-is — rejected (the 4-state encoding is a latent bug, not style).
- **Priority / effort:** P1 / M.

## T-29 — two different proposals

### T-29 (include-core) — `ConstantKind`

- **Source:** `modules/include-core.md` §5 (`include/symmath/core/constants.hpp`).
- **Before:** `pi()`/`euler()`/`imaginary_unit()` pass string literals to `constant()` (`:16, :22, :29`); `is_constant_named` takes a free `string_view`, so a user constant can impersonate a mathematical one.
- **After:** `enum class ConstantKind { Pi, Euler, ImaginaryUnit }` (append-only); `Expression constant_of(ConstantKind)` as the sole constructor for math constants; `std::optional<ConstantKind> constant_kind_of(const Expression&)`; `is_constant_named` stays as a spelling projection.
- **Short-term:** `pi()`/`euler()`/`imaginary_unit()` delegate to `constant_of`; no call-site changes.
- **Long-term:** "Is this `pi`?" becomes a type question; user constants cannot impersonate mathematical ones.
- **Alternatives:** Keep strings + enumerating test — rejected (pins today's spellings, does not stop a new stringly constant). A `bool is_pi()` per constant — rejected (N predicates for one enum).
- **Priority / effort:** P2 / S.

### T-29 (include-others) — factory-only, kind-variant `Pattern`

- **Source:** `modules/include-others.md` §22 (`engine/patterns.hpp`).
- **Before:** `Pattern` is a public aggregate with 11 fields of which any kind uses 2–3 (`:44-60`), so nonsense patterns are constructible; `pattern_equal` ignores predicates while `pattern_equality` is tri-state.
- **After:** `class Pattern` with a private `std::variant` of one struct per `PatternKind` (`Any`, `OfType`, `Variable`, `Conditional`, …); construction only through factories, fields as private accessors; `pattern_equal` removed in favour of tri-state `pattern_equality()`; `MatchResult::bind` detects duplicate names instead of silently keeping the first.
- **Short-term:** Direct aggregate constructions migrate to factories (the header already recommends them).
- **Long-term:** Nonsense patterns are unrepresentable; `pattern_equality` is the single comparison.
- **Alternatives:** Keep the aggregate + document the fields — rejected (the aggregate *is* the bug; factories already exist).
- **Priority / effort:** P1 / L.

## T-30 — two different proposals

### T-30 (include-core) — `ValidatedIndex`

- **Source:** `modules/include-core.md` §17 (`include/symmath/core/index.hpp`).
- **Before:** `struct Index { IndexKind kind; long long start, stop; }` is a public aggregate with freely writable fields; `span(from, to)` accepts negative bounds with no contract.
- **After:** Sealed `class Index` with validated factories: `static Result<Index> position(long long n)` (`n >= 1`), `from_end`, `all()`, `span(from, to)` (from/to ≥ 1; `from > to` = empty, documented); private fields, accessors.
- **Short-term:** Additive accessors; `index_equal` unchanged.
- **Long-term:** An `Index` value cannot describe an invalid address; the negative-`span` question gets an answer in the type.
- **Alternatives:** Keep the aggregate, validate in extraction — rejected (the current split duplicates the contract per consumer). Document negative bounds as errors — rejected (documentation does not stop aggregate construction).
- **Priority / effort:** P2 / S.

### T-30 (include-others) — one unified `Callback`

- **Source:** `modules/include-others.md` §19 (`engine/composition.hpp`), also §8 (`algebra/simplify.hpp`, P1 / M), §20, §23.
- **Before:** Four callback models coexist: `RewriteFunctor` (function pointer + `void* context`) vs legacy `std::function` aliases (`ExprFunction`, `ExpressionPredicate`, …) in `composition`/`rules`/`patterns`; `SimplifyOptions`' empty-`transformations` ⇒ scope-default fallback lives in a comment.
- **After:** `template <class Sig> struct Callback { Ret (*fn)(Args…, void*); void* ctx; }` generalising `RewriteFunctor`; `std::function` adapters remain only at the boundary for user lambdas; `SimplifyOptions` becomes a small class with `with_scope`/`with_transformations` mutually exclusive at construction.
- **Short-term:** Callback types change representation; `std::function` adapters keep lambdas working.
- **Long-term:** The engine's callback cost is the same as `simplify`'s (no per-call allocation), and the scope/fallback interaction is unrepresentable.
- **Alternatives:** Keep `std::function` — rejected (`simplify.hpp` already measured the cost and replaced it).
- **Priority / effort:** P2 / L (§19); P1 / M (§8 application).

## T-31 — one proposal

### T-31 (include-others) — `ComponentwiseResult<T>`

- **Source:** `modules/include-others.md` §11 (`calculus/continuity.hpp`, P1 / S), §12 (§12, P1 / M), §14, §18.
- **Before:** Five hand-copied `prefix + blocked_at + reason + ComponentBlockCause` result shapes (`DerivativeVectorResult`, `LimitVectorResult`, `GradientResult`, `JacobianResult`, `HessianResult`, `VectorFieldOutcome`); `classify_from_sides` takes raw `Expression`s where null means "not measured".
- **After:** `template <class T> struct ComponentwiseResult { std::vector<T> prefix; std::size_t blocked_at; FailureKind failure; /* typed cause */ }` — one complete() definition; `classify_from_sides(const LimitResult& below, const LimitResult& above, const LimitResult& at_point)` with a `GateReport` proof, failure derived from the first failed gate.
- **Short-term:** One signature change to an already-isolated pure function.
- **Long-term:** `Undetermined` becomes a derived verdict rather than a default; limit-based faces share a measurement type.
- **Alternatives:** Keep raw `Expression` inputs — rejected (the header's own comment admits null is ambiguous).
- **Priority / effort:** P1 / S (§11); P1 / M (§12).

## T-33 — one proposal

### T-33 (include-core) — `SealedLimbs`

- **Source:** `modules/include-core.md` §18 (`include/symmath/core/integer.hpp`).
- **Before:** `Limbs` exposes public mutable `at()`/`pop_back`/`push_back` (`:95, :125, :130`), breaking little-endian/no-trailing-zero invariants; `from_decimal`/`to_long_long` trap on untrusted input; `pow` has no budget.
- **After:** `Limbs` mutators become private (const accessor + checked operations `grow_to`/`push`/`trim` enforcing no trailing zero limbs); `Result<Integer> try_from_decimal`, `std::optional<long long> try_to_long_long`, `Integer pow(unsigned, ResourceBudget)`.
- **Short-term:** Additive `try_*` factories; trapping forms stay for internal use.
- **Long-term:** Representation invariants are structural, and untrusted text stops aborting the process.
- **Alternatives:** Keep public `Limbs` + document invariants — rejected (the public mutators are the hazard). Add a `validate()` method — rejected (a post-check can be forgotten, as with `rebuild` §8).
- **Priority / effort:** P2 / M.

# S — state / structure

## S-06 — three different proposals

### S-06 (core) — checked `IdentifierGenerator` counter

- **Source:** `modules/core.md` §13 (`src/core/identifier_generator.cpp`); header half `modules/include-core.md` §15.
- **Before:** `IdentifierGenerator::advance() const { return IdentifierGenerator(base_, counter_ + 1); }` (`:33-35`) wraps at `ULLONG_MAX` to duplicate `base#0` — a silent identity collision.
- **After:** `std::optional<IdentifierGenerator> try_advance() const` (nullopt at `ULLONG_MAX`); `advance()` kept as a `reject()`-on-overflow wrapper for invariant sites.
- **Short-term:** None for counters far from the limit (all real uses).
- **Long-term:** Identity uniqueness is enforced at the only place counters advance, instead of relying on the fit-check in `generate()`.
- **Alternatives:** Saturate at the max counter — rejected (would emit duplicate identities too).
- **Priority / effort:** P2 / S.

### S-06 (solver) — classification as a decision value

- **Source:** `modules/solver.md` §5 (`src/solver/ode_classify.cpp`).
- **Before:** Detectors mutate `OdeClassificationResult& out` and set redundant `ok` + `reason` (`:879-916`); `cond_nonzero` travels as a side field; the first-order fallback is keyed on `!out.ok`.
- **After:** `struct ClassificationDecision { OdeSpec spec; /* present iff accepted */ OdeClassificationReason reason; std::optional<Expression> cond_nonzero; bool accepted() const; }` returned by value; `decide_ode_class` chains detectors with `||` instead of mutating shared state.
- **Short-term:** Detectors return `std::optional<ClassificationDecision>`; `classify_ode_equation` chains them.
- **Long-term:** A classification is inspectable and testable as a value; the fallback is a second stage over the same decision type.
- **Alternatives:** Keep `out&` + debug assert `ok == (reason != …)` — rejected (detects the bug at runtime only). `bool` + out-param for `reason` only — rejected (today's shape with the flag removed, mutation kept).
- **Priority / effort:** P1 / M.

### S-06 (calculus) — definite-integration gate pipeline as a state machine

- **Source:** `modules/calculus.md`, "New proposals" (primary application §15, `integrate.cpp:4719`).
- **Before:** `integrate_definite` is an ordered chain of `if (const auto … = …)` calls with a `bool& inconclusive` out-parameter (`pole_gate_publication`, `integrate.cpp:4087, 4780-4792`).
- **After:** `enum class DefiniteGate { NamedTheorems, Symmetry, HalfLines, SymBound, FTCParametric, PoleGate, AbsSplit, Primitive, FTC }`; each gate returns `GateOutcome { Status, IntegrationResult value, FailureKind }`; `PoleGate` returns `Clear | ProvenPole | Inconclusive` — no out-param.
- **Short-term:** Mechanical extraction, gate order preserved byte-for-byte.
- **Long-term:** "Why did this stop?" is the gate, not a bool threaded through two call sites.
- **Alternatives:** Keep chain + comment — the current state, which hid the DEC-FUT-01 reordering bug at `integrate.cpp:4490`. Generic S-02 pipeline without calculus states — rejected (the states *are* the soundness order).
- **Priority / effort:** P1 / L. Risk in source: medium (gate order is load-bearing).

## S-07 — one proposal

### S-07 (core) — explicit mutable-global / single-thread contract

- **Source:** `modules/core.md` §18 (`src/core/machine_precision.cpp`, P2 / M) and §16 (`src/core/integer.cpp`, P2 / M); header halves `modules/include-core.md` §20, §39.
- **Before:** Mutable global `g_machine_precision` mutated by `set_machine_precision` (`:80-84`) with `reject` on degenerate config and no lock; `power_table_lookup` silently clamps exponents to [-30, 18] (`:33-37`); `Integer` uses function-local static scratch (`accumulators`, `working`/`chunks`) and `Integer::pow` is unbounded.
- **After:** `MachinePrecisionConfig { value; bool saturating; }` (clamp is opt-in); `Result<void> try_set_machine_precision`; `machine_power_of_ten_checked` returning `std::optional<double>`; caller-owned `Scratch` arena passed to `mul_magnitude` (no `static`); `Integer pow(unsigned, ResourceBudget)`.
- **Short-term:** Existing callers keep saturating behaviour; only new code opts into the checked form.
- **Long-term:** The single-thread global becomes an explicit, documented contract with a fallible probe; re-entrancy becomes structural; `pow` joins the typed-cap family.
- **Alternatives:** Make precision a passed-in context everywhere — rejected as first increment (touches every numeric consumer). `thread_local` scratch — rejected (the file's comments document the ESP32 pre-scheduler TLS crash that motivated `static`).
- **Priority / effort:** P2 / M (both halves).

## S-08 — one proposal

### S-08 (core) — delete the dead shadow header

- **Source:** `modules/core.md` §14 (`src/core/identifier.hpp`, 0 bytes).
- **Before:** An empty 0-byte `src/core/identifier.hpp` sits next to `identifier.cpp` (which includes `"symmath/core/identifier.hpp"` via the include path); if include-path order ever put `src/core/` first, the empty header would silently hide the class definition.
- **After:** Delete `src/core/identifier.hpp`; add a build-time guard test asserting no `src/**/*.hpp` shadows an `include/symmath/**/*.hpp` path.
- **Short-term:** None; nothing includes the dead file by design.
- **Long-term:** The inventory stops carrying a phantom file, and header-dependency scans cannot be fooled by a shadow.
- **Alternatives:** Keep the file and document it — rejected (the hazard is the file's existence, not its contents).
- **Priority / effort:** P2 / S.

## S-09 — three different proposals

### S-09 (algebra) — `BudgetLedger`

- **Source:** `modules/algebra.md` §1 (`src/algebra/arith_fold.cpp`), also §3, §12.
- **Before:** `LikeFold.budget{512}` (`:133`) and `merge_exponent` budget (`:281`) are unnamed caps; exhaustion falls through to a silent canonical/legacy path switch; `complex.cpp` has three disagreeing caps (depth 8, `WalkCtx` 2048/128, `|k| <= 4096`).
- **After:** `struct BudgetLedger { std::size_t limit; std::size_t used = 0; bool spend(std::size_t); FailureKind exhaustion_kind() const; }` with named limits (`kLikeFoldBudget`); `complex_conjugate_report` becomes a `ComplexOutcome` mapping `ComplexRefusal { NullInput, NotALiteral, BudgetExhausted, DepthExhausted }` to `FailureKind`.
- **Short-term:** Behaviour-neutral: handlers are the existing functions; the `512` literal moves to a named constant.
- **Long-term:** Budget exhaustion becomes queryable (`exhaustion_kind()` → E-01 `BudgetExhausted`), ending the silent path switch.
- **Alternatives:** Keep switches + comment — rejected (produced the Erfi-class omissions elsewhere). Generate switches without a single table — rejected (still duplicates the handler list).
- **Priority / effort:** P1 / M (dispatch); P2 / S (budget naming).

### S-09 (internal) — `CanonBudget` sub-allocation / `BudgetLease`

- **Source:** `modules/internal.md` §35 (`poly_canon.cpp`, P0 / L), §36, §37, §45.
- **Before:** One `CanonBudget` plain struct (`limit = 4096`) shared across independent sides, mutated through references with no lease; `poly_divrem_dense` takes no budget; `simplify_candidate` creates a fresh uncharged `CanonBudget fold_budget{256}`.
- **After:** `CanonBudget` becomes a value with `lease(sub_limit)` returning a `BudgetLease` (exhaustion attributed per attempt); `poly_divrem_dense` gains an optional budget callback returning `CanonRefusal::BudgetExhausted` instead of bare `nullopt`; fold work draws from a `BudgetLease` of the caller's budget.
- **Short-term:** Lease API added, existing `limit` retained as the top-level default; default argument preserves current `poly_divrem` callers.
- **Long-term:** Budget exhaustion is attributable per attempt; two independent normalisations sharing one budget are no longer indistinguishable from one.
- **Alternatives:** Keep the plain struct — rejected (the §35 hazard at type level). Keep budget-free division — rejected (`densepoly::poly_div` currently has no budget at all).
- **Priority / effort:** P0 / L (§35); P1 / M (§36); P2 / S (§37).

### S-09 (engine) — single iteration core

- **Source:** `modules/engine.md` §1 (`src/engine/composition.cpp`).
- **Before:** Pure `nest`/`nest_list` (`:398-412`) duplicate the budgeted cores unbounded; five `switch` arms map `IterateStatus` to parallel `converged`/`failure`/`reason` fields.
- **After:** `*_core` functions are the single implementation; pure faces project `._expression` from the same `*_core` as their `*_report` siblings (e.g. `nest(...) { return nest_list_core(...).expression; }`); stops flow through the T-18 `StopRecord`.
- **Short-term:** Behaviour below budget is unchanged; pure faces gaining a budget is pinned by X-07 tests before any golden changes.
- **Long-term:** There is no second loop to drift from the budgeted one.
- **Alternatives:** Keep the duplication + document — rejected (it is the current state and the pure faces are unbounded).
- **Priority / effort:** P1 / L (bundled with T-18 in §1).

## S-10 — two different proposals

### S-10 (algebra) — `GroebnerComputation`

- **Source:** `modules/algebra.md` §8 (`src/algebra/groebner.cpp`).
- **Before:** `Ctx` is mutable state with first-error semantics (`fail()` keeps only the first error), a `steady_clock::start` taken at construction, and accumulated `stats`; `run_with_parsed` copies `result.stats` before/after; `eliminate` re-parses the rendered basis to filter eliminated variables, losing internal state.
- **After:** `GroebnerComputation` is an RAII owner of start/timeout/limits/stats/first-error; `eliminate()` filters the internal `OrderedPoly` basis, never re-parses the rendering.
- **Short-term:** `Coeff` operations become methods; `Poly` gains a `check_order()` assert first.
- **Long-term:** Computation lifetime is one object; a timeout or first-error is attributable to the computation that produced it.
- **Alternatives:** Keep `Ctx` + document — rejected (the no-RAII boundary is the defect).
- **Priority / effort:** P1 / L (bundled with T-21/T-22 in §8).

### S-10 (engine) — `ResourceLimits` as a passed value / `LimitsScope`

- **Source:** `modules/engine.md` §3 (`src/engine/limits.cpp`).
- **Before:** Unsynchronized mutable global `g_default_limits` (`:11, :25-27`); `recursion_depth`/`time_budget` never read; three memory predicates with duplicated safety-factor logic; `LimitExceeded` only named, never produced.
- **After:** Callers resolve the budget once at the boundary and thread it through; `BudgetVerdict check(ResourceLimits, nodes, footprint_bytes)` as the single place mapping a ceiling to `LimitExceeded`; `class LimitsScope` (RAII set/restore) for tests; `recursion_depth`/`time_budget` either wired into `check()` or explicitly marked reserved.
- **Short-term:** `*_core` functions resolve the budget once into a local; `LimitsScope` gives tests a leak-free way to set budgets.
- **Long-term:** Budgets become data that travels with the call instead of ambient state; T-12's `ResourceBudget` can be the view `TransformOptions`/`RewriteOptions` embed.
- **Alternatives:** Mutex around `g_default_limits` — rejected as primary fix (thread-safe global, still test-leaking and dead-fielded). Delete `recursion_depth`/`time_budget` — rejected (breaks the published header).
- **Priority / effort:** P2 / M.

## S-11 — two different proposals

### S-11 (linalg) — `LinalgOptions` honesty: thread or narrow

- **Source:** `modules/linalg.md` §6 (`src/linalg/solve.cpp`); also §2.
- **Before:** Every public face takes an unnamed `LinalgOptions` and ignores `zero_test`/`limits` (`linear_solve :1079`, `row_reduce :1117`, `lu_factor :1130`, `inverse :1202`, `determinant :1241`); `value_or(LinearSolution{})` fallbacks read as `NotSupported` by default; proved singularity reported as `InvalidArgument`.
- **After:** Option A (threading): parametric gates consult `options.zero_test` where a decision is actually made and `options.limits` bounds the budgets (T-12); Option B (narrowing, if A is too invasive): drop `zero_test`/`limits` from signatures that cannot honour them. `LUFactors` gains a `FactorizationStatus { Factored, Singular, Undecided }`; refusals are `LinearSolution refused(RefusalCause)` with `BudgetExhausted`/`NotProven`, never `NotSupported`.
- **Short-term:** `lu_factor`'s singular case becomes a status with `failure = None`; `value_or` fallbacks become typed refusals.
- **Long-term:** The public contract stops lying about configurability.
- **Alternatives:** Thread `zero_test` into `rat_gauss_solve` — rejected (exact pivots need no decision procedure; thread only where a decision is made). Keep `NotSupported` defaults + add a `reason` string — rejected (E-05/E-02).
- **Priority / effort:** P1 / M.

### S-11 (numeric) — `QuadratureAttempt`

- **Source:** `modules/numeric.md` §1 (`src/numeric/integrate.cpp`).
- **Before:** `status_to_halt`'s `default:` collapses `GoalNotReached`/`EvaluationLimit`/`NotConverged` into `Halt::Budget` (`:747`); `QuadKernel`/`refine` mutate shared state with a sticky `MultiState.halt` merge (`:1006-1010`); mass-guard downgrades with `ResourceLimit`.
- **After:** `struct QuadratureAttempt { Sampler sample; double tol_total; double total_width; Rational domain_lo, domain_hi; long long budget, max_depth; double acc, err_sum; long long evaluations; Halt halt; void charge(long long); Halt finish() const; }` owning one attempt end-to-end; total `merge_halt(outer, inner)`; `classify` maps `Halt` → `(NumericStatus, FailureKind)` through one table (`Budget`/`Depth` → `BudgetExhausted`, `GoalNotReached` → `NotProven` E-01, `Singularity`/`Diverged` → `SingularityEncountered` E-07).
- **Short-term:** One file; the `default:` branch is deleted, `classify` becomes a table lookup.
- **Long-term:** Nested integration stops depending on "inner recorded first" ordering; a caller can distinguish "too expensive" from "no evidence" from "pole" from the result alone.
- **Alternatives:** Keep `Halt::Budget` + encode the distinction in `reason` strings — rejected (current state; strings drift). Split the enum only, keep the sticky-bool merge — rejected (the fragility is in ownership, not naming).
- **Priority / effort:** P1 / M.

## S-12 — two different proposals

### S-12 (include-core) — projection contract

- **Source:** `modules/include-core.md` §8 (`include/symmath/core/expression.hpp`, P1 / L), also §43 (`symbol.hpp`, P2 / S).
- **Before:** Projections use defensive defaults conflating absence with zero — `rational_value()`/`numeric_payload()` return `0.0` for absent; `symbol_of` returns an empty `Identifier` for non-symbols; `rebuild` manufactures unvalidated nodes.
- **After:** Every `*_of`/`*_value` projection returns `std::optional`/`Result` (e.g. `std::optional<double> numeric_payload() const`, `std::optional<Identifier> symbol_of(...)`); `rebuild()` is replaced by a fallible builder returning `Result<Expression>` (S-04).
- **Short-term:** Additive `optional` projections beside the existing defaults; callers migrate one accessor at a time.
- **Long-term:** "Is this zero or absent?" stops being a per-callsite memory exercise.
- **Alternatives:** Keep defaults + document "use `try_*`" — rejected (today's state, and the `try_*` set is incomplete). `Expression` as a `std::variant` of typed nodes — rejected for now (union and size budget are deliberate; C-05/T-15 preserve them).
- **Priority / effort:** P1 / L (§8); P2 / S (§43).

### S-12 (include-others) — compatibility-`Assumptions` honesty

- **Source:** `modules/include-others.md` §1 (`algebra/complex.hpp`), also §9, §10, §14.
- **Before:** `complex_expand(..., const Assumptions&)` is documented "as hipóteses hoje não alteram o resultado" — accepted for compatibility, not consulted; `power_expand(..., bool allow_conditional)` documents that both branches do the same guards — the flag does nothing.
- **After:** Keep the overload, add an honest channel: `FrontierReport complex_expand_report(...)` with an additive `bool assumptions_consulted = false` field; drop the lying `bool` overload of `power_expand` (deprecated shim for one release) in favour of a `_report` face naming completeness (`StructuralDescent` on budget cut, E-01).
- **Short-term:** One new `_report` overload and one field on `FrontierReport`; existing callers unchanged.
- **Long-term:** "Accepted but not consulted" becomes a checkable property (X-09 asserts `assumptions_consulted == false` only where documented).
- **Alternatives:** Delete the overload — rejected (breaks the `Assumptions`-positional convention used by `expand`/`factor`). Keep the comment — rejected (comments are exactly what S-12 is about).
- **Priority / effort:** P1 / S (§1); P2 / S (§10).

## S-13 — two different proposals

### S-13 (include-core) — `ApiSurfaceMarker`

- **Source:** `modules/include-core.md` §1 (`include/symmath/core/api.hpp`).
- **Before:** `#define SYMMATH_API SYMMATH_EXPORT` and `#define SYMMATH_STUB SYMMATH_EXPORT` are identical (`:40, :46`), so stubs are indistinguishable from real API; `SYMMATH_EXPORT` has no dllimport handling.
- **After:** A distinct `SYMMATH_STUB_MARK` attribute/namespace tag makes "stub" a machine-readable fact; MSVC `__declspec(dllexport/dllimport)` selected by `SYMMATH_BUILD_SHARED`/`SYMMATH_EXPORTS`; the X-09 inventory test counts API vs stub declarations from the source tree.
- **Short-term:** Additive macro change; existing `SYMMATH_API` declarations untouched, stubs become countable.
- **Long-term:** The API surface becomes a generated, checked artifact instead of a hand-maintained appendix column.
- **Alternatives:** Keep identical macros + review — rejected (already lost its scripts). Separate stub header — rejected (stubs are declared next to real faces by design).
- **Priority / effort:** P2 / S (tested by X-09).

### S-13 (include-others) — umbrella completeness

- **Source:** `modules/include-others.md` §51 (`include/symmath/symmath.hpp`), also §24.
- **Before:** The umbrella omits 14 of the 51 in-scope files (all `inequalities/*`, `parity`, `continuity`, `rational_shape`, `vector_ops`, `vector_geometry`, `numeric/result`, `solver/algebraic`, `ode_exact`, `recurrence`, `root_isolation`), so the "single entry point" claim is false; append-only additions land after `engine/status.hpp`, so the catalogue lags the umbrella by construction.
- **After:** Include every public header in dependency order (core → algebra → engine → calculus → linalg → numeric → inequalities → solver), the 14 missing headers added in one batch; X-09 contract test enumerates `include/symmath/**/*.hpp` (excluding `core/`) and asserts each is included by `symmath.hpp` and covered by `declared_operations()`.
- **Short-term:** 14 includes added; no API change.
- **Long-term:** The umbrella is a real entry point, and §24's catalogue becomes checkable against it.
- **Alternatives:** Keep the umbrella partial + document "include the header directly" — rejected (current state; already hid the omission).
- **Priority / effort:** P1 / S.

# C — canonicalisation / dispatch

## C-05 — two different proposals

### C-05 (core) — single payload-dispatch table

- **Source:** `modules/core.md` §21 (`src/core/node/node_identity.cpp`, P1 / L), §11, §20; header halves `modules/include-core.md` §22, §25, §26.
- **Before:** `family_subtype_count` repeats the family-to-`Count` mapping that `node_identity_name`/`is_reserved_identity` re-derive (`node_identity.cpp:14-29, 60-130, 180-196`); `family_is_valid` relies on a byte-sized contiguous enum cast; every TU re-implements the family/subtype switch (expression, equivalence, format, head, complexity, numeric_core, serialization).
- **After:** `struct NodeIdentityInfo { NodeFamily family; const char* name; bool reserved; NodeProperty properties; }` — one `constexpr std::array<NodeIdentityInfo, kIdentityCount>` from which counts, names, validity, reserved-ness and properties all derive.
- **Short-term:** None until the table replaces one consumer at a time; `serialization.cpp` and `node_descriptor.cpp` are first adopters.
- **Long-term:** Adding a subtype becomes one table row plus a property test (X-06) instead of four switch edits; the `uint8_t` cast assumption disappears.
- **Alternatives:** Generate the table from the enums with macros — rejected for this increment (a hand-written table with a `static_assert` on its size is auditable, matching house style).
- **Priority / effort:** P1 / L.

### C-05 (solver) — single residual-zero oracle

- **Source:** `modules/solver.md` §6 (`src/solver/ode_common.cpp`), header part §7, applications §9–§10.
- **Before:** `bool residual_zero_basic(const Expression&)` tries `full_simplify`, then `full_simplify(expand(...))` — no domain, no gate record, no record of which strategy proved zero; callers re-implement stronger `proof_zero`/`residual_is_zero` variants.
- **After:** `struct ZeroProof { GateReport gates; bool proven() const; }` with `ZeroProof prove_zero(const Expression&, const Assumptions& domain = {})` (gates: Plain, Expanded, Domain, Oracle); `residual_zero_basic(e)` becomes a thin wrapper `prove_zero(e).proven()`.
- **Short-term:** `ode_families.cpp`'s `residual_zero` and `ode_special.cpp`'s `proof_zero` delegate with their domains; strategy order preserved.
- **Long-term:** "What proved zero?" is a field; adding a strategy happens once instead of in four files.
- **Alternatives:** Keep `bool` helpers + document each one's strength — rejected (current state, produced the drift). `prove_zero` returning only `bool` with a domain — rejected (keeps proof-as-bool).
- **Priority / effort:** P1 / M (§6); P1 / S (§7 header).

## C-06 — one proposal

### C-06 (core) — total presentation tables

- **Source:** `modules/core.md` §31 (`src/core/format.cpp`).
- **Before:** `PredicateKind::FunctionOf` has an empty case in `predicate_label` (`format.cpp:545`) and in `dump_assumption_args` (`:600`) falling through to `SYMMATH_UNREACHABLE` — `format(Assumption{FunctionOf})` aborts; `format(Assumptions)` dedupes by splitting the rendered string on `", "` (`:880-900`).
- **After:** `case PredicateKind::FunctionOf: return "function_of";` (mirroring `assumptions.cpp:30`) and the corresponding `dump_assumption_args` arm; `format(Assumptions)` dedupes on structured `Assumption` identity, not rendered tokens.
- **Short-term:** `FunctionOf` prints instead of aborting; existing renders unchanged.
- **Long-term:** Presentation tables become total by construction (X-06 enumerates every `PredicateKind` and `NodeIdentity`); `format` stops being an identity mechanism.
- **Alternatives:** Keep string-splitting dedup + document the `", "` convention — rejected (the same stringly-typed identity being removed elsewhere). Move `try_format_nonzero_inequality` to algebra — accepted as a follow-up, not the totality fix.
- **Priority / effort:** P1 / S.

## C-07 — three different proposals

### C-07 (algebra) — single `AlgebraHead` dispatch table

- **Source:** `modules/algebra.md` §1 (`src/algebra/arith_fold.cpp`), also §4.
- **Before:** Exhaustive family/subtype switches act on only 2–4 heads (`arith_fold.cpp:780,887`, `expand.cpp:67,201,325`, `structural.cpp:931`, trig trees); a new head silently falls into `break`/fall-through.
- **After:** `constexpr auto FOLD_HANDLERS = std::to_array<std::pair<NodeIdentity, AlgebraHandler>>({ {identity_of(AlgebraicNodeType::Add), &fold_exact_add}, … })`; `fold_exact` is a table lookup returning `expr` for everything else by construction.
- **Short-term:** Behaviour-neutral; handlers are the existing functions.
- **Long-term:** A new node head is one table row; a missing handler is a static-assert question, not a probe.
- **Alternatives:** Keep switches + comment — rejected (produced the Erfi-class omissions elsewhere). Generate switches without a single table — rejected (still duplicates the handler list).
- **Priority / effort:** P1 / M.

### C-07 (internal) — internal kind-dispatch visitor/table

- **Source:** `modules/internal.md` §4 (`src/internal/binders.hpp`), also §1, §6, §19, §63.
- **Before:** `calculus_binder` (`binders.hpp:21-140`) is an exhaustive switch where only Calculus cases work, taking a `BinderInfo& out` out-parameter; `ast_args.cpp:385-430` re-implements the same arity/free-slot table with a different Sum/Product encoding.
- **After:** A `KindVisitor` table keyed by `NodeIdentity` with one entry per binder shape; `calculus_binder` returns `std::optional<BinderInfo>`; `ast_args.cpp`'s `binder_of` is deleted and calls it.
- **Short-term:** One place to add a binder shape.
- **Long-term:** The C-07 dispatch table becomes the pattern for §6/§19/§63.
- **Alternatives:** Keep `out&` + comment — rejected (the out-param is how the duplicate drifted).
- **Priority / effort:** P1 / M.

### C-07 (engine) — single dispatch table

- **Source:** `modules/engine.md` §2 (`src/engine/definitions.cpp`), also §5.
- **Before:** `subject_of` (`definitions.cpp:26-120`) and `folded_constant_value` (`rules.cpp:100-198`) are exhaustive family/subtype switches where only three subtypes act in each.
- **After:** One built-once dispatch table; `subject_of` is `dispatch_table().lookup(node.type())`; `folded_constant_value` delegates to the same table (with `PowerClass` T-09 replacing the literal-then-folded checks).
- **Short-term:** `subject_of` shrinks to a lookup; correctness becomes a table test (X-07).
- **Long-term:** A new node subtype is one table row serving both consumers.
- **Alternatives:** Keep the switch with a `static_assert` on family counts — rejected (still edits both switches, says nothing about dispatch semantics).
- **Priority / effort:** P1 / M (combined with P-05 in §2).

## C-08 — one proposal

### C-08 (algebra) — single monomial-content / common-factor owner

- **Source:** `modules/algebra.md` §14 (`src/algebra/simplify_detail.cpp`), also §17.
- **Before:** Distinct-atom collection is re-implemented as sort-then-`unique` in `polynomial.cpp:141`, `rational.cpp:116`, `simplify_detail.cpp:260`, `trigonometric.cpp:880` (4th/5th copies); monomial content is re-implemented via `mono_common_factor`, `strip_var_power` and `trigonometric.cpp:880`; `collect_atoms` returns `nullopt` for atom-free input.
- **After:** `DistinctAtomSet atoms_of(const CanonPoly&)` — sorted, unique, built once; `collect_atoms` returns an empty map for constants (empty means empty); `RationalFunction` (T-19) gains `reduced()` as a recorded `ReductionReport`.
- **Short-term:** The two special cases in `polynomial.cpp`/`rational.cpp` die.
- **Long-term:** `RatFn` becomes `RationalFunction` with reduction as a recorded gate.
- **Alternatives:** Keep `nullopt`-on-empty + document — rejected (two callers already pay for it).
- **Priority / effort:** P1 / M.

## C-09 — one proposal

### C-09 (linalg) — single `LinalgFold` owner

- **Source:** `modules/linalg.md` §5 (`src/linalg/matrix.cpp`), also §7.
- **Before:** Q-exact folding is duplicated — `fold_product`/`accumulate_folded`/`exact_rational` in `matrix.cpp:21-55` vs a second `fold_product` in `vector_geometry.cpp:202-320` — while `matvec`/`dot` use raw `*`/`+` with no fold at all.
- **After:** A new private `internal/linalg_fold.hpp`: `rational_value_of`, `fold_product`, `fold_sum` (zero/unit/rational fold + POW-combine) used by both files; `matvec`/`dot` gain the fold `matmul` already has; a `MatrixIndex` branded type (T-10 increment) keeps 1-based indexing at the boundary only.
- **Short-term:** `matvec`/`dot` gain the fold so rational results have one shape across faces; the two `fold_product`s merge into one tested function.
- **Long-term:** The POW-combine fix applied twice (the symmetry bugs at `vector_geometry.cpp:257-265`) becomes impossible to apply to one copy only.
- **Alternatives:** Extract only `fold_product`, leave `accumulate_folded` duplicated — rejected (used as a pair, drift together). Copy the function without a shared header — rejected (current state).
- **Priority / effort:** P1 / M (C-09); P2 / S (T-10 increment).

## C-10 — one proposal ⚠ partial

### C-10 (include-others) — diagnostic-name discipline

- **Source:** `modules/include-others.md` §24 (`engine/status.hpp`), also §25, §27, §44. The definition is given in the §24 proposal plus application sketches; there is no single standalone section for C-10 alone.
- **Before:** `operation_name()` returns `"?"` out-of-range (`status.hpp:140-148`), while other headers return `"unknown"`, `"undetermined"` or fall through to a *real* value — e.g. `relation_reverse`/`relation_negate` return `Relation::Equal` for out-of-enum input (`inequality.hpp:95-112`), `sign_name`'s honest `"?"` being the exception; `EvaluationStrategy` has no `*_name()` at all.
- **After:** One discipline for every `*_name()` function: total over the enum, one agreed out-of-range literal (e.g. `"unknown_operation"` for `operation_name`), no fall-through to a real value; `std::span<Relation>` tables with `static_assert` completeness for the relation functions; `evaluation_strategy_name()` added.
- **Short-term:** One contract test plus a `family()` accessor in §24; `LevelSpec`'s validated-value proposal (§25) and the relation tables (§27) are the worked applications.
- **Long-term:** The catalogue's name functions become checkable (X-09) instead of review-dependent.
- **Alternatives:** Keep the enum, trust the maintainer — rejected (§51 shows the catalogue already drifted). Keep string reasons + assert them in tests — rejected (E-02: strings drift).
- **Priority / effort:** P2 / S (§24); P1 / M (§27 application).

# P — proof

## P-04 — one proposal

### P-04 (core) — `EquivalenceVerdict`

- **Source:** `modules/core.md` §5 (`src/core/equivalence.cpp`); header `modules/include-core.md` §6.
- **Before:** `bool equivalent(...)` (`:234-250`) conflates null input, budget, non-polynomializable and trig failure into one `false`; `fold_principal_powers` re-implements `PowerClass`; `compare_values` falls through to `Equal`; a shared `CanonBudget` per side is ambiguous.
- **After:** `struct EquivalenceVerdict { bool proven_equal; enum class UnprovenReason { NullInput, BudgetExhausted, NotPolynomializable, TrigIdentityNotFound } reason; std::size_t stage; }` from `equivalent_checked`; `bool equivalent(...)` remains as `.proven`; fresh `CanonBudget` per side (or a documented shared-budget field).
- **Short-term:** Existing `bool` callers unchanged; `fold_principal_powers` split so power classification calls T-09's `classify_power`.
- **Long-term:** "Not proven" becomes queryable and retryable; the `0^0`/negative-base matrix lives in one classification.
- **Alternatives:** `std::optional<bool>` — rejected (cannot express budget vs not-polynomializable). Global "last refusal" — rejected (mutable global, S-07).
- **Priority / effort:** P1 / M.

## P-05 — three different proposals

### P-05 (algebra) — `ParityProof`

- **Source:** `modules/algebra.md` §9 (`src/algebra/parity.cpp`).
- **Before:** `report.verified = true` after `equivalent(cross_b_a, cross_a_b)` (`:115-123`) records no closing identity; five `decompose_fraction` `nullopt` shapes all report `"parity_form_outside_rational_domain"`; `Neither` is unreachable by construction.
- **After:** `struct ParityProof { GateId gate; /* CrossProductEven | CrossProductOdd */ FailureKind kind; }`; `ParityReport { Parity kind; std::optional<ParityProof> proof; /* verified derived: proof.has_value() */ FailureKind failure; }`; `parity_assumption` requires `proof` present and matching `kind`.
- **Short-term:** `verified` becomes a derived accessor; existing callers see no change.
- **Long-term:** "Proven by which identity?" is answerable from the result; `Neither` either becomes constructible with a proof or is removed from the published enum.
- **Alternatives:** Keep bool + add a `reason` string — rejected (the reason is already overloaded).
- **Priority / effort:** P1 / S.

### P-05 (internal) — `PolynomialZeroVerdict` / `EqualityVerdict`

- **Source:** `modules/internal.md` §43 (`src/internal/rat_z.cpp`, P1 / L), §10, §42, §44, §60–§61.
- **Before:** `bool rational_difference_zero` (`rat_z.cpp:429-436`) returns `false` for budget exhaustion *and* for proven-nonzero; `bool trig_id_equal` falls back to `expr_equal`, masking the difference; `RootScanResult` carries two bools; `ExactGauss` carries `consistent`/`decided` bools.
- **After:** `PolynomialZeroVerdict { ProvenZero, ProvenNonZero, BudgetExhausted, NonPolynomializable }` (backed by `CanonResult`, T-18); `EqualityVerdict { ProvenEqual, ProvenNotEqual, Unproven(UnprovenStage) }` with each side normalised under a `BudgetLease` (S-09) and a `GateReport` recording the failed stage; `RatZ` gains a `from(num, den)` factory rejecting an empty denominator; `GaussVerdict` replaces the `RatGrid`/`ExactGauss` bools.
- **Short-term:** Verdicts added beside the `bool` for one caller family (`equivalence.cpp` first).
- **Long-term:** Identity proofs report their stage; shape invariants (rectangular `RatGrid`) are structural.
- **Alternatives:** Merge `RatZ` into `CanonRatForm` — explicitly rejected by the recorded decision (EQ-23 semantics differ). Keep `bool` + comment — rejected (the P-01 defect).
- **Priority / effort:** P1 / L (§43); P1 / M (§10, §60).

### P-05 (engine) — `RewriteProof` / `AppliedRule` trail

- **Source:** `modules/engine.md` §2 (`src/engine/definitions.cpp`), also §5.
- **Before:** `RewriteState::applied` and `PassState::applied` are both bare `std::vector<RuleId>` (`definitions.cpp:15-19`, `rules.cpp:498-501`) — which rules fired, but never *when*, on what gate, or under which assumptions; `ProofOrigin::RewritingProved` cannot be derived from them.
- **After:** `struct AppliedRule { RuleId id; long long iteration; std::size_t nodes; bool assumptions_used; }`; `struct RewriteProof { std::vector<AppliedRule> applied; StopRecord stop; }` (T-18) on `RewriteOutcome`; `PassState::seen` becomes `std::vector<CanonicalKey>` (T-03).
- **Short-term:** `TransformResult::applied` gains a parallel `proof` field; `stop_reason`/`failure` stay derived from `StopRecord` for compatibility.
- **Long-term:** Every rule firing carries its gate evidence, so `ProofOrigin::RewritingProved` becomes derivable (P-01).
- **Alternatives:** Parallel vector of iteration numbers — rejected (two vectors drift). Re-inspect the rule to derive `used_assumption` — rejected (evidence only exists at firing time).
- **Priority / effort:** P1 / M.

## P-06 — two different proposals

### P-06 (inequalities) — `SignPremise` publication

- **Source:** `modules/inequalities.md` §3 (`src/inequalities/transformations.cpp`).
- **Before:** `combine_multiplicative` / `power_even_exponent` publish conditions only for strict `Positive`, so `NonNegative`-only premises leave `conditions` empty — which means "unconditional" — although the rule depended on them; there is no `nonnegative(...)` predicate in `Assumptions`.
- **After:** Append-only `PredicateKind::NonNegative` + `Assumption nonnegative(...)`; `struct SignPremise { Expression subject; Sign required; Sign established; enum Origin { Discharged, Hypothesis, Structural } }` recorded on `RuleOutcome` (additive), with `conditions` *derived* from the premises via `accepted_premised(...)`.
- **Short-term:** `combine_multiplicative`, `power_even_exponent` and `absolute_value_expansion` publish `NonNegative` premises; `scale_both_sides`/`normalize_linear` record the same `SignPremise` (replacing ad-hoc `sign_basis` strings).
- **Long-term:** "Which premises made this flip valid, and were they discharged or assumed?" is a field of the result, not a prose comment.
- **Alternatives:** Publish weak premises as `positive(...)` — rejected (strengthens the premise beyond what was established). Require strict premises only — rejected (would refuse valid `NonNegative`-only multiplications). Record premises only in a `GateReport` without extending `Assumptions` — rejected (the module's boundary contract *is* `Assumptions`; a parallel channel would drift).
- **Priority / effort:** P1 / M.

### P-06 (numeric) — `NumericConvergenceProof`

- **Source:** `modules/numeric.md` §5 (`src/numeric/ode.cpp`, P1 / M), also §1, §6, §8, §9 (P1 / S).
- **Before:** Proof is a bool in four shapes — `NSumResult::convergence_verified` stored from the caller-supplied `options.verify_convergence` (`sum.cpp:214, 384-390`), `RootsResult.complete` from a multiplicity sum, `OdeSolution::error_witness` as a bare double (adaptive only), `NumericStatus::Converged` + `BoundKind`; `StepTooSmall` and caps both map to `ResourceLimit`.
- **After:** A shared `NumericConvergenceProof` record (method, tolerances, `max_scaled_local_error`, accepted/rejected counts, evaluations, `stop_cause` — e.g. `OdeStopCause { ReachedTarget, StepFloor, BudgetExhausted, AttemptCap, BadAnchor, BadTolerance, UnsupportedMethod, ShapeOutOfScope }`); per-face instantiations such as `SumProof` (`window_gate`, `tail_gate`, `cross_check_gate`, `verified()` derived) and the §8 `RootFinding` completeness record; one stop-cause → `(NumericStatus, FailureKind)` table (`StepFloor` → E-07, caps → `BudgetExhausted` E-01).
- **Short-term:** `OdeSolution` gains a proof field (additive); `NSumResult`'s bool is retained as a derived accessor for one release.
- **Long-term:** "Verified" becomes checkable — a test can assert which gate established it; the three integrators become comparable.
- **Alternatives:** Keep `error_witness` + document — rejected (already documented, still cannot distinguish RK4 from adaptive proofs). Rename the option to `request_verification` — rejected (renames the bug). Split `WalkState` per method first — deferred (the stop-cause table is the user-visible fix).
- **Priority / effort:** P1 / M (§5, §8); P1 / S (§9).

# E — errors

## E-06 — one proposal

### E-06 (internal) — `CanonRefusal`

- **Source:** `modules/internal.md` §35 (`src/internal/poly_canon.cpp`, P0 / L), also §31, §43, §48.
- **Before:** One `nullopt` covers domain, budget, depth and exponent-cap failures in `canon_*`/`rat_of`/`densepoly` entry points; `rational_difference_zero` conflates budget with non-zero.
- **After:** `enum class CanonRefusal { None, NonPolynomializable, BudgetExhausted, DepthExceeded, ExponentCap, HypothesisMissing }` carried by `CanonResult<T>` (T-18); `special_values.cpp`'s fresh `CanonBudget{256}` and `RatZ` verdicts return `CanonRefusal` instead of bare `nullopt`/`bool`.
- **Short-term:** `CanonResult` added beside the `optional` signatures, migrated one caller family at a time.
- **Long-term:** Every canonicalisation refusal is queryable and attributable.
- **Alternatives:** Encode refusals in `reason` strings — rejected (E-02). Thread-local "last refusal" — rejected (hidden state).
- **Priority / effort:** P0 / L (§35); P1 / M (§31).

## E-07 — one proposal ⚠ partial

### E-07 (numeric) — `SingularityEncountered`

- **Source:** `modules/numeric.md` registry + §1 halt split (`src/numeric/integrate.cpp`, P1 / M) and §5 stop-cause table (`src/numeric/ode.cpp`, P1 / M). There is **no standalone E-07 proposal section**; the definition is the mapping in those two tables.
- **Before:** `classify` maps `Diverged` and `Singularity` to `FailureKind::InvalidArgument` (`integrate.cpp:253, 258`); `ode.cpp` maps `StepTooSmall` and caps both to `ResourceLimit` (`:822-826`).
- **After:** Append-only `FailureKind::SingularityEncountered` for poles / non-integrable singularities, distinct from `InvalidArgument` and from resource/proof kinds: `Halt::Singularity`/`Diverged` → `SingularityEncountered` in the §1 `classify` table; `OdeStopCause::StepFloor` → the E-07 kind in the §5 table, caps → `BudgetExhausted` (E-01).
- **Short-term:** `StepTooSmall`'s kind change affects goldens; keep `ResourceLimit` as a legacy alias during E-01 migration (as the source directs).
- **Long-term:** A caller can distinguish "pole" from "too expensive" from "no evidence" from the result alone.
- **Alternatives:** Keep `InvalidArgument`/`ResourceLimit` mappings — rejected (that is the current state; poles are not bad arguments and step-floor stops are not resource exhaustion).
- **Priority / effort:** P1 / M (as part of the §1 and §5 proposals).

## E-08 — two different proposals

### E-08 (include-core) — `FailureMatrix` validation

- **Source:** `modules/include-core.md` §10 (`include/symmath/core/failure_matrix.hpp`).
- **Before:** `kFailureMatrix` has no uniqueness or kind/reason consistency check; lookup searches by text alone (`:430`) and duplicates return the first entry silently; rows at `:160` and `:383` use `FailureKind::None` with a non-null reason, contradicting the matrix's own rule 3.
- **After:** `static_assert(is_unique_by_reason(kFailureMatrix))` and `static_assert(all_entries_consistent_with_family_kind_rules(kFailureMatrix))`; lookup keyed on `(family, reason)` returning `std::optional<FailureMatrixEntry>` instead of a null-returning pointer.
- **Short-term:** `static_assert`s plus a `lookup` overload; existing table access unchanged.
- **Long-term:** The matrix becomes a checked contract — a new literal must satisfy the rules before it can exist, instead of being audited after the fact.
- **Alternatives:** Keep the table + runtime test — accepted as a stopgap only (the table is `constexpr`, so checks are free at compile time). Generate the table from `src/` — rejected (the header states the table is the norm and code must pass through it first).
- **Priority / effort:** P1 / M (tested by X-09).

### E-08 (include-others) — trap (`reject`) vs `FailureKind::InvalidArgument`

- **Source:** `modules/include-others.md` §9 (`algebra/structural.hpp`), applications §12, §18, §44.
- **Before:** The header says invalid coordinates follow the `reject()` trap policy, yet `part()` returns `Result` — the header contradicts its own contract; `numerator`/`denominator` trap on malformed input while siblings return structs; `classify_critical_point` calls `reject()` for dimension mismatch while siblings return structs.
- **After:** Header faces taking untrusted coordinates/orders return `Result`/`FailureKind`, not abort: `part()` stays `Result<Expression>` (good); `numerator`/`denominator` stop trapping on malformed input and return `QueryResult` (T-28); `classify_critical_point` gains a real refusal channel.
- **Short-term:** `Replacement` aggregate initialisation in tests migrates to `try_make`; `n_evaluate` gains a `_report` sibling.
- **Long-term:** The trap channel is reserved for internal invariants; untrusted input is always a value.
- **Alternatives:** Keep null `Expression` for `numerator` — rejected (the T-28 problem in its purest form). Keep `reason` strings — rejected (E-02).
- **Priority / effort:** P1 / M.

# X — tests

## X-06 — three different proposals

### X-06 (core) — `NodeIdentity` conformance property test

- **Source:** `modules/core.md` §20 (`src/core/node/node_descriptor.cpp`, P1 / M), also §19, §22 (P2 / S), §21.
- **Before:** No compile-time or test-time assertion that `is_valid_properties(id, getNodeProperties(id))` holds for every identity, or that `describe(id)` round-trips `node_identity_name(id)`; the registry, property table, invariants, formatter and serializer can drift silently.
- **After:** Test-only loop over every `NodeFamily` × subtype: if constructible, check `is_valid_properties(id, getNodeProperties(id))`, `describe(id) != nullptr`, and format/serialize round-trip agreement on the identity name; enumerate flag combinations for at least one identity to pin the `Evaluatable * 2 - 1` known-bits mask assumption.
- **Short-term:** None on production code.
- **Long-term:** The registry, property table, invariants and formatter can no longer drift when a new subtype is added.
- **Alternatives:** Replace the linear `describe` scan with a map — rejected (the count is small; the risk is drift, not speed).
- **Priority / effort:** P1 / M (§20); P2 / S (§22).

### X-06 (solver) — dispatch-order / completeness property tests ⚠ gap

- **Source:** `modules/solver.md` registry only (§14, `src/solver/solve.cpp`) and `trackers/src-solver.md` row 14. **There is no dedicated proposal body in the module doc** — the §14 proposal itself is the reused S-03 + T-02 strategy-chain proposal, and X-06 appears only in the registry table and the tracker summary.
- **What the source does say:** The §14 concerns motivate it — `stuck_dispatch` (`solve.cpp:348-412`) nests policy/domain branches with no dispatch record; `solve_single_unknown` (`:2180-2262`) tries routes in a fixed order with silent `nullopt` fall-through; `RootFinding::partial` is translated to `SolveStatus::Unknown` at six sites and `NotSupported` at `:2272`. The tracker summarises X-06 as "dispatch-order/completeness property tests for `solve` routes".
- **Before:** Not given in the source (see the §14 concerns above).
- **After:** Not given in the source.
- **Short-term:** Not given in the source.
- **Long-term:** Not given in the source.
- **Alternatives:** Not given in the source.
- Do not infer these here; the missing proposal body is an open item (see `FILE_TRACKER.md` Open items §2).
- **Priority / effort:** Not stated in a proposal body (the §14 proposal is P1 / L for S-03+T-02).

### X-06 (calculus) — calculus pole / oracle property matrix

- **Source:** `modules/calculus.md`, "New proposals" (applications §§15–18).
- **Before:** Pole behaviour is pinned by named examples (`shc248_*`, `calculus_pole_audit_test`) — each fix added one.
- **After:** A seeded generator over {rational, irrational, transcendental lattice} × {interior, edge, exterior} × {odd, even, fractional order} × {removable, genuine} asserting `differentiate∘integrate` identity where `Closed`, `Divergent` only on proven poles, and `NotSupported` (E-01 kinds) otherwise.
- **Short-term:** A table test from the existing harness, no new dependency.
- **Long-term:** The `x²/x` removable-pole and `(r-1)²`-style multiplicity classes become properties.
- **Alternatives:** More named examples — rejected (that is the current state).
- **Priority / effort:** P1 / M.

## X-07 — three different proposals

### X-07 (algebra) — algebra property/oracle matrix

- **Source:** `modules/algebra.md`, "Cross-cutting test proposal" (also §11).
- **Before:** Example tests only; every fix in the module's history had a concrete counterexample that a property would have found first.
- **After:** A seeded, dependency-free PRNG property matrix beside `tests/harness.hpp`: `expand(factor(p)) ≡ p`; `factor` never returns a partial as complete (`Factorization::complete`); `rational_reduce` certificate via `canon_rat_functions_equal`; `groebner_verify(generators, groebner(generators)) == Valid`; `parity(f) == Even ⇒ f(-x) ≡ f(x)`; `exp_to_trig(trig_to_exp(e)) ≡ e`; `square_free_decomposition` recomposition; `CanonPoly` `add`/`mul` commutativity/associativity and `gcd` divides both.
- **Short-term:** One test TU per property family, reusing existing `tests/algebra_*_test.cpp` harness conventions.
- **Long-term:** The defect classes found in this analysis (budget-as-domain, partial-as-complete, proof-as-bool) become killable by construction.
- **Alternatives:** Example tests only — rejected (see Before).
- **Priority / effort:** P1 / M.

### X-07 (internal) — dispatch & table completeness property tests ⚠ partial

- **Source:** `modules/internal.md` registry (§17, §19, §33) and §33 (`src/internal/notable_angles.cpp`, P2 / S). The §17 and §19 bodies are the T-08 and C-07 proposals that merely *mention* the completeness test (e.g. §17: "`fn_spec` gains a `FnKind` completeness query"); there is no standalone X-07 proposal body covering all three sites.
- **Before (as given in §33):** Linear scans over `kMagRows`/`kRawRows`/quarter marks with `Expression` equality; no completeness assertion that every tabulated `FnKind` row is reachable.
- **After (as given in §33):** Property test enumerating every `MagRow`/`RawRow`/mark asserting `inverse_value_rule`/`pi_special_value_rule` round-trips it; a `NotableCompleteness` test pinning the deliberate absences (radical sixths) as named refusals. The registry states the general form: tests that every `FnKind`, family/subtype and catalog row is covered (§17, §19).
- **Short-term:** Tests only (§33).
- **Long-term:** Table growth is test-driven.
- **Alternatives:** Convert tables to `std::map` — rejected (linear scan over ≤ 10 rows is fine; the header documents the regime).
- **Priority / effort:** P2 / S (§33); the §17/§19 completeness aspects are carried by their P0 / S and P1 / M proposals respectively.

### X-07 (engine) — engine property matrix

- **Source:** `modules/engine.md` §4 (`src/engine/patterns.cpp`, P1 / M).
- **Before:** Matcher behaviour is specified by reading `match_node`; `rewrite_to_stable` traps via `reject_overflow` on budget instead of reporting, and `detect_cycles` is hard-wired `false` (`:619`).
- **After:** Property matrix pinning current match behaviour (sequence counts, `longest` order, `Except` trial isolation) before any change; all four rewrite faces (`transform`, `rewrite`, `replace_all`, `fixed_point`) report stops in the same T-18 `StopRecord` vocabulary; cycle detection becomes a parameter.
- **Short-term:** The X-07 matrix pins behaviour before the new `rewrite_to_stable_report` face lands.
- **Long-term:** Matcher behaviour is specified by properties instead of by reading `match_node`.
- **Alternatives:** Adding a match-attempt budget only — rejected as the whole fix (bounds the exponential case without fixing the unobservable budget stop).
- **Priority / effort:** P1 / M.

## X-08 — one proposal ⚠ gap

### X-08 (numeric) — numeric oracle matrix

- **Source:** `modules/numeric.md` registry only (§1, §5, §8, §10) and cross-references from §§1, 5–10. **There is no standalone X-08 proposal section** in the module doc.
- **What the source does say:** The registry defines it as an "mpmath/SymPy-reference tolerance matrix for quadrature, ODE, roots, sums and `numv`, asserting refusal *kinds*". §§1, 5, 6, 8, 9 and 10 each end "See also … X-08" as the test vehicle for the S-11/P-06/T-24/E-07 changes in those sections.
- **Before:** Not given in the source.
- **After:** Not given in the source.
- **Short-term:** Not given in the source.
- **Long-term:** Not given in the source.
- **Alternatives:** Not given in the source.
- Do not infer these here; the missing proposal body is an open item (see `FILE_TRACKER.md` Open items §2).
- **Priority / effort:** Not stated in a proposal body.

## X-09 — two different proposals

### X-09 (include-core) — enum-name totality test

- **Source:** `modules/include-core.md` §1 (`include/symmath/core/api.hpp`, P2 / S; also §10, §26).
- **Before:** `*_name()` functions return `"?"` out-of-range in some headers and fall through to a real value in others (`condition_policy_name`, `node_family_name`/`node_subtype_name`); nothing checks totality over an enum.
- **After:** An inventory/totality test: every `SYMMATH_API`/`SYMMATH_STUB` declaration is listed (the S-13 marker), and every `*_name()` function is checked for totality over its enum — every value named, one agreed out-of-range literal (C-10's discipline).
- **Short-term:** Additive test; the S-13 macro change makes stubs countable.
- **Long-term:** Name tables become generated, checked artifacts instead of hand-maintained appendices.
- **Alternatives:** Keep identical macros + review — rejected (already lost its scripts).
- **Priority / effort:** P2 / S.

### X-09 (include-others) — header contract tests

- **Source:** `modules/include-others.md` §51 (`include/symmath/symmath.hpp`, P1 / S) and registry (cross-cutting).
- **Before:** Default-constructed results read as "success" in 21 places (`failure` defaults to `NotSupported`, `resolved()` value-only); `*_name()` functions are not total; the umbrella omits 14 headers and nothing notices.
- **After:** Header contract tests asserting: default-constructed results are never "success"; every `*_name()` is total; every `*_report` mirrors its pure face on success; the umbrella is complete (each `include/symmath/**/*.hpp` excluding `core/` is included by `symmath.hpp` and covered by `declared_operations()`).
- **Short-term:** 14 includes added; one contract test plus a `family()` accessor.
- **Long-term:** The umbrella and the §24 catalogue become measurable instead of claimed.
- **Alternatives:** Keep the umbrella partial and document "include the header directly" — rejected (already hid the omission).
- **Priority / effort:** P1 / S.

---

## Verification

- **Counted:** 81 distinct `(ID, originating module)` new proposals under 44 bare IDs (T-13…T-31, T-33; C-05…C-10; S-06…S-13; P-04…P-06; E-06…E-08; X-06…X-09), plus the 11 baseline ID ranges reused (T-01…T-12, S-01…S-05, C-01…C-04, P-01…P-03, E-01…E-05, X-01…X-05) which are *not* re-listed. Every entry above carries a source module doc + section, a before/after, short-/long-term impact, alternatives, and priority/effort from the source — except the six ⚠ gap/partial entries, whose missing pieces are stated explicitly rather than invented.
- **Not renumbered:** IDs, priorities and efforts are the fragments' own. Renumbering into a single global registry (resolving the collision groups in the index) is a required follow-up before implementation, not something this documentation merge silently performs.
- **Files written by this merge:** only `docs/architecture/FILE_TRACKER.md` (merged canonical tracker, 279 `- [x]` rows) and this `docs/architecture/ADDENDUM_PER_FILE.md`. No production or test code was touched, and no other architecture document was edited.
