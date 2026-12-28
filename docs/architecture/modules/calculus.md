# Module: `src/calculus/` — open proposals only

**HEAD `59689ed4`, 28/dez/2026, branch `v2`.** 26 still-open proposal blocks (3 registry proposals + per-file §1–§23).

Implemented items removed (f9c40e04); only still-open proposals remain, each with file:line evidence, a condensed Before/After sketch, and priority/effort.

## Registry — T-13: `PathScopedTrail` (P1, M)

- **File:** `src/calculus/integ_detail.hpp`, `src/calculus/integ_detail.cpp`, `src/calculus/integrate.cpp`
- **Evidence:** `IntegrationTrail` is `std::vector<Expression>` at `integ_detail.hpp:31`; `on_trail` scans by `expr_equal` at `integ_detail.cpp:1192`; trail copies at `integrate.cpp:1573,1581,1778,1785,1835,1868,1896,2445`.
- **Before:**
  ```cpp
  if (calc_integ::on_trail(trail, e)) return std::nullopt;
  ```
- **After:**
  ```cpp
  // RAII TrailGuard pushes a CanonicalKey (T-03) on entry, pops on destruction;
  // on_trail becomes a membership query; depth/budget (T-12) live in the same scope.
  ```

## Registry — S-06: definite-integration gate pipeline as an explicit state machine (P1, L)

- **File:** `src/calculus/integrate.cpp`
- **Evidence:** no `DefiniteGate`/`GateOutcome`; chain still in `integrate_definite_impl` at `integrate.cpp:11853` with `bool& algebraic_inconclusive` at `:11898`, `pole_gate_publication` still taking `bool& inconclusive` at `:11220-11224`; gate helpers (`:11569,11595,11617,11722,11800`) still return `std::optional<IntegrationResult>` and are sequenced by `if`.
- **Before:**
  ```cpp
  if (const auto published = pole_gate_publication(..., algebraic_inconclusive, ...)) return *published;
  if (algebraic_inconclusive) return missing(...);
  ```
- **After:**
  ```cpp
  enum class DefiniteGate { NamedTheorems, Symmetry, HalfLines, SymBound, FTCParametric, PoleGate, AbsSplit, Primitive, FTC };
  // Each gate returns GateOutcome { Status, IntegrationResult value, FailureKind };
  // PoleGate returns Clear | ProvenPole | Inconclusive — no out-param.
  ```

## Registry — X-06: calculus pole / oracle property matrix (P1, M)

- **File:** `tests/calculus_pole_audit_test.cpp`, `src/calculus/integrate.cpp`, `src/calculus/limit_detail.cpp`, `src/calculus/integ_detail.cpp`
- **Evidence:** pole behaviour still pinned by named examples (`tests/calculus_pole_audit_test.cpp:119` and `test_shc248_*` scenarios); no seeded generator over lattice × position × order × removable/genuine, and no generated `differentiate∘integrate` property.
- **Before:** pole behaviour is pinned by named examples (`shc248_*`, `calculus_pole_audit_test`).
- **After:** a seeded generator over {rational, irrational, transcendental lattice} × {interior, edge, exterior} × {odd, even, fractional order} × {removable, genuine} asserting `differentiate∘integrate` identity where `Closed`, `Divergent` only on proven poles, and `NotSupported` (E-01 kinds) otherwise.

## §1 — `src/calculus/calc_detail.hpp` — T-06 + E-03 (P1, M)

- **File:** `src/calculus/calc_detail.hpp`
- **Evidence:** `bool confirms_antiderivative(...)` at `calc_detail.hpp:66`; `std::optional<AffineShape> affine_shape(...)` at `:80`; `count_literal_invalid_log_nodes` at `:52` with the `>= 2` threshold local to three callers (`integrate.cpp:358-359`, `limit.cpp:176-177`, `series.cpp:462`).
- **Before:**
  ```cpp
  bool confirms_antiderivative(const Expression& integrand, const Expression& primitive,
                               const Expression& var);
  ```
- **After:**
  ```cpp
  VerificationReport confirms_antiderivative(...);  // GateResult per leg:
                                                    // ExprEqual, Equivalent, CanonRat, Radical, PowerBasis
                                                    // + bool all_proven() const
  AttemptResult<AffineShape> affine_shape(...);     // E-03, carrying the failure kind
  ```

## §2 — `src/calculus/calc_detail.cpp` — C-01/T-03 + T-06 + T-09 (P1, M)

- **File:** `src/calculus/calc_detail.cpp`
- **Evidence:** `format(a) < format(b)` at `calc_detail.cpp:238`; `bool confirms_antiderivative` at `:266` with the same short-circuit leg chain at `:276-296`; `pow_domain_real` at `:359`; `CanonBudget{512}` literals at `:322,416`.
- **Before:**
  ```cpp
  return format(a) < format(b);
  ```
- **After:**
  ```cpp
  return canonical_key(a) < canonical_key(b);  // CanonicalKey built once per oracle call, T-03
  // Oracle returns the VerificationReport from §1; pow_domain_real becomes
  // classify_power(base, exponent) (T-09), shared with limit_detail and integrate.
  ```
- **Priority/effort note:** sort alone **P1 / S** (full proposal **P1 / M**).

## §3 — `src/calculus/continuity.cpp` — T-05/T-06 + E-02 (P1, M)

- **File:** `src/calculus/continuity.cpp`
- **Evidence:** `classify_from_sides(...)` still returns a bare `ContinuityClass` at `continuity.cpp:55`; `report.failure` still copied from the side reports at `:93,97`; `report.reason` is still a `const char*` at `:83,125,132`.
- **Before:**
  ```cpp
  ContinuityClass classify_from_sides(const Expression& from_below_value,
                                      const Expression& from_above_value,
                                      const Expression& value_at_point);
  ```
- **After:**
  ```cpp
  PublishResult<ContinuityClass> classify_from_sides(...);
  // GateReport with BelowMeasured, AboveMeasured, SideAgreement, ValueAtPoint gates;
  // reason becomes a typed ContinuityRefusal enum, one literal in continuity_refusal_name().
  ```

## §4 — `src/calculus/diff_detail.hpp` — E-03 + T-06 (P1, S)

- **File:** `src/calculus/diff_detail.hpp`, `src/calculus/diff_detail.cpp`
- **Evidence:** `classify_component_block` still takes only `(expression, variable)` and drops `Assumptions`; the public 2-arg boundary still calls the internal `classify_node` with `Assumptions{}` at `diff_detail.cpp:795`.
- **Before:**
  ```cpp
  ComponentBlockCause classify_component_block(const Expression& expression,
                                               const Expression& variable);
  ```
- **After:**
  ```cpp
  // Add const Assumptions& assumptions (default Assumptions{} at the boundary) and
  // return a GateReport whose first failing gate carries ComponentBlockCause plus FailureKind.
  ```

## §5 — `src/calculus/diff_detail.cpp` — T-06/E-03 (P1, M)

- **File:** `src/calculus/diff_detail.cpp`
- **Evidence:** `std::optional<Expression> diff_core` at `diff_detail.cpp:610`; diagnostic mirror `classify_node` still separate at `:677`; `diff_abs` still returns `nullopt` at `:295`; `catalog_derivative` still returns `nullopt` for `DerivShape::None` at `:505`.
- **Before:**
  ```cpp
  std::optional<Expression> diff_power(const Expression& base, const Expression& exponent,
                                       const Ctx& ctx);
  ```
- **After:**
  ```cpp
  // Internal helpers return AttemptResult<Expression> (gates: RuleExists / SignHypothesis /
  // Overflow); diff_core folds attempts into one GateReport; classify_component_block is
  // deleted in favour of reading the report (one dispatch, not two).
  ```

## §6 — `src/calculus/differentiate.cpp` — E-02 + E-03 (P1, M)

- **File:** `src/calculus/differentiate.cpp`
- **Evidence:** `derivative_gap_reason` still returns `std::optional<const char*>` at `differentiate.cpp:125`; `try_derivative_orders`/`try_mixed_partial` still take `FailureKind&` out-parameters at `:261,330`; `> 32` normalisation threshold still at `:56`.
- **Before:**
  ```cpp
  bool try_derivative_orders(..., FailureKind& failure);
  bool try_mixed_partial(..., FailureKind& failure);
  ```
- **After:**
  ```cpp
  AttemptResult<std::vector<...>> try_derivative_orders(...);
  AttemptResult<std::vector<...>> try_mixed_partial(...);
  // No FailureKind& out-parameter.
  ```

## §7 — `src/calculus/integ_closure.hpp` — E-03 + S-03 (P1, S)

- **File:** `src/calculus/integ_closure.hpp`
- **Evidence:** `std::optional<Expression> closure_antiderivative` at `integ_closure.hpp:27`; no budget or strategy identity is exposed (`kOrbitCap` is private to the `.cpp`).
- **Before:**
  ```cpp
  std::optional<Expression> closure_antiderivative(const Expression& integrand,
                                                   const Expression& var);
  ```
- **After:**
  ```cpp
  AttemptResult<Expression> closure_antiderivative(...);
  // strategy = "orbit_closure"; gates: TranscendentalFamily, OrbitClosed, SystemConsistent.
  ```

## §8 — `src/calculus/integ_closure.cpp` — C-01/T-03 + T-12 + T-06 (P1, M)

- **File:** `src/calculus/integ_closure.cpp`
- **Evidence:** keys still interned via `atom_intern(format(atom))` at `integ_closure.cpp:112`; `build_closure` still returns bare `nullopt` on cap exhaustion (`:192`), `kOrbitCap = 8` at `:33`, `kElementNodeCap = 300` at `:34`; zero-solution special case still a `nullopt` branch at `:240-250`.
- **Before:**
  ```cpp
  const std::string key = format(atom);
  ```
- **After:**
  ```cpp
  // Coord keyed by CanonicalKey/AtomId (T-03), built once per orbit;
  // build_closure returns AttemptResult<OrbitClosure> carrying BudgetExhausted (E-01)
  // vs OrbitNotClosed; caps move to a named ResourceBudget (T-12).
  ```

## §9 — `src/calculus/integ_detail.hpp` — T-10 + T-06 + E-01 (P1, M)

- **File:** `src/calculus/integ_detail.hpp`
- **Evidence:** `ProperPlan` still carries both `bool quadratic` and `std::vector<QuadraticPiece> quad_pieces` at `integ_detail.hpp:92-93`; `std::optional<int> liate_rank` at `:127`; `PvRouteOutcome` still has only `verdict` + `value` at `:225-228`; `RationalRootDeflation::budget_hit` still a `bool` at `:280`; `bool has_interior_pole` at `:145` beside typed `ray_pole_status` at `:159`.
- **Before:**
  ```cpp
  struct ProperPlan {
    std::vector<Expression> terms;
    bool quadratic = false;
    std::vector<QuadraticPiece> quad_pieces;
  ```
- **After:**
  ```cpp
  // Drop quadratic (derived: !quad_pieces.empty()); liate_rank returns
  // std::optional<PartsRank>; PvRouteOutcome gains a GateReport;
  // budget_hit becomes FailureKind::BudgetExhausted | None.
  ```

## §10 — `src/calculus/integ_detail.cpp` — E-03 + T-06 + T-12 (P1, L)

- **File:** `src/calculus/integ_detail.cpp`
- **Evidence:** caps still bare literals at `integ_detail.cpp:56-58` (`kCanonBudget = 4096`, `kMaxRootProbes = 1024`, `kMaxPoleConditions = 16`); `RootProbe.probe_budget_hit` still a `bool` at `:178`, set at `:196,205`; planning entry points still return `std::optional`/`nullopt` throughout; `PvRouteOutcome` per-piece verdicts still discarded (`pv_definite_route` at `:2071`); `solve_linear_exact` still at `:609` with underdetermined/inconsistent conflated.
- **Before:**
  ```cpp
  RootProbe next_rational_root(const DensePoly& poly) {
    ...
    if (++probes > kMaxRootProbes) return RootProbe{std::nullopt, true};
  ```
- **After:**
  ```cpp
  // Planning functions return AttemptResult<...> with strategy + gate
  // (Factorisation, CoverUp, QuadraticProof, Budget); RootProbe carries
  // FailureKind::BudgetExhausted; caps become named ResourceBudget fields.
  ```

## §11 — `src/calculus/integ_radical.hpp` — T-06 (P1, S)

- **File:** `src/calculus/integ_radical.hpp`
- **Evidence:** `bool radical_forms_equal(..., const Expression& var, CanonBudget& budget)` at `integ_radical.hpp:33-34` — `var` still required and unused, budget still by reference.
- **Before:**
  ```cpp
  bool radical_forms_equal(const Expression& left, const Expression& right,
                           const Expression& var, CanonBudget& budget);
  ```
- **After:**
  ```cpp
  GateResult radical_forms_equal(...);  // { bool proven; FailureKind kind; }
                                        // (or AttemptResult<bool>); CanonBudget by value,
                                        // drop var.
  ```

## §12 — `src/calculus/integ_radical.cpp` — T-06 + E-01 (P1, M)

- **File:** `src/calculus/integ_radical.cpp`
- **Evidence:** `radical_forms_equal` still a `return false` chain at `integ_radical.cpp:358-383` (multiple bases `:374-375`, no radicals `:376`, different bases `:378`, `q < 2` `:381`, symbol collision `:383`); `kMaxDenominator = 6` still a local literal at `:43`.
- **Before:**
  ```cpp
  if (!collect_family(left, left_base, left_hits)) return false;      // múltiplas bases
  if (!collect_family(right, right_base, right_hits)) return false;   // múltiplas bases
  if (!left_base && !right_base) return false;                        // nenhum radical
  ```
- **After:**
  ```cpp
  // Return a RadicalProof report with gates SingleFamily, DenominatorWithinCap,
  // SymbolFresh, Budget, ReducedToZero; absorb_scaled_bases returns
  // AttemptResult<...> distinguishing NoAbsorptionNeeded from AbsorptionFailed.
  ```

## §13 — `src/calculus/integ_trigpow.hpp` — T-06 (P1, S)

- **File:** `src/calculus/integ_trigpow.hpp`
- **Evidence:** `bool power_basis_equal(..., CanonBudget& budget)` at `integ_trigpow.hpp:41`; `power_basis_normalize` / `hyperbolic_definition_pass` still bare `Expression` returns at `:29,35`.
- **Before:**
  ```cpp
  bool power_basis_equal(const Expression& left, const Expression& right, CanonBudget& budget);
  ```
- **After:**
  ```cpp
  GateResult power_basis_equal(...);  // naming the attempt that proved it:
                                      // PureBasis | HyperbolicDefinition | Mirrored
  // Normalisers return AttemptResult<Expression> with a changed flag.
  ```

## §14 — `src/calculus/integ_trigpow.cpp` — C-02 + T-06 (P1, M)

- **File:** `src/calculus/integ_trigpow.cpp`, `src/internal/trig_identities.cpp`
- **Evidence:** twin Pythagorean rule still duplicated — `pythagorean_node` at `integ_trigpow.cpp:53` beside `pythagorean_rule`/`k_pythagorean_table` in `src/internal/trig_identities.cpp:76,87`, still labelled "GÊMEO CONSCIENTE" at `integ_trigpow.cpp:26`; `power_basis_equal` still returns `bool` at `:556` with A/C/B attempt order only in comments; `hyperbolic_definition_pass` still takes no budget at `:281`.
- **Before:**
  ```cpp
  bool power_basis_equal(const Expression& left, const Expression& right, CanonBudget& budget) {
    if (basis_forms_equal(left, right, budget)) return true;
    { /* mirrored attempt C */ ... }
    return basis_forms_equal(def_left, def_right, budget);
  ```
- **After:**
  ```cpp
  // Extract the shared Pythagorean rule into internal/ (C-02) used by both pipelines;
  // return a GateResult naming the attempt; give hyperbolic_definition_pass a
  // CanonBudget it actually spends.
  ```

## §15 — `src/calculus/integrate.cpp` — S-03 + E-03 + T-13 + S-06 + T-06 (P1, L)

- **File:** `src/calculus/integrate.cpp`
- **Evidence:** every `row_*` still returns `std::optional<Expression>` (`integrate_mul_row` at `integrate.cpp:2732`, `integrate_node` at `:2921`, `row_rational` at `:1692`); trail still `std::vector<Expression>` copied by value (see T-13); `kMaxDepth = 16` at `:91`, `expand_power_of_sum` cap `n > 8` at `:1531`, `row_gauss_*` cap `n > 20` at `:2246`; bare `missing(FailureKind::NotSupported)` still occurs at `:9687,9709,...` (73 sites; the definite path carries `IntegrationRefusal` at `:11814-11827,11921`); `half_line_via_primitive` and the `±∞` split duplicate the "primitive first, then tail" sequence three times (`:4413, 4484, 4490`).
- **Before:**
  ```cpp
  std::optional<Expression> integrate_mul_row(const Expression& e, ...) {
    if (const auto combined = row_exponent_combine(...)) return combined;
    ...
    if (const auto closure = calc_integ::closure_antiderivative(e, x)) return closure;
    ...
    return row_identity_candidate(...);
  }
  ```
- **After:**
  ```cpp
  // Each row_* returns AttemptResult<Expression> with strategy id; integrate_node runs an
  // ordered strategy chain (S-03) recording attempts; the trail becomes T-13's TrailGuard;
  // integrate_definite becomes S-06's state machine.
  ```
- **Priority/effort note:** strategy-chain record alone **P1 / M** (full proposal **P1 / L**).

## §16 — `src/calculus/limit.cpp` — T-06 + E-01/E-02 (P1, M)

- **File:** `src/calculus/limit.cpp`
- **Evidence:** `from_point` still stamps `ProofOrigin::ExactComputation` from `status == Exists && failure == None` at `limit.cpp:58`; `blocking_kind` still invents `FailureKind::NotSupported` at `:129-130`; `limit_multivariate` still returns a bare `FailureKind::NotSupported` at `:249-254` with no typed refusal; `limit_detail_carries_duplicate_literal_invalid_log` still re-checks the `>= 2` threshold at `:176-177`.
- **Before:**
  ```cpp
  if (result.status == LimitStatus::Exists && result.failure == FailureKind::None)
    result.origin = ProofOrigin::ExactComputation;
  ```
- **After:**
  ```cpp
  // from_point takes the GateReport from limit_detail (T-06) and derives origin from it;
  // limit_multivariate returns a typed LimitRefusal (MultivariateUndecided);
  // blocking_kind propagates the component's report.
  ```

## §17 — `src/calculus/limit_detail.hpp` — E-05 + T-06 (P1, S)

- **File:** `src/calculus/limit_detail.hpp`
- **Evidence:** `PointResult` still defaults `status` to `LimitStatus::Unknown` and `failure` to `FailureKind::None` at `limit_detail.hpp:58-60`, `used_cancellation` still a bare `bool` at `:61`; `finite_limit`/`symbolic_finite_limit`/`infinite_limit` still take `CanonBudget&` by reference (`:76,95,118`).
- **Before:**
  ```cpp
  struct PointResult {
    LimitStatus status = LimitStatus::Unknown;
    std::optional<Expression> value;
    FailureKind failure = FailureKind::None;
    bool used_cancellation = false;
  ```
- **After:**
  ```cpp
  // Default failure to a not-proven sentinel (E-05); PointResult gains a GateReport
  // (route taken: Direct | Cancellation | Pole | LeadingTerm | L'Hôpital);
  // CanonBudget by value.
  ```

## §18 — `src/calculus/limit_detail.cpp` — T-09 + T-06 + S-03 + T-12 (P1, L)

- **File:** `src/calculus/limit_detail.cpp`
- **Evidence:** `eval_pow` still re-implements the `0^k` matrix at `limit_detail.cpp:111-135`; `publishable_value` still a `bool` gate at `:1358`; local caps still literals at `:573-574` (`kMaxCancellationRounds = 32`, `kMaxPoleMultiplicity = 64`) and `:1200` (`kMaxSeriesOrder = 8`); `oscillatory` still a syntactic `bool` detector at `:3261`.
- **Before:**
  ```cpp
  if (base.value.is_zero() && !exponent->is_negative()) return ev_value(Rational(0));
  ```
- **After:**
  ```cpp
  PowerClass pc = classify_power(base, exponent);  // (T-09) shared with calc_detail/integrate
  // publishable_value returns a GateReport; the tail cascade becomes a strategy chain
  // (S-03) recording which tail fired; caps become a ResourceBudget (T-12).
  ```
- **Priority/effort note:** `PowerClass` alone **P0 / S** (full proposal **P1 / L**).

## §19 — `src/calculus/rational_shape.cpp` — T-06 + P-02 (P1, M)

- **File:** `src/calculus/rational_shape.cpp`
- **Evidence:** `report.origin = ProofOrigin::ExactComputation` still asserted for every `Analyzed` result at `rational_shape.cpp:184`; `RealRootCompleteness` still decided by `residual.size()` / `scan.aborted` heuristic at `:241-254`; `NotARationalRatio` still paired with both `InvalidArgument` (`:164,167,179`) and `NotSupported` (`:173,197,311`); `CanonBudget{65536}` literals still at `:165,309`.
- **Before:**
  ```cpp
  report.origin = ProofOrigin::ExactComputation;
  ```
- **After:**
  ```cpp
  // RationalShapeReport gains a GateReport (Reduction, RootScanComplete, SideLimits) and
  // RealRootCompleteness is constructed from the residual's degree + scan count (P-02),
  // not residual.size() >= 4.
  ```

## §20 — `src/calculus/series.cpp` — E-01 + T-12 + T-05 (P1, M)

- **File:** `src/calculus/series.cpp`
- **Evidence:** `kMaxOrder = 64` still at `series.cpp:42`; the `>` vs `>=` boundary mismatch persists (`:664` `order > kMaxOrder` vs `:935` `data.order >= kMaxOrder`), both `FailureKind::ResourceLimit`; `named_refusal` still maps `RefusedDivergent` and `ConvergedConditional` to `NotSupported` at `:1324,1342` (and `RefusedOutOfFamily` to `NotSupported` at `:1475,1482,1491`); the own expansion-point log scan `series_count_literal_invalid_log_fn_nodes` still at `:436-462` (`>= 2` at `:462`).
- **Before:**
  ```cpp
  if (order > kMaxOrder) { data.failure = FailureKind::ResourceLimit; return data; }
  ```
- **After:**
  ```cpp
  // FailureKind::BudgetExhausted for both caps (append-only E-01),
  // RefusedDivergent -> Divergent / NotProven kinds in named_refusal;
  // SeriesData gains a GateReport for the derivative_terms abort reason.
  ```

## §21 — `src/calculus/series_extensions.cpp` — E-01/E-05 + T-12 (P1, S)

- **File:** `src/calculus/series_extensions.cpp`
- **Evidence:** `order > 64 -> ResourceLimit` still a hard-coded literal at `series_extensions.cpp:31`; `radius_unknown()` still returns `FailureKind::NotSupported` at `:173-175`; `multivariate_series` still returns `NotSupported` for non-polynomial input (`:102,119,124`).
- **Before:**
  ```cpp
  if (order > 64) { data.failure = FailureKind::ResourceLimit; return data; }
  ```
- **After:**
  ```cpp
  // Use series.cpp's kMaxOrder via a shared ResourceBudget (T-12) and
  // FailureKind::BudgetExhausted; radius_unknown() becomes NotProven (E-05) with the
  // reason in a GateReport (T-06).
  ```

## §22 — `src/calculus/sum_product.cpp` — E-01 + S-03 + C-01 (P1, M)

- **File:** `src/calculus/sum_product.cpp`
- **Evidence:** `divergent()` still sets `FailureKind::NotSupported` at `sum_product.cpp:110-113`; `preserved()`/`evaluated()` still convention-set `failure` at `:85-106`; `convergence_analysis` `unknown()` still `NotSupported` at `:2301-2305`; `read_geometric` still duplicated — `GeoRead` reader here at `:299` beside the `GeometricReading` reader in `series.cpp:1084,1155`; `kDirectRangeCap = 64` still a local literal at `sum_product.cpp:12`.
- **Before:**
  ```cpp
  SumOutcome divergent() {
    SumOutcome o;
    o.status = SumStatus::Divergent;
    o.failure = FailureKind::NotSupported;
    return o;
  }
  ```
- **After:**
  ```cpp
  // divergent() -> FailureKind::Divergent (append-only, E-01); unknown() -> NotProven;
  // unify the geometric readers into one calc_detail reader (C-01); infinite_sum records
  // the attempted families in a GateReport (S-03).
  ```

## §23 — `src/calculus/vector_ops.cpp` — T-06 + E-02 (P1, M)

- **File:** `src/calculus/vector_ops.cpp`
- **Evidence:** `DiffComponentOutcome` still carries `value + kind + const char* reason + ComponentBlockCause` at `vector_ops.cpp:56-61`; `diff_component` still runs a second diagnostic derivation `differentiate_with_reason(..., Assumptions{}, ...)` at `:84`; `hessian_impl` symmetry still a `bool` at `:272` publishing `ReportedUnverified` with string `"hessian_symmetry_unchecked"` at `:287`; `classify_critical_point_impl` still returns `Unverified` for both undecidable derivatives and non-rational minors (`:462,477,484,496`); `normalized_vars` still the identity function at `:37-39`.
- **Before:**
  ```cpp
  const auto diff = differentiate(expression, {entry});
  if (ok(diff) && !value_of(diff).is_null())
    return DiffComponentOutcome{value_of(diff), FailureKind::None, nullptr, ComponentBlockCause::Unknown};
  (void)differentiate_with_reason(expression, entry.variable, Assumptions{}, &specific);
  ```
- **After:**
  ```cpp
  // One derivation returning a GateReport (T-06) whose cause is ComponentBlockCause;
  // reason becomes the typed refusal enum; hessian symmetry becomes a GateResult.
  ```
