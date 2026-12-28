# Open proposals — `include/symmath/*` except `core/` (module: include-others)

HEAD `59689ed4`, 28 Dec 2026 (branch `v2`).

Implemented items removed (umbrella `symmath.hpp` +19 includes, `complex_expand_report`, and the 7 `linalg/solve.hpp` `NotSupported` defaults changed to `None`, commit `c1fc36ba`); only the 51 still-open proposal blocks below remain, each trimmed to `file:line` evidence, a condensed Before/After sketch, and priority/effort.

---

## §1 — `include/symmath/algebra/complex.hpp` — T-28

- **Evidence:** `complex_conjugate` returns `std::optional<Expression>` (`complex.hpp:63`); `complex_conjugate_report` (`:69`) distinguishes `InvalidArgument "null_expression"` from `NotSupported`, so the pure face conflates the two.
- **Evidence:** no `QueryResult`/`GateReport` type in the header; the only discipline is the comment at `:1-3`.

```cpp
// BEFORE — complex.hpp:63
SYMMATH_API std::optional<Expression> complex_conjugate(const Expression& value);
// nullopt: out of scope or invalid input, indistinguishable

// AFTER (sketch) — T-28
SYMMATH_API QueryResult<Expression> complex_conjugate_query(const Expression& value);
// Found / Absent / NotInDomain, plus FailureKind + reason
```

- **Priority / effort:** P1 / S.

## §2 — `include/symmath/algebra/expand.hpp` — E-01 / T-05 / S-12

- **Evidence:** budget exhaustion falls into structural descent reported as `failure == None` (`expand.hpp:24-33`).
- **Evidence:** `piecewise_expand` has no `*_report` sibling (`expand.hpp:64-87`); the four `Assumptions` overloads (`:45-49`) do not say whether they are consulted.

```cpp
// BEFORE — expand.hpp:55-62 (expand_report doc)
// "entrada nula é a única recusa, InvalidArgument "null_expression""
// budget descent is reported as failure == None

// AFTER (sketch)
// FrontierReport gains: ExpansionCompleteness completeness;
// enum class ExpansionCompleteness { Full, StructuralDescent /* budget */, Identity };
// piecewise_expand_report(const Expression&) added, mirroring the other three.
```

- **Priority / effort:** P1 / S.

## §3 — `include/symmath/algebra/factor.hpp` — E-05 / T-04 / E-01

- **Evidence:** `FactorListReport.failure` defaults to `NotSupported` (`factor.hpp:58-61`).
- **Evidence:** `FactorEntry{Expression base; long long exponent}` carries no invariant (`factor.hpp:38-41`).
- **Evidence:** `factor_report` doc (`:108-116`) does not say whether a partial factorisation is published alongside `ResourceLimit`.

```cpp
// BEFORE — factor.hpp:58-61, 38-41
struct FactorListReport {
  std::vector<FactorEntry> entries;
  FailureKind failure = FailureKind::NotSupported;
  const char* reason = nullptr;
};
struct FactorEntry { Expression base; long long exponent = 1; };

// AFTER (sketch)
//   FailureKind failure = FailureKind::None;   // E-05
//   class FactorEntry { static std::optional<FactorEntry> try_make(Expression, long long); };
//   factor_report doc: "on failure, .expression echoes the input (never a partial factorisation)".
```

- **Priority / effort:** P1 / S.

## §4 — `include/symmath/algebra/groebner.hpp` — T-04 / T-05 / P-01 / E-01

- **Evidence:** `GroebnerDomain{kind, prime}` aggregate; primality only checked at computation time (`groebner.hpp:53-56`).
- **Evidence:** `GroebnerLimits` uses `-1` for "no cap" (`groebner.hpp:68-79`).
- **Evidence:** `GroebnerResult`/`GroebnerReductionResult`/`GroebnerExpressionResult` default `status` to `InternalError` (`groebner.hpp:102-113`, `:133-143`).
- **Evidence:** `GroebnerSolveResult.ok()` is `failure == None`, covering both "solutions found" and `proven_empty` (`groebner.hpp:233`, doc `:221-228`); `GroebnerVerificationResult.valid()` collapses all non-`Valid` verdicts (`:349-362`).

```cpp
// BEFORE — groebner.hpp:53-56, 102-113, 68-79
struct GroebnerDomain { GroebnerDomainKind kind = GroebnerDomainKind::QQ; long long prime = 0; };
struct GroebnerResult {
  GroebnerStatus status = GroebnerStatus::InternalError;
  std::vector<Expression> basis;  GroebnerStats stats;  const char* reason = nullptr;
  bool ok() const { return status == GroebnerStatus::Ok; }
};
struct GroebnerLimits { long long max_pairs_processed = -1; /* ... */ bool product_criterion = true; };

// AFTER (sketch)
class GroebnerDomain { static GroebnerDomain qq();
                       static std::optional<GroebnerDomain> try_gf(long long prime); };
struct GroebnerLimits { std::optional<long long> max_pairs_processed; /* nullopt = uncapped */ };
struct GroebnerResult {
  std::optional<std::vector<Expression>> basis;   // present iff status == Ok (T-05)
  GateReport proof;                                // T-06: monic, reduced, NF==0 gates
  GroebnerStatus status = GroebnerStatus::Undecided;  // appended, additive — default != success
};
```

- **Priority / effort:** P1 / M.

## §5 — `include/symmath/algebra/parity.hpp` — P-03 / T-06 / T-10

- **Evidence:** `ParityReport.verified` is a bare bool; `failure` defaults to `None` while `kind == Unknown` (`parity.hpp:41-45`).
- **Evidence:** `parity_assumption` takes a `ParityReport` by value and returns `std::optional<Assumption>` — the caller must check `verified` first (`parity.hpp:47-53`); it returns `nullopt` for "concrete subject" and for "parity not proven" (`:60-63`).

```cpp
// BEFORE — parity.hpp:41-45
struct ParityReport {
  Parity kind = Parity::Unknown;
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

// AFTER (sketch)
// struct ParityReport { Parity kind; GateReport proof; FailureKind failure; const char* reason; };
//   bool verified() const { return proof.all_proven(); }   // derived, not stored
// class ProvenParity { static ProvenParity from_report(ParityReport); Parity kind() const; };
// SYMMATH_API std::optional<Assumption> parity_assumption(const ProvenParity&, const Expression&);
```

- **Priority / effort:** P1 / S.

## §6 — `include/symmath/algebra/polynomial.hpp` — T-28 / E-05

- **Evidence:** absence encoded four ways: `std::optional` (`polynomial.hpp:77-88`), empty vector (`:90-109`), null `Expression` (`:164-179`), tri-state `DegreeResult` (`:193-198`).
- **Evidence:** `DegreeResult{bool is_polynomial; bool is_zero; long long degree}` encodes 4 states in 3 fields (`:193-198`).
- **Evidence:** `SquareFreeResult` defaults `failure` to `NotSupported` and `resolved()` requires `!parts.empty()` (`:207-216`).

```cpp
// BEFORE — polynomial.hpp:77-88, 164-179, 193-198
SYMMATH_API std::optional<Expression> coefficient(const Expression&, const Expression& variable);
SYMMATH_API Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable);   // null = "fora do domínio"
struct DegreeResult { bool is_polynomial = false; bool is_zero = false; long long degree = -1; };

// AFTER (sketch)
// template <class T> struct QueryResult {
//   std::variant<std::monostate /*Absent*/, NotInDomain, T> value;  // T-28
//   FailureKind failure = FailureKind::None; const char* reason = nullptr; };
// QueryResult<Expression> coefficient(...);
// QueryResult<Expression> polynomial_quotient(...);   // zero divisor -> NotInDomain + InvalidArgument
// struct DegreeResult { std::variant<NotPolynomial, ZeroPolynomial, long long> value; };
// SquareFreeResult.failure default -> None (E-05); resolved() -> failure==None (parts may be empty for 0).
```

- **Priority / effort:** P1 / M.

## §7 — `include/symmath/algebra/rational.hpp` — T-04 / E-01 / T-12

- **Evidence:** `GuardedExpression` is a plain aggregate `{Expression expression; Assumptions conditions;}` (`rational.hpp:57-62`).
- **Evidence:** `cancel_with_domain` returns a default `GuardedExpression` on null input (`:70-73`).
- **Evidence:** `rational_reduce` returns null `Expression` for out-of-domain or budget refusal (`:108-131`); `rational_equivalent` returns `std::optional<GuardedExpression>` including for budget exhaustion (`:95-106`).

```cpp
// BEFORE — rational.hpp:57-62, 70-73
struct GuardedExpression { Expression expression; Assumptions conditions; };
SYMMATH_API GuardedExpression cancel_with_domain(const Expression& expression);
// (doc: entrada nula devolve GuardedExpression default)

// AFTER (sketch)
class GuardedExpression {   // T-04: constructed only by the guarded factories
 public:
  static GuardedExpression make(Expression, Assumptions);  // validates premises against denominators
  const Expression& expression() const; const Assumptions& conditions() const;
 private: Expression expression_; Assumptions conditions_;
};
// cancel_with_domain / rational_equivalent return std::optional<GuardedExpression>
//   with the refusal carried in a FrontierReport sibling (BudgetExhausted vs NotProven, E-01).
// rational_reduce caps become ResourceLimits fields, not a comment.
```

- **Priority / effort:** P1 / M.

## §8 — `include/symmath/algebra/simplify.hpp` — T-30 / E-01 / T-05

- **Evidence:** `RewriteFunctor` (function pointer + `void* context`) (`simplify.hpp:53-60`) coexists with `default_transformations` returning legacy `std::function` (`:66-70`).
- **Evidence:** `simplify()` on budget exhaustion returns a null `Expression` with no kind, while `simplify_report` names `candidate_search_truncated` (`:120-124`, `:168-175`).
- **Evidence:** `SimplifyOptions` aggregate; the `transformations` empty ⇒ `default_rewrite_functors(scope)` fallback lives in a comment (`:100-110`); `simplify(const GuardedExpression&)` has different semantics under the same name (`:146-152`).

```cpp
// BEFORE — simplify.hpp:53-60, 100-110
struct RewriteFunctor { Expression (*call)(const Expression&, void* context) = nullptr; void* context = nullptr; };
struct SimplifyOptions {
  SYMMATH_API ComplexityFunction cost = node_count_cost();
  std::vector<RewriteFunctor> transformations;  // vazio => default_rewrite_functors(scope)
  ResourceLimits limits;  TransformationScope scope = TransformationScope::Automatic;
};

// AFTER (sketch)
// T-30: Callback<Expression> = { Expression (*)(const Expression&, void*), void* }
// class SimplifyOptions { static SimplifyOptions with_scope(TransformationScope);
//                         static SimplifyOptions with_transformations(std::vector<Callback<Expression>>);
//                         // scope and explicit transformations are mutually exclusive at construction
//                         bool uses_default_transformations() const; };
// simplify() pure face: on truncation return the best-so-far candidate and let
// simplify_report() carry BudgetExhausted (E-01) — never a bare null.
```

- **Priority / effort:** P1 / M.

## §9 — `include/symmath/algebra/structural.hpp` — T-28 / E-08 / S-12

- **Evidence:** `part()` returns `Result<Expression>` but `numerator`/`denominator`/`length` return null `Expression` / `long long` (`structural.hpp:29-49`).
- **Evidence:** `Replacement{Expression from; Expression to;}` defaults both to null, no `try_make` (`:62-66`).
- **Evidence:** `n_evaluate(..., const Assumptions&)` is "aceitas por compatibilidade" (`:145-148`); `evaluate_at_replacements` returns `std::vector<Expression>` with null entries in place of failures (`:91-105`); invalid coordinates follow the `reject()` trap policy while `part()` returns `Result` (`:1-6`).

```cpp
// BEFORE — structural.hpp:29-37, 62-66, 145-148
SYMMATH_API Result<Expression> part(const Expression& expression, const Index& index);
struct Replacement { Expression from = Expression(); Expression to = Expression(); };
SYMMATH_API Expression n_evaluate(const Expression& expression, const Assumptions& assumptions);
// (doc: "Hipóteses aceitas por compatibilidade")

// AFTER (sketch)
// T-28: QueryResult<Expression> numerator/denominator/length_query(...) — Absent vs NotInDomain
// class Replacement { static std::optional<Replacement> try_make(Expression from, Expression to); };
// evaluate_at_replacements returns std::vector<QueryResult<Expression>> (kind per position).
// n_evaluate_report(...) carries `assumptions_consulted == false` (S-12) — or drop the overload.
// E-08: numerator/denominator stop trapping on malformed input.
```

- **Priority / effort:** P1 / M.

## §10 — `include/symmath/algebra/trigonometric.hpp` — S-12 / E-01

- **Evidence:** `power_expand(expression, bool allow_conditional = false)` documents that both branches do the same guards; `allow_conditional` enables no conditional expansion (`trigonometric.hpp:78-83`).
- **Evidence:** the `Assumptions` and bool overloads coexist (`:17-19`); `trig_factor` returns the input unchanged outside the family while `trig_factor_report` names `InvalidArgument`/`ResourceLimit` (`:28-33`).

```cpp
// BEFORE — trigonometric.hpp:74-83
SYMMATH_API Expression power_expand(const Expression& expression, const Assumptions& assumptions);
SYMMATH_API Expression power_expand(const Expression& expression, bool allow_conditional = false);
// (doc: "Em ambos os casos as guardas são as mesmas ... allow_conditional não habilita expansão condicional alguma.")

// AFTER (sketch)
// Keep only the Assumptions overload as the new API; the bool overload becomes a
// deprecated shim for one release, then is removed (it never meant anything).
// power_expand_report(...) returns FrontierReport with completeness (StructuralDescent on budget cut, E-01).
// trig_factor_report already does this — reuse its shape for power_expand_report.
```

- **Priority / effort:** P2 / S.

## §11 — `include/symmath/calculus/continuity.hpp` — T-31 / T-06

- **Evidence:** `ContinuityReport` carries `LimitResult from_below` and `from_above` plus a top-level `failure` and `reason` — three overlapping failure channels (`continuity.hpp:43-53`).
- **Evidence:** `classify_from_sides` takes raw `Expression`s for the two sides and the point value, with null meaning "sem medição" (`:28-35`); `limit_value` is "quando os laterais concordam com Exists (nulo caso contrário)" (`:40-42`).

```cpp
// BEFORE — continuity.hpp:28-35, 43-53
SYMMATH_API ContinuityClass classify_from_sides(const Expression& from_below_value,
                                                const Expression& from_above_value,
                                                const Expression& value_at_point);
struct ContinuityReport { ContinuityClass kind = ContinuityClass::Undetermined;
  /* ... */ FailureKind failure = FailureKind::None; const char* reason = nullptr; };

// AFTER (sketch)
// enum class SideMeasurement { Measured, NotMeasured, NoLimit, Bounded };
// classify_from_sides(const LimitResult& below, const LimitResult& above, const LimitResult& at_point);
//   // null Expression no longer means two things: LimitResult.status says which.
// ContinuityReport gains GateReport proof (T-06): gates "sides agree", "f(a) exists", "values coincide".
// failure/reason are derived from the first failed gate, not chosen by the implementation.
```

- **Priority / effort:** P1 / S.

## §12 — `include/symmath/calculus/differentiate.hpp` — T-31 / E-08 / E-02

- **Evidence:** `differentiate_with_reason` takes a `const char** reason` out-param (`differentiate.hpp:83-87`).
- **Evidence:** `DerivativeVectorResult` re-implements prefix + `blocked_at` + `failure` + `complete()` (`:107-130`).
- **Evidence:** `derivative_orders` silently takes the numerator of non-`Rational` elements; `try_derivative_orders` names what the legacy face hides (`:186-198`, `:200-211`); `total_order` follows the trap policy (`:213-225`); the header comment still says negative order "lança std::domain_error" while the `Result` overload returns `Error` (`:28-35`, `:92-96`).

```cpp
// BEFORE — differentiate.hpp:83-87, 107-130
SYMMATH_API Expression differentiate_with_reason(const Expression& expression,
                         const Expression& variable, const Assumptions& assumptions = {},
                         const char** reason = nullptr);
struct DerivativeVectorResult {
  std::vector<Expression> derivatives; std::optional<std::size_t> blocked_at;
  FailureKind failure = FailureKind::None;
  bool complete() const { return !blocked_at.has_value() && failure == FailureKind::None; }
};

// AFTER (sketch)
// T-31: template <class T> struct ComponentwiseResult { std::vector<T> prefix;
//   std::optional<std::size_t> blocked_at; FailureKind failure; ComponentBlockCause cause; };
//   DerivativeVectorResult becomes a using-alias for ComponentwiseResult<Expression>.
// differentiate_with_reason -> DifferentiateResult { Expression value; FailureKind failure; const char* reason; }
//   (E-02: the const char** out-param is removed; the named refusal moves into the result.)
// total_order returns Result<long long>; the domain_error comment is deleted (E-08).
```

- **Priority / effort:** P1 / M.

## §13 — `include/symmath/calculus/integrate.hpp` — T-06 / T-27

- **Evidence:** `IntegrationResult::resolved()` is `!value.is_null()` — it ignores `status`, `failure` and `refusal` (`integrate.hpp:190`).
- **Evidence:** `IntegrationStatus` has both `Unresolved` and `Unevaluated`, and both `Conditional` and `ConditionalUnchecked` (`:64-88`); `IntegrateOptions::principal_value` is a bool whose three outcomes live in a comment (`:122-130`); `IteratedRange.variable` is a bare `Expression` (`:102-107`).

```cpp
// BEFORE — integrate.hpp:185-192
SYMMATH_API bool resolved() const { return !value.is_null(); }
SYMMATH_API bool needs_conditions() const { return !conditions.empty(); }
SYMMATH_API bool unverified() const { return status == IntegrationStatus::ConditionalUnchecked; }

// AFTER (sketch)
// struct IntegrationResult { /* ... */ GateReport proof;  // T-06: derivative-of-antiderivative gate, FTC gate, pole gate
//   bool resolved() const { return status == IntegrationStatus::Closed ||
//                           status == IntegrationStatus::Conditional; }  // derived, not value-only
//   bool has_value() const { return !value.is_null(); }  // the old semantics, renamed honestly
// struct IteratedRange { Variable variable; Expression lower, upper; };  // T-27
// principal_value opt-in moves into a typed enum PrincipalValuePolicy { Off, RationalPolesOnly }.
```

- **Priority / effort:** P1 / M.

## §14 — `include/symmath/calculus/limit.hpp` — S-12 / T-31 / T-27

- **Evidence:** `assumptions` is "aceito por compatibilidade de assinatura ... mas hoje as regras escalares de `limit()` não o consultam" (`limit.hpp:110-115`).
- **Evidence:** `LimitResult::resolved()` is `!value.is_null()`, so a `DoesNotExist` result publishing an `Extended` value reads as resolved (`:83`).
- **Evidence:** `LimitVectorResult` is the second hand-copied prefix + `blocked_at` shape (`:148-161`); `LimitPoint.variable` is a bare `Expression` (`:130-135`).

```cpp
// BEFORE — limit.hpp:79-85, 107-115
struct LimitResult { Expression value; LimitStatus status = LimitStatus::Unknown;
  /* ... */ SYMMATH_API bool resolved() const { return !value.is_null(); } };
SYMMATH_API LimitResult limit(const Expression& expression, const LimitPoint& point,
                  const Assumptions& assumptions = {}, const LimitOptions& options = {});
// (doc: "assumptions ... não o consultam")

// AFTER (sketch)
// LimitResult gains GateReport proof (T-06); resolved() becomes
//   status == LimitStatus::Exists && proof.all_proven(); has_value() carries the old reading.
// LimitPoint { Variable variable; Expression target; Direction direction; } (T-27)
// limit_nested / limit_multivariate validate the point list once (duplicate variable ->
//   InvalidArgument + LimitRefusal::DuplicateVariable, E-02) instead of trusting the caller.
// assumptions_consulted flag on the _report sibling, or the parameter is dropped from the scalar face (S-12).
```

- **Priority / effort:** P1 / M.

## §15 — `include/symmath/calculus/rational_shape.hpp` — T-06 / E-05 / E-01

- **Evidence:** `RationalShapeReport::resolved()` checks only `verdict == Analyzed` (`rational_shape.hpp:126`).
- **Evidence:** `Hole` and `RationalSingularity` are plain aggregates with no invariant (`:90-108`); `RationalShapeReport` defaults `verdict` to `NotARationalRatio` (`:110-126`); the two `analyze_rational` overloads have no `_report` sibling (`:137-143`).

```cpp
// BEFORE — rational_shape.hpp:110-126
struct RationalShapeReport {
  RationalShapeVerdict verdict = RationalShapeVerdict::NotARationalRatio;
  FailureKind failure = FailureKind::None;
  ProofOrigin origin = ProofOrigin::Unverified;
  /* ... */
  SYMMATH_API bool resolved() const { return verdict == RationalShapeVerdict::Analyzed; }
};

// AFTER (sketch)
// verdict default -> Undecided (new append-only value); OutOfBudget -> FailureKind::BudgetExhausted (E-01).
// RationalShapeReport gains GateReport proof: gates "reduced ratio", "poles enumerated",
//   "horizontal case decided", "completeness decided". resolved() requires all gates, not just verdict.
// Hole / RationalSingularity become validated constructions (T-04): side_above/below are
//   std::optional<Expression> with an explicit Unmeasured vs NoSide distinction.
```

- **Priority / effort:** P1 / S.

## §16 — `include/symmath/calculus/series.hpp` — E-05 / T-06 / E-01 / T-27

- **Evidence:** `SeriesData::resolved()` requires `!expression.is_null() && failure == None`, but `SeriesData` has no `status` (`series.hpp:30-35`).
- **Evidence:** `SeriesSumOutcome` and `RadiusOfConvergenceResult` default `failure` to `NotSupported` (`:136`, `:190`).
- **Evidence:** `integrate_series`/`differentiate_series` take `SeriesData` by value and publish absence as a null `expression` with a named `failure` (`:120-131`); `series_sum` admits a mapping where insufficient hypotheses yield `status == ConvergedConditional` plus `NotSupported` (`:160-170`).

```cpp
// BEFORE — series.hpp:128-142
struct SeriesSumOutcome {
  Expression value;
  SeriesSumStatus status = SeriesSumStatus::RefusedOutOfFamily;
  FailureKind failure = FailureKind::NotSupported;   // motivo nominal da recusa/ausência
  Assumptions conditions;
  SYMMATH_API bool resolved() const { return !value.is_null() && failure == FailureKind::None; }
};

// AFTER (sketch)
// failure default -> None (E-05); SeriesSumStatus gains an explicit Undecided default.
// SeriesSumOutcome gains GateReport proof: gates "ratio decided", "hypothesis supplied or literal".
//   ConvergedConditional + NotSupported is unrepresentable: insufficient hypothesis -> status Undecided
//   + BudgetExhausted/NotProven kind (E-01), never a converged status with a failure.
// SeriesData::resolved() requires proof.all_proven() (T-06); order-0 legitimacy is a gate, not a null check.
// series() takes Variable (T-27) instead of a bare Expression.
```

- **Priority / effort:** P1 / M.

## §17 — `include/symmath/calculus/sum_product.hpp` — T-05 / T-06 / E-05

- **Evidence:** `SumOutcome`, `ProductOutcome` and `ConvergenceOutcome` all default `failure` to `NotSupported` (`sum_product.hpp:160`, `:200`, `:230`).
- **Evidence:** `SumOutcome.value` is the closed form for `Evaluated`, the node for `UnevaluatedPreserved`, and null otherwise (`:155-168`).
- **Evidence:** `ConvergenceOutcome.proven()` checks only `verdict != Unknown && failure == None` (`:210-240`); the accessors (`sum_term`, `sum_index`, ...) return null `Expression` for a malformed node (`:95-130`).

```cpp
// BEFORE — sum_product.hpp:155-175
struct SumOutcome {
  Expression value;        // Evaluated: forma fechada; UnevaluatedPreserved: nó Sum; senão nulo
  SumStatus status = SumStatus::RefusedOutOfFamily;
  FailureKind failure = FailureKind::NotSupported;
  Assumptions conditions;
  SYMMATH_API bool resolved() const { return status == SumStatus::Evaluated && failure == FailureKind::None && !value.is_null(); }
  SYMMATH_API bool preserved() const { return status == SumStatus::UnevaluatedPreserved && !value.is_null(); }
};

// AFTER (sketch)
// struct SumOutcome { std::variant<ClosedForm, PreservedNode, std::monostate> value;  // T-05
//   SumStatus status; GateReport proof; FailureKind failure = FailureKind::None; };  // E-05
// ConvergenceOutcome gains GateReport proof naming the test and its hypotheses (T-06 / P-03);
//   proven() becomes proof.all_proven(), so a verdict without its test's premises is not "proven".
// Accessors return QueryResult<Expression> (T-28) instead of null.
```

- **Priority / effort:** P1 / M.

## §18 — `include/symmath/calculus/vector_ops.hpp` — T-31 / E-08 / T-06

- **Evidence:** `GradientResult`, `JacobianResult`, `HessianResult` and `VectorFieldOutcome` each hand-copy prefix + `blocked_at`/`blocked_row` + `FailureKind` + `const char* reason` + `ComponentBlockCause` (`vector_ops.hpp:56-84`, `:96-118`, `:148-168`, `:190-205`).
- **Evidence:** each `complete()`/`ok()` definition differs slightly (`:78`, `:115`, `:202`).
- **Evidence:** `classify_critical_point` is documented to call `reject()` for a dimension mismatch (`:266-295`); `CriticalPointReport.reason` is documented as "canal TIPADO ... permanece nullptr" (`:236-247`).

```cpp
// BEFORE — vector_ops.hpp:56-84, 266-295
struct GradientResult {
  std::vector<Expression> components; std::optional<std::size_t> blocked_at;
  FailureKind failure = FailureKind::None; const char* reason = nullptr;
  ComponentBlockCause block_cause = ComponentBlockCause::Unknown;
  SYMMATH_API bool complete() const { return !blocked_at.has_value() && failure == FailureKind::None; }
};
SYMMATH_API CriticalPointReport classify_critical_point(const Expression& f, const Vector& point,
                                                        const std::initializer_list<DiffVar>& vars);
// (doc: divergência é entrada inválida (reject() nomeado, política dot/matmul — sem literal))

// AFTER (sketch)
// GradientResult / JacobianResult / HessianResult / VectorFieldOutcome become aliases over
//   ComponentwiseResult<Expression> (T-31) with one shared complete() definition.
// classify_critical_point returns CriticalPointReport (it already does) and stops calling
//   reject(): dimension mismatch -> FailureKind::InvalidArgument + CriticalPointRefusal::DimensionMismatch (E-02, E-08).
// CriticalPointReport gains GateReport proof (T-06): gates "gradient zero proven", "leading minors decided".
//   reason is replaced by the typed refusal; `klass == Unverified` is then derived from the proof.
```

- **Priority / effort:** P1 / M.

## §19 — `include/symmath/engine/composition.hpp` — T-30 / T-12 / E-03

- **Evidence:** all four callback types are `std::function<...>` aliases (`composition.hpp:31-39`).
- **Evidence:** `CompositionOutcome` carries `converged` and `failure`, with `failed() = !converged || is_failure(failure)` (`:160-175`).
- **Evidence:** `nest_while` is documented as having "Sem teto próprio além do orçamento padrão" (`:90-100`); the `_report` half uses `bool` + out-params while the iterative half uses `CompositionOutcome` (`:200-353`).

```cpp
// BEFORE — composition.hpp:31-39, 160-175
SYMMATH_API using ExprFunction = std::function<Expression(const Expression&)>;
SYMMATH_API using ExpressionPredicate = std::function<bool(const Expression&)>;
struct CompositionOutcome {
  Expression expression; bool converged = false; long long steps_used = 0;
  FailureKind failure = FailureKind::None; const char* reason = nullptr;
  SYMMATH_API bool failed() const { return !converged || is_failure(failure); }
};

// AFTER (sketch)
// T-30: template <class Sig> struct Callback { Ret (*)(Args..., void*) fn; void* ctx; };  // generalises RewriteFunctor
//   ExprFunction / ExpressionPredicate / ExprBinary / ExprMultiFunction become Callback aliases;
//   std::function adapters remain only at the boundary for user lambdas.
// CompositionOutcome gains ResourceBudget budget (T-12) and a single success predicate:
//   bool succeeded() const { return converged && failure == FailureKind::None; }  // failed() stays for compatibility
// The try_* bool + out-param faces become CompositionOutcome / AttemptResult (E-03) siblings.
```

- **Priority / effort:** P2 / L.

## §20 — `include/symmath/engine/definitions.hpp` — T-04 / T-12 / T-30 / C-10

- **Evidence:** `with_rule` takes a `RewriteRule` whose `right` is a raw `std::function<Expression(const MatchResult&)>`, so a rule can be built with a null builder and only fail at rewrite time (`definitions.hpp:60-77`).
- **Evidence:** `RewriteOptions` uses `max_iterations = 32` and `max_nodes = 1024` as bare literals, duplicating `ResourceLimits` defaults (`:144-157`).
- **Evidence:** `RewriteOutcome` carries `applied`, `stabilized` and `failure`, with the D14 precedence rule in a comment (`:160-170`); `EvaluationStrategy` has no `*_name()` function (`:30-37`).

```cpp
// BEFORE — definitions.hpp:144-170
struct RewriteOptions {
  EvaluationStrategy strategy = EvaluationStrategy::Sequential;
  long long max_iterations = 32; std::size_t max_nodes = 1024;
  bool stop_on_first_match = false; std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes;
};
struct RewriteOutcome {
  Expression expression; std::vector<RuleId> applied; long long iterations = 0;
  bool stabilized = false; FailureKind failure = FailureKind::None;
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

// AFTER (sketch)
// RewriteTable::with_rule validates the rule (non-null builder, non-empty pattern) and returns
//   std::optional<RewriteTable> — an invalid rule is a refusal at construction, not at rewrite time (T-04).
// RewriteOptions embeds ResourceLimits (T-12) instead of re-declaring max_iterations/max_nodes.
// RewriteOutcome.expression becomes std::optional<Expression> (present iff !failed()) — the D14
//   echo rule becomes structural (T-05). evaluation_strategy_name() added (C-10).
```

- **Priority / effort:** P1 / M.

## §21 — `include/symmath/engine/limits.hpp` — T-12 / S-12

- **Evidence:** `default_limits()` / `set_default_limits()` are global mutable configuration (`limits.hpp:83-90`).
- **Evidence:** `ResourceLimits` uses `0` for "no time budget" and for "no memory budget" (`:31-46`); `exceeds()` / `exceeds_memory()` / `exceeds_memory_estimate()` are three predicates with three different units (`:55-70`); `LimitExceeded` has five values but no `FailureKind` mapping in the header (`:72-80`).

```cpp
// BEFORE — limits.hpp:31-46, 83-90
struct ResourceLimits {
  long long recursion_depth = 256; long long iterations = 32;
  std::size_t max_nodes = 1024; std::chrono::milliseconds time_budget{0};  // 0 => sem limite temporal
  std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes;
};
SYMMATH_API ResourceLimits default_limits();
SYMMATH_API void set_default_limits(const ResourceLimits& limits);

// AFTER (sketch)
// ResourceLimits uses std::optional<...> for every cap: nullopt = uncapped, value = cap.
//   The "0 means off" convention is deleted; exceeds() becomes one method over a BudgetCheck result.
// default_limits()/set_default_limits() are deprecated in favour of threading ResourceLimits
//   through options structs (the A3 convention already used by solve/integrate/limit).
// LimitExceeded gains FailureKind limit_exceeded_kind(LimitExceeded) -> BudgetExhausted (E-01), one mapping.
```

- **Priority / effort:** P1 / M.

## §22 — `include/symmath/engine/patterns.hpp` — T-29 / T-28 / T-30

- **Evidence:** `Pattern` is a public aggregate with 11 fields, of which any given kind uses only 2-3 (`patterns.hpp:44-60`).
- **Evidence:** `pattern_equal` ignores predicates and is documented as *not* suitable for cache keys, while `pattern_equality` returns a tri-state (`:201-225`).
- **Evidence:** `MatchResult` stores bindings as `std::vector<std::pair<Identifier, Expression>>` and `bound()` returns `std::optional<Expression>` — a duplicate binding name returns the first match (`:270-290`); `replace_all` returns a bare `Expression` with no stopping reason (`:320-345`).

```cpp
// BEFORE — patterns.hpp:44-60
struct Pattern {
  PatternKind kind = PatternKind::Any;
  NodeIdentity target = identity_of(NumericNodeType::Rational);
  Identifier name; std::vector<Pattern> parts; PatternTest test;
  Identifier predicate_id; Expression fallback;
  long long min_count = 0; long long max_count = -1; bool longest = true;
};

// AFTER (sketch)
// T-29: class Pattern { private: struct Any {}; struct OfType { NodeIdentity target; };
//     struct Variable { Identifier name; } /* ... one variant per PatternKind ... */;
//     std::variant<Any, OfType, Variable, Conditional, ...> data_; };
//   Only the factories construct Patterns; fields are private accessors (kind(), target(), ...).
// pattern_equal is removed in favour of pattern_equality() (tri-state, T-28 for the verdict).
// MatchResult::bind detects a duplicate name and reports it instead of silently keeping the first.
// replace_all gains a _report sibling returning CompositionOutcome (E-03).
```

- **Priority / effort:** P1 / L.

## §23 — `include/symmath/engine/rules.hpp` — T-30 / T-12 / T-05

- **Evidence:** `RuleFunction` is a `std::function<RuleResult(const Expression&, const TransformContext&)>` (`rules.hpp:55-60`).
- **Evidence:** `TransformOptions` re-declares `max_iterations = 32` and `max_nodes = 1024` (`:160-185`); `TransformResult` carries `stop_reason` and `failure` with the D14 precedence rule in a comment (`:190-210`); `Rule` is a public aggregate `{RuleId id; RuleFunction apply;}` — a rule with a null `apply` is constructible (`:70-85`).

```cpp
// BEFORE — rules.hpp:55-60, 160-185, 190-210
SYMMATH_API using RuleFunction = std::function<RuleResult(const Expression&, const TransformContext&)>;
struct TransformOptions { long long max_iterations = 32; std::size_t max_nodes = 1024;
  bool cycle_detection = true; std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes; };
struct TransformResult {
  Expression expression; long long iterations = 0; std::size_t nodes = 0;
  StopReason stop_reason = StopReason::NoRules; FailureKind failure = FailureKind::None;
  std::vector<RuleId> applied;
  SYMMATH_API bool converged() const { return !is_failure(failure) && stop_reason == StopReason::FixedPoint; }
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

// AFTER (sketch)
// T-30: RuleFunction becomes Callback<RuleResult, const Expression&, const TransformContext&>.
// TransformOptions embeds ResourceLimits (T-12) — max_iterations/max_nodes stop being literals.
// TransformResult.expression becomes std::optional<Expression> (present iff stop_reason is a success
//   kind and failure == None) — the D14 precedence becomes structural (T-05).
// Rule gains a factory: static std::optional<Rule> try_make(RuleId, Callback) — null apply refused at construction.
```

- **Priority / effort:** P1 / M.

## §24 — `include/symmath/engine/status.hpp` — S-13 / C-10

- **Evidence:** `Operation` is a hand-maintained enum of ~80 values with no completeness check against the headers (`status.hpp:10-137`).
- **Evidence:** `operation_name()` returns `"?"` for an out-of-range value (`:140-148`); the enum groups operations by family in comments only, with no `OperationFamily` type (`:25-137`); `operation_is_stub()` has no provenance or date (`:145-148`).

```cpp
// BEFORE — status.hpp:140-148
SYMMATH_API std::vector<Operation> declared_operations();
SYMMATH_API const char* operation_name(Operation operation);  // diagnostico / relatorio
SYMMATH_API bool operation_is_stub(Operation operation);

// AFTER (sketch)
// S-13: Operation gains a compile-time count check — static_assert(declared_operations().size() == kOperationCount)
//   in a contract test (X-09) that enumerates the headers, so adding a public face without a catalogue
//   entry fails the build. operation_name() uses the C-10 out-of-range literal ("unknown_operation").
// OperationFamily enum added; Operation gains family() — the comment grouping becomes a type.
// operation_is_stub() gains a provenance field (OperationStatus { Implemented, Stub, Unmeasured }) instead of a bool.
```

- **Priority / effort:** P2 / S.

## §25 — `include/symmath/engine/traversal.hpp` — T-04 / C-10

- **Evidence:** `LevelSpec{long long depth = -1; bool include_self = false;}` uses `-1` as the "all levels" sentinel and `include_self` is redundant for `depth == 0` (`traversal.hpp:13-17`).
- **Evidence:** `level_spec_equal` exists because `LevelSpec` has no `operator==` (`:36-45`); the header has no `FailureKind`/`Result` import, so there is no `try_at_depth` for a negative depth (`:1-12`).

```cpp
// BEFORE — traversal.hpp:13-17, 36-45
struct LevelSpec {
  long long depth = -1;          // -1 representa "todos os niveis" (Infinity do Wolfram)
  bool include_self = false;     // nivel 0 (o proprio no)
};
SYMMATH_API bool level_spec_equal(const LevelSpec& left, const LevelSpec& right);

// AFTER (sketch)
// class LevelSpec { enum class Scope { All, Exact }; Scope scope; long long depth; bool include_self;
//   static LevelSpec all(bool include_root); static std::optional<LevelSpec> try_exact(long long depth);
//   // depth < 0 rejected at construction; include_self derived for Exact(0) — the factories remain.
//   bool operator==(const LevelSpec&) const; bool operator<(const LevelSpec&) const; };  // level_spec_equal removed
// The -1 sentinel is deleted; `all()` is the only way to say "every level".
```

- **Priority / effort:** P2 / S.

## §26 — `include/symmath/inequalities/analysis.hpp` — P-03 / T-06

- **Evidence:** `RelationWitness` carries `verdict`, `exact`, `lhs`/`rhs` (doubles) and a `const char* reason` — `lhs`/`rhs` are "só significativos quando !exact" (`analysis.hpp:55-78`).
- **Evidence:** `sign_of` returns a bare `Sign` (`:30-45`); `sign_implies` is documented as a lattice relation but `Sign` is a bare enum with no `operator<` or partial-order type (`:22-29`).

```cpp
// BEFORE — analysis.hpp:55-78
struct RelationWitness {
  RelationVerdict verdict = RelationVerdict::Undecided;
  bool exact = false;
  double lhs = 0.0; double rhs = 0.0;
  const char* reason = nullptr;
};
SYMMATH_API Sign sign_of(const Expression& expression, const Assumptions& hypotheses = {});

// AFTER (sketch)
// struct RelationWitness { RelationVerdict verdict; std::variant<Rational, Approx> lhs, rhs; GateReport proof; };
//   // `exact` is derived from the variant, not a separate bool; a double witness carries its error bound.
// class SignVerdict { Sign sign; GateReport proof; };  // P-03: sign_of returns SignVerdict; sign_of() stays as a projection.
// Sign gains a partial-order type: struct SignOrder { bool implies(Sign, Sign) const; }  (sign_implies becomes a method).
```

- **Priority / effort:** P1 / S.

## §27 — `include/symmath/inequalities/inequality.hpp` — T-04 / C-10

- **Evidence:** `relation_reverse` and `relation_negate` document "Valor fora do enumerador devolve Equal"; `relation_symbol` returns `"?"` and `relation_to_expression` returns `nullopt` for the same input (`inequality.hpp:95-112`).
- **Evidence:** `InequalityConstraint` is a public aggregate whose validity is checked by a separate `is_valid_constraint` function, and `make_constraint` is documented as "Não valida os lados: quem consome deve checar" (`:125-142`); `InequalitySystem` represents only one operator level (`:145-159`).

```cpp
// BEFORE — inequality.hpp:95-112, 125-142
SYMMATH_API Relation relation_reverse(Relation relation);   // doc: "Valor fora do enumerador devolve Equal."
SYMMATH_API Relation relation_negate(Relation relation);    // doc: "Valor fora do enumerador devolve Equal."
struct InequalityConstraint { Expression lhs; Relation relation = Relation::Equal; Expression rhs; };
SYMMATH_API InequalityConstraint make_constraint(const Expression& lhs, Relation relation, const Expression& rhs);
// (doc: "Não valida os lados: quem consome deve checar is_valid_constraint.")

// AFTER (sketch)
// class InequalityConstraint { static std::optional<InequalityConstraint> try_make(Expression, Relation, Expression);
//                              const Expression& lhs() const; /* ... */ };  // T-04: null sides refused at construction
// relation_reverse / relation_negate return std::optional<Relation> (nullopt = out of enum) — or take a
//   std::span<Relation> table indexed by enum value with a static_assert on completeness (C-10).
// InequalitySystem gains a validated factory; system_to_expression returns QueryResult (T-28) naming which constraint is invalid.
```

- **Priority / effort:** P1 / S.

## §28 — `include/symmath/inequalities/inequality_solve.hpp` — T-05 / E-02 / E-01

- **Evidence:** `InequalityReductionResult.resolved()` is `failure == None` — it ignores `reason` and `pieces` (`inequality_solve.hpp:40-53`).
- **Evidence:** `empty_proven` is a bare bool alongside `pieces` and `failure` (`:45-48`); `reduce_inequality` refuses `==` and `!=` by contract without saying whether the refusal is `InvalidArgument` or `NotSupported` (`:55-76`).

```cpp
// BEFORE — inequality_solve.hpp:40-53
struct InequalityReductionResult {
  std::vector<Expression> pieces;
  bool empty_proven = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  SYMMATH_API bool resolved() const { return failure == FailureKind::None; }
};

// AFTER (sketch)
// enum class InequalityRefusal { None, RelationNotAnInequality, OutsideRationalFamily,
//                                FrontierNotCertifiable, BudgetExhausted };
// struct InequalityReductionResult {
//   std::variant<std::vector<Expression>, ProvenEmpty> outcome;   // T-05: empty-proof is a value, not a bool
//   InequalityRefusal refusal = InequalityRefusal::None; FailureKind failure; GateReport proof; };
// resolved() requires outcome present && proof.all_proven(); == / != refusals are InvalidArgument with a typed refusal.
```

- **Priority / effort:** P1 / S.

## §29 — `include/symmath/inequalities/transformations.hpp` — P-03 / T-06 / E-02

- **Evidence:** `RuleOutcome` carries `result`, `conditions`, `rule`, `sign_basis`, `failure`, `reason` — three `const char*` diagnostic strings, and a `result` that "ecoa a entrada RECEBIDA" on failure (`transformations.hpp:14-35`).
- **Evidence:** `combine_multiplicative` requires `NonNegative` on the smaller extremes and refuses with `"sign_premise_missing"` (`:85-95`); `reciprocal_transform` requires `Positive` on both sides for non-equality relations but only non-zero for equality (`:127-138`); `sign_basis` values are presentation literals (`:21-28`).

```cpp
// BEFORE — transformations.hpp:14-35
struct RuleOutcome {
  InequalitySystem result; Assumptions conditions;
  const char* rule = nullptr;
  const char* sign_basis = nullptr;   // literal de APRESENTAÇÃO (não é recusa)
  FailureKind failure = FailureKind::None; const char* reason = nullptr;
  SYMMATH_API bool ok() const { return !is_failure(failure); }
};

// AFTER (sketch)
// struct RuleOutcome { std::optional<InequalitySystem> result; Assumptions conditions;
//   RuleId rule; GateReport proof;  // gates: "multiplier sign proven", "nonnegative premises established"
//   SignVerdict sign_basis;         // P-03: the sign that legitimised the flip, as a proof, not a literal
//   FailureKind failure; InequalityRefusal refusal; };
// multiply/divide_both_sides publish the *missing* premise in `conditions` (as a goal) so the caller
//   can retry with a hypothesis — the refusal becomes actionable (E-02).
```

- **Priority / effort:** P1 / M.

## §30 — `include/symmath/linalg/eigen.hpp` — E-05 / T-06 / P-01

- **Evidence:** `EigenResult.failure` defaults to `NotSupported` (`eigen.hpp:31`).
- **Evidence:** `EigenResult` carries `ProofOrigin origin` but no gate information (`:29-35`); `Eigenpair.eigenspace_basis` "pode ser vazia: ausência geométrica" — an empty basis is simultaneously "geometric multiplicity 0" and "not computed" (`:21-25`).

```cpp
// BEFORE — eigen.hpp:29-35
struct EigenResult {
  std::vector<Eigenpair> pairs;
  FailureKind failure = FailureKind::NotSupported;
  ProofOrigin origin = ProofOrigin::Unverified;
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

// AFTER (sketch)
// FailureKind failure = FailureKind::None;   // E-05: default = "not yet decided"
// GateReport proof;  // T-06: gates "charpoly computed", "deflation closed", "basis dimension == geometric multiplicity"
// ProofOrigin origin is derived from proof (P-01): ExactComputation only if all gates are proven.
// Eigenpair gains std::optional<std::vector<Vector>> basis: nullopt = not computed, empty = proven zero-dimensional.
```

- **Priority / effort:** P1 / S.

## §31 — `include/symmath/linalg/linear_programming.hpp` — T-04 / E-05

- **Evidence:** `LpResult.failure` defaults to `NotSupported` (`linear_programming.hpp:55`).
- **Evidence:** `LinearProgram` is a public aggregate whose fields must satisfy `constraints.rows() == senses.size()`, `rhs.size() == constraints.rows()`, and `bounds` indices in range — none checked at construction (`:40-50`); `linear_programming` takes a `LinalgOptions` but the header does not say whether `zero_test` or `limits` are consulted (`:70-72`); `VariableBounds.variable_index` is 1-based with no `try_make` guard (`:28-32`).

```cpp
// BEFORE — linear_programming.hpp:40-56
struct LinearProgram {
  Vector cost; Matrix constraints; Vector rhs;
  std::vector<ConstraintSense> senses; std::vector<VariableBounds> bounds;
  bool assume_nonnegative = true;
};
struct LpResult { Vector solution; Expression objective; LpStatus status = LpStatus::Unknown;
  FailureKind failure = FailureKind::NotSupported; };

// AFTER (sketch)
// class LinearProgram { static std::optional<LinearProgram> try_make(Vector, Matrix, Vector,
//     std::vector<ConstraintSense>, std::vector<VariableBounds>, bool assume_nonnegative = true);
//   // T-04: row/sense/rhs arity and bounds indices validated once, here.
//   const Matrix& constraints() const; /* ... */ };
// LpResult.failure default -> None (E-05). LpStatus gains Undecided as the neutral default.
// linear_programming's LinalgOptions gains a documented consumption contract (S-12): zero_test used for
//   the parametric branch only, limits for the simplex iteration cap — or the parameter is dropped.
```

- **Priority / effort:** P1 / S.

## §32 — `include/symmath/linalg/matrix.hpp` — T-28 / T-04

- **Evidence:** `at()` returns `Result<Expression>` and `try_at()` returns `std::optional<Expression>` — `try_at` conflates out-of-range with a null entry (`matrix.hpp:100-112`).
- **Evidence:** `diagonal(const Vector&)` is a non-`Result` factory that cannot signal a bad input (`:69-73`); `try_matrix` returns a bare `std::optional<Matrix>` while `MatrixReadReport` is the named-refusal channel (`:145-176`).

```cpp
// BEFORE — matrix.hpp:100-112, 145-148
SYMMATH_API Result<Expression> at(long long row, long long column) const;
SYMMATH_API std::optional<Expression> try_at(long long row, long long column) const;  // nullopt = fora de alcance OU entrada nula
SYMMATH_API std::optional<Matrix> try_matrix(const Expression& value);

// AFTER (sketch)
// T-28: QueryResult<Expression> try_at(...) — OutOfRange vs NullEntry are distinct cases; at() becomes a
//   thin Result adapter over try_at(). diagonal() returns Result<Matrix> (empty vector -> 0x0 is a decision, not a default).
// try_matrix is removed in favour of try_matrix_report (the named channel) — one read face, with reasons.
```

- **Priority / effort:** P1 / M.

## §33 — `include/symmath/linalg/solve.hpp` — E-05 / T-06 / S-12

- **Evidence:** `LinalgOptions` is a public aggregate with a `ZeroTest` defaulting to `default_zero_test`; every face takes `const LinalgOptions& options = {}` but the header never says which faces consult `zero_test` and which consult `limits` (`solve.hpp:37`).
- **Evidence:** `LinearSolution` carries `particular`, `null_space`, `rank`, `consistency`, `conditions` and `failure`; `unique()` (`:68`) checks them all, but a caller reading only `particular` cannot tell whether the solution is unique, conditional, or inconsistent (`:52-68`).
- **Evidence:** `RowReduceResult` (`:101`) has no `reason` field, unlike the `reason` channel on e.g. `LeastSquaresResult` (`:173`).

```cpp
// BEFORE — solve.hpp:37, 52-68
struct LinalgOptions { ZeroTest zero_test = default_zero_test; ResourceLimits limits; };
struct LinearSolution {
  Vector particular; std::vector<Vector> null_space; long long rank = 0;
  Consistency consistency = Consistency::Unknown; Expression conditions;
  FailureKind failure = FailureKind::None;
  SYMMATH_API bool unique() const;   // checks failure, consistency, null_space, conditions
};

// AFTER (sketch)
// LinearSolution gains GateReport proof (T-06): gates
//   "pivot decisions proven", "residual zero", "null-space basis complete". unique() becomes proof.all_proven().
// LinalgOptions gains a consumption contract per face (S-12): a face that does not consult zero_test/limits
//   takes no options parameter at all; faces that do, document which field they use.
// RowReduceResult / LUFactors gain `const char* reason` (E-02) — the named channel the other linalg faces have.
```

- **Priority / effort:** P1 / M.

## §34 — `include/symmath/linalg/vector_geometry.hpp` — E-02 / S-12

- **Evidence:** `AngleCosResult` and `ProjectionResult` carry `FailureKind` + `const char* reason` with no typed refusal enum (`vector_geometry.hpp:50-62`).
- **Evidence:** `project_onto` takes `LinalgOptions` and uses the injected `ZeroTest`, but `angle_cos` takes no options at all (`:65-80`); `cross`/`norm_sq`/`norm` return `Result` while `angle_cos`/`project_onto` return result structs (`:28-48`); `vector_add`/`vector_sub` refuse empty vectors without saying whether the kind is `InvalidArgument` or `NotSupported` (`:82-100`).

```cpp
// BEFORE — vector_geometry.hpp:50-80
struct AngleCosResult { Expression cos_theta; FailureKind failure = FailureKind::None; const char* reason = nullptr; };
SYMMATH_API AngleCosResult angle_cos(const Vector& a, const Vector& b);
struct ProjectionResult { Vector value; Expression conditions; FailureKind failure; const char* reason = nullptr; };
SYMMATH_API ProjectionResult project_onto(const Vector& v, const Vector& axis, const LinalgOptions& options = {});

// AFTER (sketch)
// enum class NormRefusal { None, EmptyVector, DimensionMismatch, ZeroNormProven, ZeroNormUndecided };
//   AngleCosResult / ProjectionResult carry NormRefusal + FailureKind + GateReport (T-06: gate "norm proven nonzero").
// angle_cos gains the same LinalgOptions as project_onto (S-12) — the zero decision is injectable in both.
// cross / norm_sq / norm keep Result (they are pure computations); the norm-division faces keep structs (they publish conditions).
```

- **Priority / effort:** P2 / S.

## §35 — `include/symmath/numeric/integrate.hpp` — E-05 / E-04

- **Evidence:** `NIntegrationResult.failure` defaults to `NotSupported` while `status` defaults to `NotConverged` (`integrate.hpp:33`, `:28-46`).
- **Evidence:** `n_integrate_contour` is documented as "Atualmente devolve ComplexApproximation vazio" — a public face with no status or failure channel at all (`:64-68`); `NIntegrateOptions` extends `NumericOptions` but the header does not say which fields the adaptive quadrature consults (`:19-21`); `origin` defaults to `MachineApproximation` with no way to distinguish "origin asserted by the face" from "origin measured" (`:40-44`).

```cpp
// BEFORE — integrate.hpp:28-46, 64-68
struct NIntegrationResult {
  Approximation value; NumericStatus status = NumericStatus::NotConverged;
  std::vector<NumericWarning> warnings; long long evaluations = 0;
  FailureKind failure = FailureKind::NotSupported;
  NumericOrigin origin = NumericOrigin::MachineApproximation;
  SYMMATH_API bool converged() const { return status == NumericStatus::Converged && failure == FailureKind::None; }
};
SYMMATH_API ComplexApproximation n_integrate_contour(const Expression& integrand, const Expression& variable,
                                                    const std::vector<Expression>& waypoints, const NIntegrateOptions& options = {});
// (doc: atualmente devolve ComplexApproximation vazio)

// AFTER (sketch)
// failure default -> None (E-05). NumericStatus gains a distinct stop reason for the contour face
//   (E-04: ContourNotImplemented is a refusal, not NotConverged).
// n_integrate_contour returns NContourResult { ComplexApproximation value; NumericStatus status;
//   FailureKind failure; const char* reason; } — an always-empty return becomes a named refusal.
// NIntegrateOptions gains a documented consumption contract (S-12): which NumericOptions fields the ladder uses.
```

- **Priority / effort:** P1 / S.

## §36 — `include/symmath/numeric/ode_advanced.hpp` — T-05 / E-05

- **Evidence:** all four result structs default `failure` to `NotSupported` (`ode_advanced.hpp:99`, `:151`, `:180`, `:204`).
- **Evidence:** `ShootingOutcome` carries an `OdeSolution`, an `optional<Rational> residual`, an `integrated` bool, a `NumericStatus` and a `FailureKind` — five overlapping "did it work" channels (`:145-157`); `StiffnessDiagnosis` carries four `optional<Rational>` scales plus `stiff_declared` plus `status` plus `failure` (`:165-186`); `JacobianOutcome.complete()` checks `rows.size() == components && components > 0` (`:190-211`).

```cpp
// BEFORE — ode_advanced.hpp:145-157, 165-186
struct ShootingOutcome {
  OdeSolution solution; std::optional<Rational> residual; bool integrated = false;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported; const char* reason = nullptr;
  SYMMATH_API bool resolved() const { return integrated && !is_failure(failure); }
};
struct StiffnessDiagnosis {
  std::optional<Rational> fastest_scale; std::optional<Rational> slowest_scale;
  std::optional<Rational> ratio_estimate; long long sampled_nodes = 0; bool stiff_declared = false;
  /* ... */ FailureKind failure = FailureKind::NotSupported;
};

// AFTER (sketch)
// All four defaults -> a dedicated Undecided status (append-only) with failure None; the
//   "not implemented" refusal is produced by the function, not by the default (E-05).
// ShootingOutcome / StiffnessDiagnosis / JacobianOutcome gain GateReport proof (T-06): the completeness
//   definition (rows measured, scales sampled, residual computed) becomes a gate, not a bool+count check.
// ode_advanced_available() stays the single capability query — the header's registry discipline is good;
//   keep it and pin it with X-09 (available == false for all four until a body lands).
```

- **Priority / effort:** P1 / S.

## §37 — `include/symmath/numeric/ode.hpp` — E-05 / T-04 / T-06

- **Evidence:** `OdeSolution.failure` defaults to `NotSupported` (`ode.hpp:95`); `error_witness` is documented as `0.0 = NÃO MEDIDO` (`:88-112`).
- **Evidence:** `OdeOptions` has two tolerance sources (explicit `abs_tol`/`rel_tol` and goal-derived `goals.accuracy_digits`/`precision_digits`) with a documented priority but no refusal channel in the options type (`:62-84`); `Interpolant` is a public aggregate whose `derivs` may be "vazias/desalinhadas" and then `interpolate` silently falls back to linear interpolation (`:79-88`, `:100-112`).

```cpp
// BEFORE — ode.hpp:88-112
struct OdeSolution {
  std::vector<Interpolant> branches; NumericStatus status = NumericStatus::NotConverged;
  Rational reached; long long steps = 0; long long evaluations = 0;
  FailureKind failure = FailureKind::NotSupported;
  NumericOrigin origin = NumericOrigin::MachineApproximation; double error_witness = 0.0;  // 0.0 = NÃO MEDIDO
  SYMMATH_API bool converged() const { return status == NumericStatus::Converged && failure == FailureKind::None; }
};

// AFTER (sketch)
// failure default -> None (E-05). error_witness becomes std::optional<double> (nullopt = not measured);
//   a measured 0.0 is then distinguishable from "fixed method, no estimate".
// class Interpolant { static std::optional<Interpolant> try_make(nodes, values, derivs);
//   // T-04: derivs empty-or-aligned is validated once; interpolate refuses a misaligned interpolant
//   //   instead of silently falling back to linear interpolation. }
// OdeOptions gains a validate() that names an invalid goal-derived tolerance before the solve starts (E-02).
```

- **Priority / effort:** P1 / M.

## §38 — `include/symmath/numeric/optimize.hpp` — E-05 / T-06 / E-02

- **Evidence:** `OptimizationResult.failure` defaults to `NotSupported` (`optimize.hpp:31`); `scope` defaults to `Local`, so a default-constructed result claims a local search was attempted (`:24-44`).
- **Evidence:** all four faces take `std::vector<Expression> constraints` and refuse non-empty ones by name, but the header does not say whether the refusal is `InvalidArgument` or `NotSupported` (`:57-92`); `converged()` requires `status == Converged && failure == None`, but `value` may be an `Approximation` with `BoundKind::Estimated` (`:46-48`).

```cpp
// BEFORE — optimize.hpp:24-48
struct OptimizationResult {
  Approximation value; std::vector<ComplexApproximation> point;
  OptimizationScope scope = OptimizationScope::Local;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported; const char* reason = nullptr;
  std::vector<NumericWarning> warnings;
  SYMMATH_API bool converged() const { return status == NumericStatus::Converged && failure == FailureKind::None; }
};

// AFTER (sketch)
// failure default -> None (E-05); scope default -> Undecided (append-only) — a default result claims no search.
// OptimizationResult gains GateReport proof (T-06): gates "search completed", "bound kind is Estimated"
//   (never Rigorous); converged() requires proof.all_proven().
// Constraints refusal becomes a typed OptimizationRefusal::UnsupportedConstraints (E-02) with InvalidArgument.
```

- **Priority / effort:** P2 / S.

## §39 — `include/symmath/numeric/result.hpp` — E-05 / T-06

- **Evidence:** `NumericalResult` defaults `failure` to `None`, while its siblings default to `NotSupported` (`result.hpp:60-73`).
- **Evidence:** `precision_digits` is documented as "dígitos DECLARADOS na publicação (não os effective digits internos do engine)" — a declared-vs-effective distinction only in a comment (`:55-63`); the bridge converters take `status` and `failure` as caller-supplied parameters (`:78-118`); `result_from_n_sum` converts `convergence_verified == false` into a `ConvergenceNotVerified` warning (`:95-100`).

```cpp
// BEFORE — result.hpp:50-73
struct NumericalResult {
  std::optional<Approximation> value; std::optional<Approximation> residual;
  long long precision_digits = 0; long long iterations = 0;
  NumericalMethod method = NumericalMethod::Unspecified;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::None;   // the only numeric default that is None
  std::vector<NumericWarning> warnings;
  SYMMATH_API bool converged() const { return value.has_value() && status == NumericStatus::Converged && failure == FailureKind::None; }
};

// AFTER (sketch)
// NumericalResult gains a dedicated Undecided default: failure = None is replaced by a
//   "not yet decided" state (a status value, not a FailureKind), so a default result is falsy
//   without claiming "no failure". GateReport proof (T-06) replaces the bool-to-warning conversion
//   in result_from_n_sum: the convergence gate is recorded, not warned about.
// results_from_complex / result_from_approximation take a GateReport instead of caller-invented
//   status/failure — the bridge derives them from the witness (E-02).
```

- **Priority / effort:** P1 / M.

## §40 — `include/symmath/numeric/roots.hpp` — T-06 / T-04 / E-05

- **Evidence:** `RootsResult.complete` is a bare bool documented as "true significa que o número de raízes encontradas == grau do polinômio, PROVADO" (`roots.hpp:35-43`); both result structs default `failure` to `NotSupported` (`:37`, `:69`).
- **Evidence:** `StartPoint` is a public aggregate `{Expression variable; Expression start;}` with no validation (`:59-63`); `n_roots` takes a `ClosedFormPolicy` defaulting to `RootObjects` on a numeric face (`:86-98`).

```cpp
// BEFORE — roots.hpp:28-43, 59-63
struct RootsResult {
  std::vector<ComplexApproximation> roots; std::vector<long long> multiplicities;
  std::vector<std::vector<ComplexApproximation>> points;
  bool complete = false; NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported; const char* reason = nullptr;
};
struct StartPoint { Expression variable; Expression start; };

// AFTER (sketch)
// RootsResult gains GateReport proof (T-06): gates "deflation closed", "Σ multiplicities == degree",
//   "all roots within budget". complete() becomes proof.all_proven() (derived, not stored).
// failure defaults -> None (E-05). class StartPoint { static std::optional<StartPoint> try_make(Expression, Expression);
//   // T-04: variable is a symbol, start is rational — the named refusal moves into the factory. }
// n_roots's ClosedFormPolicy is documented as affecting only the exact-rational route, or the parameter moves to a separate face.
```

- **Priority / effort:** P1 / M.

## §41 — `include/symmath/numeric/sum.hpp` — T-06 / E-05

- **Evidence:** `NSumResult.convergence_verified` is a bare bool (`sum.hpp:35-40`); `NSumResult.failure` defaults to `NotSupported` (`:40`); `NSumOptions.verify_convergence` is a bool that requests verification, with no statement of what happens when verification is requested but the method cannot verify (`:25-30`); `n_sum`/`n_product` accept arbitrary `Expression`s for term, index, first, last and step, with no validation that `first <= last` or that `step` is non-zero (`:50-74`).

```cpp
// BEFORE — sum.hpp:25-40
struct NSumOptions : NumericOptions { SumMethod method = SumMethod::Auto; long long explicit_terms = 15; bool verify_convergence = true; };
struct NSumResult {
  Approximation value; SumMethod method_used = SumMethod::Auto;
  bool convergence_verified = false; NumericStatus status = NumericStatus::NotConverged;
  std::vector<NumericWarning> warnings; FailureKind failure = FailureKind::NotSupported;
};

// AFTER (sketch)
// NSumResult gains GateReport proof (T-06): gates "method applicable", "convergence verified",
//   "tail bounded". convergence_verified() becomes proof.at(ConvergenceGate).proven() — derived.
// failure default -> None (E-05). verify_convergence becomes an enum ConvergenceVerification { Required, BestEffort, Skip }
//   so "requested but impossible" is a distinct outcome (BudgetExhausted / NotProven, E-01).
// n_sum / n_product take a validated SumRange (T-04): first <= last, step != 0, checked before the method runs.
```

- **Priority / effort:** P2 / S.

## §42 — `include/symmath/numeric/transcendent.hpp` — T-04 / T-05

- **Evidence:** `TranscendentDigits` is a public aggregate with 12 fields and no invariant that `available == false` implies `value` is meaningless (`transcendent.hpp:38-64`).
- **Evidence:** `NumvEvaluated` is a 16-field aggregate; a complex result is represented by not using the `value` field (`:120-155`); `method` and `rounding` are `const char*` literals (`:45-52`); `numv_eval` takes `const std::vector<Replacement>* bindings = nullptr` (`:88-118`).

```cpp
// BEFORE — transcendent.hpp:38-64, 120-155
struct TranscendentDigits {
  bool available = false; TranscendentRefusal refusal = TranscendentRefusal::ComposedDeferred;
  const char* symbol = nullptr; NumericOrigin origin = NumericOrigin::Exact;
  double value = 0.0; long long requested_digits = 0; long long effective_digits = 0;
  unsigned mantissa_bits = 0; std::size_t decimal_digits = 0;
  double truncation_error_bound = 0.0; double representation_error = 0.0; double achieved_error = 0.0;
  const char* method = nullptr; const char* rounding = "ieee754-round-nearest";
  const char* refusal_name_or_empty() const { return available ? "" : transcendent_refusal_name(refusal); }
};

// AFTER (sketch)
// class TranscendentDigits { static TranscendentDigits available(...); static TranscendentDigits refused(TranscendentRefusal);
//   // T-04: available() enforces origin == MachineApproximation and achieved_error >= truncation + representation.
//   NumericOrigin origin() const; double value() const; };  // accessors refuse to expose a meaningless value
// NumvEvaluated: std::variant<RealValue, ComplexValue> — the is_complex split becomes a type (T-05).
// method / rounding become typed enums (DigitisationMethod, RoundingMode) with name functions (C-10).
// numv_eval takes std::optional<std::reference_wrapper<const std::vector<Replacement>>> instead of a raw pointer.
```

- **Priority / effort:** P1 / M.

## §43 — `include/symmath/numeric/value.hpp` — T-04 / T-12

- **Evidence:** `Approximation` is a public aggregate `{Rational value; Rational error; BoundKind bound;}` with the invariant "error nunca negativo por construção" — but publicly constructible (`value.hpp:78-92`).
- **Evidence:** `ComplexApproximation` is a pair of `Approximation`s with no coupling (`:94-103`); `NumericLimits` uses `max_recursion = 256` aligned with `ResourceLimits::recursion_depth` "porque a proposta original pedia 12" (`:111-126`); `NumericOptions` carries `record_trace` with a side-effect flag on an otherwise pure options struct (`:128-143`).

```cpp
// BEFORE — value.hpp:78-92, 111-126
struct Approximation {
  Rational value; Rational error; BoundKind bound = BoundKind::Unknown;
  SYMMATH_API bool trustworthy() const { return bound != BoundKind::Unknown; }
  SYMMATH_API bool exact() const { return bound == BoundKind::Rigorous && error.is_zero(); }
};
struct NumericLimits { long long min_recursion = 0; long long max_recursion = 256;
  long long max_evaluations = 100000; ResourceLimits resources; };

// AFTER (sketch)
// class Approximation { static std::optional<Approximation> try_make(Rational, Rational, BoundKind);
//   // T-04: error >= 0 enforced; Rigorous + error == 0 is the only exact state. }
// ComplexApproximation gains a combined bound() derived from both parts (worst case) — one status for the pair.
// NumericLimits embeds ResourceLimits directly (T-12) instead of re-declaring max_recursion; the "aligned by hand" comment is deleted.
// record_trace moves out of NumericOptions into a separate TraceOptions — a pure options struct gains no side effects.
```

- **Priority / effort:** P1 / M.

## §44 — `include/symmath/solver/algebraic.hpp` — T-04 / T-28 / E-05

- **Evidence:** `AlgebraicNumber` has a public default constructor that creates a number with an empty polynomial and no isolation witness (`algebraic.hpp:52-108`).
- **Evidence:** `equals()` requires the same polynomial *and* the same isolation witness (`:86-100`); `AlgebraicFromExpression` defaults `refusal` to `NaoRadicalPuro` (`:110-126`); `AlgebraicComparisonStatus` has only `Decided` and `BudgetExhausted` (`:128-142`).

```cpp
// BEFORE — algebraic.hpp:52-56, 86-100
class AlgebraicNumber {
 public:
  SYMMATH_API AlgebraicNumber() = default;   // default = sem polinômio mínimo nem testemunho
  /* ... */
  SYMMATH_API bool equals(const AlgebraicNumber& other) const;  // mesmo polinômio mínimo E mesmo testemunho
};

// AFTER (sketch)
// AlgebraicNumber loses the public default constructor; the only constructions are the friend factories
//   (algebraic_from_expression, algebraic_compare's refinement) — a witness-less number is unrepresentable (T-04).
// equals() compares the minimal polynomial only (uniqueness makes that sound); the isolation witness
//   is a cache, not identity. AlgebraicComparisonStatus gains InvalidInput for a witness-less input (T-28).
// AlgebraicFromExpression.refusal default -> Undecided (append-only), not NaoRadicalPuro (E-05).
```

- **Priority / effort:** P1 / S.

## §45 — `include/symmath/solver/numeric.hpp` — T-04 / E-05

- **Evidence:** `BoundedValue` carries `midpoint`, `lower`, `upper` as `Expression`s with no invariant that `lower <= midpoint <= upper` (`numeric.hpp:30-38`); `BoundedValue.failure` defaults to `NotSupported` and `status` to `NotConverged`, with `converged` a separate bool (`:36`, `:32`); `BoundedRootsOutcome` defaults the same way (`:78-84`); `approximation_of` returns an `Unknown`-bound approximation when the midpoint or bounds are not rational (`:95-101`).

```cpp
// BEFORE — numeric.hpp:28-38
struct BoundedValue {
  Expression midpoint; Expression lower; Expression upper;
  bool converged = false;
  FailureKind failure = FailureKind::NotSupported;
  NumericStatus status = NumericStatus::NotConverged;
  BoundKind bound = BoundKind::Unknown;
};

// AFTER (sketch)
// class BoundedValue { static std::optional<BoundedValue> try_make(Expression midpoint, Expression lower, Expression upper);
//   // T-04: lower <= midpoint <= upper checked at construction; a non-rational bound is a refusal, not Unknown.
//   bool converged() const; };
// failure defaults -> None (E-05); `converged` becomes derived from status + failure, not a stored bool.
// approximation_of returns std::optional<Approximation> (nullopt = non-rational bounds) instead of a degraded Unknown bound.
```

- **Priority / effort:** P2 / S.

## §46 — `include/symmath/solver/ode_exact.hpp` — T-06 / P-01 / P-02 / T-04

- **Evidence:** `SymbolicOdeResult` carries `residual_verified` (bool) and `origin`, and the header defines `FailureKind::ResourceLimit` as "não provei dentro do orçamento" (`ode_exact.hpp:163-176`, `:12`).
- **Evidence:** `OdeSpec` is a public aggregate with 14 fields, most of them "ignored" for the requested class (`:66-98`); `SymbolicIvResult` carries `solution`, `general`, `determined`, `inconsistent`, `conditions`, `failure` with no gate record (`:186-197`); `special_derivative` returns `nullopt` for an unsupported form with no kind (`:200-273`).

```cpp
// BEFORE — ode_exact.hpp:163-176
struct SymbolicOdeResult {
  Expression family; bool implicit_form = false;
  std::vector<Identifier> constants; std::vector<Expression> singular;
  SolveStatus status = SolveStatus::Unknown; Assumptions conditions;
  FailureKind failure = FailureKind::None;
  bool residual_verified = false;       // true ⇔ substituição exata deu identicamente zero
  ProofOrigin origin = ProofOrigin::Unverified;
};

// AFTER (sketch)
// SymbolicOdeResult gains GateReport proof (T-06): gates "residual zero", "basis count == order",
//   "singular solutions enumerated". residual_verified() becomes proof.at(ResidualGate).proven();
//   origin is derived from proof (P-01), never asserted. ResourceLimit-as-proof-failure becomes NotProven (E-01).
// OdeSpec gains per-class factories: OdeSpec::separable(fx, gy, ...), OdeSpec::first_order_linear(px, qx, ...)
//   — the ignored-field problem is unrepresentable (T-04). SymbolicIvResult gains GateReport proof for
//   "system consistent", "null space empty" (P-02: determined only on a constructive count).
```

- **Priority / effort:** P1 / M.

## §47 — `include/symmath/solver/ode_families.hpp` — T-06 / P-01

- **Evidence:** `OdeFamily` and `OdeClass` are two enums for the same mathematical classification with overlapping values (`ode_families.hpp:44-58`); `ode_support_status` derives `Solved` from `result.residual_verified`, a bool (`:70-79`, `:112-118`); `SymbolicSeriesSolution` carries `recurrence_verified` as a bool (`:240-260`); `OdeExactSpec`/`OdeHomogeneousSpec`/`OdeBernoulliSpec` are public aggregates whose required fields are checked only at solve time (`:150-165`).

```cpp
// BEFORE — ode_families.hpp:44-58, 112-118
SYMMATH_API OdeFamily ode_family_of_class(OdeClass kind);
SYMMATH_API OdeSupportStatus ode_support_status(const OdeSpec& spec, const SymbolicOdeResult& result);
// (doc: Solved quando há família com resíduo provado — derived from result.residual_verified, a bool)

// AFTER (sketch)
// OdeFamily is folded into OdeClass (append-only extension of the one enum) — ode_family_of_class is removed
//   and existing OdeFamily values become aliases for one release. The three orthogonal axes
//   (family / method / problem type) remain, but the family axis is single-sourced.
// ode_support_status reads result.proof (T-06) instead of residual_verified: Solved iff proof.all_proven().
// SymbolicSeriesSolution gains GateReport proof; recurrence_verified() becomes derived.
// Per-family spec structs gain try_make factories (T-04) — required fields checked at construction.
```

- **Priority / effort:** P1 / M.

## §48 — `include/symmath/solver/recurrence.hpp` — T-06 / P-02 / E-02

- **Evidence:** `RecurrenceSolutionResult` carries `rule_verified` (bool), `terms_checked` and `period` — `rule_verified`'s truth depends on how many terms were checked (`recurrence.hpp:70-84`).
- **Evidence:** `RecurrenceSpec.initial_values` must have exactly `k` entries, checked only at solve time (`:45-52`); `RecurrenceVerdict` has six values but no `FailureKind` mapping (`:56-66`); `period` is an `optional<long long>` with no distinction between "period proven" and "period observed" (`:76-84`).

```cpp
// BEFORE — recurrence.hpp:70-84
struct RecurrenceSolutionResult {
  RecurrenceVerdict verdict = RecurrenceVerdict::OrderUnsupported;
  FailureKind failure = FailureKind::None; ProofOrigin origin = ProofOrigin::Unverified;
  Expression closed_form; std::vector<Rational> generated_terms;
  bool rule_verified = false; std::size_t terms_checked = 0;
  std::optional<long long> period;
};

// AFTER (sketch)
// RecurrenceSolutionResult gains GateReport proof (T-06): gates "characteristic roots complete",
//   "initial system determined", "closed form verified over terms_checked terms".
//   rule_verified() becomes proof.at(VerificationGate).proven() — derived, with terms_checked as a gate input.
// RecurrenceSpec gains try_make (T-04): initial_values.size() == coefficients.size() checked at construction.
// Period becomes a PeriodCertificate { long long period; std::size_t evidence_terms; } — measured vs proven
//   is a gate, not a bare optional. RecurrenceVerdict gains a FailureKind mapping function (E-02).
```

- **Priority / effort:** P2 / S.

## §49 — `include/symmath/solver/root_isolation.hpp` — T-06 / T-04

- **Evidence:** `RootIsolationResult` carries `roots`, `complete` (bool), `refusal`, `failure`, and `evaluations` — `ok()` checks only `refusal == None` (`root_isolation.hpp:60-84`).
- **Evidence:** `IsolatedRealRoot` carries `interval` plus `point_exact` — a bool that duplicates `lo == hi` (`:52-58`); `RootIsolationOptions` uses `max_coefficient_bits = 512` as an `int` and `max_bisection_steps` as a `long long` with no validation that the caps are non-negative (`:40-47`); `isolate_real_roots` has no `GateReport` (`:88-97`).

```cpp
// BEFORE — root_isolation.hpp:52-84
struct IsolatedRealRoot { RationalInterval interval; bool point_exact = false; };
struct RootIsolationResult {
  std::vector<IsolatedRealRoot> roots; bool complete = false;
  RootIsolationRefusal refusal = RootIsolationRefusal::None;
  FailureKind failure = FailureKind::None; std::size_t evaluations = 0;
  SYMMATH_API bool ok() const { return refusal == RootIsolationRefusal::None; }
};

// AFTER (sketch)
// IsolatedRealRoot loses point_exact: point_exact() is derived from interval.lo == interval.hi (T-04 —
//   the bool and the interval cannot disagree). RootIsolationOptions gains try_make: negative caps refused.
// RootIsolationResult gains GateReport proof (T-06): gate "Sturm count closes the real line" —
//   complete() becomes proof.all_proven(); ok() becomes failure == None && refusal == None (not refusal alone).
// Budget exhaustion becomes FailureKind::BudgetExhausted (E-01), not the shared ResourceLimit.
```

- **Priority / effort:** P1 / S.

## §50 — `include/symmath/solver/solve.hpp` — T-05 / T-06

- **Evidence:** `SolutionSet.empty()` is documented as "não distingue prova de ausência de busca parcial", and `proven_empty()` requires `status == Complete && failure == None && solutions.empty()` (`solve.hpp:165-195`).
- **Evidence:** `ReductionResult.resolved()` is `!statement.is_null()` — it ignores `status` and `failure` (`:110-121`); `solve_values` and `find_instance` carry provenance via a `SolveProvenance&` out-param (`:230-265`); `SolveOptions` is a public aggregate whose `mode`, `domain` and `closed_form` interact only in a comment (`:130-160`).

```cpp
// BEFORE — solve.hpp:165-195, 230-265
struct SolutionSet {
  std::vector<std::vector<Replacement>> solutions; SolveStatus status = SolveStatus::Unknown;
  Assumptions conditions; FailureKind failure = FailureKind::None;
  ProofOrigin origin = ProofOrigin::Unverified; SolveRefusal refusal = SolveRefusal::None;
  SYMMATH_API bool empty() const { return solutions.empty(); }
  SYMMATH_API bool proven_empty() const { return status == SolveStatus::Complete && failure == FailureKind::None && solutions.empty(); }
};
SYMMATH_API std::vector<std::vector<Expression>> solve_values(const std::vector<Expression>& equations,
                                                 const std::vector<Expression>& unknowns,
                                                 const Assumptions& assumptions = {}, const SolveOptions& options = {});

// AFTER (sketch)
// SolutionSet gains GateReport proof (T-06): gates "search complete", "conditions closed", "closed form proven".
//   proven_empty() becomes proof.all_proven() && solutions.empty(); empty() is renamed has_no_solutions() —
//   the lossy reading is no longer available under a misleading name.
// solve_values / find_instance return ProjectionResult { values; SolveProvenance provenance; } —
//   provenance is a return value, not an out-param (T-05 / E-03); the lossy variants become deprecated shims.
// ReductionResult.resolved() requires status == Complete && proof.all_proven() (P-02).
```

- **Priority / effort:** P1 / M.

## §51 — `include/symmath/symmath.hpp` — X-09

- **Evidence:** the include order is append-only by history, not by dependency — `calculus/vector_ops.hpp` includes `linalg/matrix.hpp` and `solver/ode_families.hpp` includes `solver/ode_exact.hpp`, neither included before it in `symmath.hpp` (`symmath.hpp:1-83`).
- **Evidence:** the append-only additions after `engine/status.hpp` (`:69-83`) mean `Operation` (§24) cannot enumerate those faces — the catalogue lags the umbrella by construction, and no contract test asserts umbrella inclusion or `declared_operations()` coverage.

```cpp
// BEFORE — symmath.hpp:22-83 (excerpt)
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/series.hpp"
#include "symmath/calculus/sum_product.hpp"
// ... append-only order, status.hpp before later additions

// AFTER (sketch)
// X-09 contract test: enumerate include/symmath/**/*.hpp (excluding core/) and assert each is included
//   by symmath.hpp (string search) and that declared_operations() covers each public face — the omission
//   fails the build instead of drifting silently.
```

- **Priority / effort:** P1 / S.
