# Module: `src/numeric/` — open proposals only

**HEAD `59689ed4`, 28 Dec 2026 (branch `v2`).** Implemented items removed (commit `f9c40e04`: typed `OdeAdvancedRefusal`, `precision_digits` derived from error, single shared Bernoulli table); only the 10 still-open proposal blocks below remain (§4 `ode_advanced.cpp` closed by `f9c40e04`), each trimmed to `file:line` evidence, a condensed Before/After sketch, and priority/effort.

---

## §1 — `src/numeric/integrate.cpp` — S-11 `QuadratureAttempt` + E-04/E-07 halt split

- **Evidence:** `status_to_halt` maps `Converged`/`GoalNotReached`/`EvaluationLimit`/`StepTooSmall`/`NotConverged` to `Halt::Budget` in its `default:` at `integrate.cpp:734-750`; `classify` maps `Diverged`/`Singularity` to `FailureKind::InvalidArgument` at `integrate.cpp:253-260`.
- **Evidence:** `Halt` has 5 values at `integrate.cpp:113` and `QuadKernel` is mutable attempt state at `integrate.cpp:115`; the mass-guard downgrade sets `ResourceLimit` at `integrate.cpp:508-520`.
- **Evidence:** `run_dimension` merges only `if (state.halt == Halt::Ok)` at `integrate.cpp:1006-1012`.

```cpp
// BEFORE — integrate.cpp:734-750 (condensed)
Halt status_to_halt(NumericStatus status) {
  switch (status) {
    case NumericStatus::Diverged: return Halt::Diverged;
    case NumericStatus::NonIntegrableSingularity: return Halt::Singularity;
    case NumericStatus::RecursionLimit: return Halt::Depth;
    case NumericStatus::Converged:
    case NumericStatus::GoalNotReached:
    case NumericStatus::EvaluationLimit:
    case NumericStatus::StepTooSmall:
    case NumericStatus::NotConverged:
    default: return Halt::Budget;
  }
}
// classify: Halt::Diverged / Halt::Singularity -> FailureKind::InvalidArgument
```

```cpp
// AFTER — sketch
enum class Halt { Ok, Diverged, Singularity, Budget, Depth, GoalNotReached };

struct QuadratureAttempt {  // S-11: owns one attempt end-to-end
  Sampler sample; double tol_total; double total_width;
  Rational domain_lo, domain_hi;
  long long budget; long long max_depth;
  double acc = 0.0; double err_sum = 0.0; long long evaluations = 0;
  Halt halt = Halt::Ok;
  double zero_span = 0.0; bool saw_nonzero = false;
  void charge(long long n);
  Halt finish() const;
};

Halt merge_halt(Halt outer, Halt inner);  // inner cause wins if recorded first
// classify maps Halt -> (NumericStatus, FailureKind) through one table:
//   Budget -> (EvaluationLimit, BudgetExhausted)         [E-01]
//   Depth  -> (RecursionLimit,  BudgetExhausted)         [E-01]
//   GoalNotReached -> (GoalNotReached, NotProven)        [E-01]
//   Singularity / Diverged -> (..., SingularityEncountered) [E-07]
```

- **Priority / effort:** P1 / M

---

## §2 — `src/numeric/num_detail.cpp` — C-07 dispatch table

- **Evidence:** Three exhaustive family/subtype switches over the same tree: `eval_node` at `num_detail.cpp:1162`, `sample_node` at `num_detail.cpp:1336`, `gauss_lit` at `num_detail.cpp:1511`.
- **Evidence:** Absence semantics diverge: `eval_node` returns `nullopt` for `Approximate`/`Complex`/`Constant` at `num_detail.cpp:1201-1205,1212`, while `sample_node` returns the payload for `Approximate` and `nullopt` for `Complex` at `num_detail.cpp:1339-1341`.

```cpp
// BEFORE — num_detail.cpp:1162 (representative; same shape at :1336, :1511)
switch (expr.type().family) {
  case NodeFamily::Algebraic:
    switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
      case AlgebraicNodeType::Add: { /* ... */ }
      case AlgebraicNodeType::Mul: { /* ... */ }
      case AlgebraicNodeType::Pow: return eval_pow_exact(expr, var, point);
      case AlgebraicNodeType::RootOf:
      case AlgebraicNodeType::Count: break;   // silent absence
    }
    break;
  // ... all families fall through to std::nullopt ...
}
```

```cpp
// AFTER — sketch: one table per traversal, keyed by (family, subtype)
namespace num_detail::detail {
  using ExactHandler  = std::optional<Rational> (*)(const Expression&, const Expression&, const Rational&);
  using SampleHandler = std::optional<double> (*)(const Expression&, const Expression&, const Rational&, const BindingSet*);
  constexpr auto kExactTable  = ...;  // C-07
  constexpr auto kSampleTable = ...;
  // Adding a subtype without a table entry is a compile error
  // (static_assert on table size vs NodeFamily/Count), not a silent fall-through.
}
```

- **Priority / effort:** P1 / M

---

## §3 — `src/numeric/num_detail.hpp` — T-25 `BindingSet`

- **Evidence:** `sample_double_with` takes `const std::vector<std::pair<Expression, Rational>>&` at `num_detail.hpp:97-99`; lookup scans with `expr_equal`, first match wins, at `num_detail.cpp:1281-1286`.
- **Evidence:** `integrate.cpp:921-928` rebuilds the vector per sample call; separate binding shapes in `ode.cpp:206` (`subst_symbol_state`) and `optimize.cpp:74` (`subst_points`).

```cpp
// BEFORE — num_detail.hpp:97-99
std::optional<double> sample_double_with(const Expression& expr, const Expression& var,
                                         const Rational& point,
                                         const std::vector<std::pair<Expression, Rational>>& bindings);
// lookup at num_detail.cpp:1281-1286: expr_equal scan, first match wins, duplicates tolerated
```

```cpp
// AFTER — sketch
class BindingSet {
 public:
  static std::optional<BindingSet> from(std::vector<std::pair<Identifier, Rational>> entries);
  std::optional<Rational> at(Identifier id) const;
  std::size_t size() const;
};
std::optional<double> sample_double_with(const Expression& expr, const Expression& var,
                                         const Rational& point, const BindingSet& bindings);
// ode.cpp subst_symbol_state and optimize.cpp subst_points take a BindingSet
// adapter instead of their own vector<pair<...>> shapes.
```

- **Priority / effort:** P2 / S

---

## §5 — `src/numeric/ode.cpp` — P-06 `NumericConvergenceProof` + E-01/E-07 stop-cause table

- **Evidence:** Combined `!prepare_walk(...) || !read_tolerance(...)` maps both a bad anchor and a non-positive tolerance to `InvalidArgument` at `ode.cpp:1981-1985`; `solution.error_witness = walk.witness` is a bare `double` at `ode.cpp:2012`.
- **Evidence:** Blanket `Converged ? None : ResourceLimit` appears at `ode.cpp:690,1043,1231,1458,1629,2014,2215`; `WalkState` at `ode.cpp:338-357` carries `tol_abs`/`tol_rel`/`witness` used only by adaptive; `BoundKind::Unknown` nodes carry `decimal_unit(digits)` errors at `ode.cpp:302-308,317-322`.
- **Evidence:** `n_ode_solve` returns default-constructed `OdeSolution{}` for unsupported shapes at `ode.cpp:2468,2481,2487-2489`.

```cpp
// BEFORE — ode.cpp:1981-1985, 2012-2014 (condensed)
if (!prepare_walk(walk, initial, range, options, interpolant, shape) || !read_tolerance(options, walk)) {
  solution.status = NumericStatus::NotConverged;    // anchor invalid OR tolerance non-positive
  solution.failure = FailureKind::InvalidArgument;
  return solution;
}
solution.error_witness = walk.witness;              // bare double, adaptive only
solution.failure = status == NumericStatus::Converged ? FailureKind::None : FailureKind::ResourceLimit;
```

```cpp
// AFTER — sketch
enum class OdeStopCause { ReachedTarget, StepFloor, BudgetExhausted, AttemptCap,
                          BadAnchor, BadTolerance, UnsupportedMethod, ShapeOutOfScope };

struct NumericConvergenceProof {          // P-06, shared by numeric faces
  OdeMethod method; double abs_tol; double rel_tol;
  double max_scaled_local_error;          // was walk.witness, now with its tolerances
  long long accepted_steps; long long rejected_attempts; long long evaluations;
  OdeStopCause stop_cause;
};

// One table: stop cause -> (NumericStatus, FailureKind). StepFloor is a
// singularity-driven stop (E-07); caps are BudgetExhausted (E-01);
// BadAnchor/BadTolerance are InvalidArgument; UnsupportedMethod/Shape
// are NotSupported with a typed refusal (E-02).
OdeSolution result_from_proof(const NumericConvergenceProof& proof);
```

- **Priority / effort:** P1 / M

---

## §6 — `src/numeric/optimize.cpp` — T-24 `TrackedValue` / `ErrorBound` for the published point

- **Evidence:** `assemble_result` takes `bool converged` at `optimize.cpp:383-395`, derived from `below_resolution` at `optimize.cpp:672`; status/failure are a `Converged ? None : ResourceLimit` ternary at `optimize.cpp:394-395`.
- **Evidence:** `coordinate_witness` attaches `decimal_unit(digits)` as the `Estimated` error at `optimize.cpp:371-373`; `OptimizationResult` still has `Approximation value` + `failure = NotSupported` default at `include/symmath/numeric/optimize.hpp:81-86`.
- **Evidence:** `SearchState::budget` defaults to `100000` at `optimize.cpp:179` and is immediately overwritten from `options.limits.max_evaluations` at `optimize.cpp:317`.

```cpp
// BEFORE — optimize.cpp:371-373, 394-395
ComplexApproximation coordinate_witness(const Rational& value, long long digits) {
  const Approximation re{value, num_detail::decimal_unit(digits), BoundKind::Estimated};
  const Approximation im{Rational(0), Rational(0), BoundKind::Rigorous};
  return ComplexApproximation{re, im};
}
result.status = converged ? NumericStatus::Converged : NumericStatus::EvaluationLimit;
result.failure = converged ? FailureKind::None : FailureKind::ResourceLimit;
```

```cpp
// AFTER — sketch
struct ErrorBound {
  Rational magnitude;
  BoundKind kind;                       // Rigorous | Estimated | Unknown
  enum class Origin { Truncation, Rounding, Sampling, Resolution, Extrapolation } origin;
};
struct TrackedValue { Rational value; ErrorBound bound; };   // variant for complex in §10

// assemble_result publishes a NumericConvergenceProof (P-06) with
// stop_cause = ResolutionFloor | BudgetExhausted | StartUnsamplable,
// and value = TrackedValue{..., {decimal_unit(digits), Estimated, Resolution}}.
OptimizationResult assemble_result(const SearchState& state, NumericConvergenceProof proof);
```

- **Priority / effort:** P1 / S

---

## §7 — `src/numeric/result.cpp` — bridge from a proof, not from a status

- **Evidence:** `bridge_component` still takes `status`/`failure`/`iterations`/`method`, not a proof, at `result.cpp:67-79`; `results_from_roots` still publishes only `witness.roots.front()` at `result.cpp:99-107`.
- **Evidence:** `NumericalResult` fields are still non-optional `long long`/`NumericalMethod` at `include/symmath/numeric/result.hpp:64-66`; `result_from_n_integration` still sets `iterations = witness.evaluations` at `result.cpp:127-132`.
- **Evidence:** `result_from_n_sum` still labels only `SumMethod::WynnEpsilon` and maps the other methods to `Unspecified` at `result.cpp:150-157`.

```cpp
// BEFORE — result.cpp:67-69, 102 (condensed)
NumericalResult bridge_component(const Approximation& component, NumericStatus status,
                                 FailureKind failure, long long iterations,
                                 NumericalMethod method) { /* ... */ }
const ComplexApproximation& first = witness.roots.front();   // only the first root survives
```

```cpp
// AFTER — sketch
struct NumericalResult {
  std::optional<Approximation> value;
  std::optional<long long> precision_digits;   // nullopt = not recorded
  std::optional<long long> iterations;         // nullopt = not recorded
  std::optional<NumericalMethod> method;       // nullopt = not recorded
  std::optional<NumericConvergenceProof> proof; // completeness/multiplicity live here
  NumericStatus status; FailureKind failure;
};

NumericalResult bridge_component(const Approximation& component,
                                 const NumericConvergenceProof& proof,
                                 NumericalMethod method);
std::vector<NumericalResult> results_from_roots(const RootsResult& witness);  // all roots, proof.complete carried
```

- **Priority / effort:** P1 / S

---

## §8 — `src/numeric/roots.cpp` — T-04 sparse polynomial + P-06 completeness proof

- **Evidence:** `CoeffMap` is a bare `flat_ordered_map` at `roots.cpp:211`; Q and Q(i) multiplicity loops are duplicated at `roots.cpp:255` (`multiplicity_of`) and `roots.cpp:315` (`multiplicity_of_gauss`); `record_root` dedups linearly by `root.re.value` only at `roots.cpp:439-443`.
- **Evidence:** `n_roots` publishes `Converged`/`None` from `scanned.stopped` and sets completeness only by multiplicity sum at `roots.cpp:842-844`, with the incomplete cause as the string `"non_gaussian_root_pair"` at `roots.cpp:848-849`; `find_root_bracketed` maps an unverified residual to `InvalidArgument` at `roots.cpp:1083-1088`.
- **Evidence:** Budgets are `long long&` decremented by reference at `roots.cpp:137,350,451,475,767,953`, with `budget_hit`/`stopped` bools re-read by `n_roots`.

```cpp
// BEFORE — roots.cpp:211, 842-849 (condensed)
using CoeffMap = flat_ordered_map<long long, Rational>;   // degree recovered from rbegin() everywhere
result.complete = !result.roots.empty() && sum_multiplicities(result) == view->first;
result.status = scanned.stopped ? NumericStatus::EvaluationLimit : NumericStatus::Converged;
result.failure = scanned.stopped ? FailureKind::ResourceLimit : FailureKind::None;
if (!result.complete && !scanned.stopped && result.failure == FailureKind::None)
  result.reason = "non_gaussian_root_pair";   // completeness is a string
```

```cpp
// AFTER — sketch
template <class Coeff> class SparsePoly {
  std::map<long long, Coeff> coeffs;   // sorted, trailing zeros trimmed on insert
 public:
  long long degree() const;            // coeffs.rbegin()->first, once, in the class
  Coeff coeff_at(long long) const;     // missing == zero
  std::optional<SparsePoly> deflate(Coeff root) const;   // Ruffini, one implementation
  long long multiplicity(Coeff root) const;
};
using RationalPoly = SparsePoly<Rational>;
using GaussianPoly = SparsePoly<GaussianValue>;

struct RootFinding {                   // P-06 completeness as a derived record
  std::vector<ComplexApproximation> roots;
  std::vector<long long> multiplicities;
  bool complete() const { return !roots.empty() &&
      std::accumulate(multiplicities.begin(), multiplicities.end(), 0LL) == degree; }
  NumericConvergenceProof proof;       // stop cause: BudgetExhausted | NonGaussianPair | ...
};
// n_roots publishes status/failure from proof.stop_cause; "Converged"
// is only reachable when proof.complete() or when the stop is a budget
// cut reported as EvaluationLimit.
```

- **Priority / effort:** P1 / M

---

## §9 — `src/numeric/sum.cpp` — P-06 `NumericConvergenceProof` with measured gates

- **Evidence:** `estimated_result` stores the caller-supplied `verified` verbatim as `convergence_verified` at `sum.cpp:215-222`, fed by `options.verify_convergence` at `sum.cpp:498-499,521,533-534`.
- **Evidence:** `double_accumulation` sets `convergence_verified = true` with an `Estimated` rounding radius at `sum.cpp:302-306`; `uncalled_sum` relies on the header default `NotSupported` at `sum.cpp:202-207` and picks `Diverged` vs `NotConverged` by `shows_growth` at `sum.cpp:519-521,530`.
- **Evidence:** Caps are still literals: `kWindowSamples = 24` at `sum.cpp:88`, `kMaxWynnOrder = 12` at `sum.cpp:177`.

```cpp
// BEFORE — sum.cpp:215-222, 521 (condensed)
NSumResult estimated_result(SumMethod method, const Rational& center, const Rational& radius,
                            bool verified) {
  NSumResult result;
  result.value = Approximation{center, radius, BoundKind::Estimated};
  result.convergence_verified = verified;   // caller-supplied, not measured
  result.status = NumericStatus::Converged;
  result.failure = FailureKind::None;
  ...
}
return ratio_publication(*terms, partials, wynn, *q, options.verify_convergence);
```

```cpp
// AFTER — sketch
// P-06: proof is a record of gates, each with the evidence that
// established it. `verify_convergence` becomes a request (may be
// refused), never a value stored as fact.
struct SumProof {
  SumMethod method_used;
  GateResult window_gate;        // T-06: alternating-decreasing or ratio bound, with window size
  GateResult tail_gate;          // Leibniz bound or geometric tail, with q and radius
  GateResult cross_check_gate;   // present only when both routes were applicable
  bool verified() const { return window_gate.proven() && tail_gate.proven() &&
                                 (!cross_check_gate.present() || cross_check_gate.proven()); }
};
struct NSumResult {
  ...
  SumProof proof;                // replaces bool convergence_verified
  // double_accumulation: proof has only a rounding gate; verified()==false
  // by construction, and the result is Estimated, never "verified".
};
```

- **Priority / effort:** P1 / S

---

## §10 — `src/numeric/transcendent.cpp` — T-24 `TrackedValue` variant

- **Evidence:** `NumvTrack` still carries `exact_ok`/`approx_ok`/`complex_ok` plus `const char* method` at `transcendent.cpp:293-305`; `numv_combine(char op, ...)` at `transcendent.cpp:536` has three switches whose `default:` performs division at `transcendent.cpp:562,593,632`.
- **Evidence:** Private rational arithmetic duplicates `canon_rat_*` at `transcendent.cpp:40-85` (`Frac`/`make_frac`/`fadd`/`fmul`); per-kind error floors are switch-local literals at `transcendent.cpp:1414-1418` (32·eps for `Zeta`); `fn_error_bound` remains a `switch (kind)` at `transcendent.cpp:1036-1041` with `default: return FnErrorBound{true}` at `transcendent.cpp:1101`.

```cpp
// BEFORE — transcendent.cpp:293-305, 588-593 (condensed)
struct NumvTrack {
  bool exact_ok = true;
  Rational exact_value{};
  bool approx_ok = true;
  double approx_value = 0.0;
  double approx_error = 0.0;   // cota ABSOLUTA pior-caso (witness R5)
  bool complex_ok = false;
  double approx_re = 0.0; double approx_im = 0.0;
  double complex_error = 0.0;  // cota |Delta z| pior-caso
  const char* method = nullptr;
};
switch (op) { case '+': ... case '-': ... case '*': ...
  default: return numeric_div(l, r);   // any other char divides
}
```

```cpp
// AFTER — sketch
struct ErrorBound {
  double magnitude;                 // 0.0 for exact tracks
  BoundKind kind;                   // Rigorous | Estimated | Unknown
  enum class Origin { Truncation, Rounding, Sampling, Derivative, Extrapolation } origin;
};
struct TrackedValue {
  using Value = std::variant<Rational, double, std::pair<double, double>>;  // exact, real, complex
  Value value;
  ErrorBound bound;
  MethodId method;                  // enum, not const char*
};
// numv_combine takes an enum Op { Add, Sub, Mul, Div } -- no default division.
NumvStep numv_combine(Op op, const TrackedValue& left, const TrackedValue& right);
```

- **Priority / effort:** P1 / M

---

## §11 — `src/numeric/value.cpp` — E-01/E-05 kind migration with a typed refusal

- **Evidence:** `n_value` still returns `NotSupported` for `Apply`/`Piecewise` and for the outside-exact-trajectory path at `value.cpp:83-93`; `n_value_complex` still returns `NotSupported` at `value.cpp:117`.
- **Evidence:** `digits` is still validated (`<= 0` at `value.cpp:79-80,99-100`) and otherwise ignored on the exact trajectory; reasons are string literals at `value.cpp:84,86,93,117`.

```cpp
// BEFORE — value.cpp:77-93 (condensed)
Result<Approximation> n_value(const Expression& expression, long long digits,
                              const Assumptions&) {
  if (digits <= 0)
    return Error{FailureKind::InvalidArgument, "n_value: dígitos deve ser positivo"};
  if (is_kind(expression.type(), FunctionalNodeType::Apply))
    return Error{FailureKind::NotSupported, "n_value: ApplyNotSupported"};
  if (is_kind(expression.type(), StructuralNodeType::Piecewise))
    return Error{FailureKind::NotSupported, "n_value: PiecewiseNotSupported"};
  const auto exact = exact_real_trajectory(expression);
  if (!exact)
    return Error{FailureKind::NotSupported, "n_value: fora da aritmetica exata"};
  return Approximation{*exact, Rational(0), BoundKind::Rigorous};
}
```

```cpp
// AFTER — sketch
// E-02: one refusal enum for the face; E-01/E-05: "cannot prove an
// exact value" is NotProven/Incomplete, not NotSupported.
enum class NValueRefusal { NonPositiveDigits, ApplyNotSupported,
                           PiecewiseNotSupported, OutsideExactTrajectory,
                           OutsideGaussianTrajectory };
const char* n_value_refusal_name(NValueRefusal);

Result<Approximation> n_value(const Expression& expression, long long digits,
                              const Assumptions&) {
  if (digits <= 0) return Error{FailureKind::InvalidArgument, n_value_refusal_name(NValueRefusal::NonPositiveDigits)};
  if (is_kind(expression.type(), FunctionalNodeType::Apply))
    return Error{FailureKind::NotSupported, n_value_refusal_name(NValueRefusal::ApplyNotSupported)};
  if (is_kind(expression.type(), StructuralNodeType::Piecewise))
    return Error{FailureKind::NotSupported, n_value_refusal_name(NValueRefusal::PiecewiseNotSupported)};
  const auto exact = exact_real_trajectory(expression);
  if (!exact) return Error{FailureKind::NotProven, n_value_refusal_name(NValueRefusal::OutsideExactTrajectory)};
  return Approximation{*exact, Rational(0), BoundKind::Rigorous};
}
```

- **Priority / effort:** P1 / S
