# Module: `src/core/` — open proposals only

**HEAD `59689ed4`, 28/dez/2026, branch `v2`.** 23 proposal blocks (21 unique IDs).
Implemented items removed; only still-open residuals remain, each with file:line evidence, a condensed Before/After sketch, and priority/effort.

## §1 — T-14: `CostVerdict` + `FootprintReport` (P1, M)

- **File:** `src/core/complexity.cpp`
- **Evidence:** `complexity.cpp:20-23` (`leaf_count_cost` alias); `complexity.cpp:25-36` (`-1`/`0` sentinels); `complexity.cpp:74-170` (recursive, payload-undercounting `estimate_footprint`).
- **Before:**
  ```cpp
  ComplexityFunction leaf_count_cost() { return node_count_cost(); }  // alias, not leaves
  long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression) {
    return cost ? cost(expression) : 0;  // empty criterion == cost 0
  }
  ```
- **After:**
  ```cpp
  struct CostVerdict { enum class Kind { Value, Rejected, Overflow, NoCriterion } kind;
                       long long value = 0; };  // Value only when kind == Value
  CostVerdict evaluate_cost_checked(const ComplexityFunction&, const Expression&);
  ComplexityFunction leaf_count_cost();  // counts arity-0 nodes via node_properties, not alias
  struct FootprintReport { std::size_t bytes; std::size_t counted_payload_nodes;
                           std::size_t uncounted_payload_nodes; ResourceBudget budget_used; };
  FootprintReport estimate_footprint(const Expression&, ResourceBudget);  // iterative worklist
  ```

## §2 — T-13: validated `greater`/`less`/`equal` factories (P1, M)

- **File:** `src/core/assumptions.cpp`
- **Evidence:** plain `greater`/`less`/`equal` still return bare `Assumption` at `assumptions.cpp:3188`, `assumptions.cpp:3196`, `assumptions.cpp:3204`.
- **Before:**
  ```cpp
  Assumption greater(const Expression& lhs, const Expression& rhs);  // bare, unvalidated
  ```
- **After:**
  ```cpp
  Result<Assumption> greater(const Expression&, const Expression&);  // validated, like injective()
  // likewise less() and equal()
  ```

## §3 — C-04: normalize in constructors (P2, S)

- **File:** `src/core/attributes.cpp`
- **Evidence:** constructors store the vector as given at `attributes.cpp:48-52` (no normalize/sort/unique); `attribute_name` returns `"?"` at `attributes.cpp:21`.
- **Before:**
  ```cpp
  SymbolAttributes::SymbolAttributes(std::vector<Attribute> attributes)
      : attributes_(std::move(attributes)) {}  // duplicates preserved
  ```
- **After:**
  ```cpp
  SymbolAttributes::SymbolAttributes(std::vector<Attribute> attributes)
      : attributes_(normalize(std::move(attributes))) {}  // sort by enum order, unique
  ```

## §5 — P-04: `EquivalenceVerdict` (P1, M)

- **File:** `src/core/equivalence.cpp`
- **Evidence:** `bool equivalent` at `equivalence.cpp:250-276`; shared `CanonBudget` passed to both sides at `equivalence.cpp:203-210`.
- **Before:**
  ```cpp
  bool equivalent(const Expression& left, const Expression& right, const EquivalenceQuery& query) {
    if (expr_equal(left, right)) return true;
    if (left.is_null() || right.is_null()) return false;  // which absence? unknown
    if (!within_work_budget(left, right, query.max_nodes)) return false;
    ...
    if (polynomial_equivalence(folded_left, folded_right, query)) return true;
    return transcendental_equivalence(folded_left, folded_right, query);
  }
  ```
- **After:**
  ```cpp
  struct EquivalenceVerdict { bool proven_equal;
    enum class UnprovenReason { NullInput, BudgetExhausted, NotPolynomializable,
                                TrigIdentityNotFound } reason; std::size_t stage; };
  EquivalenceVerdict equivalent_checked(const Expression&, const Expression&, const EquivalenceQuery&);
  // polynomial_equivalence: fresh CanonBudget per side, or a documented shared budget field
  ```

## §6 — T-15: fallible payload accessors (P1, M)

- **File:** `src/core/expression.cpp`
- **Evidence:** aborting `reject_wrong_payload` at `expression.cpp:413-471`; silent defaults at `expression.cpp:684-697`.
- **Before:**
  ```cpp
  [[noreturn]] void reject_wrong_payload(NodeIdentity type, const char* member) {
    reject(std::string("Node: acceso a membro inativo '") + member + "' em " + node_identity_name(type));
  }
  const NumericValue& Node::numeric_value_ref() const {
    if (!is_any_of(type, NumericNodeType::Rational, NumericNodeType::Approximate))
      reject_wrong_payload(type, "value");
    return value;
  }
  ```
- **After:**
  ```cpp
  std::optional<NumericValue> Node::try_numeric_value() const;  // nullopt == wrong type
  std::optional<Identifier> Node::try_symbol_id() const;
  std::optional<FnPayload> Node::try_fn_payload() const;
  // construction/copy/move share one payload-init table keyed by NodeIdentity (C-05)
  ```

## §7 — E-01: fail-loud name table, migrate `ResourceLimit` sites (P1, L)

- **File:** `src/core/failure.cpp`
- **Evidence:** `failure_kind_name` still falls through to `"?"` at `failure.cpp:18`.
- **Before:**
  ```cpp
  const char* failure_kind_name(FailureKind kind) {
    switch (kind) { /* ... */ }
    return "?";
  }
  ```
- **After:**
  ```cpp
  const char* failure_kind_name(FailureKind kind) {
    switch (kind) { /* ... */ }
    SYMMATH_UNREACHABLE("failure_kind");  // fail-loud, not "?"
  }
  // ResourceLimit call sites migrate to the specific kinds.
  ```

## §8 — E-02: typed matrix keys (P1, M)

- **File:** `src/core/failure_matrix.cpp`
- **Evidence:** string lookup at `failure_matrix.cpp:60-65`; 256-byte truncating `line_of` at `failure_matrix.cpp:37-50`; `failure_family_name` returns `"?"` at `failure_matrix.cpp:54-58`, no `static_assert` tying `kFamilyNames` to `FailureFamily::Count`.
- **Before:**
  ```cpp
  const FailureMatrixEntry* failure_matrix_lookup(const char* reason) {
    if (reason == nullptr) return nullptr;
    for (const FailureMatrixEntry& entry : kFailureMatrix)
      if (entry.reason != nullptr && std::string(entry.reason) == reason) return &entry;
    return nullptr;
  }
  ```
- **After:**
  ```cpp
  const FailureMatrixEntry* failure_matrix_lookup(FailureFamily, FailureKind);  // typed key
  // reason stays a diagnostic literal; line_of uses a std::string accumulator and reports overflow
  static_assert(kFamilyNames.size() == static_cast<std::size_t>(FailureFamily::Count));
  ```

## §10 — X-01: property test for the `GaussianValue` facade (P2, S)

- **File:** `src/core/gaussian_value.cpp`
- **Evidence:** generated property test still missing — `tests/gaussian_foundation_test.cpp:127-137` are fixed examples only; `gaussian_pow` still unsigned at `gaussian_value.cpp:71-75`.
- **Before:** no property test in this TU pins the facade algebra (fixed examples only).
- **After:**
  ```cpp
  // for generated a, b in Q(i) with b != 0:  div(mul(a, b), b) == a
  // gaussian_pow(a, 0) == 1; gaussian_pow(a, n+1) == mul(gaussian_pow(a, n), a)
  // gaussian_to_double returns nullopt iff imag != 0
  ```

## §11 — T-15 + C-05: fallible, table-driven `head` (P1, M)

- **File:** `src/core/head.cpp`
- **Evidence:** `head()` rejects on null at `head.cpp:65`; fabricated defaults at `head.cpp:30-36`; final fallback at `head.cpp:154`.
- **Before:**
  ```cpp
  Head head(const Expression& expression) {
    if (expression.is_null()) reject("head: expressao nula nao tem cabecalho");
    switch (expression.type().family) {
      case NodeFamily::Functional: /* Fn -> functional; Apply -> arg0 if present, else fallthrough */ ...
  ```
- **After:**
  ```cpp
  std::optional<Head> try_head(const Expression&);  // nullopt == null input; head() kept as aborting wrapper
  Head Head::structural_type() const;  // returns the stored identity; empty/optional for non-structural
  // family classification from the C-05 dispatch table, not a per-TU switch
  ```

## §13 — S-06: checked counter (P2, S)

- **File:** `src/core/identifier_generator.cpp`
- **Evidence:** unchecked `counter_ + 1` at `identifier_generator.cpp:31-33` (wraps at `ULLONG_MAX`).
- **Before:**
  ```cpp
  IdentifierGenerator IdentifierGenerator::advance() const {
    return IdentifierGenerator(base_, counter_ + 1);  // wraps at ULLONG_MAX
  }
  ```
- **After:**
  ```cpp
  std::optional<IdentifierGenerator> IdentifierGenerator::try_advance() const;
  // nullopt at ULLONG_MAX; advance() kept as reject()-on-overflow wrapper for invariant sites
  ```

## §14 — S-08: delete the dead shadow header (P2, S)

- **File:** `src/core/identifier.hpp`
- **Evidence:** `src/core/identifier.hpp` still present and 0 bytes.
- **Before:** `src/core/identifier.hpp` exists with 0 bytes; `src/core/identifier.cpp:2` includes `"symmath/core/identifier.hpp"` (resolves to `include/`).
- **After:** delete `src/core/identifier.hpp`; add a build-time guard test asserting no `src/**/*.hpp` shadows an `include/symmath/**/*.hpp` path.

## §16 — S-07 (scratch) + T-12 (pow budget) (P2, M)

- **File:** `src/core/integer.cpp`
- **Evidence:** mutable function-local statics at `integer.cpp:263` (`accumulators`) and `integer.cpp:666-667` (`working`/`chunks`); `Integer::pow` has no budget at `integer.cpp:634-642`.
- **Before:**
  ```cpp
  static std::vector<Word> accumulators;  // shared scratch across multiplications
  accumulators.assign(a.size() + b.size(), 0u);
  ...
  Integer result(accumulators.size(), 0u);  // copy out of shared scratch
  ```
- **After:**
  ```cpp
  Integer mul_magnitude(const Limbs&, const Limbs&, Scratch&);  // caller-owned arena, no static
  Integer pow(unsigned exponent, ResourceBudget) const;  // T-12 cap on limbs/iterations
  ```

## §17 — T-17: budget-typed `pow` (P1, M)

- **File:** `src/core/interval.cpp`
- **Evidence:** `pow_report` takes no budget at `include/symmath/core/interval.hpp:168`; the cap is still the file-local `kPowExponentCap = 1024` at `interval.cpp:134`.
- **Before:**
  ```cpp
  IntervalResult RationalInterval::pow_report(long long exponent) const {
    if (exponent < 0) return refused_result(IntervalRefusal::ExpoenteNegativo);
    if (exponent > kPowExponentCap) return refused_result(IntervalRefusal::ExpoenteAcimaDoTeto);
    ...
  }
  ```
- **After:**
  ```cpp
  IntervalResult pow(long long exponent, ResourceBudget) const;  // cap becomes a budget field
  ```

## §18 — S-07: explicit precision contract (P2, M)

- **File:** `src/core/machine_precision.cpp`
- **Evidence:** saturating `power_table_lookup` at `machine_precision.cpp:33-37`; unguarded global at `machine_precision.cpp:49`; `set_machine_precision` rejects without a lock at `machine_precision.cpp:80-84`.
- **Before:**
  ```cpp
  double power_table_lookup(long long exponent) {
    if (exponent < kPowerExponentMin) exponent = kPowerExponentMin;  // silent clamp
    if (exponent > kPowerExponentMax) exponent = kPowerExponentMax;
    return kDecimalPowers[static_cast<std::size_t>(exponent - kPowerExponentMin)];
  }
  void set_machine_precision(MachinePrecision precision) { ... g_machine_precision = precision; }
  ```
- **After:**
  ```cpp
  struct MachinePrecisionConfig { MachinePrecision value; bool saturating; };  // clamp is opt-in
  Result<void> try_set_machine_precision(MachinePrecision);  // fallible probe, global kept
  // machine_power_of_ten_checked returns std::optional<double> for out-of-table exponents
  ```

## §19 — T-06: `InvariantReport` (P1, M)

- **File:** `src/core/node_invariants.cpp`
- **Evidence:** `invariant_violation` returns the single generic `"invariante de no violada"` at `node_invariants.cpp:191-193`; no `InvariantReport`/`check_invariants`; the `RootOf` case reads `ast_arg_at(expression, 1)` before the `arity == 2` check at `node_invariants.cpp:67-70`.
- **Before:**
  ```cpp
  bool node_invariants_hold(const Expression& expression) {
    if (expression.is_null()) return true;
    return invariants_hold(expression);
  }
  const char* invariant_violation(const Expression& expression) {
    if (node_invariants_hold(expression)) return nullptr;
    return "invariante de no violada";
  }
  ```
- **After:**
  ```cpp
  struct InvariantReport { bool holds; NodeIdentity identity; const char* rule; };
  InvariantReport check_invariants(const Expression&) const;  // first failing rule, not just bool
  // factories that can violate arity return Result<Expression> (S-04), invariants checked at build
  ```

## §20 — X-06: conformance property test (P1, M)

- **File:** `src/core/node/node_descriptor.cpp`
- **Evidence:** format/serialize agreement on the identity name still unchecked in `tests/core_node_descriptor_test.cpp` and `tests/node_identity_intrafamiliar_test.cpp`; fragile `Evaluatable * 2u - 1u` known-bits mask at `node/node_descriptor.cpp:63`.
- **Before:** no test that format/serialize round-trip agrees on the identity name.
- **After:**
  ```cpp
  // X-06: for every NodeFamily f, every subtype s in [0, node_identity_count(f)):
  //   if is_constructible_identity({f, s}): check is_valid_properties(id, getNodeProperties(id));
  //   describe(id) != nullptr; format/serialize round-trip agrees on the identity name
  ```

## §21 — C-05: single dispatch table (P1, L)

- **File:** `src/core/node/node_identity.cpp`
- **Evidence:** `family_subtype_count` repeats the family-to-`Count` switch at `node_identity.cpp:14-29`; `family_is_valid` casts to `std::uint8_t` at `node_identity.cpp:36-39`; name/reserved switches below are unchanged, no `NodeIdentityInfo`/`kNodeIdentityInfo` table.
- **Before:**
  ```cpp
  std::size_t family_subtype_count(NodeFamily family) {
    switch (family) {
      case NodeFamily::Numeric: return static_cast<std::size_t>(NumericNodeType::Count);
      case NodeFamily::Atomic: return static_cast<std::size_t>(AtomicNodeType::Count);
      /* ... 10 families, repeated in name and reserved switches below ... */
    }
  }
  ```
- **After:**
  ```cpp
  struct NodeIdentityInfo { NodeFamily family; const char* name; bool reserved;
                            NodeProperty properties; };  // one row per subtype, generated once
  constexpr std::array<NodeIdentityInfo, kIdentityCount> kNodeIdentityInfo = { ... };
  // counts, names, validity, reserved-ness, and properties all derive from this table
  ```

## §22 — X-06: property conformance test (P2, S)

- **File:** `src/core/node/node_properties.cpp`
- **Evidence:** exhaustive `hasProperty` agreement for every flag still only spot-checked at `tests/core_node_descriptor_test.cpp:100-129`; `getNodeProperties`/`hasProperty` at `node_properties.cpp:150-183`.
- **Before:** no test pins `hasProperty(id, flag)` agreement with `getNodeProperties(id) & flag` for all flags.
- **After:** enumerate all `(family, subtype)` pairs as in §20 and assert `is_valid_properties(id, getNodeProperties(id))` and the `hasProperty` agreement for every flag in the enum.

## §23 — T-16: typed scalar payloads (P1, M)

- **File:** `src/core/nodes.cpp`
- **Evidence:** `HoldKind` stored as a `Rational` child at `nodes.cpp:27-36`; `hold_kind_of` masks malformed as `HoldKind::None` at `nodes.cpp:37-47`; `reject` factories at `nodes.cpp:143` and `nodes.cpp:186-188`.
- **Before:**
  ```cpp
  Expression hold(HoldKind kind, const std::vector<Expression>& arguments) {
    auto mode = new_node(identity_of(NumericNodeType::Rational));
    mode->numeric_value_ref() = NumericValue(static_cast<long long>(kind));  // enum as Rational
    ...
  }
  HoldKind hold_kind_of(const Expression& expression) {
    if (/* malformed */) return HoldKind::None;  // masks malformed
  }
  ```
- **After:**
  ```cpp
  std::optional<HoldKind> try_hold_kind(const Expression&) const;  // nullopt == not Hold / malformed
  Result<Expression> try_piecewise(...);  // odd pair count is a refusal, not a trap
  // ExtendedKind / RelationKind / bool accessors gain try_* forms alongside the defaulting ones
  ```

## §24 — E-02 + E-03: typed refusal, stored origin (P1, M)

- **File:** `src/core/numeric_core.cpp`
- **Evidence:** derived origin at `numeric_core.cpp:35-37` (`ArbitraryApproximation` never returned); string refusal at `numeric_core.cpp:164-170`; default-constructed `recognize_rational` result on every invalid path at `numeric_core.cpp:310-325`.
- **Before:**
  ```cpp
  NumericOrigin numeric_origin_of(const NumericValue& value) {
    return value.is_machine() ? NumericOrigin::MachineApproximation : NumericOrigin::Exact;
  }  // ArbitraryApproximation never returned
  NumericFacadeBoundary numeric_accepts(const Rational& exact) {
    boundary.accepted = ...; boundary.refusal = boundary.accepted ? nullptr : "inteiro_fora_de_long_long";
  }
  ```
- **After:**
  ```cpp
  // variant gains a third alternative carrying origin, or a stored origin field beside the variant
  NumericOrigin numeric_origin_of(const NumericValue&) const;  // stored, not derived from is_machine()
  struct NumericAcceptance { std::optional<Rational> value; NumericRefusal refusal; };
  ```

## §28 — T-08 + S-04: FnKind registry, fallible deserialization (P0, S + M)

- **File:** `src/core/serialization.cpp`
- **Evidence:** two duplicated `std::array<FnKind, 37>` tables at `serialization.cpp:24` and `serialization.cpp:38`; direct `Identifier(...)` construction at `serialization.cpp:272`; `push_operand` called unguarded at `serialization.cpp:500`.
- **Before:**
  ```cpp
  static constexpr std::array<FnKind, 29> all{ FnKind::None, FnKind::Sin, ... FnKind::Erfi };
  // ... and the identical array again in fn_kind_from_index
  ```
- **After:**
  ```cpp
  constexpr auto FN_KIND_REGISTRY = std::to_array<FnKind>({ ... });  // one registry
  static_assert(FN_KIND_REGISTRY.size() == kFnKindCount);
  std::size_t fn_kind_index(FnKind);  FnKind fn_kind_from_index(std::size_t);  // derived
  // parse_node: try_identifier(...) instead of Identifier(...); try_push_operand returning bool
  ```

## §30 — S-04 + E-02: typed trap kind (P1, M)

- **File:** `src/core/trap.cpp`
- **Evidence:** untyped `int kind` (0/1) at `trap.cpp:17-30`; `reject`/`reject_overflow` at `trap.cpp:34-41`.
- **Before:**
  ```cpp
  void reject(const char* context) { trap(context, 0); }
  void reject(std::string_view context) { trap(context.data(), 0); }
  void reject_overflow(const char* context) { trap(context, 1); }
  ```
- **After:**
  ```cpp
  enum class TrapKind { Invariant, Overflow, InvalidArgument };  // replaces int 0/1
  void reject(TrapKind, std::string_view);  // hook receives the kind, not a parsed string
  // untrusted-input paths use try_* factories (T-15/T-16) and never reach reject
  ```

## §31 — C-06: total presentation tables (P1, S)

- **File:** `src/core/format.cpp`
- **Evidence:** `format(const Assumptions&)` still deduplicates by splitting the rendered string on `" , "` at `format.cpp:874-903`; `dump` still recursive with no depth budget at `format.cpp:299`; `try_format_nonzero_inequality` still calls `factor()` at `format.cpp:13, 815`.
- **Before:**
  ```cpp
  // format(Assumptions): dedupe by splitting the rendered string on ", "
  ```
- **After:**
  ```cpp
  // format(Assumptions): dedupe on structured Assumption identity, not on rendered ", " tokens
  ```
