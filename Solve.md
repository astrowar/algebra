# Solve — Equation Solvers

Documentation of the currently implemented solvers in the algebra CAS.
(Updated 2026-06-11: Cardano/Ferrari, Gauss n×n, content-GCD factoring —
TODO_CAPACIDAD §2–3 DONE.)

## 1. API Overview

```cpp
// Univariate equation solver: solve expr = 0 for `var`
[[nodiscard]] auto solve(UExpr expr, std::string_view var) -> SolveResult;

// Verify a candidate root by exact substitution
[[nodiscard]] auto verify_root(const Expr& expr, std::string_view var,
                                NumValue value) -> bool;

// Linear system solver (exact Gauss for n×n numeric; Cramer 2×2 symbolic).
// Failures are reported through `err` (never thrown): inconsistent,
// singular, or #equations != #variables systems return an empty map.
[[nodiscard]] auto solve_system(std::vector<UExpr> equations,
                                 std::vector<std::string> vars,
                                 std::string* err = nullptr)
    -> std::map<std::string, UExpr>;
```

## 2. Result Types

```cpp
enum class SolveStatus {
    Finite,   // finitely many solutions found (roots listed)
    All,      // identity (every value satisfies)
    None,     // contradiction (no value satisfies)
    Partial,  // some roots found, more may exist (or: honest refusal reason)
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
`"rational_root"`, `"rational_root (+cubic factor)"`,
`"rational_root (+quartic factor)"`, `"cubic (cardano)"`,
`"quartic (ferrari)"`, `"content-gcd(…) divided out, roots assume content != 0"`,
`"no rational roots (+N remaining degree)"` (Partial),
`"symbolic coefficients: no parametric formula for degree >= 3 …"` (Partial).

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

**Source:** `src/solve/solve_solvers_1.cpp` → `solve_quadratic()` / `solve_quadratic_numeric()`.

### 3.4. Degree ≥ 3 — Rational Roots + Cardano / Ferrari

For `p(x) = c_n·x^n + … + c_1·x + c_0`:

1. **Content-GCD factoring (symbolic coefficients).** The checked multivariate
   GCD (`gcd_multivariate_checked`) is folded over the non-zero coefficients;
   when the content is non-constant it is divided out (exact division, verified)
   and the reduced polynomial is solved. The method states
   `"roots assume content != 0"`. A GCD *refusal* (overflow / resource limit)
   is never read as "coprime" — the checked status gates the path.
   Example: `solve(a*x^3 + a*x, x)` → `a·(x³+x)` → Cardano → `x = 0`.
2. **Rational-root search (numeric coefficients).** Rational coefficients are
   scaled to int64 (LCM of denominators, `__int128` overflow guard); candidate
   roots `p/q` (`p | c_0`, `q | c_n`) are verified by Horner and removed by
   synthetic division (repeated roots handled, duplicates deduped).
3. **Residual dispatch:**
   - quadratic leftover → exact quadratic solver (`"rational_root (+quadratic factor)"`);
   - cubic leftover → **Cardano** (`"cubic (cardano)"`): depressed form
     `t³+pt+q`, discriminant `Δ=(q/2)²+(p/3)³` — `Δ>0` one real root (cube
     roots), `Δ<0` three real roots (trigonometric form), `Δ=0` repeated roots;
   - quartic leftover → **Ferrari** (`"quartic (ferrari)"`): depression
     `x = t − b/4`, biquadratic shortcut when `q≈0`, else resolvent cubic
     `8λ³−4pλ²−8rλ+(4pr−q²)` split into two quadratics, refined by 3 Newton
     steps on the original polynomial;
   - degree ≥ 5 without rational roots → honest `Partial`
     (`"no rational roots (+N remaining degree)"`) — Abel–Ruffini: no general
     radical formula exists.

| Scenario | Status | Method |
|----------|--------|--------|
| All roots rational | `Finite` | `"rational_root"` |
| Rational roots + quadratic/cubic/quartic leftover | `Finite` | `"rational_root (+… factor)"` |
| Irreducible cubic/quartic (numeric) | `Finite` | `"cubic (cardano)"` / `"quartic (ferrari)"` |
| Symbolic content factored out | as reduced poly | `"content-gcd(…) divided out, …"` |
| No rational roots, degree ≥ 5 | `Partial` | `"no rational roots (+N remaining degree)"` |
| Symbolic coefficients, no content | `Partial` | `"symbolic coefficients: no parametric formula…"` |

- Numeric real roots print with 12 digits and snap to exact integers within
  tolerance (same contract as the quadratic solver).
- Degree ceiling: `kMaxSolveDegree = 4096`. Exponents above this refuse with a stated diagnostic.

**Source:** `src/solve/solve_solvers_2.cpp` → `solve_higher()` + `divide_content()`;
`src/solve/solve_solvers_3.cpp` → `solve_cubic_numeric()` / `solve_quartic_numeric()`.

## 4. Linear System Solver

```cpp
solve_system({eq1, …, eqn}, {x1, …, xn}) -> map<string, UExpr>
```

Two paths, tried in order:

1. **Exact rational Gauss elimination (`try_gauss`, any n×n numeric system).**
   A strict linearity extraction rejects (rather than silently misreads) any
   term that is not a Number, a bare solve variable, or a Number times those.
   Forward elimination with pivoting over exact `Rational` arithmetic keeps
   fractions reduced; back substitution produces the solution.
2. **Cramer's rule (2×2, symbolic coefficients preserved).** Fully symbolic
   coefficient expressions (e.g. `x + y − 6a − 3b`) are still solved when the
   system is 2×2.

**Failure contract — reported, never thrown:**

| Situation | `err` | Return |
|-----------|-------|--------|
| Inconsistent system | `"solve_system: inconsistent system (no solution)"` | empty map |
| Singular / infinitely many solutions | `"solve_system: singular system (infinitely many solutions)"` | empty map |
| `#equations != #variables` | `"solve_system: requires #equations == #variables"` | empty map |
| Coefficient overflow during elimination | `"solve_system: coefficient overflow"` | empty map |
| Nonlinear / symbolic beyond 2×2 | `"solve_system: nonlinear/symbolic system; only 2x2 …"` | empty map |

**Examples:**
```
solve_system({x + y + z − 6, x − y − 1, y − z − 1}, {x, y, z})
→ {x: 3, y: 2, z: 1}                    (exact Gauss, 3×3)

solve_system({x + y − 1, x − y}, {x, y})
→ {x: 1 / 2, y: 1 / 2}                  (fractions stay reduced; the
                                         printer emits `p / q` by contract)

solve_system({x + y − 6a − 3b, −2x + y − 9a}, {x, y})
→ x = −a + b,  y = 7a + 2b              (symbolic Cramer, 2×2)
```

**Source:** `src/solve/solve_2.cpp` → `solve_system()`, `try_gauss()`.

## 5. Term Classification Pipeline

The main `solve()` entry point (`src/solve/solve_1.cpp`) uses this pipeline:

```
expr
  │
  ▼ simplify()
  │
  ▼ walk_add_tree()  — flatten the Add tree into (coeff, degree) pairs
  │     via classify_term()  [patterns: a·x^n, x^n, a·x, x, a,
  │                          plus split_mul_chain() for nested products]
  │
  ▼ polynomial_coefficients()  — build dense [c_0, …, c_n]
  │
  ▼ dispatch by degree:
  │   0 → trivial
  │   1 → solve_linear
  │   2 → solve_quadratic
  │  ≥3 → solve_higher  (content-GCD → rational roots → Cardano/Ferrari)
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
| nested product `k · (a · x^n)` (what `simplify` emits) | coeff = product of non-`var` leaves, degree = Σ exponents (`split_mul_chain`) |

## 6. Supported vs. Unsupported

### Implemented

| Capability | Status |
|------------|--------|
| Linear (symbolic + numeric) | ✅ |
| Quadratic (symbolic + numeric, all discriminant cases) | ✅ |
| Cubic/quartic with rational roots | ✅ |
| Cubic/quartic: rational root + quadratic/cubic/quartic factor | ✅ |
| Irreducible cubic (Cardano) / quartic (Ferrari), real roots | ✅ |
| Content-GCD factoring for symbolic coefficients (degree ≥ 3) | ✅ |
| Non-polynomial detection → `Unknown` | ✅ |
| Linear systems n×n (exact rational Gauss) | ✅ |
| 2×2 linear systems (symbolic Cramer) | ✅ |
| Inconsistent/singular detection (reported, never thrown) | ✅ |
| Root verification by substitution | ✅ |
| Degree ceiling (4096) with stated diagnostic | ✅ |
| `SolveStatus` classification (Finite/All/None/Partial/Unknown) | ✅ |

### Not implemented

| Capability | Notes |
|-------------|-------|
| Non-polynomial equations (`sin(x)=0`, `e^x = x+1`, …) | Returns `Unknown` |
| Parametric formula for symbolic coefficients, degree ≥ 3 | Honest `Partial` with reason (no general formula exists) |
| Degree ≥ 5 without rational roots | Honest `Partial` (Abel–Ruffini) |
| Complex / non-real roots | Only real roots reported |
| Symbolic `RootOf` objects | Numeric real roots only (12 digits + integer snap) |
| Isolation / Sturm sequences | Not present |
| Iterative methods (Newton, bisection) as solvers | Newton used only internally to refine Ferrari roots |
| Resultant-based elimination for multi-variate | `eliminate_resultant` exists but not wired to solve |

## 7. Source Files

| File | Lines | Content |
|------|-------|---------|
| `src/solve/solve_1.cpp` | ~70 | `solve()` entry: simplify, classify, dispatch |
| `src/solve/solve_2.cpp` | ~347 | `solve_system()`: exact Gauss n×n + Cramer 2×2 fallback |
| `src/solve/solve_detail_1.cpp` | ~213 | Term classification (`classify_term`, `split_mul_chain`), coefficient extraction |
| `src/solve/solve_detail_2.cpp` | ~184 | Multi-variable linear term classification |
| `src/solve/solve_solvers_1.cpp` | ~157 | `solve_linear`, `solve_quadratic` (symbolic), `solve_quadratic_numeric`, `all_numeric` |
| `src/solve/solve_solvers_2.cpp` | ~342 | `solve_higher`, `divide_content` (content-GCD), rational-root search |
| `src/solve/solve_solvers_3.cpp` | ~215 | Cardano (`solve_cubic_numeric`) / Ferrari (`solve_quartic_numeric`) |

## 8. Test Coverage

All tests live in `tests/expression_solve_tests.cpp`:

- 4 linear equations
- 7 quadratic (integer roots), 1 irrational, 1 no-real
- 3 cubic (all rational), 1 partial (`x³−1`), 1 mixed
- 1 quartic (`x⁴−1`)
- Root verification (positive + negative)
- `SolveStatus`: Finite, All, None, Partial, Unknown
- 2 symbolic coefficient solves (linear + quadratic)
- 3 linear system solves (numeric, symbolic, symbolic determinant)
- 1 defensive ceiling test
- **C1–C10** (2026-06): Cardano/Ferrari — irreducible cubic (`x³+x+1`),
  `cbrt(2)`, casus irreducibilis (3 trigonometric roots), perfect cube
  (exact snap), rational + irrational factor mix, irreducible quartic
  (`x⁴−x−1`), `x⁴−4`, biquadratic, degree-5 `Partial`, symbolic `Partial`
  — all verified by residual `|p(root)| < 1e-8`
- **C11–C14** (2026-06): content-GCD factoring (`a·x³+a·x`, `2a·(x³+x²−2x)`,
  multivariate content `a·b`, coprime refusal)
- **S1–S6** (2026-06): Gauss n×n — 3×3 `{3,2,1}`, 4×4 `{1,2,−1,3}`,
  fractions stay reduced, inconsistent, singular, `#eq ≠ #vars` (all
  reported via `err`, never thrown)

Plus apart-side integration in `tests/expression_value_preservation_tests.cpp`
(AP cases) and the parser depth bail-out regression in
`tests/expression_robustness_tests.cpp` (ROB-04).