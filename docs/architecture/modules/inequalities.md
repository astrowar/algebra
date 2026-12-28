# Open proposals — `src/inequalities/` (module: inequalities)

HEAD `59689ed4`, 28 Dec 2026 (branch `v2`).

Implemented items were removed (`SignVerdict` and typed `RelationWitnessRefusal`, commit `f9c40e04`); only the 8 still-open proposal blocks below remain, each trimmed to `file:line` evidence, a condensed Before/After sketch, and priority/effort.

---

## §1 — `src/inequalities/analysis.cpp` — T-24 `SignAlgebra` (total sign tables + `PowerClass` lookup)

- **Evidence:** `combine_sum` `analysis.cpp:431-453` and `combine_product` `:462-493` are still flag functions.
- **Evidence:** `classify`'s `Pow` arm `analysis.cpp:667-715` is still an ordered if-sequence.

```cpp
// BEFORE — analysis.cpp:462-493 (combine_product, abridged)
Sign combine_product(const std::vector<Sign>& parts) {
  bool seen_zero = false;  bool negative = false;  bool any_strict = false;
  bool all_nonzero = true;                       // NonNegative/NonPositive/NonZero all land here
  for (const Sign part : parts) {
    switch (part) {
      case Sign::Positive: any_strict = true; break;
      case Sign::Negative: negative = !negative; any_strict = true; break;
      case Sign::NonNegative: case Sign::NonPositive:
      case Sign::NonZero: all_nonzero = false; break;   // three distinct weak kinds, one flag
      ...
    }
  }
  if (!any_strict) return all_nonzero && !parts.empty() ? Sign::NonZero : Sign::Unknown;
  return negative ? Sign::Negative : Sign::Positive;  // weak factors forgotten
}
```

```cpp
// AFTER — total 7x7 tables, generated once and unit-tested exhaustively (X-01)
constexpr Sign sign_product(Sign, Sign);   // Positive x NonPositive -> NonPositive, etc.
constexpr Sign sign_sum(Sign, Sign);       // Unknown dominates; weak+weak stays weak
// Pow arm becomes a PowerClass lookup (T-09): classify_power(PowerClass, base),
// replacing the ordered if-sequence (1/2, denominator-parity, x^0 become table rows).
Sign sign_of(const Expression&, const Assumptions&);   // unchanged public face
```

- **Priority / effort:** P0 / M (sign feeds inequality flips).

---

## §2 — `src/inequalities/analysis.cpp` — C-07 dispatch tables + T-12 named budget

- **Evidence:** four family/subtype switches unchanged in shape: `eval_exact` `analysis.cpp:90`, `eval_double` `:309`, `classify` leaf `:548` and compound `:641`.
- **Evidence:** `kMaxPower` is still the bare `constexpr int` at `analysis.cpp:49`.

```cpp
// BEFORE — analysis.cpp:90, 309, 548, 641
switch (expression.type().family) {           // eval_exact; eval_double; classify x2
  case NodeFamily::Algebraic: switch (subtype) { case Add: ... }
  case NodeFamily::Functional: switch (subtype) { case Fn: ... }
  case NodeFamily::Numeric: switch (subtype) { case Rational: ... }
  ... // every family, every subtype, mostly `break;`
}
constexpr int kMaxPower = 64;
```

```cpp
// AFTER — one head table, one named budget
enum class HeadKind { Scalar, Add, Mul, Pow, Fn, Other };   // one table: NodeType -> HeadKind
static_assert(head_dispatch.size() == kNodeTypeCount);
HeadKind head_of(const Expression&);   // eval_exact / eval_double / classify all dispatch on it
ResourceBudget budget{ /* .max_integer_power = 64 (was kMaxPower) */ };
```

- **Priority / effort:** P1 / M.

---

## §3 — `src/inequalities/inequality.cpp` — T-25 validated constraint construction + total `Relation` tables

- **Evidence:** `make_constraint` still copies without validation `inequality.cpp:86-91`; `relation_reverse` / `relation_negate` still fall through to `return Relation::Equal;` (`:79`, `:89`).
- **Evidence:** `is_valid_constraint` guards are still repeated at 11 `transformations.cpp` sites.

```cpp
// BEFORE — inequality.cpp:86-91, 67, 79
InequalityConstraint make_constraint(const Expression& lhs, Relation relation,
                                    const Expression& rhs) {
  InequalityConstraint constraint;          // no validation; null sides allowed
  constraint.lhs = lhs;  constraint.relation = relation;  constraint.rhs = rhs;
  return constraint;
}
Relation relation_reverse(Relation relation) {
  switch (relation) { /* ... */ }
  return Relation::Equal;                    // out-of-enum guess
}
```

```cpp
// AFTER — additive: existing make_constraint kept as a precondition-guarded wrapper
std::optional<InequalityConstraint> try_make_constraint(const Expression& lhs,
                                                        Relation relation,
                                                        const Expression& rhs);  // null side -> nullopt
constexpr std::array<std::array<Relation, 6>, 6> kReverseTable;   // indexed by Relation ordinal
constexpr std::array<std::array<Relation, 6>, 6> kNegateTable;
static_assert(kReverseTable.size() == 6 && kNegateTable.size() == 6);
std::optional<Relation> try_relation_reverse(Relation);            // table lookup; no guess default
std::optional<Relation> try_relation_negate(Relation);
```

- **Priority / effort:** P1 / M.

---

## §4 — `src/inequalities/transformations.cpp` — P-06 publish sign premises, including weak ones

- **Evidence:** `combine_multiplicative` still publishes only strict `Positive` premises `transformations.cpp:236-238`; `power_even_exponent` still only strict ones `:418-422`.
- **Evidence:** `absolute_value_expansion` still builds its `=`/`!=` outcome by hand with no conditions `:523-525` (after the `Sign::NonNegative` check at `:510`).

```cpp
// BEFORE — transformations.cpp:234-239
Assumptions conditions;
std::vector<Assumption> items;
if (sign_implies(small_first, Sign::Positive)) items.push_back(positive(both_up ? first.lhs : first.rhs));
if (sign_implies(small_second, Sign::Positive)) items.push_back(positive(both_up ? second.lhs : second.rhs));
if (!items.empty()) conditions = Assumptions(std::move(items));   // NonNegative-only -> empty = "unconditional"
return accepted(result, "multiplicative_combine", std::move(conditions));
```

```cpp
// AFTER — append-only vocabulary in core/assumptions.hpp + one gate (P-03/T-06)
PredicateKind::NonNegative;  Assumption nonnegative(const Expression&);
struct SignPremise { Expression subject; Sign required; Sign established;
                     enum class Origin { Discharged, Hypothesis, Structural } origin; };
struct RuleOutcome { /* ... existing fields ... */
  std::vector<SignPremise> premises;   // additive; conditions derived from premises, not hand-built
};
RuleOutcome accepted_premised(..., std::vector<SignPremise>);  // builds conditions from premises
```

- **Priority / effort:** P1 / M.

---

## §5 — `src/inequalities/transformations.cpp` — E-02 typed refusals + E-01 kinds + E-03/S-02 publish pipeline

- **Evidence:** `refused()` still takes `const char*` `transformations.cpp:28-37`, with 37 literal call sites; `FailureKind` is still chosen per call site (`NotSupported` for unproven premises at `:223, 348, 400, 411, 434, 442`; `InvalidArgument` for domain cases at `:158, 277, 295, 333, 382`).
- **Evidence:** the three hand-built outcomes in `absolute_value_expansion` (`:489-491, 502-504, 523-525`) still bypass `accepted()` / `refused()`.

```cpp
// BEFORE — transformations.cpp:28-37, 153-169
RuleOutcome refused(FailureKind failure, const char* reason, const InequalityConstraint& echo) {
  RuleOutcome outcome;  outcome.result.constraints.push_back(echo);  // failure looks like a result
  outcome.failure = failure;  outcome.reason = reason;  return outcome;
}
return refused(FailureKind::NotSupported, "sign_premise_missing", first);   // unproven != unimplemented
return refused(FailureKind::InvalidArgument, "zero_multiplier_collapse", constraint);  // domain != malformed
```

```cpp
// AFTER — one enum, one literal table, one kind mapping
enum class TransformationRefusal { ConstraintInvalid, MiddleTermMismatch, ChainDirectionConflict,
  SignPremiseMissing, MultiplierSignUnknown, ZeroMultiplierCollapse, ZeroDivisor,
  CoefficientVanishes, ExponentNotOdd, /* ... one per literal today */ };
const char* transformation_refusal_name(TransformationRefusal);          // single literal table
FailureKind kind_of(TransformationRefusal);  // NotProven for premises, InvalidArgument for malformed, NotSupported only for unsupported families
RuleOutcome refused(TransformationRefusal, const InequalityConstraint& echo);  // reason = projection
// S-02: accepted() only from a verified candidate; absolute_value_expansion goes through the helpers
```

- **Priority / effort:** P1 / M.

---

## §6 — `src/inequalities/inequality_solve.cpp` — E-02 typed `InequalityRefusal` + E-03 attempt shape (+ S-03, E-01)

- **Evidence:** `collect_critical_boundaries` still returns `std::optional<const char*>` with an out-param `inequality_solve.cpp:204-207`; the boundary helpers still return `std::optional<std::variant<…, const char*>>` (`:459, 534, 577`); `inequality_solve_impl` is still a bare `variant` (`:613`).
- **Evidence:** `failure_kind_for_reason` still maps 4 literals to `InvalidArgument`, 2 to `ResourceLimit`, everything else to `NotSupported` (`:814-829`); the Radicals re-run still clears `critical` / `algebraic_irrational` (`:308-309`).

```cpp
// BEFORE — inequality_solve.cpp:204-211, 814-827
std::optional<const char*> collect_critical_boundaries(const Expression& poly,
                                                       const Expression& variable,
                                                       std::vector<CriticalBoundary>* out);  // out-param + string
FailureKind failure_kind_for_reason(const char* reason) {
  if (reason == nullptr) return FailureKind::NotSupported;
  if (/* 4 literals */) return FailureKind::InvalidArgument;
  if (/* 2 literals */) return FailureKind::ResourceLimit;
  return FailureKind::NotSupported;   // critical_root_not_verified, critical_points_not_complete, ...
}
```

```cpp
// AFTER — typed refusal + attempt record, no variant<result, const char*> / out-params
enum class InequalityRefusal { RelationNotAnAtom, RelationIsEquationUseSolve, RelationNeqUnsupported,
  NonPolynomialInequality, CriticalRootNotVerified, CriticalPointsNotComplete,
  CriticalIsolationOverBudget, CriticalIsolMatchAmbiguous, SampleSignNotDecidable, /* ... */ };
const char* inequality_refusal_name(InequalityRefusal);   // single literal table (public reason = projection)
struct ReductionAttempt {          // E-03: replaces variant<result, const char*> + out-params
  std::optional<InequalityReductionResult> value;   // present iff no refusal
  InequalityRefusal refusal;                   // meaningful iff !value
  std::vector<AttemptRecord> strategies;       // S-03: default solve, Radicals re-run, isolation
};
ReductionAttempt collect_critical_boundaries(const Expression& poly, const Expression& variable);
FailureKind kind_of(InequalityRefusal);  // BudgetExhausted / NotProven / InvalidArgument / NotSupported
```

- **Priority / effort:** P1 / M.

---

## §7 — `src/inequalities/inequality_solve.cpp` — T-26 `RootCertificate` / certified critical boundary

- **Evidence:** `CriticalBoundary` still has the two independent bools `inequality_solve.cpp:176-182`; dedup by `(sort_lo, sort_hi)` is still implemented twice (`:385-395` and `:685-698`).
- **Evidence:** Sturm-leaf matching still uses an unrigorous `double` probe (`:357-359`) with `std::size_t(-1)` / `SIZE_MAX` sentinels (`:352-353, 360, 370`).

```cpp
// BEFORE — inequality_solve.cpp:176-182, 352-378
struct CriticalBoundary {
  Rational sort_lo;  Rational sort_hi;  Expression expr;
  bool point_exact = false;  bool discontinuity = false;
};
std::vector<size_t> leaf_user(open_leaves.size(), std::size_t(-1));   // sentinel indices
const double probe = approximated.numeric_payload();                  // n_evaluate: no error bound
for (size_t j = 0; j < open_leaves.size(); j++) { /* interval containment by double */ }
if (hits != 1u || found == std::size_t(-1) || leaf_user[found] != std::size_t(-1)) return "...";
```

```cpp
// AFTER — location as a variant, one DistinctSet merge, error-bound matching
using Location = std::variant<Rational, RationalInterval>;  // Exact vs Isolated, not a bool
struct RootCertificate {
  Location location;              // Exact(r) or Interval(lo, hi) with lo < hi
  Expression published;           // rational via canon_rat_expr, or radical from the solver
  bool discontinuity;             // denominator root: divides the axis, never a solution
  GateReport proof;               // T-06: rootness + isolation gates that closed
};
std::vector<RootCertificate> merge_boundaries(num, den);   // one DistinctSet<CanonicalKey> (T-03)
std::optional<RootCertificate> match_leaf(const Expression& radical,
                                          const IsolatedRealRoot& leaf);  // numv_eval with error bound
```

- **Priority / effort:** P1 / M.

---

## §8 — `src/inequalities/inequality_solve.cpp` — E-03 tri-state interval intersection + P-02 proven emptiness

- **Evidence:** `intersect_intervals` still returns `std::optional<PieceInterval>` and returns `std::nullopt` for both undecidable boundaries (`inequality_solve.cpp:949, 962, 974`) and proven-empty intersections (`:975, 977`).
- **Evidence:** `reduce_inequality_system` still sets `empty_proven = true` whenever `next.empty()` (`:1058-1060`), and `atom_relation_bound` still returns `false` for `±∞` bounds (`:896`).

```cpp
// BEFORE — inequality_solve.cpp:944-994, 1057-1060
std::optional<PieceInterval> intersect_intervals(const PieceInterval& a, const PieceInterval& b) {
  ...
  if (!cmp) return std::nullopt;          // undecidable
  ...
  if (*cmp > 0) return std::nullopt;      // proven empty  -- same shape as undecidable
}
if (next.empty()) { result.empty_proven = true; return result; }   // undecidable -> "proven empty"
```

```cpp
// AFTER — tri-state born in intersect_intervals, never nullopt
enum class IntersectionOutcome { Intersected, ProvenEmpty, Undecidable };
struct Intersection { IntersectionOutcome outcome; PieceInterval interval; GateId undecidable_gate; };
Intersection intersect_intervals(const PieceInterval& a, const PieceInterval& b);  // never nullopt
// flatten_pieces: ±∞ bounds produce PieceBound{present=false} (ray), not failure;
// reduce_inequality_system: empty_proven only when every outcome is ProvenEmpty
// (P-02: completeness from a constructive partition, not from an empty accumulator).
```

- **Priority / effort:** P0 / M (correctness of a published proof claim).
