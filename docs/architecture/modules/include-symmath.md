# Module: `include/symmath/` — open proposals only

**HEAD `59689ed4`, 28/dez/2026, branch `v2`.** 8 proposals remain open.
Implemented, superseded, and decided items removed; each proposal below retains only file:line evidence, a condensed Before/After sketch, and priority/effort.

## §1 — T-06: `GateReport` / `PublishResult` / `RootSet` / `VerifiedFamily` (M / P1)

- **Evidence:** no `GateReport`, `PublishResult`, `RootSet`, or `VerifiedFamily` in `include/`, `src/`, or `tests/`; `SymbolicOdeResult` still carries `bool residual_verified` at `include/symmath/solver/ode_exact.hpp:200` and `ProofOrigin::Unverified` at `:201`; `ParityReport` still carries `bool verified` at `include/symmath/algebra/parity.hpp:42`; `bool verified` persists throughout `include/symmath/calculus/vector_ops.hpp` (e.g. `:431`).
- **Before:**
  ```cpp
  // include/symmath/solver/ode_exact.hpp:192-201 (condensed)
  struct SymbolicOdeResult {
    bool residual_verified = false;          // which gates? unknown
    ProofOrigin origin = ProofOrigin::Unverified;
  };
  ```
- **After:**
  ```cpp
  struct SymbolicOdeResult {
    GateReport proof;                        // residual, basis_count, domain — each named
    ProofOrigin origin = ProofOrigin::Unverified;  // derived from proof, not asserted
  };
  struct GateResult { GateId id; GateStatus status; FailureKind kind; };
  struct GateReport { std::vector<GateResult> gates; bool all_proven() const; };
  template <class T> struct PublishResult {
    std::optional<T> value;                   // present iff published
    GateReport gates;
    static PublishResult published(T, GateReport);
    static PublishResult refused(GateReport);  // no partial write
  };
  ```

## §2 — E-01: `NotProven` defaults (L / P1)

- **Evidence:** 19 result-struct defaults still use `FailureKind::NotSupported` (excluding the `failure_matrix.hpp` table): `include/symmath/numeric/integrate.hpp:33`, `include/symmath/numeric/ode.hpp:164`, `include/symmath/numeric/optimize.hpp:86`, `include/symmath/numeric/sum.hpp:40`, `include/symmath/numeric/roots.hpp:37,69`, `include/symmath/linalg/eigen.hpp:63`, `include/symmath/linalg/linear_programming.hpp:55`, `include/symmath/calculus/integrate.hpp:486`, `include/symmath/calculus/continuity.hpp:115`, `include/symmath/calculus/finite_sum.hpp:38`, `include/symmath/calculus/sum_product.hpp:400,440,470,539,556`, `include/symmath/solver/numeric.hpp:36,81`, `include/symmath/algebra/polynomial.hpp:207`.
- **Before:**
  ```cpp
  FailureKind failure = FailureKind::NotSupported;   // default-constructed result looks like a refusal
  ```
- **After:**
  ```cpp
  FailureKind failure = FailureKind::NotProven;       // nothing proven yet; NotSupported reserved for declared non-support
  // or FailureKind::Incomplete where nothing was published yet
  ```

## §3 — E-02: typed `ok` + `reason` on the remaining faces (M / P1 overall, S / P1 per face)

- **Evidence:** 85 `const char* reason` declaration sites in 26 headers, e.g. `include/symmath/inequalities/inequality_solve.hpp:47`, `include/symmath/numeric/roots.hpp:43,73`, `include/symmath/linalg/eigen.hpp:94`, `include/symmath/calculus/vector_ops.hpp:69,108`, `include/symmath/engine/composition.hpp:169`; exemplar to extend is `OdeClassificationResult` (`bool ok` + typed `OdeClassificationReason`) at `include/symmath/solver/ode_exact.hpp:150-155`.
- **Before:**
  ```cpp
  const char* reason = nullptr;   // literal of refusal, or nullptr
  ```
- **After:**
  ```cpp
  // typed reason, one canonical literal per value in a single *_name()
  struct Result { bool ok = false; /* typed */ RefusalReason reason; };
  SYMMATH_API const char* result_reason_name(RefusalReason);
  ```

## §4 — Append-only refusal enum for each new face (M / P1)

- **Evidence:** `include/symmath/calculus/finite_sum.hpp:32` (`bool verified`) and `:38` (`FailureKind::NotSupported` default) with no per-face refusal enum; `include/symmath/calculus/vector_ops.hpp:431` (`bool verified`) and `:433` (`const char* reason`).
- **Before:**
  ```cpp
  FailureKind failure = FailureKind::NotSupported;
  const char* reason = nullptr;
  ```
- **After:**
  ```cpp
  enum class FaceRefusal { None, /* append-only: new values only at the end */ };
  SYMMATH_API const char* face_refusal_name(FaceRefusal);  // one literal per value
  // refusal == None on success; reason is a projection, never the source
  ```

## §5 — T-08: single-source `FnKind` registry + `static_assert` (S / P0)

- **Evidence:** `FnKind` enum at `include/symmath/core/expression.hpp:123`, `fn_kind_of` at `:221` and `fn_kind_name` at `:227`; the only catalog is internal, at `src/internal/fn_catalog.hpp`; no `FN_KIND_REGISTRY` / `kFnKindCount` and no `static_assert` over `FnKind` in `include/`.
- **Before:**
  ```cpp
  enum class FnKind { None, Sin, Cos, /* ... */ };
  SYMMATH_API FnKind fn_kind_of(std::string_view name);
  SYMMATH_API std::string_view fn_kind_name(FnKind kind);
  ```
- **After:**
  ```cpp
  constexpr auto FN_KIND_REGISTRY = std::to_array<FnKind>({..., FnKind::Erfi, ...});
  static_assert(FN_KIND_REGISTRY.size() == kFnKindCount);
  std::size_t fn_kind_index(FnKind);              // derived from registry
  FnKind fn_kind_from_index(std::size_t);          // derived, append-only
  ```

## §6 — T-12: typed `ResourceBudget` (S / P2 audit, M / P1 type)

- **Evidence:** no public `ResourceBudget` in `include/`; only the single-cap internal struct at `src/inequalities/analysis.cpp:52-55` and per-call `ResourceLimits` at `include/symmath/engine/limits.hpp:38-47`.
- **Before:**
  ```cpp
  struct ResourceLimits { long long recursion_depth = 256; long long iterations = 32;
                          std::size_t max_nodes = 1024; /* ... */ };
  // plus per-file magic caps
  ```
- **After:**
  ```cpp
  struct ResourceBudget { std::size_t nodes; long long iterations; std::size_t depth;
    FailureKind on_exhaustion() const;   // BudgetExhausted, not ResourceLimit catch-all
  };
  ```

## §7 — C-03: `ZeroPolicy` as a parameter (M / P1)

- **Evidence:** no `ZeroPolicy` in `include/`, `src/`, or `tests/`; only the distinct `ZeroTest` alias at `include/symmath/linalg/solve.hpp:35`.
- **Before:**
  ```cpp
  // zero/absorption handled per face; no ZeroPolicy parameter
  ```
- **After:**
  ```cpp
  enum class ZeroPolicy { Pointwise, RationalFunction };
  // one has_unsafe_zero_factor implementation taking a ZeroPolicy;
  // simplify keeps its BUG-21 convention as a mode; eval/adapter uses Pointwise
  ```

## §8 — T-10: branded types (`VerifiedExpression`, `MatrixIndex`) (M / P1 `VerifiedExpression`, S / P2 `MatrixIndex`)

- **Evidence:** no `VerifiedExpression` or `MatrixIndex` in `include/`, `src/`, or `tests/`; `Matrix::at` / `try_at` / `with_entry` still take raw 1-based `long long` indices at `include/symmath/linalg/matrix.hpp:97,105,115` (1-based documented at `:11`).
- **Before:**
  ```cpp
  SYMMATH_API Result<Expression> at(long long row, long long column) const;  // 1-based leaks into arithmetic
  ```
- **After:**
  ```cpp
  struct VerifiedExpression { Expression value; GateReport proof; };  // constructible only from a proven GateReport
  struct MatrixIndex { std::size_t zero_based; };                    // 1-based only at the UI boundary
  ```
