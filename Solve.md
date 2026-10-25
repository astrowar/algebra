# Solve — Equation Solvers

Documentation of the currently implemented solvers in the algebra CAS.

## 1. API Overview

```cpp
// Univariate equation solver: solve expr = 0 for `var`
[[nodiscard]] auto solve(UExpr expr, std::string_view var) -> SolveResult;

// Verify a candidate root by exact substitution
[[nodiscard]] auto verify_root(const Expr& expr, std::string_view var,
                                NumValue value) -> bool;

// Linear system solver (Cramer's rule, 2×2)
[[nodiscard]] auto solve_system(std::vector<UExpr> equations,
                                 std::vector<std::string> vars)
    -> std::map<std::string, UExpr>;
```

## 2. Result Types

```cpp
enum class SolveStatus {
    Finite,   // finitely many solutions found (roots listed)
    All,      // identity (every value satisfies)
    None,     // contradiction (no value satisfies)
    Partial,  // some roots found, more may exist
    Unknown   // cannot decide (non-polynomial, unsupported form, etc.)
};

struct SolveResult {
    SolveStatus               status;
    std::vector<UExpr>       expr_roots;   // exact symbolic roots (Expr trees)
    std::vector<std::string> roots;        // legacy string representation
    std::string              method;       // human-readable method name
};
```

The `method` field carries the classification: `"identity"`, `"constant"`,
`"linear"`, `"quadratic"`, `"quadratic-irrational"`, `"quadratic-no-real"`,
`"rational_root"`, `"rational_root+quadratic"`, `"not polynomial"`.

## 3. Implemented Solvers by Degree

### 3.1. Degree 0 — Constants

| Input form | Result | Method |
|------------|--------|--------|
| `expr` simplifies to `0` | `All` (identity) | `"identity"` |
| `expr` is a nonzero constant | `None` (contradiction) | `"constant"` |

No variable appears in the expression. Detected after one `simplify()` pass.

### 3.2. Degree 1 — Linear

```
a·x + b = 0   →   x = −b/a
```

- **Symbolic coefficients supported.** Example: `solve(a*x + b, x)` → `x = −b/a`.
- Fast path when all coefficients are `Number` leaves: direct rational arithmetic.
- Symbolic path: builds the expression `−b/a` as an `Expr` tree and returns it in `expr_roots`.
- If `a` evaluates to zero: falls through to degree-0 handling.

**Source:** `src/solve/solve_solvers_1.cpp` → `solve_linear()`.

### 3.3. Degree 2 — Quadratic

```
a·x² + b·x + c = 0
```

Three sub-cases based on the discriminant `Δ = b² − 4ac`:

| Discriminant | Roots | Method |
|-------------|-------|--------|
| `Δ > 0` (both rational) | `(−b±√Δ)/(2a)` reduced to rational | `"quadratic"` |
| `Δ > 0` (irrational) | `(−b±√Δ)/(2a)` kept as radical | `"quadratic-irrational"` |
| `Δ = 0` | `−b/(2a)` (double root) | `"quadratic"` |
| `Δ < 0` | No real roots | `"quadratic-no-real"` |

- **Symbolic coefficients supported.** Example: `solve(a*x*x + b*x + c, x)` → two symbolic roots with `√(b²−4ac)`.
- The numeric fast path (`solve_quadratic_numeric`) uses exact rational arithmetic for the discriminant test.
- The symbolic path builds `√` expressions and returns them in `expr_roots`.

**Source:** `src/solve/solve_solvers_2.cpp` → `solve_quadratic()` / `solve_quadratic_numeric()`.

### 3.4. Degree ≥ 3 — Rational Root Theorem + Synthetic Division

For `p(x) = c_n·x^n + … + c_1·x + c_0` with **numeric** coefficients:

1. **Rational root theorem:** enumerate candidate roots `p/q` where `p | c_0` and `q | c_n`.
2. **Synthetic division:** for each verified rational root, divide the polynomial.
3. **Remaining factor:** if the residual is quadratic, hand off to the quadratic solver.

| Scenario | Result | Method |
|----------|--------|--------|
| All roots rational | All listed | `"rational_root"` |
| Some rational + quadratic leftover | Rational roots + note | `"rational_root+quadratic"` |
| No rational roots found | `Unknown` | `"rational_root"` |

- **Symbolic coefficients at degree ≥ 3:** returns `Unknown` (method `"not polynomial"`).
- Degree ceiling: `kMaxSolveDegree = 4096`. Exponents above this refuse with a stated diagnostic.

**Source:** `src/solve/solve_solvers_2.cpp` → `solve_higher()`.

## 4. Linear System Solver (2×2)

```cpp
solve_system({eq1, eq2}, {"x", "y"}) -> map<string, UExpr>
```

Uses **Cramer's rule** with symbolic (Expr) coefficients:

```
| a1  b1 |   | x |   | c1 |
| a2  b2 | · | y | = | c2 |

x = (c1·b2 − c2·b1) / det
y = (a1·c2 − a2·c1) / det
```

- Works with fully symbolic coefficient expressions.
- If `det` evaluates to zero: returns empty map (singular system).
- Result values are simplified `Expr` trees.

**Example:**
```
solve_system({x + y − 6a − 3b, −2x + y − 9a}, {x, y})
→ x = −a + b,  y = 7a + 2b
```

**Source:** `src/solve/solve_2.cpp` → `solve_system()`.

## 5. Term Classification Pipeline

The main `solve()` entry point (`src/solve/solve_1.cpp`) uses this pipeline:

```
expr
  │
  ▼ simplify()
  │
  ▼ walk_add_tree()  — flatten the Add tree into (coeff, degree) pairs
  │     via classify_term()  [pattern: a·x^n, x^n, a·x, x, a]
  │
  ▼ polynomial_coefficients()  — build dense [c_0, …, c_n]
  │
  ▼ dispatch by degree:
  │   0 → trivial
  │   1 → solve_linear
  │   2 → solve_quadratic
  │  ≥3 → solve_higher
  │
  ▼ SolveResult
```

### Term classification rules

| Term form | Classification |
|-----------|---------------|
| `a · x^n` (n ≥ 2) | coeff = `a`, degree = n |
| `x^n` (n ≥ 2) | coeff = 1, degree = n |
| `a · x` | coeff = `a`, degree = 1 |
| `x` | coeff = 1, degree = 1 |
| `a` (Number) | coeff = `a`, degree = 0 |

## 6. Supported vs. Unsupported

### Implemented

| Capability | Status |
|------------|--------|
| Linear (symbolic + numeric) | ✅ |
| Quadratic (symbolic + numeric, all discriminant cases) | ✅ |
| Cubic/quartic with rational roots | ✅ |
| Cubic/quartic: rational root + quadratic factor | ✅ |
| Non-polynomial detection → `Unknown` | ✅ |
| 2×2 linear systems (symbolic Cramer) | ✅ |
| Root verification by substitution | ✅ |
| Degree ceiling (4096) with stated diagnostic | ✅ |
| `SolveStatus` classification (Finite/All/None/Unknown) | ✅ |

### Not implemented

| Capability | Notes |
|-------------|-------|
| Non-polynomial equations (`sin(x)=0`, `e^x = x+1`, …) | Returns `Unknown` |
| Systems of 3+ variables | Only 2×2 Cramer's rule |
| Symbolic coefficients at degree ≥ 3 | Returns `Unknown` |
| Full factorization → root extraction | Not wired into solver |
| Complex roots | Only real roots reported |
| Isolation / Sturm sequences | Not present |
| Iterative methods (Newton, bisection) | Not present |
| Parametric solve (solve for both x and a parameter) | Not present |
| Resultant-based elimination for multi-variate | `eliminate_resultant` exists but not wired to solve |

## 7. Source Files

| File | Lines | Content |
|------|-------|---------|
| `src/solve/solve_1.cpp` | ~170 | `solve()` entry: simplify, classify, dispatch |
| `src/solve/solve_2.cpp` | 179 | `solve_system()` (Cramer 2×2) |
| `src/solve/solve_detail_1.cpp` | ~100 | Term classification, polynomial coefficient extraction |
| `src/solve/solve_detail_2.cpp` | ~80 | Multi-variable linear term classification |
| `src/solve/solve_solvers_1.cpp` | ~100 | `solve_linear`, `solve_quadratic_numeric` |
| `src/solve/solve_solvers_2.cpp` | ~120 | `solve_quadratic` (symbolic), `solve_higher` |

## 8. Test Coverage

All tests live in `tests/expression_solve_tests.cpp`:

- 4 linear equations
- 7 quadratic (integer roots), 1 irrational, 1 no-real
- 3 cubic (all rational), 1 partial (`x³−1`), 1 mixed
- 1 quartic (`x⁴−1`)
- Root verification (positive + negative)
- `SolveStatus`: Finite, All, None, Unknown
- 2 symbolic coefficient solves (linear + quadratic)
- 3 linear system solves (numeric, symbolic, symbolic determinant)
- 1 defensive ceiling test

Total: **23 test assertions**, all passing.
