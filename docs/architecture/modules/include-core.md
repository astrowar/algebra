# Module: `include/symmath/core/` — open proposals only

**HEAD `59689ed4`, 28/dez/2026, branch `v2`.** 39 still-open proposal blocks.
Implemented items removed; only still-open proposals remain, each with file:line evidence, a condensed Before/After sketch, and priority/effort.

## §1 — S-13 `ApiSurfaceMarker` + X-09 inventory (P2, S)

- **File:** `include/symmath/core/api.hpp`
- **Evidence:** `api.hpp:40,46` — `SYMMATH_API` and `SYMMATH_STUB` both expand to `SYMMATH_EXPORT`; `api.hpp:28-30` handles visibility only.

**Before:**

```cpp
#define SYMMATH_API SYMMATH_EXPORT
#define SYMMATH_STUB SYMMATH_EXPORT
```

**After:**

```cpp
#define SYMMATH_API  SYMMATH_EXPORT
// A stub is marked, not just exported: a distinct tag makes "stub" machine-readable
// and the inventory test (X-09) can count API vs stub declarations.
#define SYMMATH_STUB SYMMATH_EXPORT SYMMATH_STUB_MARK
// MSVC: __declspec(dllexport/dllimport) by SYMMATH_BUILD_SHARED / SYMMATH_EXPORTS;
// SYMMATH_NO_EXPORT for internal helpers.
```

X-09: every `SYMMATH_API`/`SYMMATH_STUB` declaration is listed, and every `*_name()` function is checked for totality over its enum.

## §2 — T-13 `Assumption` variant + E-02 (P1, M)

- **File:** `include/symmath/core/assumptions.hpp`
- **Evidence:** `assumptions.hpp:60-64` — single `Assumption` struct with `subject`/`lhs`/`rhs` slots whose meaning depends on `kind`; `assumptions.hpp:257,272,277` — bare factories `real`/`integer`/`positive`; `assumptions.hpp:300` — `Result<Assumption> even`.

**Before:**

```cpp
struct Assumption {
  PredicateKind kind = PredicateKind::Real;
  Expression subject = Expression();   // meaning depends on kind
  Expression lhs = Expression();       // Greater/Less/Equal (or Periodic period)
  Expression rhs = Expression();
};
SYMMATH_API Assumption real(const Expression& x);
SYMMATH_API Result<Assumption> even(const Expression& f);   // some factories refuse, others cannot
```

**After:**

```cpp
using Assumption = std::variant<UnaryAssumption,   // Real|Integer|Positive|Nonzero
                                BinaryAssumption,  // Greater|Less|Equal
                                FunctionAssumption>; // Even|Odd|Periodic|Injective|...
// Every factory is Result<Assumption>: null / wrong-shape / non-positive period
// are refusals with a typed reason (E-02), never a malformed Assumption.
SYMMATH_API Result<Assumption> real(const Expression& x);
SYMMATH_API Result<Assumption> even(const Expression& f);
```

## §3 — T-28 `AttributeSet` (P2, S)

- **File:** `include/symmath/core/attributes.hpp`
- **Evidence:** `attributes.hpp:89` — `std::vector<Attribute> attributes_` stored as given; `attributes.hpp:76` — `attributes()` exposes the raw vector.

**Before:**

```cpp
class SymbolAttributes {
 public:
  explicit SymbolAttributes(std::vector<Attribute> attributes);
  const std::vector<Attribute>& attributes() const { return attributes_; }
 private:
  std::vector<Attribute> attributes_;   // duplicates and order: unspecified
};
```

**After:**

```cpp
// Bitmask over the (append-only) enum: duplicates are unrepresentable and
// equality is order-free by construction.
class SymbolAttributes {
  std::uint32_t mask_ = 0;
 public:
  bool has(Attribute) const noexcept;
  SymbolAttributes with(Attribute) const;       // mask | bit
  SymbolAttributes without(Attribute) const;    // mask & ~bit
  std::vector<Attribute> attributes() const;    // derived, sorted
};
```

## §4 — T-14 `CostVerdict` + `FootprintReport` (P1, M)

- **File:** `include/symmath/core/complexity.hpp`
- **Evidence:** `complexity.hpp:16,45` — `long long` criterion with `-1` rejection / `0` empty sentinel; `complexity.hpp:53` — `estimate_footprint()` returns bare `std::size_t`, no budget; `src/core/complexity.cpp:20-23` — `leaf_count_cost` aliases node count.

**Before:**

```cpp
SYMMATH_API using ComplexityFunction = std::function<long long(const Expression&)>;
SYMMATH_API long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression);
// -1 = reject, 0 = empty criterion: two outcomes, one integer.
```

**After:**

```cpp
struct CostVerdict {
  std::optional<long long> cost;   // absent iff rejected, with a reason
  CostRefusal refusal = CostRefusal::None; // EmptyCriterion | Overflow | NodeBudget
};
using ComplexityFunction = std::function<CostVerdict(const Expression&)>;
struct FootprintReport { std::size_t bytes; std::size_t nodes_visited; bool budget_hit; };
FootprintReport estimate_footprint(const Expression& e, ResourceBudget budget);
```

## §5 — T-29 `ConstantKind` (P2, S)

- **File:** `include/symmath/core/constants.hpp`
- **Evidence:** `constants.hpp:16` — `pi()` is `constant("pi")`; `constants.hpp:34` — `is_constant_named` takes a free `std::string_view`.

**Before:**

```cpp
SYMMATH_API inline Expression pi() { return constant("pi"); }
SYMMATH_API bool is_constant_named(const Expression& expression, std::string_view name);
```

**After:**

```cpp
enum class ConstantKind { Pi, Euler, ImaginaryUnit };  // append-only
SYMMATH_API Expression constant_of(ConstantKind kind);   // sole constructor for math constants
SYMMATH_API std::optional<ConstantKind> constant_kind_of(const Expression& e);
// is_constant_named stays as a spelling projection for legacy callers.
```

## §6 — P-04 `EquivalenceVerdict` (P1, M)

- **File:** `include/symmath/core/equivalence.hpp`
- **Evidence:** `equivalence.hpp:40,48,57` — every `equivalent` overload returns bare `bool`; `equivalence.hpp:30` — magic `max_nodes = 4096`, no `ResourceBudget`.

**Before:**

```cpp
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
                            const EquivalenceQuery& query);
// false: unproven? over budget? numeric? non-polynomializable? indistinguishable.
```

**After:**

```cpp
struct EquivalenceVerdict {
  bool proven_equal;                 // true only with a closed proof
  EquivalenceRefusal refusal;        // None | Unproven | BudgetExhausted | NumericPayload
  std::optional<GateReport> proof;   // which gate closed, if any
};
EquivalenceVerdict equivalent_verdict(const Expression& l, const Expression& r,
                                      const EquivalenceQuery& query);
// bool equivalent(...) remains as `verdict.proven_equal`.
struct EquivalenceQuery { Assumptions assumptions; ResourceBudget budget{/* 4096 nodes */}; };
```

## §7 — E-02 typed refusal factories + E-03 (P1, S)

- **File:** `include/symmath/core/error.hpp`
- **Evidence:** `error.hpp:22-24` — `Error` defaults `kind = InvalidArgument`, `reason = nullptr`; `error.hpp:36` — `MaybeResult<T> = variant<optional<T>, Error>`.

**Before:**

```cpp
struct Error {
  FailureKind kind = FailureKind::InvalidArgument;  // default looks like a real refusal
  const char* reason = nullptr;                     // absence or omission?
};
template <typename T> using MaybeResult = std::variant<std::optional<T>, Error>;
```

**After:**

```cpp
struct Error {
  FailureKind kind;                 // no default: construct via a named factory
  TypedRefusal refusal;              // enum, not const char*; reason string is diagnostic only
  const char* diagnostic = nullptr;  // static literal, never derived from kind
  static Error invalid_argument(TypedRefusal);
  static Error budget_exhausted(TypedRefusal);
};
// MaybeResult collapses to one discriminated shape with E-03's AttemptResult
// for internal strategies; public faces keep Result<T>.
```

## §8 — S-12 Projection Contract + T-15/C-05 (P1, L)

- **File:** `include/symmath/core/expression.hpp`
- **Evidence:** `expression.hpp:628,634,648` — `rational_value()` / `numeric_payload()` returning `0.0` / `fn_kind()` sentinel defaults; `expression.hpp:1085` — `bool_value_of`; `expression.hpp:891` — `rebuild(NodeIdentity, args)` without validation.

**Before:**

```cpp
SYMMATH_API double numeric_payload() const {   // 0.0: absent, or a real zero?
  if (!node_ || node_->type != identity_of(NumericNodeType::Approximate)) return 0.0;
  ...
}
SYMMATH_API Expression rebuild(NodeIdentity head, const std::vector<Expression>& arguments);
// payload discarded; no invariant check; malformed nodes are public.
```

**After:**

```cpp
// Every projection is total and discriminated (S-12):
std::optional<double> numeric_payload() const;          // absent = not Approximate
std::optional<ExtendedKind> extended_kind_of(const Expression&) const;
std::optional<bool> bool_value_of(const Expression&) const;
// *_ref() on Node become try_*_ref() returning optional<reference-witness>,
// and the union is driven by one C-05 dispatch table (construction, copy,
// move, destruction, accessors all read the same table).
// rebuild() is replaced by a fallible builder (S-04) returning Result<Expression>;
// the unchecked form moves to internal/ only.
```

Also reuses T-10 (branded `VerifiedExpression` at publish points), T-03 (`expr_equal` over `CanonicalKey`), T-08 (`FnKind` registry), and S-04 (fallible builder).

## §9 — E-01 `FailureKind` split + T-06 `GateReport` (residual: `GateReport`) (P1, L)

- **File:** `include/symmath/core/failure.hpp`
- **Evidence:** `failure.hpp:82-85` — `FrontierReport` carries `reason = nullptr` and no `GateReport`; no `GateReport` in `include/symmath/core/`.

**Before:**

```cpp
struct FrontierReport {
  Expression expression;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};
```

**After:**

```cpp
struct FrontierReport {
  Expression expression;
  FailureKind failure = FailureKind::None;
  GateReport gates;               // T-06: which gate, with its own kind
  const char* reason = nullptr;   // diagnostic only, never the kind
};
```

## §10 — E-08 `FailureMatrix` validation (residual: compile-time checks + `None` rows) (P1, M)

- **File:** `include/symmath/core/failure_matrix.hpp`
- **Evidence:** `failure_matrix.hpp:87` — `kFailureMatrix` with no `static_assert` of uniqueness/consistency; `failure_matrix.hpp:635` — text-only `failure_matrix_lookup(const char* reason)`; `failure_matrix.hpp:163,442` — `FailureKind::None` rows with non-null reason (`fixed_point_structural_cycle`, `hessian_symmetry_unchecked`).

**Before:**

```cpp
SYMMATH_API const FailureMatrixEntry* failure_matrix_lookup(const char* reason);
// linear scan by text; duplicates return the first entry silently.
```

**After:**

```cpp
// Compile-time: a duplicate (family, reason) or a kind/reason pairing that
// contradicts the family x kind rules is a build error, not a review note.
static_assert(is_unique_by_reason(kFailureMatrix));
static_assert(all_entries_consistent_with_family_kind_rules(kFailureMatrix));
// The two None+reason rows are migrated to a distinct "marker" kind or
// removed in the E-01 batch; the table no longer normalizes them.
```

## §13 — E-03 `GaussianResult` refusal form (P2, S)

- **File:** `include/symmath/core/gaussian_value.hpp`
- **Evidence:** `gaussian_value.hpp:149,157` — `gaussian_div` / `gaussian_pow` return bare `std::optional<GaussianValue>`; no `GaussianResult`.

**Before:**

```cpp
SYMMATH_API std::optional<GaussianValue> gaussian_pow(const GaussianValue& base,
                                                      unsigned long long exponent);
// zero-divisor / zero-base-negative-exponent failures are plain absence.
```

**After:**

```cpp
// Div/pow gain a refusal-carrying form for new callers (E-03):
struct GaussianResult { std::optional<GaussianValue> value; GaussianRefusal refusal; };
```

## §14 — T-27 `ValidatedHead` (P1, M)

- **File:** `include/symmath/core/head.hpp`
- **Evidence:** `head.hpp:51,56,61` — sentinel accessors (`structural_type()` → `Rational`, `symbolic_name()` → empty `Identifier`, `functional_term()` → null `Expression`); `head.hpp:72` — default `kind_ = Structural`, `structural_type_ = Rational`.

**Before:**

```cpp
SYMMATH_API NodeIdentity structural_type() const;  // Rational when not structural
SYMMATH_API Identifier symbolic_name() const;      // empty Identifier when not symbolic
SYMMATH_API Expression functional_term() const;    // null Expression when not functional
private:
  HeadKind kind_ = HeadKind::Structural;
  NodeIdentity structural_type_ = identity_of(NumericNodeType::Rational);
  Identifier symbol_; Expression term_;
```

**After:**

```cpp
// A variant: exactly one payload, exactly one kind. No sentinel defaults.
using Head = std::variant<StructuralHead, SymbolicHead, FunctionalHead>;
struct StructuralHead { NodeIdentity type; };     // validated, non-Count
struct SymbolicHead   { Identifier symbol; };     // non-empty
struct FunctionalHead { Expression term; };       // non-null
std::optional<NodeIdentity> structural_type(const Head&) const;  // absent if not Structural
```

## §15 — S-06 checked counter (P2, S)

- **File:** `include/symmath/core/identifier_generator.hpp`
- **Evidence:** `identifier_generator.hpp:54` — `advance()` increments `counter_` with no overflow check; no `try_advance()`.

**Before:**

```cpp
SYMMATH_API IdentifierGenerator advance() const;
// counter_ + 1, unchecked: ULLONG_MAX wraps to 0 and re-issues base#0.
```

**After:**

```cpp
SYMMATH_API std::optional<IdentifierGenerator> try_advance() const;  // nullopt at ULLONG_MAX
SYMMATH_API IdentifierGenerator advance() const;                      // traps on overflow, as generate() does
```

## §16 — T-15/S-04 fallible factory (P1, M)

- **File:** `include/symmath/core/identifier.hpp`
- **Evidence:** `identifier.hpp:44` — trap-only constructor; no `try_identifier()`.

**Before:**

```cpp
SYMMATH_API Identifier(std::string_view text, Origin origin = Origin::User);
// too long or '#' in a user name: reject() -> abort. No way to probe.
```

**After:**

```cpp
SYMMATH_API Result<Identifier> try_identifier(std::string_view text, Origin origin = Origin::User);
// typed refusal: TooLong | HashInUserName. The trapping constructor stays
// for trusted, internally generated names.
```

## §17 — T-30 `ValidatedIndex` (P2, S)

- **File:** `include/symmath/core/index.hpp`
- **Evidence:** `index.hpp:43-47` — public aggregate `Index` fields; `index.hpp:79` — `span()` accepts any bounds, negative bounds unspecified; no `Result<Index>`.

**Before:**

```cpp
struct Index {
  IndexKind kind = IndexKind::Position;
  long long start = 0;
  long long stop = 0;   // freely writable; no invariant
};
SYMMATH_API inline Index span(long long from, long long to) {
  return Index{IndexKind::Span, from, to};   // negative bounds: unspecified
}
```

**After:**

```cpp
// Sealed: construction only through validated factories, fields private.
class Index {
 public:
  static Result<Index> position(long long n);    // n >= 1, else typed refusal
  static Result<Index> from_end(long long n);    // n >= 1
  static Index all();
  static Index span(long long from, long long to); // from/to >= 1; from > to = empty, documented
  IndexKind kind() const; long long start() const; long long stop() const;
};
```

## §18 — T-33 `SealedLimbs` + E-02 fallible boundaries (P2, M)

- **File:** `include/symmath/core/integer.hpp`
- **Evidence:** `integer.hpp:95,108,125,130` — public mutable `Limbs::at()` / `operator[]` / `pop_back()` / `push_back()`; `integer.hpp:267,304,363` — trap-only `from_decimal` / `to_long_long` / `pow(unsigned)`, no budget.

**Before:**

```cpp
std::uint32_t& at(std::size_t index);           // public mutation; invariants unenforced
SYMMATH_API static Integer from_decimal(std::string_view digits);
// bad digit or empty input: reject() -> abort, on untrusted text.
```

**After:**

```cpp
// Limbs' mutators become private; a small set of validated operations
// (grow_to, push, trim) enforce "no trailing zero limbs" at the boundary.
class Limbs { /* at() becomes a const accessor; mutation via checked ops */ };
SYMMATH_API Result<Integer> try_from_decimal(std::string_view digits);  // typed refusal
SYMMATH_API std::optional<long long> try_to_long_long() const;          // nullopt out of range
SYMMATH_API Integer pow(unsigned exponent, ResourceBudget budget);      // T-12
```

## §19 — T-17 `IntervalResult` (residual: `pow` budget) (P1, M)

- **File:** `include/symmath/core/interval.hpp`
- **Evidence:** `interval.hpp:168` — `pow_report(long long)` takes no `ResourceBudget`; `src/core/interval.cpp:134` — cap is an internal constant `kPowExponentCap = 1024`.

**Before:**

```cpp
SYMMATH_API IntervalResult pow_report(long long exponent) const;
// cap is an internal constant, not a caller-visible budget.
```

**After:**

```cpp
IntervalResult pow_report(long long exponent, ResourceBudget budget = /* 1024 */);
// The bare-optional forms stay as projections during migration.
```

## §20 — S-07 explicit precision contract (P2, M)

- **File:** `include/symmath/core/machine_precision.hpp`
- **Evidence:** `machine_precision.hpp:55,61` — mutable global `machine_precision()` / `set_machine_precision()`; `machine_precision.hpp:90` — `machine_power_of_ten()` saturating `double`.

**Before:**

```cpp
SYMMATH_API const MachinePrecision& machine_precision();   // mutable global
SYMMATH_API void set_machine_precision(MachinePrecision precision);
SYMMATH_API double machine_power_of_ten(long long exponent);  // saturates silently
```

**After:**

```cpp
// A validated value type, not a mutable global:
class MachinePrecision {
  static Result<MachinePrecision> from_ieee(unsigned mantissa, unsigned exponent);
  // decimal_digits and eps are derived, never stored independently.
};
// Consumers take a MachinePrecision by value (or a LimitsScope that restores
// the previous one); machine_power_of_ten returns optional<double> for
// out-of-range exponents instead of clamping.
```

## §21 — T-06 `GateReport` (P1, M)

- **File:** `include/symmath/core/node_invariants.hpp`
- **Evidence:** `node_invariants.hpp:20,27` — only `bool` + one generic `const char*` from `invariant_violation()`; no `InvariantReport` / `GateReport`.

**Before:**

```cpp
SYMMATH_API bool node_invariants_hold(const Expression& expression);
SYMMATH_API const char* invariant_violation(const Expression& expression);
// false + one generic string: which invariant, on which node, unknown.
```

**After:**

```cpp
struct InvariantReport {
  std::vector<GateResult> gates;   // T-06: arity, payload, depth, per node
  bool holds() const;              // derived from the gates, not asserted
};
InvariantReport check_node_invariants(const Expression& e);  // null = Absent gate
// node_invariants_hold stays as report.holds() for existing tests.
```

## §22 — C-05 single dispatch table (P1, L)

- **File:** `include/symmath/core/node/node_descriptor.hpp`
- **Evidence:** `node_descriptor.hpp:32` — `describe()` returns a pointer; `node_descriptor.hpp:38` — `all_node_descriptors()` returns `std::vector` of pointers, lifetime unspecified.

**Before:**

```cpp
SYMMATH_API const NodeDescriptor* describe(NodeIdentity identity);
// nullptr: invalid, or valid-but-reserved if the store omits it?
SYMMATH_API std::vector<const NodeDescriptor*> all_node_descriptors();  // lifetime unspecified
```

**After:**

```cpp
// One table, owned by node_descriptor.cpp, built once from the family enums
// (C-05): describe() and getNodeProperties() read the same rows.
std::optional<NodeDescriptor> describe(NodeIdentity) const;  // value, not pointer
std::span<const NodeDescriptor> all_node_descriptors();      // lifetime = table lifetime
```

## §25 — C-05 single dispatch table (P1, L)

- **File:** `include/symmath/core/node/node_identity.hpp`
- **Evidence:** `node_identity.hpp:23` — `family_of` traps on a null `Expression`; `node_identity.hpp:31,70` — `node_identity_count` / `is_valid_subtype` duplicate family/subtype knowledge in separate switches.

**Before:**

```cpp
SYMMATH_API NodeFamily family_of(const Expression& expression);   // traps on null
SYMMATH_API std::size_t node_identity_count(NodeFamily family);
// counts, names, validity, and reserved-ness: separate hand-synced switches.
```

**After:**

```cpp
// One registry row per family: { enum range, name, reserved subtypes }.
// node_identity_count, is_valid_subtype, node_subtype_name, and
// is_reserved_identity all read the same rows (C-05).
std::optional<NodeFamily> family_of(const Expression&) const;  // nullopt on null
```

## §26 — C-05 + X-06 conformance (P1, M)

- **File:** `include/symmath/core/node/node_properties.hpp`
- **Evidence:** `node_properties.hpp:55` — `getNodeProperties()` returns `None` for invalid, reserved, or out-of-enum identity; no `static_assert` of flag contiguity.

**Before:**

```cpp
SYMMATH_API NodeProperty getNodeProperties(NodeIdentity identity);
// None: no properties, reserved, or invalid identity — indistinguishable.
```

**After:**

```cpp
// Properties are read from the same C-05 registry row as the descriptor
// (node_descriptor.hpp), so getNodeProperties cannot disagree with
// describe(). A separate getNodeProperties_result returns
// optional<NodeProperty> to distinguish "valid, no properties" from
// "invalid identity".
static_assert(contiguous_flag_values<NodeProperty>());
```

## §27 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/algebraic_node.hpp`
- **Evidence:** `algebraic_node.hpp:20` — `identity_of()` accepts `Count`; no registry row listing the family's subtypes.

**Before:**

```cpp
constexpr NodeIdentity identity_of(AlgebraicNodeType subtype) {
  return NodeIdentity{NodeFamily::Algebraic, static_cast<std::uint16_t>(subtype)};
}  // Count accepted: validity is checked later, elsewhere.
```

**After:**

```cpp
// The registry row for Algebraic lists its subtypes; identity_of is
// generated from the row, and the family's subtype list is shared with
// names and properties.
```

## §28 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/atomic_node.hpp`
- **Evidence:** `atomic_node.hpp:18` — `identity_of()` accepts `Count`; payload sharing (`symbol_id` for both `Symbol` and `Constant`) is recorded only in prose.

**Before:**

```cpp
constexpr NodeIdentity identity_of(AtomicNodeType subtype) {
  return NodeIdentity{NodeFamily::Atomic, static_cast<std::uint16_t>(subtype)};
}
```

**After:**

```cpp
// Registry row: { Symbol -> payload symbol_id, Constant -> payload symbol_id }.
// The payload sharing is recorded once, and C-05's table can drive
// construction, destruction, and accessors uniformly.
```

## §29 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/calculus_node.hpp`
- **Evidence:** `calculus_node.hpp:26` — `identity_of()` accepts `Count`; `calculus_node.hpp:15-22` — no arity / bound-variable shape recorded (e.g. `Integral` 2 vs 4 arguments).

**Before:**

```cpp
constexpr NodeIdentity identity_of(CalculusNodeType subtype) {
  return NodeIdentity{NodeFamily::Calculus, static_cast<std::uint16_t>(subtype)};
}
```

**After:**

```cpp
// Registry row per subtype carries arity and bound-variable shape, so
// node_invariants and the factories read one description instead of
// re-deriving it per call site.
struct CalculusNodeSpec { std::size_t arity; bool has_bound_vars; };
```

## §30 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/evaluation_node.hpp`
- **Evidence:** `evaluation_node.hpp:18` — `identity_of()` accepts `Count`; `Hold`/`Inactive` traversal semantics (`HoldsArguments`) not recorded in the header.

**Before:**

```cpp
constexpr NodeIdentity identity_of(EvaluationNodeType subtype) {
  return NodeIdentity{NodeFamily::Evaluation, static_cast<std::uint16_t>(subtype)};
}
```

**After:**

```cpp
// Registry row carries the HoldsArguments property, so getNodeProperties
// and the traversal engines read one fact instead of re-deriving it.
```

## §31 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/functional_node.hpp`
- **Evidence:** `functional_node.hpp:19` — `identity_of()` accepts `Count`; payload `FnPayload` for `Fn` only is not recorded (vs `Lambda`/`Apply` with none).

**Before:**

```cpp
constexpr NodeIdentity identity_of(FunctionalNodeType subtype) {
  return NodeIdentity{NodeFamily::Functional, static_cast<std::uint16_t>(subtype)};
}
```

**After:**

```cpp
// Registry row records the payload member (FnPayload for Fn, none for
// Lambda/Apply), driving C-05's single payload-init/destroy table.
```

## §32 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/linear_algebra_node.hpp`
- **Evidence:** `linear_algebra_node.hpp:21` — `identity_of()` accepts `Count` / reserved `Tensor` (`:16`); reserved status is a comment only.

**Before:**

```cpp
constexpr NodeIdentity identity_of(LinearAlgebraNodeType subtype) {
  return NodeIdentity{NodeFamily::LinearAlgebra, static_cast<std::uint16_t>(subtype)};
}  // Tensor: valid but reserved; Count: invalid. Both pass this mapping.
```

**After:**

```cpp
// Registry row marks Tensor reserved, so is_constructible_identity reads
// the same fact instead of a separate switch.
```

## §33 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/logic_node.hpp`
- **Evidence:** `logic_node.hpp:21` — `identity_of()` accepts `Count`; payload sharing (`relation` for `Relation`/`LogicalOp`, `boolean_value` for `Boolean`) recorded in prose only.

**Before:**

```cpp
constexpr NodeIdentity identity_of(LogicNodeType subtype) {
  return NodeIdentity{NodeFamily::Logic, static_cast<std::uint16_t>(subtype)};
}
```

**After:**

```cpp
// Registry row records the payload member (relation for Relation and
// LogicalOp, boolean_value for Boolean), driving the single payload table.
```

## §34 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/numeric_node.hpp`
- **Evidence:** `numeric_node.hpp:26` — `identity_of()` accepts `Count` and reserved `SpecialFunction` (`:20`); payload/leaf shape is recorded only in `expression.hpp`.

**Before:**

```cpp
constexpr NodeIdentity identity_of(NumericNodeType subtype) {
  return NodeIdentity{NodeFamily::Numeric, static_cast<std::uint16_t>(subtype)};
}
```

**After:**

```cpp
// Registry row records payload member and leaf/children shape, and marks
// SpecialFunction reserved. The Rational/Approximate unification is one row.
```

## §35 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/quantum_node.hpp`
- **Evidence:** `quantum_node.hpp:23` — `identity_of()` accepts every subtype of the wholly reserved family; reserved status is not encoded in the mapping.

**Before:**

```cpp
constexpr NodeIdentity identity_of(QuantumNodeType subtype) {
  return NodeIdentity{NodeFamily::Quantum, static_cast<std::uint16_t>(subtype)};
}  // every subtype: reserved; Count: invalid. Neither is distinguished here.
```

**After:**

```cpp
// Registry row marks the whole family reserved, so is_constructible_identity
// and the builder refuse at one place.
```

## §36 — C-05 single registry (residual: registry row) (P1, L)

- **File:** `include/symmath/core/node/types/structural_node.hpp`
- **Evidence:** `structural_node.hpp:18` — `identity_of()` accepts `Count`; `Piecewise` pair shape is not recorded in the header.

**Before:**

```cpp
constexpr NodeIdentity identity_of(StructuralNodeType subtype) {
  return NodeIdentity{NodeFamily::Structural, static_cast<std::uint16_t>(subtype)};
}
```

**After:**

```cpp
// Registry row records Piecewise's pair shape (even arity, optional
// trailing default), so node_invariants and the factory read one spec.
```

## §37 — E-02/E-03 typed conversion result (P1, M)

- **File:** `include/symmath/core/numeric_core.hpp`
- **Evidence:** `numeric_core.hpp:32-36` — `NumericFromExpression` defaults `refusal` to `NaoNumerico`; `numeric_core.hpp:49` — `expression_from_numeric()` returns bare `std::optional<Expression>`.

**Before:**

```cpp
struct NumericFromExpression {
  std::optional<NumericValue> value;
  NumericRefusal refusal = NumericRefusal::NaoNumerico;  // default looks like a refusal
};
SYMMATH_API std::optional<Expression> expression_from_numeric(const NumericValue& value);
// nullopt: outside long long, or anything else — indistinguishable.
```

**After:**

```cpp
// One discriminated result for both directions (E-03):
struct NumericConversion {
  std::optional<NumericValue> value;          // facade direction
  std::optional<Expression> expression;       // AST direction
  NumericRefusal refusal = NumericRefusal::Accepted;  // default = success, not a refusal
};
NumericConversion numeric_from_expression(const Expression&);
NumericConversion expression_from_numeric(const NumericValue&);
```

## §38 — T-16 typed scalar payloads + E-02/E-03 (P1, M) — explicit-ctor part blocked-by-D-02

- **File:** `include/symmath/core/numeric_facade.hpp`
- **Evidence:** `numeric_facade.hpp:48,53,58,63` — four non-`explicit` constructors (`int`, `long long`, `Rational`, `double`); `numeric_facade.hpp:122,146` — `numeric_add`/`numeric_div` return bare `std::optional<NumericValue>`; `numeric_facade.hpp:178-188` — `RationalRecognition` sentinel zeros.
- **Blocked:** making the constructors `explicit` / removing implicit conversion — **blocked-by-D-02**.

**Before:**

```cpp
SYMMATH_API NumericValue(int value);
SYMMATH_API NumericValue(double value);          // implicit: double -> exact-looking value
SYMMATH_API std::optional<NumericValue> numeric_add(const NumericValue&, const NumericValue&);
// nullopt: overflow, zero divisor (div), promotion failure — indistinguishable.
```

**After:**

```cpp
// Arithmetic returns a discriminated result carrying the refusal kind:
struct NumericResult { std::optional<NumericValue> value; NumericRefusal refusal; };
NumericResult numeric_add(const NumericValue&, const NumericValue&);
// RationalRecognition gains a present/absent flag instead of sentinel zeros.
// (Explicit factories integer/rational/machine exist at :70,76,82; the
// explicit-constructor change itself is blocked-by-D-02.)
```

## §39 — S-07 explicit tolerance (P2, S)

- **File:** `include/symmath/core/numeric_value.hpp`
- **Evidence:** `numeric_value.hpp:64-65` — `approximately_equal` defaults `tolerance` to `machine_default_tolerance()`; `numeric_value.hpp:103` — `operator/` propagates inf/NaN on division by zero with no refusal channel.

**Before:**

```cpp
SYMMATH_API bool approximately_equal(Numeric other,
                                     double tolerance = machine_default_tolerance()) const {
  return std::fabs(value_ - other.value_) <= tolerance;  // global read, hidden
}
```

**After:**

```cpp
// Tolerance is a parameter, not a global default. A convenience overload
// takes a MachinePrecision by value (S-07) so the comparison carries its
// own precision context instead of reading the mutable global.
bool approximately_equal(Numeric other, double tolerance) const;  // no default
bool approximately_equal(Numeric other, const MachinePrecision& mp) const;
```

## §41 — T-15 fallible factory (P2, S)

- **File:** `include/symmath/core/rational_value.hpp`
- **Evidence:** `rational_value.hpp:58` — `Rational(Integer, Integer)` trap-only constructor; no `try_rational()` for `Rational`.

**Before:**

```cpp
SYMMATH_API Rational(const Integer& numerator, const Integer& denominator);
// denominator == 0: reject() -> abort. No way to probe from untrusted text.
```

**After:**

```cpp
SYMMATH_API Result<Rational> try_rational(const Integer& numerator,
                                          const Integer& denominator);  // typed refusal: ZeroDenominator
SYMMATH_API Result<Rational> try_rational(long long numerator, long long denominator);
```

## §42 — S-04/T-08 single `FnKind` registry (residual: T-08) (P0, M)

- **Files:** `include/symmath/core/serialization.hpp`, `src/core/serialization.cpp`
- **Evidence:** `src/core/serialization.cpp:25,39` — duplicated `static constexpr std::array<FnKind, 37> all{...}` in `fn_kind_index` and `fn_kind_from_index`; `src/core/serialization.cpp:171-173` — `serialize_expression` on a null expression emits `"null"`.

**Before:**

```cpp
std::size_t fn_kind_index(FnKind kind) {
  static constexpr std::array<FnKind, 37> all{ /* ... */ };  // hand-synced copy 1
  ...
}
std::optional<FnKind> fn_kind_from_index(std::size_t index) {
  static constexpr std::array<FnKind, 37> all{ /* ... */ };  // hand-synced copy 2
  ...
}
```

**After:**

```cpp
// The FnKind tables used by the implementation become one registry (T-08),
// so a new FnKind cannot silently fail to round-trip.
constexpr std::array<FnKind, 37> kFnKinds{ /* single list */ };
std::size_t fn_kind_index(FnKind kind);             // index into kFnKinds
std::optional<FnKind> fn_kind_from_index(std::size_t index);  // same list
```

## §43 — S-12 Projection Contract (P2, S)

- **File:** `include/symmath/core/symbol.hpp`
- **Evidence:** `symbol.hpp:27` — `symbol_of()` returns empty `Identifier()` for non-symbols; `symbol.hpp:18` — `is_symbol()`.

**Before:**

```cpp
SYMMATH_API Identifier symbol_of(const Expression& expression);
// Identifier() empty: not a symbol, or a symbol with no name? Call is_symbol first.
```

**After:**

```cpp
SYMMATH_API std::optional<Identifier> symbol_of(const Expression& expression);
// nullopt: not a Symbol node. is_symbol stays as a projection.
```

## §44 — S-04 typed trap boundary (P1, M)

- **File:** `include/symmath/core/trap.hpp`
- **Evidence:** `trap.hpp:26,32,39` — three distinct functions `reject(const char*)`, `reject(std::string_view)`, `reject_overflow()`; no `TrapKind`.

**Before:**

```cpp
SYMMATH_API [[noreturn]] void reject(const char* context);
SYMMATH_API [[noreturn]] void reject(std::string_view context);   // may point at a temporary
SYMMATH_API [[noreturn]] void reject_overflow(const char* context); // kind by name only
```

**After:**

```cpp
enum class TrapKind { Invariant, Overflow, BadParameter };
SYMMATH_API [[noreturn]] void reject(TrapKind kind, const char* static_context);
// One function, static-literal context only; the string_view overload is removed.
// User-input paths use Result/optional (E-02) and never reach reject.
```
