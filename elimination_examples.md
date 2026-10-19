# Variable Elimination — Language-Agnostic Examples

## Objective

Eliminate one or more variables from a system of equations while preserving the constraints on the remaining variables. These examples specify **mathematical inputs and expected results**, not syntax for any programming language.

**Notation:** `=` is equality, `∧` means AND, `∨` means OR, `≠` means not equal, and `True`/`False` denote a tautology/contradiction. Variables are real unless a case explicitly says otherwise. Equivalent factored, expanded, or rearranged forms are acceptable. Where inequalities or domain restrictions are needed, they are stated.

> **Semantic note:** Exact real-variable elimination means projecting the solution set onto the remaining coordinates. Eliminating via polynomial resultants alone can sometimes introduce spurious solutions, notably for rational equations and degenerate parameter values. An implementation should distinguish those semantics.

## A. Linear equations

### 1. Basic two-equation system
- **Input:** `x + y = 10 ∧ x - y = 4`
- **Eliminate:** `y`
- **Expected:** `x = 7`

### 2. Chained substitution
- **Input:** `x = y + 2 ∧ y = z + 3`
- **Eliminate:** `y`
- **Expected:** `x = z + 5`

### 3. Three variables, one eliminated
- **Input:** `x + y + z = 10 ∧ 2x - y + z = 5`
- **Eliminate:** `z`
- **Expected:** `x - 2y = -5`

### 4. Eliminate two variables
- **Input:** `x + y + z = 10 ∧ x - y = 2 ∧ y + z = 6`
- **Eliminate:** `y, z`
- **Expected:** `x = 4`

### 5. Dependent equations
- **Input:** `2x + 2y = 10 ∧ x + y = 5`
- **Eliminate:** `y`
- **Expected:** `True`

### 6. Inconsistent system
- **Input:** `x + y = 1 ∧ x + y = 2`
- **Eliminate:** `y`
- **Expected:** `False`

### 7. Free eliminated variable
- **Input:** `x = 3 ∧ y + z = 1`
- **Eliminate:** `y`
- **Expected:** `x = 3`

### 8. Parameter-dependent consistency
- **Input:** `a y = 1 ∧ y = x`
- **Eliminate:** `y`
- **Expected:** `a x = 1`

## B. Polynomial equations

### 9. Line and circle
- **Input:** `x² + y² = 25 ∧ y = x + 1`
- **Eliminate:** `y`
- **Expected:** `x² + x - 12 = 0` (equivalently `(x + 4)(x - 3) = 0`)

### 10. Quadratic substitution
- **Input:** `x = y² ∧ z = y + 1`
- **Eliminate:** `y`
- **Expected:** `x = (z - 1)²`

### 11. Sum and difference of squares
- **Input:** `x² + y² = 10 ∧ x² - y² = 2`
- **Eliminate:** `y`
- **Expected over reals:** `x² = 6` (since then `y² = 4`)

### 12. Two powers of one variable
- **Input:** `x = t² ∧ y = t³`
- **Eliminate:** `t`
- **Expected over reals:** `y² = x³` (this implies `x ≥ 0`)

### 13. Ellipse projection (domain-sensitive)
- **Input:** `x² + y² = 1`
- **Eliminate:** `y`
- **Expected over reals:** `-1 ≤ x ≤ 1`
- **Caution:** The equation-only polynomial relation is `True`, which loses the real solvability restriction.

### 14. Quadratic and line
- **Input:** `y² = x ∧ y = 2x - 1`
- **Eliminate:** `y`
- **Expected:** `(2x - 1)² = x` (equivalently `4x² - 5x + 1 = 0`)

### 15. Product constraint
- **Input:** `xy = 6 ∧ y = x + 1`
- **Eliminate:** `y`
- **Expected:** `x² + x - 6 = 0`

### 16. Two quadratics with a shared variable
- **Input:** `y² = x + 1 ∧ y² = 2x - 3`
- **Eliminate:** `y`
- **Expected over reals:** `x = 4`

### 17. Zero-product branches
- **Input:** `xy = 0 ∧ y = x - 2`
- **Eliminate:** `y`
- **Expected:** `x = 0 ∨ x = 2`

### 18. Two eliminated variables, nonlinear
- **Input:** `x = u + v ∧ y = uv ∧ u = v`
- **Eliminate:** `u, v`
- **Expected:** `x² = 4y`

## C. Rational expressions and exceptional cases

### 19. Rational substitution
- **Input:** `x = 1/y ∧ y = z + 1` (with `y ≠ 0`)
- **Eliminate:** `y`
- **Expected:** `x(z + 1) = 1`

### 20. Cancellation must retain exclusions
- **Input:** `(y² - 1)/(y - 1) = x` (expression defined only when `y ≠ 1`)
- **Eliminate:** `y`
- **Expected over reals:** `x ≠ 2`
- **Why:** For `y ≠ 1`, the equation reduces to `x = y + 1`; the only candidate for `x = 2` would require the excluded `y = 1`.

### 21. Reciprocal pair
- **Input:** `xy = 1 ∧ y = x`
- **Eliminate:** `y`
- **Expected:** `x² = 1`

### 22. Parameter zero branch
- **Input:** `a y = a ∧ y = x`
- **Eliminate:** `y`
- **Expected:** `a(x - 1) = 0`, or `a = 0 ∨ x = 1`

## D. Unsatisfiable, underdetermined, and edge cases

### 23. No remaining variables
- **Input:** `x = 2 ∧ y = 3`
- **Eliminate:** `x, y`
- **Expected:** `True`

### 24. Contradiction after full elimination
- **Input:** `x = 2 ∧ x = 3`
- **Eliminate:** `x`
- **Expected:** `False`

### 25. One equation, one variable eliminated
- **Input:** `x + y = 5`
- **Eliminate:** `y`
- **Expected:** `True`

### 26. Degenerate coefficient with solvability constraint
- **Input:** `a y = b`
- **Eliminate:** `y`
- **Expected over reals:** `a ≠ 0 ∨ b = 0`
- **Why:** When `a = 0`, a solution exists only if `b = 0`.

### 27. Squared variable under real semantics
- **Input:** `y² = a`
- **Eliminate:** `y`
- **Expected over reals:** `a ≥ 0`
- **Expected over complex numbers:** `True`

### 28. Conjunction with a fixed variable
- **Input:** `x = 1 ∧ y² = z`
- **Eliminate:** `y`
- **Expected over reals:** `x = 1 ∧ z ≥ 0`

## E. Systems with disjunctions

### 29. Alternative branches
- **Input:** `(y = x + 1) ∨ (y = x - 1)`
- **Eliminate:** `y`
- **Expected:** `True`

### 30. Branching constraints
- **Input:** `(y = 1 ∧ x = y + 2) ∨ (y = -1 ∧ x = y + 2)`
- **Eliminate:** `y`
- **Expected:** `x = 3 ∨ x = 1`

## F. Higher-degree / algebraic relationships

### 31. Parametric parabola
- **Input:** `x = t + 1 ∧ y = t² + 2t`
- **Eliminate:** `t`
- **Expected:** `y = x² - 1`

### 32. Parametric cubic
- **Input:** `x = t² ∧ y = t⁴ + t²`
- **Eliminate:** `t`
- **Expected over reals:** `y = x² + x ∧ x ≥ 0`

### 33. Shared square and cube
- **Input:** `a = t² ∧ b = t³ ∧ c = t⁴`
- **Eliminate:** `t`
- **Expected over reals:** `b² = a³ ∧ c = a²`

### 34. Two circles
- **Input:** `x² + y² = 25 ∧ (x - 4)² + y² = 9`
- **Eliminate:** `y`
- **Expected over reals:** `x = 4` (with `y = ±3`)

### 35. Cubic with a linear link
- **Input:** `y³ - y = 0 ∧ x = y + 2`
- **Eliminate:** `y`
- **Expected:** `(x - 1)(x - 2)(x - 3) = 0`

## Suggested test assertions

For each case, test:

1. **Equivalence:** For sampled assignments of retained variables, the output agrees with the existence of an eliminated-variable assignment (subject to exact-domain semantics).
2. **Variable removal:** No eliminated variable appears free in the result.
3. **Canonical equivalence:** Expanded, factored, and reordered expressions are accepted as the same relation.
4. **Degenerate cases:** Zero coefficients, inconsistent equations, and rational denominator exclusions are handled.
5. **Domains:** Document whether the implementation performs elimination over reals, complex numbers, or only polynomial/algebraic constraints; these can yield different answers.
6. **Idempotence:** Eliminating an already-absent variable leaves a logically equivalent result.

## Implementation note

For polynomial **equations**, common approaches include substitution, Gaussian elimination (linear systems), resultants, and Gröbner bases with an elimination order. For exact **real projection** (particularly inequalities or missing real roots), quantifier elimination methods such as cylindrical algebraic decomposition may be needed. Rational equations require tracking denominator nonzero conditions; resultants alone are not sufficient for all cases.
