# TODO: Polynomial Subsystem Improvements

This file tracks technical debt and required algorithmic improvements for the `algebra::detail::polynomial` and `poly_ops` subsystems.

## 1. Critical: Multivariate GCD and Division
**Issue:** The current long-division algorithm (`detail::poly_ops::divide`) and Euclidean GCD (`detail::poly_ops::gcd`) in `src/polynomial/polynomial_ops.cpp` are strictly univariate by mathematical design, but operate on a global lexicographically-ordered `CoefficientMap` of multivariate monomials. 
**Symptoms:** 
- Pseudo-division on multivariates often terminates prematurely when the global leading term of the remainder is not cleanly divisible by the divisor's leading term (even if other permutations would divide perfectly). 
- `gcd` returns trivial `1` for multivariates (e.g., `cancel_checked((x^2+2xy+y^2)/(x+y))` fails to cancel).
- A fallback `if (q.empty()) return 1;` prevents hangs but masks the algorithmic deficiency.
**Action Items:**
- [ ] Implement a recursive univariate representation `(Q[y, ...])[x]` for multivariate division.
- [ ] Upgrade the `gcd` algorithm to Subresultant Pseudo-Remainder Sequences (PRS) or Brown's Algorithm to compute exact multivariate GCDs without rational coefficient swell.

## 2. Robustness: Exception Safety and Division by Zero
**Issue:** `polynomial_divide` explicitly throws `std::runtime_error` when the divisor simplifies to zero polynomial (`mb.empty()`).
**Symptoms:** Exposes the symbolic pipeline to hard crashes if an untrusted AST dynamically simplifies to zero during the extraction phase.
**Action Items:**
- [ ] Replace `throw std::runtime_error{"polynomial_divide: zero divisor"};` in `src/polynomial/polynomial_ops.cpp` with a graceful failure path (e.g., returning the original trees un-divided).

## 3. Robustness: Unbounded Exponentiation
**Issue:** Binary exponentiation in `try_to_polynomial` (`E::Op::Pow`) bounds loop conditions by `max_monomials` and `max_degree`, but `simplify` explicitly passes `0` (unbounded).
**Symptoms:** Computing `(w + x + y + z)^50` expands the dense polynomial combinatorially, leading to potential `OOM` or `TimeOut` before any `int64_t` bounds overflow.
**Action Items:**
- [ ] Enforce a hard fallback maximum limit on `CoefficientMap` size inside `try_to_polynomial` or `safe_pow` even when `max_monomials == 0`, to ensure untrusted inputs degrade to `Unknown` instead of hanging the thread.

## 4. Code Quality: Ignored `[[nodiscard]]` Returns
**Issue:** Unchecked results of overflow-guarded arithmetic during division.
**Symptoms:** Build logs contain warnings regarding `polynomial::add_term` ignored returns in `polynomial_ops.cpp`.
**Action Items:**
- [ ] Add explicit checks and `break`/`return std::nullopt` (or `{}`) when `add_term` returns false during `poly_ops::divide`.

## 5. Integration: Advanced Elementary Factorization
**Issue:** The newly implemented elementary simplification engine (Phase 5) relies heavily on quotient cancellations (e.g., handling complex identities disguised as multivariate fractions). Currently, the lack of a proper multivariate GCD (Item 1) forces the engine to bypass deeper structural simplification where polynomials share non-trivial multivariate roots.
**Symptoms:** Identifications like `cancel_checked((4a+2b)/(2a+b)) -> 2` work via simple scalar extraction, but full multivariate polynomial reduction (e.g. `(x^2 + 2xy + y^2)/(x+y) -> x + y` and subsequent substitutions in Cramer's Rule or inverse trigonometric chains) remains opaque. 
**Action Items:**
- [ ] Re-run the integration tests of `solve_system` (Cramer's Rule fractions) and advanced trigonometric simplifications post-Item 1 (Multivariate GCD) resolution to verify the engine handles deep multivariate factoring properly.
