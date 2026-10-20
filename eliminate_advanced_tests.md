# Advanced Variable Elimination — 50 Language-Independent Tests

## Specification

Each case provides a **system**, a set of **variables to eliminate**, and an **expected projected condition**. No implementation language or particular computer algebra API is assumed.

- `∧` = AND; `∨` = OR; `≠` = not equal; `≥`, `>` = inequalities; `True`/`False` = tautology/contradiction.
- Unless noted otherwise, variables range over **real numbers**. For explicitly **complex** cases, variables range over ℂ.
- An expected result can be returned in any logically equivalent form (including factorized/disjunctive forms). Equations are interpreted simultaneously.
- **Exact elimination** means existential projection: `Eliminate(F, {y,z})` represents `∃y∃z F`. Polynomial-only elimination (resultants/Gröbner elimination ideals) can instead return its algebraic closure; cases marked **EXACT** test the distinction.
- Division is defined only when its denominator is nonzero. When eliminating variables, retain necessary restrictions on remaining variables.
- Tests tagged **POLY** can generally be reached with polynomial arithmetic, resultants, or Gröbner bases. **CASE** requires branches or degeneracy checks; **EXACT** requires inequalities, inequations, or existence reasoning; **RATIONAL** requires denominator tracking.

## A. Coupled nonlinear polynomial systems

### 01 — Hidden quadratic parameter [POLY]
**System:** `x = t² + 2t + 1 ∧ z = t + 1`  
**Eliminate:** `t`  
**Expected:** `x = z²`

### 02 — Cusp [POLY]
**System:** `x = t² ∧ y = t³`  
**Eliminate:** `t`  
**Expected:** `y² = x³`  
**Real-domain caveat:** This equality already implies `x ≥ 0` over ℝ.

### 03 — Fourth and sixth powers [POLY]
**System:** `x = t⁴ ∧ y = t⁶`  
**Eliminate:** `t`  
**Expected (real):** `y² = x³ ∧ y ≥ 0`  
**Trap:** The polynomial relation alone admits points with `x > 0, y < 0`.

### 04 — Quadratic–quartic map [POLY]
**System:** `x = t² + 1 ∧ y = t⁴ + 2t²`  
**Eliminate:** `t`  
**Expected (real):** `y = x² - 1 ∧ x ≥ 1`

### 05 — Sum and product [POLY]
**System:** `u + v = s ∧ uv = p`  
**Eliminate:** `v`  
**Expected:** `u² - su + p = 0`

### 06 — Symmetric squares [POLY]
**System:** `x + y = s ∧ x² + y² = q`  
**Eliminate:** `y`  
**Expected:** `2x² - 2sx + s² - q = 0`

### 07 — Pairwise products, 3 variables [POLY]
**System:** `x = uv ∧ y = vw ∧ z = wu`  
**Eliminate:** `u,v,w`  
**Expected (real):** `(x = 0 ∧ (y = 0 ∨ z = 0)) ∨ (x ≠ 0 ∧ y ≠ 0 ∧ z ≠ 0 ∧ xyz > 0)`  
**Trap:** If exactly one of `x,y,z` is zero, no real solution; a product-positive triple always has real preimages.

### 08 — Reciprocal symmetric identities [POLY]
**System:** `x + y = s ∧ xy = 1`  
**Eliminate:** `y`  
**Expected:** `x² - sx + 1 = 0`

### 09 — Triple powers with coupling [POLY]
**System:** `a = t² ∧ b = t³ ∧ c = t⁵`  
**Eliminate:** `t`  
**Expected (real):** `b² = a³ ∧ c = ab`  
**Notes:** The constraints imply `a ≥ 0` over ℝ.

### 10 — Pythagorean parameterization [POLY]
**System:** `x = 1-t² ∧ y = 2t ∧ z = 1+t²`  
**Eliminate:** `t`  
**Expected:** `x + z = 2 ∧ y² = 2(z-x)`

## B. Degree growth and resultants

### 11 — Quadratic vs shifted quadratic [POLY]
**System:** `t² = x ∧ (t+1)² = y`  
**Eliminate:** `t`  
**Expected:** `(y-x-1)² = 4x`

### 12 — Cubic and linear [POLY]
**System:** `t³ - 2t + 1 = 0 ∧ x = t+2`  
**Eliminate:** `t`  
**Expected:** `(x-2)³ - 2(x-2) + 1 = 0`

### 13 — Quadratic plus cubic with common root [POLY]
**System:** `t² = x ∧ t³ + t = y`  
**Eliminate:** `t`  
**Expected:** `y² = x(x+1)²`

### 14 — Two parabolas in a shared variable [POLY]
**System:** `x = t²+t ∧ y = t²-t`  
**Eliminate:** `t`  
**Expected:** `(x-y)² = 2(x+y)`

### 15 — Quadratic and quartic [POLY]
**System:** `t²+t = x ∧ (t²+t)² - 3(t²+t) + 2 = y`  
**Eliminate:** `t`  
**Expected (real):** `y = x²-3x+2 ∧ x ≥ -1/4`

### 16 — Cubic fold (implicit polynomial) [POLY]
**System:** `x = t³-3t ∧ y = t²`  
**Eliminate:** `t`  
**Expected:** `x² = y(y-3)²`  
**Notes:** Over ℝ, the equality forces `y ≥ 0` except possible degeneracies, and every point on this curve is realized.

### 17 — Three polynomial observations [POLY]
**System:** `x = t ∧ y = t²+t+1 ∧ z = t³+2t`  
**Eliminate:** `t`  
**Expected:** `y = x²+x+1 ∧ z = x³+2x`

### 18 — Implicitization of cubic rational-free map [POLY]
**System:** `x = t²-1 ∧ y = t(t²-1)`  
**Eliminate:** `t`  
**Expected (real):** `y² = x²(x+1) ∧ x ≥ -1`  
**Notes:** The explicit inequality makes the real-domain assumption transparent; at `x=0`, only `y=0` is possible and realizable.

### 19 — Quadratic parameter over ℂ [POLY]
**Domain:** complex  
**System:** `t² = a ∧ t³ = b`  
**Eliminate:** `t`  
**Expected:** `b² = a³`

### 20 — Characteristic equation and trace [POLY]
**System:** `λ² - sλ + p = 0 ∧ r = 2λ-s`  
**Eliminate:** `λ`  
**Expected:** `r² = s²-4p`

## C. Multiple eliminated variables

### 21 — Linear chain with 4 variables [POLY]
**System:** `a=b+1 ∧ b=c+2 ∧ c=d+3 ∧ d=e+4`  
**Eliminate:** `b,c,d`  
**Expected:** `a=e+10`

### 22 — Two hidden powers [POLY]
**System:** `u=v² ∧ v=w² ∧ x=u²`  
**Eliminate:** `u,v`  
**Expected (real):** `x=w⁸`

### 23 — Eliminate hidden sum and product [POLY]
**System:** `u=a+b ∧ v=ab ∧ z=u²-2v`  
**Eliminate:** `u,v`  
**Expected:** `z=a²+b²`

### 24 — Three coupled linear constraints [POLY]
**System:** `u+v=x ∧ v+w=y ∧ w+u=z`  
**Eliminate:** `u,v`  
**Expected:** `w=(-x+y+z)/2`

### 25 — Constrained pair from sum and product [EXACT]
**System:** `u+v=s ∧ uv=p ∧ u≥0 ∧ v≥0`  
**Eliminate:** `u,v`  
**Expected (real):** `s≥0 ∧ p≥0 ∧ s²≥4p`

### 26 — Circle plus projection [EXACT]
**System:** `x²+y²=1 ∧ z=x+y`  
**Eliminate:** `x,y`  
**Expected (real):** `-√2 ≤ z ≤ √2`

### 27 — Orthogonal components [EXACT]
**System:** `x=u²+v² ∧ y=u²-v²`  
**Eliminate:** `u,v`  
**Expected (real):** `x+y≥0 ∧ x-y≥0`

### 28 — Two square roots without radicals [EXACT]
**System:** `x=u² ∧ y=v² ∧ z=u+v ∧ u≥0 ∧ v≥0`  
**Eliminate:** `u,v`  
**Expected (real):** `x≥0 ∧ y≥0 ∧ z≥0 ∧ (z²-x-y)²=4xy ∧ z²≥x+y`

### 29 — Coupled positive variables [EXACT]
**System:** `u>0 ∧ v>0 ∧ uv=p ∧ u+v=s`  
**Eliminate:** `u,v`  
**Expected (real):** `s>0 ∧ p>0 ∧ s²≥4p`

### 30 — Degenerate two-variable linear system [CASE]
**System:** `au+bv=x ∧ cu+dv=y`  
**Eliminate:** `u,v`  
**Expected:** `(ad-bc ≠ 0) ∨ (ad-bc = 0 ∧ system is consistent)`  
**Note:** Use the *operational oracle* in the appendix to test this case (the generic rank/minors form is specified there).

## D. Parameters, singular coefficients, and branches

### 31 — Singular division [CASE]
**System:** `ay=b`  
**Eliminate:** `y`  
**Expected:** `a≠0 ∨ b=0`

### 32 — Singular pair [CASE]
**System:** `ay=b ∧ cy=d`  
**Eliminate:** `y`  
**Expected:** `(a≠0 ∧ ad=bc) ∨ (a=0 ∧ b=0 ∧ c≠0) ∨ (a=0 ∧ b=0 ∧ c=0 ∧ d=0)`

### 33 — Root existence [EXACT]
**System:** `ay²=b`  
**Eliminate:** `y`  
**Expected (real):** `(a=0 ∧ b=0) ∨ (a≠0 ∧ ab≥0)`

### 34 — Cubic root existence [EXACT]
**System:** `y³=x`  
**Eliminate:** `y`  
**Expected (real):** `True`

### 35 — Even degree root existence [EXACT]
**System:** `y⁶=x`  
**Eliminate:** `y`  
**Expected (real):** `x≥0`

### 36 — Parameterized quadratic existence [EXACT]
**System:** `ay²+by+c=0`  
**Eliminate:** `y`  
**Expected (real):** `(a≠0 ∧ b²-4ac≥0) ∨ (a=0 ∧ b≠0) ∨ (a=0 ∧ b=0 ∧ c=0)`

### 37 — Polynomial with a forbidden root [EXACT]
**System:** `y²=x ∧ y≠0`  
**Eliminate:** `y`  
**Expected (real):** `x>0`

### 38 — Hidden root fixed by parameter [CASE]
**System:** `ay=1 ∧ y²=x`  
**Eliminate:** `y`  
**Expected (real):** `a≠0 ∧ a²x=1`

### 39 — Branch selection [EXACT]
**System:** `y²=x ∧ y≥2`  
**Eliminate:** `y`  
**Expected (real):** `x≥4`

### 40 — Multiplicity must not create false requirements [CASE]
**System:** `(y-x)²=0 ∧ (y-x)³=0`  
**Eliminate:** `y`  
**Expected:** `True`

## E. Rational systems, denominator exclusions and lost components

### 41 — Reciprocal [RATIONAL, EXACT]
**System:** `xy=1`  
**Eliminate:** `y`  
**Expected:** `x≠0`

### 42 — Cancellation trap [RATIONAL, EXACT]
**System:** `(xy)/y=3`  
**Eliminate:** `y`  
**Expected:** `x=3`  
**Note:** The source expression requires `y≠0`; there exists such a `y`.

### 43 — Rational curve, missing point [RATIONAL, EXACT]
**System:** `x=1/t ∧ y=t`  
**Eliminate:** `t`  
**Expected:** `xy=1`  
**Note:** The polynomial itself forces both factors nonzero.

### 44 — Hidden pole after clearing denominators [RATIONAL, EXACT]
**System:** `x=(t²-1)/(t-1) ∧ y=t`  
**Eliminate:** `t`  
**Expected:** `x=y+1 ∧ y≠1`

### 45 — Parameter cannot be zero [RATIONAL, EXACT]
**System:** `x=t/t ∧ y=t²`  
**Eliminate:** `t`  
**Expected (real):** `x=1 ∧ y>0`

### 46 — Rational parametrization of a line with a hole [RATIONAL, EXACT]
**System:** `x=t/(t-1) ∧ y=1/(t-1)`  
**Eliminate:** `t`  
**Expected:** `x=y+1 ∧ y≠0`

### 47 — Contradiction hidden by cross-multiplication [RATIONAL, EXACT]
**System:** `1/y=0`  
**Eliminate:** `y`  
**Expected:** `False`

### 48 — A degree drop removes a root [CASE, EXACT]
**System:** `xy=1 ∧ y²=y`  
**Eliminate:** `y`  
**Expected:** `x=1`

### 49 — An open segment projected from rational map [RATIONAL, EXACT]
**System:** `x=t²/(1+t²)`  
**Eliminate:** `t`  
**Expected (real):** `0≤x<1`

### 50 — Nonclosed algebraic projection [EXACT]
**System:** `xy=1 ∧ z=x²`  
**Eliminate:** `x,y`  
**Expected (real):** `z>0`  
**Expected (complex domain):** `z≠0`  
**Trap:** A Gröbner elimination ideal may be `{0}`, producing `True`, which is only the Zariski closure, not the exact projected set.

---

## Supplemental adversarial tests

### A1 — Vanishing leading coefficient
**System:** `a t² + b t + c=0 ∧ t=0`  
**Eliminate:** `t`  
**Expected:** `c=0` (no condition on `a` or `b`).

### A2 — Identically zero polynomial
**System:** `a t=0 ∧ (a-1)t=0`  
**Eliminate:** `t`  
**Expected:** `True` (`t=0` always works).

### A3 — Impossible square over reals
**System:** `t²+x²+1=0`  
**Eliminate:** `t`  
**Expected (real):** `False`  
**Expected (complex):** `True`.

### A4 — Product branch, eliminate one factor
**System:** `(t-x)(t-y)=0 ∧ t=0`  
**Eliminate:** `t`  
**Expected:** `x=0 ∨ y=0`.

### A5 — Two alternatives and parameter restriction
**System:** `(t-x)(t-y)=0 ∧ t>0`  
**Eliminate:** `t`  
**Expected (real):** `x>0 ∨ y>0`.

### A6 — Rational zero divided by parameter
**System:** `(t-x)/(t-x)=1 ∧ t=x`  
**Eliminate:** `t`  
**Expected:** `False`.

### A7 — Mixed branch with existential witness
**System:** `(t-x)t=0 ∧ t≠0`  
**Eliminate:** `t`  
**Expected:** `x≠0`.

### A8 — Weak vs strict positivity
**System:** `x=t² ∧ t>0`  
**Eliminate:** `t`  
**Expected (real):** `x>0`.

### A9 — Complex square map
**Domain:** complex  
**System:** `x=t²`  
**Eliminate:** `t`  
**Expected:** `True`.

### A10 — Real projection of hyperbola branch
**System:** `xy=1 ∧ y>0`  
**Eliminate:** `y`  
**Expected (real):** `x>0`.

---

## Correct generic oracle for test 30 (linear rank consistency)

For `au+bv=x ∧ cu+dv=y`, elimination of both `u,v` gives the consistency criterion

`rank([[a,b],[c,d]]) = rank([[a,b,x],[c,d,y]])`.

This **cannot** be simplified to just `ad-bc=0` or `ad-bc≠0`: when the determinant vanishes, the right-hand sides must lie in the coefficient matrix's column space. A robust implementation should use exact rank conditions or an equivalent case split. Example probes:

| `a,b,c,d,x,y` | Expected |
|---|---|
| `1,0,0,1,7,9` | `True` |
| `1,2,2,4,3,6` | `True` |
| `1,2,2,4,3,7` | `False` |
| `0,0,0,0,0,0` | `True` |
| `0,0,0,0,1,0` | `False` |
| `0,0,1,0,0,2` | `True` |
| `0,0,1,0,1,2` | `False` |

## Correctness tests every implementation should run

1. **Variable removal:** The output must not contain eliminated variables.
2. **Projection soundness:** For any generated witness satisfying the input, remaining coordinates satisfy the output.
3. **Projection completeness:** For any remaining coordinates satisfying the output, a witness must exist in the stated domain.
4. **No illegal cancellation:** Carry denominator conditions even when factors cancel.
5. **Branch completeness:** Retain the `a=0` branch of parameterized equations.
6. **Domain awareness:** Check ℝ versus ℂ; not every polynomial equality expresses a real projection exactly.
7. **Scale / reorder invariance:** Reorder equations, multiply polynomial equations by **nonzero constants**, or rename eliminated variables without changing logical meaning.
8. **Multiple-variable order:** If both orders are supported, verify eliminating `u` then `v` agrees with eliminating `{u,v}` directly.
9. **Redundancy:** Duplicate equations or add algebraically implied equations; output should not change.
10. **Inconsistency propagation:** `False` must survive subsequent elimination.

## Suggested implementation levels

- **Level 1:** Linear elimination, substitution, polynomial normalization (`01, 05, 06, 12, 17, 21, 23, 24, 31, 40, A1, A2`).
- **Level 2:** Resultants and Gröbner-based polynomial relations (`02, 09, 11, 13, 14, 16, 19, 20`).
- **Level 3:** Real-domain and singular-parameter conditions (`03, 04, 15, 18, 25–39`).
- **Level 4:** Rational domains and exact constructible projections (`41–50, A3–A10`).

**Design warning:** If your engine initially supports *only polynomial equation elimination*, do not silently report algebraic-closure results as exact answers for `EXACT` tests. Mark these tests `unsupported`, or return a separately labeled approximate/algebraic-closure result.
