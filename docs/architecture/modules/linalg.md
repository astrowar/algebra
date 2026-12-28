# Module: `src/linalg/` — open proposals only

HEAD `59689ed4` — 2026-12-28

Implemented items removed; only still-open proposals remain.

## 1. `src/linalg/eigen.cpp` — T-02/T-12, T-07/S-01

**Evidence**

- `eigen.cpp:690-713`: `deflate_rationals` retries a probe with an empty `tried` set (`eigen.cpp:709`) after the restricted probe exhausts, re-probing roots already excluded.
- `eigen.cpp:949-951`: `finish_higher` checks duplicate values with an O(n²) pairwise scan.
- `eigen.cpp:901-902`: `rational_entries` deduplicates with `find` + `count` over the occurrence list.
- `eigen.cpp:312, 499, 523, 580`: `CanonBudget budget{4096}` literals; `eigen.cpp:643`: `kSld01ProbeLimit = 64`; `eigen.cpp:383`: 256-step cap in `reduce_modulo_square` — untyped constants with no exhaustion kind attached (T-12).

**Before**

```cpp
// deflate_rationals: empty-`tried` retry
const solver_detail::RationalProbe repeat =
    solver_detail::probe_rational_root(poly, {}, kSld01ProbeLimit);

// finish_higher: O(n^2) distinctness scan
for (std::size_t i = 0; i < roots.size(); ++i)
  for (std::size_t j = i + 1; j < roots.size(); ++j)
    if (roots[i].value == roots[j].value) return std::nullopt;

// rational_entries: find/count dedup
if (std::find(emitted.begin(), emitted.end(), lambda) != emitted.end()) continue;
const long long multiplicity = std::count(found.begin(), found.end(), lambda);
```

**After (sketch)**

```cpp
// Probe state owns `tried`; no empty-`tried` retry (T-07/S-01).
// Distinctness/multiplicity handled structurally in CertifiedRoot grouping,
// not by post-hoc find/count or pairwise scans (T-02).
// Budget literals named with a typed exhaustion outcome (T-12).
```

**Priority/effort:** P1 / M.

## 2. `src/linalg/linear_programming.cpp` — E-02/E-01, S-11

**Evidence**

- `linear_programming.cpp:78-84`: `unsupported(const char* reason)` discards `reason` with `(void)reason` and maps every cause to `FailureKind::NotSupported`.
- `linear_programming.cpp:361, 433, 560, 565, 568, 576, 580, 620, 622`: all `unsupported` call sites.
- `linear_programming.cpp:169`: silent zero cost projection, `constant.value_or(Rational{})` in `parsed.cost`.
- `linear_programming.cpp:610`: `linear_programming(const LinearProgram&, const LinalgOptions&)` — parameter unnamed, never read.
- `include/symmath/linalg/linear_programming.hpp:55`: `LpResult::failure` defaults to `NotSupported`.

**Before**

```cpp
LpResult unsupported(const char* reason) {
  LpResult result;
  result.status = LpStatus::Unknown;
  result.failure = FailureKind::NotSupported;
  (void)reason;   // the only diagnostic is thrown away
  return result;
}
// solve_expanded: if (run_simplex(...) != LpOutcome::Optimal)
//   return unsupported("fase 1 nao concluiu ...");
```

**After (sketch)**

```cpp
enum class LpRefusal {  // E-02: one canonical literal per value
  UnparseableInput, SymbolicBound, PhaseOneUnexpected, AmbiguousMonomial,
  CostOutsideRowspace, CertificateDiverged, RenderFailed, BudgetExhausted };
struct LpResult {  // additive fields only
  LpStatus status = LpStatus::Unknown;
  std::optional<LpRefusal> refusal;      // present iff failure != None
  FailureKind failure = FailureKind::NotProven;  // E-05 default
};
LpResult refused(LpRefusal r, FailureKind kind);  // kind derived from r
// parse_program: cost becomes std::optional<Rational> per entry; the
// rational path requires every entry present. The zero-projection disappears.
```

**Priority/effort:** P1 / M.

## 3. `src/linalg/lp_detail.cpp` — T-24

**Evidence**

- `lp_detail.cpp:101-105`: `pivot` returns early without touching `basis` when the inverse lookup fails; `lp_detail.cpp:189-197`: `run_simplex` loops `while (true)` with no cap or outcome for a failed pivot.
- `lp_detail.cpp:64, 77`: `choose_entering`/`choose_leaving` return `long long` with `-1` as the no-pivot signal; `lp_detail.cpp:92-95`: `static_cast<std::size_t>(chosen)` after the `chosen < 0` check.
- `lp_detail.cpp:163-188`: `build_standard_form` indexes `a[row]`, `rhs[row]` and `senses[row]` without checking equal length.
- `lp_detail.cpp:218-235`: `read_solution` always returns a value; `evaluate_objective` guards the impossible `!solution` branch.
- `lp_detail.cpp:199-216`: `remove_artificials` rebuilds `kept_rows`/`kept_basis` by hand.

**Before**

```cpp
void pivot(SimplexTableau& tableau, std::size_t pivot_row, std::size_t entering) {
  const auto inverse = canon_rat_div(Rational{1}, pivot_line[entering]);
  if (!inverse) return;   // silent no-op: run_simplex loops forever
  ...
}
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective) {
  while (true) {          // no cap, no outcome for a failed pivot
    const long long entering = choose_entering(tableau, objective);
    if (entering < 0) return LpOutcome::Optimal;
    const long long leaving = choose_leaving(tableau, static_cast<std::size_t>(entering));
    if (leaving < 0) return LpOutcome::Unbounded;
    pivot(tableau, static_cast<std::size_t>(leaving), static_cast<std::size_t>(entering));
  }
}
```

**After (sketch)**

```cpp
struct PivotDecision {  // replaces long long -1 sentinels
  std::optional<std::size_t> entering;  // absent = optimal
  std::optional<std::size_t> leaving;   // absent (with entering) = unbounded
};
enum class PivotOutcome { Applied, ZeroPivot, RowWidthMismatch };
class SimplexTableau {   // T-24: invariants enforced at construction
 public:
  static SimplexTableau build(const RatGrid& a, const RatVec& rhs,
                              const std::vector<ConstraintSense>& senses);  // checks sizes
  PivotOutcome apply_pivot(std::size_t row, std::size_t column);  // atomic
  RatVec read_solution() const;  // plain value: it cannot fail
};
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective, SimplexBudget budget);
// budget exhaustion -> LpOutcome::BudgetExhausted (E-01), never a hang
```

**Priority/effort:** P1 / S (wrapper + `PivotDecision`); budget parameter P2 / S.

## 4. `src/linalg/lp_detail.hpp` — T-24 (header half)

**Evidence**

- `lp_detail.hpp:25-30`: `SimplexTableau` is a public struct of parallel vectors; invariants (row width, `rhs >= 0`, `first_artificial`, `n_original`) live only in comments.
- `lp_detail.hpp:32-41`: `build_standard_form` documents non-negative decisions only; the same-length precondition for `a`/`rhs`/`senses` is unstated.
- `lp_detail.hpp:49`: `run_simplex(SimplexTableau&, const RatVec&)` takes no budget or iteration limit.
- `lp_detail.hpp:23`: `LpOutcome` has only `Optimal`/`Infeasible`/`Unbounded`.
- `lp_detail.hpp:60`: `read_solution` returns `std::optional<RatVec>`, always filled by `lp_detail.cpp:218-225`.

**Before**

```cpp
struct SimplexTableau {
  std::vector<RatVec> rows;              // each row: ncols + 1 entries (last = rhs >= 0 on basis)
  std::vector<std::size_t> basis;        // basic column per row
  std::size_t first_artificial = 0;      // columns >= here are artificial (phase 1)
  std::size_t n_original = 0;            // original decision columns [0, n_original)
};
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective);
std::optional<RatVec> read_solution(const SimplexTableau& tableau);
```

**After (sketch)**

```cpp
class SimplexTableau {  // T-24: members private; invariants checked in build()/apply_pivot()
 public:
  static SimplexTableau build(const RatGrid& a, const RatVec& rhs,
                              const std::vector<ConstraintSense>& senses);  // size mismatch -> nullopt
  RatVec read_solution() const;          // plain value; invalid basis is unrepresentable
  PivotOutcome apply_pivot(std::size_t row, std::size_t column);
};
struct SimplexBudget { std::size_t iterations; };  // T-12
enum class LpOutcome { Optimal, Infeasible, Unbounded, BudgetExhausted };  // additive
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective, SimplexBudget budget);
```

**Priority/effort:** P1 / S.

## 5. `src/linalg/matrix.cpp` — C-09

**Evidence**

- `matrix.cpp:21-54`: `exact_rational`, `fold_product`, `accumulate_folded` (and `fold_sum`, `matrix.cpp:392-397`) live only here.
- `matrix.cpp:286-301`: `matmul` folds rational terms; `matrix.cpp:303-319`: `matvec` accumulates raw `*`/`+`; `matrix.cpp:321-331`: `dot` likewise.
- `vector_geometry.cpp:199`: second `fold_product` with different semantics; `vector_geometry.cpp:26`: `rational_tree_value`.

**Before**

```cpp
std::optional<Rational> exact_rational(const Expression& expr) { ... }  // matrix.cpp:21
Expression fold_product(const Expression& left, const Expression& right) { ... }  // matrix.cpp:30
// vector_geometry.cpp:199 has a second fold_product with POW-combine semantics
Result<Vector> matvec(const Matrix& matrix, const Vector& vector) {
  const Expression term = entry_or_null(...) * vector[column];   // no fold at all
  accumulator = accumulator.is_null() ? term : accumulator + term;
}
```

**After (sketch)**

```cpp
// internal/linalg_fold.hpp (new, private): the single Q-exact fold owner
std::optional<Rational> rational_value_of(const Expression&);  // literal Rational only
Expression fold_product(const Expression&, const Expression&); // zero/unit/rational fold + POW-combine
Expression fold_sum(const Expression& accumulator, const Expression& term);
// matrix.cpp and vector_geometry.cpp both call these; matvec/dot use fold_product/fold_sum.
```

**Priority/effort:** P1 / M.

## 6. `src/linalg/solve.cpp` — S-11 / T-12 (internal budgets)

**Evidence**

- `solve.cpp:1094-1102`: `options` is read only through the `options_refusal` gate (`solve.cpp:1145-1180`), which checks entry/iteration counts and literal `zero_test` disagreement; internal `CanonBudget` ceilings remain operation ceilings.
- `solve.cpp:344-346`: `kMat03MaxDim = 7`, `kMat03Budget = 8192`; `solve.cpp:359`: `CanonBudget budget{kMat03Budget}`.
- `solve.cpp:525`: `kSld05Limit = 65536`; `solve.cpp:700, 790, 1010, 1035`: `work.budget.set_limit(kSld05Limit)` / `canon->budget.set_limit(kSld05Limit)`.
- `solve.cpp:1386`: `CanonBudget budget{4096}`.

**Before**

```cpp
constexpr std::size_t kMat03Budget = 8192;   // solve.cpp:346
constexpr std::size_t kSld05Limit = 65536;   // solve.cpp:525
CanonBudget budget{kMat03Budget};            // solve.cpp:359
work.budget.set_limit(kSld05Limit);          // solve.cpp:700, 790, 1010, 1035
// options_refusal (solve.cpp:1176-1182) gates only entry/iteration counts
// and literal zero_test disagreement; internal ceilings stay literals.
```

**After (sketch)**

```cpp
// S-11 option A, remaining part: options.limits bounds the internal
// CanonBudget ceilings instead of the kMat03Budget / kSld05Limit / 4096
// literals (T-12).
```

**Priority/effort:** P1 / M.

## 7. `src/linalg/vector_geometry.cpp` — C-01, T-03/T-12, S-11

**Evidence**

- `vector_geometry.cpp:26-189`: `rational_tree_value` re-implements the canonical kernel as a per-family switch.
- `vector_geometry.cpp:91, 93, 112`: literal exponent caps `b > 64`, `a < -64 || a > 64`, `n < -64 || n > 64`.
- `vector_geometry.cpp:228-245`: `fold_product` merges same-base powers by an O(n²) `expr_equal` scan.
- `vector_geometry.cpp:369-379`: `angle_cos` takes no options and hard-codes `default_zero_test`; `vector_geometry.cpp:390, 398`: `project_onto` consults `options.zero_test`.
- `vector_geometry.cpp:356-365`: `norm` re-runs `rational_tree_value` on `norm_sq`'s result.
- `include/symmath/linalg/vector_geometry.hpp:54-57, 72-76`: `AngleCosResult`/`ProjectionResult` default `FailureKind::None` + `const char* reason`.

**Before**

```cpp
std::optional<Rational> rational_tree_value(const Expression& expr) {
  switch (expr.type().family) {        // ~150 lines re-implementing the kernel
    case NodeFamily::Numeric: switch (...) { ... }
    case NodeFamily::Algebraic: switch (...) { ... }
    ...                               // every family, every subtype
  }
}
// angle_cos has no LinalgOptions, so its zero decision is hard-coded:
const ZeroKind za = default_zero_test(value_of(norm_sq(a)));
```

**After (sketch)**

```cpp
std::optional<Rational> rational_value_of(const Expression& expr, CanonBudget& budget) {
  // C-01: the canonical entry. canon_polynomial + constant_part, exactly as
  // linear_programming.cpp:128-157 already does; no per-family switch here.
  const auto poly = canon_polynomial(expr, Assumptions{}, budget);
  return poly && poly->size() == 1 && poly->begin()->first.empty()
             ? std::optional<Rational>{poly->begin()->second} : std::nullopt;
}
struct VectorGeometryOptions { LinalgOptions options; };  // S-11: both faces take it
AngleCosResult angle_cos(const Vector& a, const Vector& b, const LinalgOptions& options = {});
// POW-combine merges on CanonicalKey (T-03), computed once per factor.
// norm() receives the already-computed norm_sq value instead of recomputing it.
```

**Priority/effort:** P1 / M.
