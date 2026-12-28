# Open proposals — `src/solver/` (module: solver)

HEAD `59689ed4`, 28 Dec 2026 (branch `v2`).

Implemented items were removed (typed `prove_zero`/`ZeroProof`, polynomial identity vs witness separation, and additive `classify_ode_equation_decision`, commit `f9c40e04`); only the 17 still-open proposal blocks below remain, each trimmed to `file:line` evidence, a condensed Before/After sketch, and priority/effort.

---

## §1 — `src/solver/algebraic.cpp` — T-12 residual (bare budgets; unenforced leading coefficient)

- **Evidence:** `kIsolationDepth = 80` at `algebraic.cpp:17`, used at `:83`; `kSeparationBudget = 512` at `algebraic.cpp:214`, loop at `:215` — both bare constants, no named policy distinguishing isolation from separation.
- **Evidence:** `to_expression` at `algebraic.cpp:117-124` assumes the leading coefficient is `1` by comment (`:120-121`) and checks only `polynomial_.size() < 2` at `:118`.

```cpp
// BEFORE — algebraic.cpp:17, :214, :117-124
constexpr int kIsolationDepth = 80;
constexpr int kSeparationBudget = 512;   // in algebraic_compare
std::optional<Expression> AlgebraicNumber::to_expression() const {
  if (polynomial_.size() < 2) return std::nullopt;
  // x^n − q com líder +1 ... aqui líder==1 sempre (comment, not enforced)
  const Rational radicand = canon_rat_neg(Rational(polynomial_[0]));
  ...
}
```

```cpp
// AFTER — T-12: caps are named fields of one budget; the leading invariant is checked
struct ResourceBudget { std::size_t isolation_depth; std::size_t separation_budget; };
// to_expression: reject unless polynomial_.back() == Integer{1} (x^n − q form), not by comment
```

- **Priority / effort:** P1 / S.

---

## §2 — `src/solver/cardano_detail.cpp` — C-04 (sort-before-`unique` / `DistinctSet`); secondary E-03

- **Evidence:** `std::unique` without a preceding sort at `cardano_detail.cpp:506` (`even_quartic_roots`), `:559` (`shift_roots`), `:580` (`ferrari_from_resolvent_root`); only `cubic_multiple_roots` sorts first at `:390-391`.
- **Evidence (secondary):** `even_quartic_roots` at `cardano_detail.cpp:491-510` returns `std::nullopt` for non-even input, unhandled complex `y` (`append_complex_y_roots`, `:466-488`), and sign-unknown `real_only` (`append_y_roots` returns `bool`, `:427`).

```cpp
// BEFORE — cardano_detail.cpp:506 (and :559, :580)
out.erase(std::unique(out.begin(), out.end()), out.end());
```

```cpp
// AFTER — DistinctSet (T-03) canonicalizes on insert; duplicates impossible
DistinctSet<Expression> out;
out.add(...);                            // +/- pairs from each y, any order
return out.values();                     // sorted by CanonicalKey, deterministic
```

```cpp
// AFTER (secondary, E-03) — even_quartic_roots returns AttemptResult<...>
// carrying a GateReport (T-06) distinguishing shape / sign-unknown / complex-y,
// instead of one std::nullopt for all three.
```

- **Priority / effort:** P0 / S (C-04); P1 / M (secondary E-03).

---

## §3 — `src/solver/cardano_detail.hpp` — T-07 (`DeflationAttempt` RAII owner)

- **Evidence:** `RationalTriedSet` is a self-map at `cardano_detail.hpp:33`; `probe_rational_root` still takes `const RationalTriedSet& tried` at `cardano_detail.hpp:50-52`.
- **Evidence:** `find_roots` scopes `tried` inside the loop at `solve.cpp:468-469`, but `certify_polynomial_structure` declares it outside the loop at `cardano_detail.cpp:719-721`.

```cpp
// BEFORE — cardano_detail.hpp:50-52 / callers manage `tried` lifetime by hand
RationalProbe probe_rational_root(const DensePoly& poly, const RationalTriedSet& tried,
                                  std::size_t trial_limit);
//   solve.cpp:468          RationalTriedSet tried;   // inside loop
//   cardano_detail.cpp:719 RationalTriedSet tried;   // outside loop
```

```cpp
// AFTER — attempt owns its tried set; destruction discards it
class DeflationAttempt {
 public:
  RationalProbe probe(const DensePoly& poly, std::size_t trial_limit);
  void note_tried(const Rational& root);
};  // no `tried` parameter anywhere; lifetime is lexical
```

- **Priority / effort:** P0 / S.

---

## §4 — `src/solver/numeric.cpp` — T-14 (`NumericProjection`); secondary E-04/E-05

- **Evidence:** complex witnesses dropped silently at `numeric.cpp:153-155` (`purely_real` + `continue`, no count); first-failure-only aggregation at `numeric.cpp:149` (`aggregate == FailureKind::None`).
- **Evidence:** `NoBracket` → `FailureKind::InvalidArgument` at `numeric.cpp:185-188`; `NotSampleable` → `FailureKind::NotSupported` at `numeric.cpp:179-184`; `interval_of` default at `numeric.cpp:44-53`; `definite_integral` default `absent` at `numeric.cpp:196-211`.

```cpp
// BEFORE — numeric.cpp:153-155 (witnesses vanish without a trace)
const bool purely_real = root.im.value.is_zero() && root.im.error.is_zero() &&
                         root.im.bound == BoundKind::Rigorous;
if (!purely_real) continue;
```

```cpp
// AFTER — projection is a value that counts what it dropped
struct NumericProjection {
  std::vector<BoundedValue> real_roots;
  std::size_t complex_witnesses_dropped = 0;
  std::vector<GateResult> gates;                  // T-06: per-equation, not first-failure-only
};
NumericProjection project_real_only(const RootsResult& swept);
// NoBracket -> BudgetExhausted (E-01), not InvalidArgument; defaults get NotSupported (E-05).
```

- **Priority / effort:** P1 / M.

---

## §5 — `src/solver/ode_classify.cpp` — S-06 (classification decision value, internal detectors)

- **Evidence:** detectors still take `OdeClassificationResult& out`: `decide_ode_class_direct` at `ode_classify.cpp:842`, `decide_ode_class_cauchy_euler` at `:1014`, `decide_ode_class` at `:1027`; `out.ok = true` set separately from `out.reason` at e.g. `:861`, `:883`, `:946`, `:1066`.
- **Evidence:** `classify_ode_equation` still branches on `if (!out.ok)` at `ode_classify.cpp:1805-1806`; `cond_nonzero` travels as a side field (`:890`).

```cpp
// BEFORE — ode_classify.cpp:1027-1070 (mutation + redundant flag)
void decide_ode_class(OdeClassificationResult& out, const OdeTermCollection& collection, ...) {
  ...
  out.ok = true;
  out.reason = OdeClassificationReason::ConstantCoefficients;
  out.spec.kind = OdeClass::ConstantCoefficients;
}
```

```cpp
// AFTER — detectors return the decision value; `ok` is derived, never stored
// (ClassificationDecision, include/symmath/solver/ode_exact.hpp:173-180)
ClassificationDecision decide_ode_class(const OdeTermCollection&, const Expression&);
bool ClassificationDecision::accepted() const { return spec.kind != OdeClass::Unspecified; }
// detectors return ClassificationDecision (cond_nonzero travels with it);
// classify_ode_equation chains them instead of mutating a shared result.
```

- **Priority / effort:** P1 / M.

---

## §6 — `src/solver/ode_common.cpp` — C-05 (single residual-zero oracle: caller migration)

- **Evidence:** `nth_derivative` iterates `differentiate` with no budget at `ode_common.cpp:19-24`; `collect_ids` is an out-param with a linear `std::find` dedup at `ode_common.cpp:92-97`.
- **Evidence:** callers still use their own `bool` zero proofs: `residual_is_zero` at `ode_exact.cpp:640-655` (multi-strategy: normalize, combined coefficients, `complex_expand`, oracle) and `proof_zero` at `ode_special.cpp:1064-1084` (fixed-point rounds under a domain); `residual_zero` wrapper at `ode_families.cpp:200`.

```cpp
// BEFORE — ode_exact.cpp:640, ode_special.cpp:1064, ode_families.cpp:200
bool residual_is_zero(const Expression& residual) { /* 5 strategies, bool */ }
bool proof_zero(const Expression& coefficient, const Assumptions& domain) { /* 3 rounds, bool */ }
bool residual_zero(const Expression& candidate) { return residual_zero_basic(candidate); }
```

```cpp
// AFTER — one oracle (ode_common.cpp:31, ode_common.hpp:88); local helpers delegate,
// keeping their extra strategies/rounds as additional ZeroProof gates
ZeroProof prove_zero(const Expression& candidate, const Assumptions& domain = {});
bool residual_is_zero(const Expression& residual) { return prove_zero(residual).proven(); }
bool proof_zero(const Expression& coefficient, const Assumptions& domain) {
  return prove_zero(coefficient, domain).proven();   // extra rounds -> domain gates
}
// nth_derivative: budget-bounded; collect_ids: returns a vector, no out-param.
```

- **Priority / effort:** P1 / M.

---

## §7 — `src/solver/ode_common.hpp` — C-05 header part (`collect_ids` / single freshness owner)

- **Evidence:** `collect_ids` declared with an `out` vector at `ode_common.hpp:104`; `fresh_constants` declared at `ode_common.hpp:112-113`.
- **Evidence:** duplicate generator `fresh_constant_pair` (out-param `Identifier&`) at `ode_families.cpp:225-238`, call sites `:321` and `:1333`.

```cpp
// BEFORE — ode_common.hpp:104; ode_families.cpp:225-238
void collect_ids(const Expression& expression, std::vector<Identifier>& out);
Expression fresh_constant_pair(const std::vector<Expression>& scope, unsigned long long index,
                               Identifier& identifier_out) { /* re-implements IdentifierGenerator loop */ }
```

```cpp
// AFTER — value-returning collector; ode_common::fresh_constants is the only generator
std::vector<Identifier> collect_ids(const Expression& expression);
auto [id, symbol] = fresh_constants(scope, 1).front();   // delete fresh_constant_pair
```

- **Priority / effort:** P1 / S (header) / M (migration).

---

## §8 — `src/solver/ode_exact.cpp` — T-11 + T-06 + S-02 (`OdeBasis`, publish as a value); secondary T-02/C-02

- **Evidence:** `publish_basis` mutates `SymbolicOdeResult&` and returns `bool` at `ode_exact.cpp:1879-1892`; `binomial_basis` returns parallel `basis`/`proofs` vectors, size checked at the end at `:1908-1950`.
- **Evidence:** `characteristic_basis` uses a linear `processed_roots` scan at `ode_exact.cpp:1514-1557`; `euler_characteristic_basis` duplicates pairing without occurrence dedup at `:2726-2770`; `cardano_residual_is_zero` sorts by `format()` at `:1769-1770`; `FailureKind::ResourceLimit` ×17 in this file.

```cpp
// BEFORE — ode_exact.cpp:1879-1892
bool publish_basis(const OdeSpec& spec, const Expression& family, const Expression& variable,
                   SymbolicOdeResult& result) {
  if (!constant_coeffs_residual_proven(spec, family, variable)) {
    result.family = Expression();
    return false;
  }
  result.family = family;
  result.residual_verified = true;   // independence: unproven, but no field says so
  return true;
}
```

```cpp
// AFTER — publish is a value; basis carries its own invariant
class OdeBasis {  // construction asserts size == order, distinctness
  OdeBasis(std::vector<ClosedFormRoot> roots, std::vector<RootProof> proofs);  // T-01
};
PublishResult<VerifiedFamily> publish_basis(const OdeSpec&, const OdeBasis&,
                                            const Expression& variable) {
  GateReport gates = GateReport{{.residual = verify(...), .basis_count = basis.size() == order,
                                 .independence = GateStatus::Unchecked}};
  if (!gates.all_proven()) return PublishResult::refused(gates);   // no partial write
  return PublishResult::published(VerifiedFamily{...}, gates);     // T-05
}
// Secondary: RootSet (T-02) for characteristic_basis; radical key extracted from
// cardano_residual_is_zero (C-02) instead of format() sorting.
```

- **Priority / effort:** P1 / L; T-02 P0, C-02 P1 (secondary).

---

## §9 — `src/solver/ode_families.cpp` — C-01 + C-05 (single-owner helpers); secondary E-01

- **Evidence:** `bool residual_zero` wrapper over `residual_zero_basic` at `ode_families.cpp:200`; `fresh_constant_pair` (out-param `Identifier&`) at `:225-238`, call sites `:321` and `:1333`.
- **Evidence (secondary):** `FailureKind::ResourceLimit` ×17 in this file (e.g. `:297`, `:315`, `:409`, `:514`, `:603`, `:617`) for "proof did not close", not budget.

```cpp
// BEFORE — ode_families.cpp:225-238, :200
Expression fresh_constant_pair(const std::vector<Expression>& scope, unsigned long long index,
                               Identifier& identifier_out) { /* second IdentifierGenerator loop */ }
bool residual_zero(const Expression& candidate) { return residual_zero_basic(candidate); }
```

```cpp
// AFTER — one owner for each helper
auto [id, symbol] = fresh_constants(scope, 1).front();   // ode_common, pair-returning
if (!prove_zero(candidate).proven()) { /* ZeroProof gates say which gate */ }  // C-05
// Secondary (E-01): proof-failure ResourceLimit sites -> NotProven.
```

- **Priority / effort:** P1 / S.

---

## §10 — `src/solver/ode_special.cpp` — T-08 (registry) + C-05 (proof oracle)

- **Evidence:** `SpecialRule` has no `kind` field at `ode_special.cpp:64-70`; three switches over the same table: `rule_index_of` `:84-`, `kind_at` `:180-`, `family_token` `:195-`.
- **Evidence:** `proof_zero` still `bool` at `ode_special.cpp:1064-1084` (`PROOF_ZERO_EXTRA_ROUNDS = 3` at `:1056`); `AuditState` mutable `ok`/`budget` at `:894-901`; `solve_airy_layer` still `std::pair<SymbolicOdeResult, bool>` at `:2176`.

```cpp
// BEFORE — ode_special.cpp:84-90, :180-195 (three switches, one table)
int rule_index_of(SpecialFunction kind) { switch (kind) { case SpecialFunction::BesselJ: return 0; ... } }
SpecialFunction kind_at(int index)      { switch (index) { case 0: return SpecialFunction::BesselJ; ... } }
std::string_view family_token(int index) { if (index < 0 || index > 3) return {}; return RULE_TABLE[index].token; }
```

```cpp
// AFTER — the table is the single source; lookups are derived
struct SpecialRule { SpecialFunction kind; /* existing fields */ };
constexpr std::array<SpecialRule, 4> SPECIAL_RULES = { ... };  // RULE_TABLE
SpecialFunction kind_at(std::size_t i) { return SPECIAL_RULES[i].kind; }
std::string_view family_token(std::size_t i) { return SPECIAL_RULES[i].token; }
// proof_zero delegates to the C-05 oracle with the audit's domain (extra rounds as gates).
```

- **Priority / effort:** P2 / S (registry).

---

## §12 — `src/solver/recurrence.cpp` — T-16 (`QuadraticField<Q(√D)>`)

- **Evidence:** `QuadElem {u, v}` is a free pair at `recurrence.cpp:369-372`; `quad_add`/`quad_sub` at `:373-374` and `quad_mul`/`quad_div` at `:375-389` thread `const Rational& d` through every call.
- **Evidence:** `solve_quadratic_irrational` at `recurrence.cpp:396-`; `kVerifyTerms = 12` at `:53`, `kMaxPeriodSearch = 64` at `:58`, unbounded iterative `rational_pow` at `:80-83`.

```cpp
// BEFORE — recurrence.cpp:369-389 (discriminant threaded through every op)
struct QuadElem { Rational u; Rational v; };
QuadElem quad_mul(QuadElem a, QuadElem b, const Rational& d) { ... }
std::optional<QuadElem> quad_div(QuadElem a, QuadElem b, const Rational& d) { ... }
```

```cpp
// AFTER — the field owns D; elements cannot be mixed across fields
class QuadraticField {
  Rational d_;                                   // invariant: d > 0, not a rational square
 public:
  static std::optional<QuadraticField> with_discriminant(Rational d);
  struct Element { Rational u, v; };             // u + v·√d
  Element add(Element, Element) const;  Element mul(Element, Element) const;
  std::optional<Element> div(Element, Element) const;   // nullopt iff norm == 0
  Expression to_expression(Element) const;
};
```

- **Priority / effort:** P1 / M.

---

## §13 — `src/solver/root_isolation.cpp` — T-12 + E-03 (`ResourceBudget` / `AttemptResult` for the isolator)

- **Evidence:** `class Isolator` with mutable `chain_ready`/`budget_exhausted` at `root_isolation.cpp:94-`, `:200`, `:273`; `ensure_chain` sets `budget_exhausted` as a side effect at `:265-266`; `count_checked` returns `nullopt` for budget and invalid chain alike at `:227-232`.
- **Evidence:** `FailureKind::ResourceLimit` ×6 at `root_isolation.cpp:116`, `:137`, `:146`, `:149`, `:300`, `:330`.

```cpp
// BEFORE — root_isolation.cpp:94-110, :265-266, :273 (flag state; one kind for all causes)
class Isolator {
 private:
  bool chain_ready = false;
  bool budget_exhausted = false;   // set inside ensure_chain()
};
RootIsolationResult refused(RootIsolationRefusal reason, FailureKind kind, std::size_t evals);
```

```cpp
// AFTER — budget is a value; each attempt returns its own result
struct SturmBudget { std::size_t max_depth; std::size_t max_evaluations; int max_coefficient_bits; };
struct SturmAttempt { SturmBudget budget; std::size_t evals = 0; bool over_budget() const; };
AttemptResult<IsolatedRealRoot> isolate_node(const SturmNode&, SturmAttempt&);  // E-03
// run() aggregates AttemptResults; FailureKind is BudgetExhausted (E-01) with a GateResult per cap
```

- **Priority / effort:** P1 / M.

---

## §14 — `src/solver/solve.cpp` — S-03 + T-02 (strategy chain with a dispatch record)

- **Evidence:** `stuck_dispatch` nested policy/domain branches at `solve.cpp:369-430`; `ordered_merge` dual dedup by `std::find`/`compare_root_of_families` at `:201-235`; `solve_single_unknown` chain of `std::optional<SolutionSet>` with silent fallthrough at `:2248-`.
- **Evidence:** `verified_partial_roots` closed-world candidate list at `solve.cpp:2206-2237`; `RootFinding::partial` the only completeness signal at `solve_detail.hpp:31-37`.

```cpp
// BEFORE — solve.cpp:369-430 (nested policy branches, no record of what ran)
RootFinding stuck_dispatch(const DensePoly& original, const DensePoly& residual, ...,
                           SolveDomain domain, ClosedFormPolicy policy, std::size_t trial_limit) {
  if (policy == ClosedFormPolicy::Auto && domain != SolveDomain::Real) {
    RootFinding closed = (residual.size() == 4) ? cubic_stuck_set(...)
                        : (residual.size() == 5) ? quartic_stuck_set(...) : root_failed(...);
    if (closed.failure == FailureKind::None && !closed.partial) { ... }
    // fall through to root_of enumeration
  }
  ...
}
```

```cpp
// AFTER — ordered strategy chain returning a RootSet and a record
struct DispatchRecord { std::vector<GateResult> attempts; };   // T-06
struct RootFinding2 { RootSet roots; DispatchRecord record; };  // T-02
RootFinding2 find_roots(...) {
  for (const auto& strategy : strategies_for(policy, domain)) {
    if (auto found = strategy(residual)) return found;         // first proven wins
  }
  return RootFinding2::refused(record);
}
```

- **Priority / effort:** P1 / L.

---

## §15 — `src/solver/solve_detail.cpp` — T-04 + T-12 (invariant `Polynomial` wrapper, typed caps)

- **Evidence:** bare caps scattered: `k_max_power_exponent = 64` at `solve_detail.cpp:203`, `degree > 1024` at `:796`, `kDegreeSaturation = 100000` at `:816`, `kMaxRationalDenominators = 64` at `:884`; `CanonBudget budget{4096}` at `:610`, `:726`, `:872`, `:921`.
- **Evidence:** three quadratic readers — `read_x_term` `:160`, `read_poly_monomials` `:205`/`:273`, `cased_quadratic_roots` `:709`; `collect_denominator_pow_bases` global linear dedup by `std::find` at `:884-910`.

```cpp
// BEFORE — solve_detail.cpp:796 (degree check is a convention, budget is a literal)
if (degree < 0 || degree > 1024) return std::nullopt;
coeffs.resize(static_cast<std::size_t>(degree) + 1, Rational{});
```

```cpp
// AFTER — invariant wrapper; caps come from one ResourceBudget
class Polynomial {                            // T-04: non-empty => leading != 0
  static Polynomial from(std::vector<Rational>);
  degree() const;  leading() const;  Polynomial monic() const;
  std::optional<Polynomial> deflate(Rational root) const;
};
std::optional<Polynomial> univariate_coeffs(..., const ResourceBudget& budget);  // T-12
// dense_univariate_from becomes Polynomial::from(dense) with budget.max_degree checked once
```

- **Priority / effort:** P1 / M.

---

## §16 — `src/solver/solve_detail.hpp` — T-01 + T-02 + T-04 (typed root finding)

- **Evidence:** `DensePoly` alias with no invariants at `solve_detail.hpp:28`; `RootFinding { roots; failure; bool partial; }` at `:31-37`; `RationalEquationForm` at `:130-134` (`std::optional<DensePoly>` + empty==zero + `zero_denominator`).

```cpp
// BEFORE — solve_detail.hpp:28-37
using DensePoly = densepoly::Dense;              // no degree / leading / monic invariant
struct RootFinding {
  std::vector<Expression> roots;                 // how was each made? unknown
  FailureKind failure = FailureKind::None;
  bool partial = false;                          // completeness is a bool
};
```

```cpp
// AFTER — roots carry their form; multiplicity is a field; partial is a report
using ClosedFormRoot = std::variant<RationalRoot, RadicalRoot, RootOfRoot, ComplexPairRoot, TrigScaledRoot>;  // T-01
struct RootSet {
  std::map<CanonicalKey, RootOccurrence> by_key;   // distinct key -> {root, multiplicity, proof}
  std::vector<Expression> expand() const;          // occurrences, for legacy callers
};
struct RootFinding { RootSet roots; FailureKind failure = FailureKind::None; GateReport gates; };  // T-06
```

- **Priority / effort:** P0 / L.

---

## §17 — `src/solver/trig_solve.cpp` — T-15 (`TrigCompleteness` proof carrier)

- **Evidence:** `gated_rational_family` sets status from the spelling of `value` at `trig_solve.cpp:205-214` (`Rational ? Complete : BranchLimited`); `split_trig_difference` takes `rest`/`argument`/`coefficient` by reference and returns `bool` at `:109-115`; `family_parameter` tries only `{"k", "n"}` at `:181-190`.

```cpp
// BEFORE — trig_solve.cpp:205-214 (status from the spelling of `value`)
SolutionSet gated_rational_family(..., const Expression& value, ...) {
  ...
  result.status = value.type() == identity_of(NumericNodeType::Rational)
                      ? SolveStatus::Complete : SolveStatus::BranchLimited;
}
```

```cpp
// AFTER — completeness is a proof value, not a type test
struct TrigCompleteness {
  enum Kind { RangeProven, ZeroTheorem, HarmonicTheorem, BranchOnly } kind;
  GateReport gates;                              // T-06: range / periodicity / domain gates
  bool complete() const { return kind != BranchOnly && gates.all_proven(); }
};
SolutionSet publish_family(..., TrigCompleteness completeness) {
  result.status = completeness.complete() ? SolveStatus::Complete : SolveStatus::BranchLimited;
}
```

- **Priority / effort:** P1 / M.

---

## §18 — `src/solver/trig_solve.hpp` — E-02 (typed refusal at the trig boundary)

- **Evidence:** `trig_family_solution` still `std::optional<SolutionSet>` with default `SolveDomain::Complex` at `trig_solve.hpp:21-23`; sole caller passes `options.domain` explicitly at `solve.cpp:2184`.

```cpp
// BEFORE — trig_solve.hpp:21-23
std::optional<SolutionSet> trig_family_solution(const Expression& difference,
                                               const Expression& unknown,
                                               SolveDomain domain = SolveDomain::Complex);
```

```cpp
// AFTER — refusal kind travels with the result
struct TrigFamilyResult {
  std::optional<SolutionSet> family;             // present iff a fold applies
  FailureKind failure = FailureKind::None;       // BudgetExhausted (E-01) vs NotSupported
  TrigCompleteness completeness;                 // T-15, when a family is present
};
TrigFamilyResult trig_family_solution(const Expression& difference,
                                      const Expression& unknown, SolveDomain domain);
```

- **Priority / effort:** P2 / S.
