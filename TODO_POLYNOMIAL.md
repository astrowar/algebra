# TODO: Polynomial Subsystem Improvements

This file tracks technical debt and required algorithmic improvements for the `algebra::detail::polynomial` and `poly_ops` subsystems.

## 1. Multivariate GCD and Division

### 1a. Monomial order — **DONE (2026-10-23, ISSUES.md R31)**
**Was:** `CoefficientMap` used the default `std::less<Monomial>`, i.e. lexicographic comparison of the exponent maps. That is **not translation invariant** — `{y:2} > {x:2}` but multiplying both by `x` gives `{x:1,y:2} < {x:3}` — so the "leading term" long division repeatedly recomputes had no stable meaning, and division of an exact divisor stalled on a nonzero remainder. `gcd` then read the stall as "nothing in common" and returned `1`.

**Now:** the map carries a graded reverse lexicographic comparator (`MonomialLess`), alphabetical name order as the variable priority (`x ≻ y ≻ z`). Grevlex is a well order and translation invariant, so a single divisor is a Gröbner basis of the ideal it generates: the remainder is empty exactly when the division is exact. `from_polynomial` presents the highest monomial first to match the rest of the system.

**Measured (2026-10-23) — the ordering part is closed:**
```
polynomial_gcd(x^2+2xy+y^2, x+y)  ->  x + y           (was 1)
polynomial_gcd(x^2-y^2, x-y)       ->  x - y           (was 1)
polynomial_gcd((x+y)^3, x+y)       ->  x + y           (was 1)
polynomial_gcd(x^4-1, x^2-1)       ->  x^2 - 1         (was -1 + x^2)
polynomial_gcd(x^2*y+x*y^2, x*y)   ->  x * y           (was 1)
cancel_checked((x^2-y^2)/(x-y))    ->  x + y  guard x-y  (was changed=false)
cancel_checked((x^4-1)/(x^2-1))    ->  x^2 + 1  guard x^2-1
```
and genuinely-coprime pairs stay `1` (`x^3+x+1 / x+1`, `x^2+1 / x+1`). Pinned by the PV
suite in `tests/expression_formula_tests.cpp`, which pins the exact `q`/`r`/`gcd` answers
because a value oracle cannot see this class of defect (the value is unchanged before and
after; only *which factor is found* changes).

### 1b. The GCD loop is not a GCD algorithm over `ℚ[x,y]` — **STILL OPEN**
**Issue:** with the ordering fixed, `detail::poly_ops::divide` / `gcd` (`src/polynomial/polynomial_ops.cpp`) are sound — the returned gcd divides both sides (pinned by `PV the gcd divides both sides`) — but the Euclid loop over *multivariate* division is not complete. It returns `1` whenever one division step's leading term is not divisible by the divisor's leading term, even when a real common factor exists.

**Measured (2026-10-23) — these still return `1` (true factor in parentheses):**
```
polynomial_gcd(x^2*y+x*y^2, x^2-y^2)     ->  1     (true: x + y)
polynomial_gcd(x^4-y^4, x^3-y^3)         ->  1     (true: x + y)
polynomial_gcd(x^2-y^2, x^2+2xy+y^2)     ->  1     (true: x + y)
cancel_checked((x^4-y^4)/(x^3-y^3))       ->  changed = false
```
`check_equality` still decides `(x^2+2xy+y^2)/(x+y) == x+y` under `CommonDomain` via the
cross product `P1Q2 - P2Q1`, which never needs a GCD — so the equality suite stays green
while every *value-producing* pipeline that reads the gcd is bounded by it.

**Action Items:**
- [ ] Implement a recursive univariate representation `(Q[y, ...])[x]` for multivariate division.
- [ ] Upgrade the `gcd` algorithm to Subresultant Pseudo-Remainder Sequences (PRS) or Brown's Algorithm to compute exact multivariate GCDs without rational coefficient swell. Until then, a `polynomial_gcd` of `1` means "found nothing common", **not** "coprime".

## 2. Robustness: Exception Safety and Division by Zero — **DONE (2026-10-22)**
`polynomial_divide` used to throw `std::runtime_error{"polynomial_divide: zero divisor"}`,
aborting the pipeline when an untrusted AST simplified the divisor to zero — a
mathematical refusal, not a use error, so it contradicted the contract in `README.md`
("mathematical incompleteness is reported, never thrown").

**Now:** `divide_maps` (`src/polynomial/polynomial_ops.cpp`) returns `std::nullopt` for
every refusal (non-polynomial side, coefficient overflow, zero divisor) and the public
functions report it:
- `polynomial_divide` → the two expanded inputs come back unchanged;
- `polynomial_remainder` → the dividend comes back unchanged (documented in
  `include/algebra/polynomial/polynomial_ops.hpp`).

```
polynomial_divide(x, x-x, "x")     -> (x | x-x)        no exception
polynomial_remainder(x^2, x-x)     -> x^2              no exception
polynomial_divide(x^2-1, x-1, "x") -> (1 + x | 0)      unchanged behaviour
polynomial_remainder(x^2+1, x+1)   -> 2                unchanged behaviour
```
Covered by ROB-06 in `tests/expression_robustness_tests.cpp`.

**Remaining:** the same audit for the other `throw std::runtime_error` sites
(`src/derivative/derivative.cpp:128` for `fact(f(x))`, `solve_system` for n×n) belongs to
`TODO_CAPACIDAD.md`; `TODO_ROBUSTEZ_E_HIGIENE.md` §1 tracks the audit.

## 3. Robustness: Unbounded Exponentiation — **DONE (2026-10-22)**

**Was:**
**Issue:** Binary exponentiation in `try_to_polynomial` (`E::Op::Pow`) bounds loop conditions by `max_monomials` and `max_degree`, but `simplify` explicitly passes `0` (unbounded).
**Symptoms:** Computing `(w + x + y + z)^50` expands the dense polynomial combinatorially, leading to potential `OOM` or `TimeOut` before any `int64_t` bounds overflow. `try_to_polynomial` defaults to `max_monomials = 0, max_degree = 0` (`include/algebra/polynomial/polynomial.hpp:30`) and the guard is `if (max_monomials > 0 && …)` (`src/polynomial/polynomial.cpp:23`), so `0` really means *no bound at all*.

**Measured on `HEAD` (2026-10-21):**
```
expand((w+x+y+z)^20)   ->   9.8 s, 58909 chars of output
expand((x+y+z+w)^100)  ->   returned un-expanded (347 ms)
expand((x+1)^400)      ->   returned un-expanded
```
The limits existed but were inconsistent: a moderate multivariate blow-up cost ~10 s
while a larger one silently bailed out.

**Now:** the ceiling is a library constant, not a caller courtesy
(`include/algebra/core/limits.hpp`, aliased at `<algebra/limits.hpp>`):
- `try_to_polynomial(e, out)` with a non-positive `max_monomials` / `max_degree` now means
  *"use `kDefaultMaxMonomials` (4096) / `kDefaultMaxPolyDegree` (4096)"* — never "no bound"
  (`src/polynomial/polynomial.cpp`). Callers that want a different bound (the equality
  tiers, via `ResourceLimits::max_poly_monomials`) still pass it explicitly.
- The `Pow` extraction checks the bounds **at every binary-exponentiation step**, so a
  runaway exponent stops instead of paying for the full map first.
- `expand()` is stricter than extraction: a `Pow` only goes through the polynomial backend
  when the result stays under `kMaxExpandMonomials` (1024), and the Add/Mul distribution is
  capped by `kMaxExpandSteps` (100 000). Exceeding either leaves the power / an un-distributed
  product standing — a partial expansion is still an equivalent expression.

```
expand((w+x+y+z)^20)      ->  (w + x + y + z)^20   (was 9.8 s / 58 909 chars)
expand((x+y+z+w)^100)     ->  (x + y + z + w)^100  (was 347 ms of wasted work)
expand((x+1)^100)         ->  101 terms            (still expands: under the ceiling)
try_to_polynomial((x+y+z+w)^30)            -> false (5456 monomials > 4096)
try_to_polynomial((x+y+z+w)^30, 1<<20)     -> true, 5456 monomials
```
Covered by ROB-01/02/03 in `tests/expression_robustness_tests.cpp`.

**Remaining:** making the *bigger* expansions actually complete (multivariate Pow
expansion under a budget, `ExpandAll`) is capability work — `TODO_FUNCOES_CAS.md`,
`TODO_CAPACIDAD.md` §1. Nothing here changes what the engine can prove; it changes what
it is willing to spend.

## 4. Code Quality: Ignored `[[nodiscard]]` Returns — **DONE (2026-10-22)**

**Was:**
**Issue:** Unchecked results of overflow-guarded arithmetic — `add_term` *is* the overflow guard, and its verdict is discarded.
**Symptoms:** `cmake --build build` emits **35 warnings**, of which **19 are `-Wunused-result`** on `polynomial::add_term`:
```
tests/expression_overflow_tests.cpp  19
src/manipulation/apart_1.cpp          4
src/manipulation/apart_3.cpp          1
src/manipulation/factor_terms.cpp     1
src/manipulation/horner.cpp           1
src/polynomial/polynomial_ops.cpp     2   (divide: lines 55, 59)
```

**Now: the tree builds with zero warnings** (`gcc-14 -Wall -Wextra -Wvla -Wformat=2
-Wcast-qual`), and `-Werror` is available as `-DALGEBRA_WERROR=ON` and used by CI
including an ASan/UBSan configuration.

- `poly_ops::divide`: an `add_term` refusal now clears the quotient and returns the
  remaining dividend — an aborted expansion is read as "nothing proved", and the GCD loop
  reads the empty quotient as "stop" (documented in `polynomial_ops.hpp`).
- Same treatment in `apart_1.cpp` (divisor build / factor build), `apart_3.cpp`
  (numerator build → fraction left undecomposed), `factor_terms.cpp` (sum left expanded),
  `horner.cpp` (nesting abandoned).
- Stale `inline std::string skey(const Expr&);` declaration deleted.
- `-Wunused-but-set-variable` in `tests/expression_overflow_tests.cpp` was a symptom of a
  worse problem: those blocks were guarded by `assert()`, which `-DNDEBUG` compiles out of
  every Release build. The expression suite now uses `TEST_ASSERT` (always live, reports
  through `test::check`) — see `TODO_ROBUSTEZ_E_HIGIENE.md` §6.

**Remaining:** `-Wshadow` is deliberately not enabled yet (193 pre-existing shadowings:
`Real`, `var`, `e`). The sweep is a hygiene follow-up, not a flag flip.

## 5. Integration: Advanced Elementary Factorization
**Issue:** The newly implemented elementary simplification engine (Phase 5) relies heavily on quotient cancellations (e.g., handling complex identities disguised as multivariate fractions). Currently, the lack of a complete multivariate GCD (Item 1b) forces the engine to bypass deeper structural simplification where polynomials share non-trivial multivariate roots. The ordering half (1a) is now fixed, so single-factor divisors cancel; the loop still misses a factor it could reach by another permutation, which is the remaining opacity.
**Symptoms:** Identifications like `cancel_checked((4a+2b)/(2a+b)) -> 2` work via simple scalar extraction, but full multivariate polynomial reduction (e.g. `(x^2 + 2xy + y^2)/(x+y) -> x + y` and subsequent substitutions in Cramer's Rule or inverse trigonometric chains) remains opaque. 
**Action Items:**
- [ ] Re-run the integration tests of `solve_system` (Cramer's Rule fractions) and advanced trigonometric simplifications post-Item 1b (Multivariate GCD) resolution to verify the engine handles deep multivariate factoring properly.
