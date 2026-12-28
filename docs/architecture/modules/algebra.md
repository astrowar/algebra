# Open proposals — `src/algebra/` (module: algebra)

HEAD `59689ed4`, 28 Dec 2026 (branch `v2`).

Implemented items were removed (typed `FactorOutcome`/`FactorRefusal` and the `FactorListReport::failure` default fix, commit `f9c40e04`); only the 18 still-open proposal blocks below remain, each trimmed to `file:line` evidence, a Before/After sketch, and priority/effort.

---

## §1 — `src/algebra/arith_fold.cpp` — C-07 + S-09

- **Evidence:** `normalize_container` `arith_fold.cpp:1089` and `fold_exact` `:1211` (switch `:1216`) are still exhaustive family/subtype switches; no `AlgebraHead` table.
- **Evidence:** `LikeFold` still carries `CanonBudget budget{512}` `arith_fold.cpp:133`; `merge_exponent` still uses `CanonBudget{512}` `:281`; `assemble_fold` still dedups by linear scan over `emitted` `:220-236`; no `BudgetLedger`.
- **Evidence:** zero handling is still per-function, e.g. `fold_product` `:589`.

```cpp
// BEFORE — arith_fold.cpp:1211 (fold_exact, switch :1216, abbreviated)
switch (expr.type().family) {
  case NodeFamily::Algebraic:
    switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
      case AlgebraicNodeType::Add: { /* flatten -> fold_sum */ }
      case AlgebraicNodeType::Mul: { /* flatten -> fold_product */ }
      case AlgebraicNodeType::Pow: return fold_pow(expr);
      case AlgebraicNodeType::RootOf:
      case AlgebraicNodeType::Count: break;
    }
    break;
  // ... Numeric, Atomic, Functional, Evaluation, Structural, Calculus,
  //     LinearAlgebra, Logic, Quantum: all `break` except Fn -> fold_fn
}
return expr;
```

```cpp
// AFTER — C-07: dispatch is data, not nested switches
using AlgebraHandler = Expression (*)(const Expression&);
constexpr auto FOLD_HANDLERS = std::to_array<std::pair<NodeIdentity, AlgebraHandler>>({
  {identity_of(AlgebraicNodeType::Add),  &fold_exact_add},
  {identity_of(AlgebraicNodeType::Mul),  &fold_exact_mul},
  {identity_of(AlgebraicNodeType::Pow),  &fold_pow},
  {identity_of(FunctionalNodeType::Fn),  &fold_fn},
});
Expression fold_exact(const Expression& expr) {
  if (auto h = lookup(FOLD_HANDLERS, expr.type())) return (*h)(expr);
  return expr;  // everything else: structural, by construction
}
// S-09: the 512 becomes a named, scoped budget whose exhaustion is a value
struct BudgetLedger { std::size_t limit; std::size_t used = 0;
  bool spend(std::size_t n); FailureKind exhaustion_kind() const; };
LikeFold::budget -> BudgetLedger{LikeFoldBudget};
```

- **Priority / effort:** P1 / M (dispatch) + P2 / S (budget naming).

---

## §2 — `src/algebra/arith_fold.hpp` — T-18 `PowerMergePolicy`

- **Evidence:** `merge_power_factors` still takes three booleans `arith_fold.hpp:144-147`; call sites pass them positionally — `arith_fold.cpp:1054` (`false,false,true`) and `expand.cpp:616-622` (`true,true,false`).
- **Evidence:** header-template scan unchanged `arith_fold.hpp:161-197`; no `PowerMergePolicy` type exists.

```cpp
// BEFORE — arith_fold.hpp:144-147
template <typename SumExponents>
std::optional<std::vector<Expression>> merge_power_factors(
    const std::vector<Expression>& factors,
    SumExponents&& sum_exponents,
    bool preserve_mul_base, bool absorb_unitary_fractions, bool fold_result);
```

```cpp
// AFTER — the policy is a named value; the template takes it, not three flags
struct PowerMergePolicy {
  enum class MulBase { Fuse, Preserve };          // was preserve_mul_base
  enum class UnitaryFractions { Absorb, Keep };   // was absorb_unitary_fractions
  enum class Result { FoldEach, Leave };          // was fold_result
  MulBase mul_base = MulBase::Fuse;
  UnitaryFractions unitary = UnitaryFractions::Keep;
  Result result = Result::FoldEach;
  static PowerMergePolicy fold_product();         // Fuse / Keep / FoldEach
  static PowerMergePolicy expand_postpass();      // Preserve / Absorb / Leave
};
template <typename SumExponents>
std::optional<std::vector<Expression>> merge_power_factors(
    const std::vector<Expression>& factors, SumExponents&& sum_exponents,
    PowerMergePolicy policy);
```

- **Priority / effort:** P1 / M.

---

## §3 — `src/algebra/complex.cpp` — S-09 + E-02 (C-07 dispatch increment)

- **Evidence:** caps are bare literals: `depth >= 8` `complex.cpp:101,118,137`; `|k| <= 4096` `:243`; `WalkCtx` `budget = 2048` / `depth >= 128` `:36,670`.
- **Evidence:** `reduce_node` still an exhaustive switch `complex.cpp:519`; `complex_conjugate_report`/`complex_abs_report` still return `NotSupported, nullptr` `:789,826`.
- **Evidence:** no `ComplexOutcome`/`BudgetLedger`.

```cpp
// BEFORE — complex.cpp:789
FrontierReport complex_conjugate_report(const Expression& value) {
  if (value.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  const auto result = complex_conjugate(value);
  if (!result) return FrontierReport{value, FailureKind::NotSupported, nullptr};  // why?
  return FrontierReport{*result, FailureKind::None, nullptr};
}
```

```cpp
// AFTER — the refusal carries its kind; the walk budget is a ledger value
enum class ComplexRefusal { NullInput, NotALiteral, BudgetExhausted, DepthExhausted };
struct ComplexOutcome { std::optional<Expression> value; ComplexRefusal refusal = ComplexRefusal::NullInput; };
// complex_conjugate() -> ComplexOutcome; *_report maps refusal -> FailureKind
// (NotALiteral -> NotSupported + "not_a_literal"; Budget/Depth -> E-01 BudgetExhausted)
WalkCtx -> BudgetLedger{ComplexWalkBudget /*2048*/, ComplexDepthBudget /*128*/};
```

- **Priority / effort:** P1 / M (outcome) + P2 / S (dispatch table via C-07).

---

## §4 — `src/algebra/expand.cpp` — S-03 + C-07 (`ExpansionReport`)

- **Evidence:** `expand_report` still returns `FrontierReport{expand(...), FailureKind::None, nullptr}` for every non-null input `expand.cpp:811-816`; no strategy/`complete` record.
- **Evidence:** binomial cap still `count > 64` `expand.cpp:38,202`; four exhaustive switches remain `:296,432,558,1176`; no `ExpansionReport`/`ExpansionStrategy`.

```cpp
// BEFORE — expand.cpp:811-816
FrontierReport expand_report(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  return FrontierReport{expand(expression, assumptions), FailureKind::None, nullptr};
  // canon cut? structural fallback? binomial cap? all "None"
}
```

```cpp
// AFTER — expansion records which strategy ran and whether it completed
struct ExpansionReport { Expression value; ExpansionStrategy strategy;
                         bool complete = true;  // false => canon cut, fallback only
                         FailureKind failure = FailureKind::None; };
enum class ExpansionStrategy { Canon, StructuralFallback, Binomial };
FrontierReport expand_report(...) -> reports complete=false with
  FailureKind::BudgetExhausted (E-01) when the canon cut, else None.
```

- **Priority / effort:** P1 / M.

---

## §5 — `src/algebra/expand_factor_detail.cpp` — T-20 `Factorization` + S-09

- **Evidence:** `FactorResult` still has no completeness field `expand_factor_detail.hpp:87-90`; legacy `factorize` still returns `std::optional<FactorResult>` and takes `const char** abort_reason` `expand_factor_detail.hpp:153-154`.
- **Evidence:** internal threading still present: `fail_scan(bool* truncated, const char** abort, …)` `expand_factor_detail.cpp:332`; `recurse_factor` `:639-641` (same `bool*`/`const char**` shape at `:589-590`).
- **Evidence:** three budget accounts remain: `CanonBudget` (`kDefaultBudget = 65536`, `expand_factor_detail.hpp:28`), `ScanWorkAccount` `expand_factor_detail.cpp:68`, `kDivisorEnumerationUnits` `:49`; no `Factorization`/`BudgetLedger`.

```cpp
// BEFORE — expand_factor_detail.hpp:153-154 / expand_factor_detail.cpp:332,639-641
std::optional<FactorResult> factorize(const CanonPoly& poly, CanonBudget& budget,
                                      const char** abort_reason = nullptr);
// callers recover the reason via bool* truncated + const char* abort
```

```cpp
// AFTER — the outcome is a value; completeness is a field, not a side channel
struct Factorization {
  Rational content; std::vector<FactorPiece> pieces;   // primitive, distinct, multiplicity >= 1
  bool complete = false;                               // true iff no budget cut anywhere
  FactorRefusal refusal = FactorRefusal::None;         // BudgetExhausted | DomainLimit | NotApplicable
};
Factorization factorize(const CanonPoly& poly, BudgetLedger& budget);  // no out-params
// FactorResult kept as a projection: Factorization::to_factor_result() for existing callers
```

- **Priority / effort:** P1 / M.

---

## §6 — `src/algebra/expand_factor_detail.hpp` — T-20 (header half of §5)

- **Evidence:** `FactorResult` still has no completeness field `expand_factor_detail.hpp:87-90`; `factorize` still takes `const char** abort_reason` `:153-154`.
- **Evidence:** `reciprocal` still carries the caller-guaranteed `r != 0` precondition `expand_factor_detail.hpp:71` (defined `expand_factor_detail.cpp:701`); `kDefaultBudget = 65536` `:28` still a bare literal.
- **Evidence:** no `Factorization` / `try_reciprocal`.

```cpp
// BEFORE — expand_factor_detail.hpp:87-90, 153-154
struct FactorResult { Rational content = Rational{1}; std::vector<FactorPiece> pieces; };
std::optional<FactorResult> factorize(const CanonPoly& poly, CanonBudget& budget,
                                      const char** abort_reason = nullptr);
```

```cpp
// AFTER — header carries the invariant, not the out-param
struct Factorization {  // see §5
  Rational content; std::vector<FactorPiece> pieces;
  bool complete; FactorRefusal refusal;
  // invariant: pieces are pairwise-distinct CanonPolys, each primitive,
  // content * prod(pieces^exp) == input (when complete)
};
Factorization factorize(const CanonPoly& poly, BudgetLedger& budget);
std::optional<Rational> try_reciprocal(const Rational& r);  // nullopt on zero
```

- **Priority / effort:** P1 / S.

---

## §7 — `src/algebra/factor.cpp` — T-20 `Factorization` + C-08 (remaining)

- **Evidence:** `FactorResult` (no completeness field) is still the value carried by `assemble_pieces` `factor.cpp:46` and defined at `expand_factor_detail.hpp:87-90`; legacy `factorize` still takes `const char** abort_reason` `expand_factor_detail.hpp:153-154`.
- **Evidence:** monomial-content extraction is still re-implemented here: `min_exponent_of` `factor.cpp:135`, `strip_var_power` `:155`.
- **Evidence:** no `Factorization` type exists.

```cpp
// BEFORE — factor.cpp:46, expand_factor_detail.hpp:87-90, 153-154; factor.cpp:135,155
struct FactorResult { Rational content = Rational{1}; std::vector<FactorPiece> pieces; };
std::optional<FactorResult> factorize(const CanonPoly& poly, CanonBudget& budget,
                                      const char** abort_reason = nullptr);
long long min_exponent_of(const CanonPoly& poly, AtomId atom);
CanonPoly strip_var_power(const CanonPoly& poly, AtomId atom, long long power, const Rational& content);
```

```cpp
// AFTER — the Factorization value from §5/§6, plus one monomial-content owner
struct Factorization {  // see §5
  Rational content; std::vector<FactorPiece> pieces;
  bool complete; FactorRefusal refusal;
  // invariant: pieces are pairwise-distinct CanonPolys, each primitive,
  // content * prod(pieces^exp) == input (when complete)
};
Factorization factorize(const CanonPoly& poly, BudgetLedger& budget);
// min_exponent_of / strip_var_power -> single monomial-content owner (C-08)
```

- **Priority / effort:** P1 / M.

---

## §8 — `src/algebra/groebner.cpp` — T-21 + T-22 + S-10 (E-01 status map)

- **Evidence:** `Coeff` still a tagged union keyed on `bool gf` `groebner.cpp:23-35`; `Poly` still a bare `std::vector<Term>` with the order invariant by comment `:185`.
- **Evidence:** `Ctx` still mutable first-error/timeout state `:187-207`; `is_groebner` still a bare `bool` `:1183`; `extract_level` still `bool` + `const char**` `:1694`; `eliminate` still re-parses the rendered basis `:1294-1296`.
- **Evidence:** `groebner_solve_system` status switch still falls `Ok`/`Unsupported`/`Cancelled`/`InternalError` through to `failure` unchanged (`Overflow` → `ResourceLimit`) `groebner.cpp:1795-1825`.
- **Evidence:** no `FieldElement`/`OrderedPoly`/`GroebnerComputation`.

```cpp
// BEFORE — groebner.cpp:23-35, 185
struct Coeff { bool gf = false; long long prime = 0; long long mod = 0; Rational rat{}; };
using Poly = std::vector<Term>;  // invariant: sorted decreasing by ctx.order — by comment only
```

```cpp
// AFTER — the field and the order are parameters of the value
template <class Field> struct FieldElement;   // QQ: Rational; GF(p): residue in [0,p), prime in Field
using QQElem = FieldElement<QqField>;  using GfElem = FieldElement<GfField>;  // T-21
template <class Elem, MonomialOrder Order> class OrderedPoly {
  // construction asserts descending order; front() is the leading term by construction (T-22)
  // coeff operations are FieldElement methods, not free functions keyed on bool gf.
};
// Ctx -> GroebnerComputation: RAII owner of start/timeout/limits/stats/first-error (S-10);
// eliminate() filters the internal OrderedPoly basis, never re-parses the rendering.
```

- **Priority / effort:** P1 / L.

---

## §9 — `src/algebra/parity.cpp` — P-05 `ParityProof`

- **Evidence:** `report.verified = true` still set after each `equivalent(...)` with no closing-identity record `parity.cpp:117,122`; `parity_assumption` still trusts the bool `:138`.
- **Evidence:** `decompose_fraction` failures still collapse to the single reason `"parity_form_outside_rational_domain"` `:102-111`.
- **Evidence:** no `ParityProof`/`GateReport`.

```cpp
// BEFORE — parity.cpp:117,122
if (equivalent(cross_b_a, cross_a_b)) {
  report.kind = Parity::Even;
  report.verified = true;
  return report;
}
if (equivalent(cross_b_a, make_mul({number(-1), n_a, d_b}))) {
  report.kind = Parity::Odd;
  report.verified = true;
  return report;
}
```

```cpp
// AFTER — proof is a derived GateReport naming the closing identity
struct ParityProof { GateId gate;                 // CrossProductEven | CrossProductOdd
                     FailureKind kind = FailureKind::None; };
struct ParityReport { Parity kind; std::optional<ParityProof> proof; /* verified derived: proof.has_value() */
                      FailureKind failure; const char* reason; };
// parity_assumption requires proof.has_value() AND proof->gate matches kind.
```

- **Priority / effort:** P1 / S.

---

## §10 — `src/algebra/polynomial.cpp` — T-19 + T-04 (C-08 for atom sets)

- **Evidence:** `KFrac` still an unreduced `CanonPoly` fraction with `den` "never zero" by comment `polynomial.cpp:179-182`; `PVoly` still `std::vector<KFrac>` `:273`; `RationalSlice` still a third dense-rational representation `:953`.
- **Evidence:** `budget.limit + 1` guard remains, e.g. `kWorkBudget + 1` at `polynomial.cpp:1119`.
- **Evidence:** no `RationalFunction`/`UnivariatePolynomial`.

```cpp
// BEFORE — polynomial.cpp:179, 273, 953
struct KFrac { CanonPoly num; CanonPoly den;   // never zero — by comment
};
using PVoly = std::vector<KFrac>;   // position == exponent of the main variable
// vs simplify_detail.hpp:93-96: struct RatFn { CanonPoly num; CanonPoly den; };
// vs polynomial.cpp:953: struct RationalSlice { std::vector<Rational> coeffs; AtomMap atoms; };
```

```cpp
// AFTER — one rational-function value, one dense-polynomial value
template <class Coeff> class UnivariatePolynomial {  // T-04 generalised: Coeff = Rational or CanonPoly-fraction
  // invariant: trimmed, degree() == last nonzero index, monic() is a view
};
using RationalFunction = RationalFunction<CanonPoly>;  // T-19: den != 0, reduced on demand
// KFrac -> RationalFunction<CanonPoly>; PVoly -> UnivariatePolynomial<RationalFunction<CanonPoly>>
// RationalSlice -> UnivariatePolynomial<Rational>. Atom sets via C-08 DistinctAtomSet.
```

- **Priority / effort:** P1 / M.

---

## §11 — `src/algebra/rational.cpp` — T-19 + X-07 (E-01/E-02 report mapping)

- **Evidence:** `frontier_of` still maps every `Tagged.reason` to `InvalidArgument` `rational.cpp:523-525`; `Tagged` still carries only `const char* reason` `simplify_detail.hpp:208`.
- **Evidence:** `rational_equivalent` still returns `std::optional<GuardedExpression>`, publishing `lhs` `rational.cpp:627-634`.
- **Evidence:** no typed `RationalRefusal`.

```cpp
// BEFORE — rational.cpp:523-525
FrontierReport frontier_of(const Tagged& tagged) {
  if (!tagged.reason) return FrontierReport{tagged.expr, FailureKind::None, nullptr};
  return FrontierReport{tagged.expr, FailureKind::InvalidArgument, tagged.reason};  // every reason
}
```

```cpp
// AFTER — Tagged carries a typed refusal; RatFn becomes RationalFunction (T-19, §10)
struct Tagged { Expression expr; RationalRefusal refusal = RationalRefusal::None; };
enum class RationalRefusal { None, NotRationalizable, NoUniqueSymbol, PoleShapeUnsupported,
                             PolyDivisionFailed, RebuildFailed, BudgetExhausted };
FailureKind failure_kind_of(RationalRefusal r);  // BudgetExhausted -> E-01 BudgetExhausted; others -> typed
// RationalFunction (T-19) gains den != 0 invariant; apart() records which
// DenominatorShape path (structural vs factorize) produced the shape in its result.
```

- **Priority / effort:** P1 / M.

---

## §12 — `src/algebra/rational_reduce.cpp` — E-01 + S-09 (C-07 for the switches)

- **Evidence:** caps still `kMaxExponent = 64`, `kMaxLeaves = 64`, `kMaxBases = 8` `rational_reduce.cpp:16-18` and still reported as `InvalidArgument` / `"outside_polynomial_domain"` (e.g. `:283,290,318,334,357`).
- **Evidence:** the `canon_rat_functions_equal` certificate still maps failure to `InvalidArgument` / `"rebuild_failed"` `rational_reduce.cpp:410-414`.
- **Evidence:** two exhaustive switches remain `rational_reduce.cpp:36,142`.

```cpp
// BEFORE — rational_reduce.cpp:313-318, 410-414
if (too_big || leaves.empty()) {
  report.failure = FailureKind::InvalidArgument;
  report.reason = "outside_polynomial_domain";   // a cap is not the domain
  return report;
}
if (!canon_rat_functions_equal(reduced, expression, Assumptions{}, certificate)) {
  report.failure = FailureKind::InvalidArgument;
  report.reason = "rebuild_failed";
  return report;
}
```

```cpp
// AFTER — caps are BudgetExhausted; the certificate is a gate
struct RationalReduceOutcome { std::optional<Expression> value; GateReport gates; };
GateId::Certificate;   // canon_rat_functions_equal result recorded, not inferred from failure
// kMax* become fields of ResourceBudget (T-12) passed in; exceeding them -> BudgetExhausted.
```

- **Priority / effort:** P1 / M.

---

## §13 — `src/algebra/simplify.cpp` — S-03 + T-05 (C-03/T-09 zero-policy increment)

- **Evidence:** `CandidateSearch.truncated` is still a bool `simplify.cpp:551-568`; `choose_searched` still returns `Expression()` on truncation `:791-792`; `simplify_report` still re-runs `build_candidates` after `simplify_recursive` `:1243-1244`.
- **Evidence:** no `SimplifyOutcome`/`CandidateTrace`.

```cpp
// BEFORE — simplify.cpp:791-792, 1243-1244
Expression choose_searched(const CandidateSearch& search, const ComplexityFunction& cost) {
  if (search.truncated || search.forms.empty()) return Expression();
  return choose_best(search.origin, cost, search.forms);
}
FrontierReport simplify_report(...) {
  const Expression simplified = simplify_recursive(...);
  if (!simplified.is_null()) return FrontierReport{simplified, FailureKind::None, nullptr};
  const CandidateSearch search = build_candidates(...);   // second full search
  if (search.truncated) return FrontierReport{expression, FailureKind::ResourceLimit, "candidate_search_truncated"};
  ...
}
```

```cpp
// AFTER — one search, one outcome value
struct SimplifyOutcome { std::optional<Expression> value; CandidateTrace trace;
                         bool complete = true; /* !complete => BudgetExhausted (E-01) */ };
SimplifyOutcome simplify_search(const Expression& e, const Assumptions& a, const SimplifyOptions& o);
// simplify() -> value_or(input); simplify_report() -> one call; candidate_forms() -> trace.forms.
// CandidateTrace records: which transforms ran, which candidate won, which gates (guards_covered,
//   zero-power screen) blocked cancellation — S-03 strategy record.
```

- **Priority / effort:** P1 / L.

---

## §14 — `src/algebra/simplify_detail.cpp` — T-19 + C-08 (E-02 for `Tagged`)

- **Evidence:** `rf_from_expr` still an exhaustive switch `simplify_detail.cpp:292`; `collect_atoms` still returns `std::nullopt` for an atom-free input `:176-181`; `rf_reduce` still returns `reduced` silently when a stage is out of domain `:513-545`.
- **Evidence:** `Tagged` still stringly-typed `simplify_detail.hpp:208`; no `RationalFunction` type.

```cpp
// BEFORE — simplify_detail.cpp:176-181, 260-281
std::vector<AtomId> atom_keys_of(const CanonPoly& poly) { /* sort + unique, 4th copy */ }
std::optional<AtomMap> collect_atoms(const Expression& expr, CanonBudget& budget) {
  AtomMap atoms; walk_atoms(expr, atoms, budget);
  if (atoms.empty()) return std::nullopt;   // atom-free is not failure
  return atoms;
}
```

```cpp
// AFTER — one atom-set type, one empty-means-empty contract
DistinctAtomSet atoms_of(const CanonPoly& poly);   // C-08: sorted, unique, built once
AtomMap collect_atoms(const Expression& expr, BudgetLedger& b);  // empty map is a valid result
struct RationalFunction { CanonPoly num, den; /* den != 0 invariant, T-19 */
  bool reduced() const;  // rf_reduce records which stages ran in a ReductionReport
};
```

- **Priority / effort:** P1 / M.

---

## §15 — `src/algebra/simplify_detail.hpp` — T-19 (header half of §14)

- **Evidence:** `RatFn` still a bare `num`/`den` struct `simplify_detail.hpp:93-96`; `degree_in`/`poly_degree_in` still return `-1` for absent `:56,78`; `Tagged` still `const char* reason` `:208`.
- **Evidence:** no `RationalFunction` class or `RationalRefusal`.

```cpp
// BEFORE — simplify_detail.hpp:93-96, 56, 208
struct RatFn { CanonPoly num; CanonPoly den; };
long long degree_in(const MonoKey& mono, AtomId atom);   // -1 when absent
struct Tagged { Expression expr; const char* reason = nullptr; };
```

```cpp
// AFTER — invariants and optionals, same names where possible
class RationalFunction { /* num/den, den != 0, T-19 */ };
std::optional<long long> degree_in(const MonoKey& mono, AtomId atom);  // absent is a value
struct Tagged { Expression expr; RationalRefusal refusal = RationalRefusal::None; };
```

- **Priority / effort:** P1 / S.

---

## §16 — `src/algebra/structural.cpp` — T-09 + E-03 (C-07 for the switch)

- **Evidence:** `n_evaluate` still returns `Expression()` for every failure mode `structural.cpp:1102-1111`; `eval_numeric_node` still an exhaustive switch `:992`; `fold_rat_int_pow` still returns `nullopt` for `0^0` `:710-711`.
- **Evidence:** `replace_deep` still has no budget/depth bound `:102`; no `EvaluationOutcome`/`PowerClass`.

```cpp
// BEFORE — structural.cpp:710-711
std::optional<Expression> fold_rat_int_pow(...) { if (expo.is_zero()) return base.is_zero() ? std::nullopt : ...; }
// non-finite -> Expression() (absence), domain error -> Expression() (absence), not-numeric -> nullopt
```

```cpp
// AFTER — one evaluation outcome; PowerClass decides 0^0 once
struct EvaluationOutcome { std::optional<Expression> value; EvalRefusal refusal = EvalRefusal::None; };
enum class EvalRefusal { None, DomainError, NonFinite, NotNumeric, BudgetExhausted };
PowerClass classify_power(base, exponent) -> ZeroBaseZeroExponent => refuse (DEC-09), total
// fold_pow uses classify_power; the three zero-ness re-derivations collapse into it.
```

- **Priority / effort:** P1 / M.

---

## §17 — `src/algebra/trigonometric.cpp` — T-23 + C-07

- **Evidence:** `EulerShape` still a loose struct `trigonometric.cpp:638`, `parse_euler` `:756` still fills it and `to_trig_tree` still assembles twice `:997-998`; `addition_formula`'s `default:` still falls through to `quotient_formula` `:165`.
- **Evidence:** `rebuild_with` still recomputes `Node::depth` by hand with a `uint16_t` cast and no overflow check `:28-40`; `monomial_content` still re-implements monomial content `:1062`; five tree traversals still duplicate the `Evaluation`/`Hold` guard switches `:194,374,582,951,1694`.
- **Evidence:** no `EulerForm` factory.

```cpp
// BEFORE — trigonometric.cpp:997-998
const auto shape = parse_euler(expr);
if (shape && assemble_trig(*shape)) return *assemble_trig(*shape);   // assembled twice
// EulerShape: loose struct { coefficient, inverted_i, circular, alternating, angle, scale }
```

```cpp
// AFTER — parse once, validate at construction
class EulerForm {  // T-23
  Rational coefficient; bool inverted_i, circular, alternating; Expression angle; Rational scale;
  static std::optional<EulerForm> parse(const Expression& node);  // checks coefficient == 1/2,
     // inverted_i == (circular && alternating) inside the factory
  Expression to_trig() const;   // no re-validation
};
// addition_formula: explicit case FnKind::Tan / FnKind::Tanh -> quotient_formula;
// default: return std::nullopt. Family membership stays in fn_catalog (T-08 pattern).
```

- **Priority / effort:** P1 / M.

---

## X-07 — Cross-cutting test proposal — algebra property/oracle matrix

- **Evidence:** no generated, seeded-PRNG property matrix for `src/algebra` exists beside `tests/harness.hpp` (grep for `mt19937` / seeded property generators in `tests/*algebra*` is empty).
- **Evidence:** the eight rows are covered only by *example* tests: `expand(factor(x))` round-trips `tests/algebra_expand_factor_test.cpp:34,467`; `groebner_verify` checks `tests/algebra_groebner_test.cpp:244-255`; `exp_to_trig(trig_to_exp(e))` round-trips `tests/algebra_trig_identities_test.cpp:263-264,605-609`; `square_free_decomposition` examples `tests/algebra_expand_factor_test.cpp:693-728`.
- **Evidence:** no property asserts `Factorization::complete` (that type does not exist, §5), `parity` cross-product proof on generated rationals, or `CanonPoly` add/mul commutativity over random sparse polys.

| Property | Oracle / invariant | Catches |
|---|---|---|
| `expand(factor(p))` ≡ `p` (canonical) | `canon_rat_functions_equal` | T-20 completeness, §5 |
| `factor` never returns a partial factorization as complete | `Factorization::complete` + X-03 taxonomy mutant | E-01 |
| `rational_reduce` certificate | `canon_rat_functions_equal(reduced, input)` | §12 |
| `groebner_verify(generators, groebner(generators)) == Valid` | round-trip through `compute_basis` | T-21/T-22, §8 |
| `parity(f) == Even ⇒ f(-x) ≡ f(x)` (cross-product) | `equivalent` on generated rational `f` | P-05, §9 |
| `exp_to_trig(trig_to_exp(e))` ≡ `e` for `e` in the generated image | structural equality | T-23, §17 |
| `square_free_decomposition` recomposes: `content · ∏ Cⱼ^mⱼ == f` | exact quotient check | §10 |
| `CanonPoly` `add`/`mul` commutative/associative, `gcd` divides both | random sparse polys over Q | C-01, X-01 |

- **Priority / effort:** P1 / M.
