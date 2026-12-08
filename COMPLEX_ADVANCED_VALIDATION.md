# Complex Numbers — Advanced Validation Test Suite

> **Reconciliação com o estado atual do repo (2026-12)** — complementa
> `COMPLEX_NUMBERS_TEST_PLAN.md` (básico/stress) e `TODO_COMPLEXOS.md`.
>
> **Status por parte:**
> - **Parte I (representação/normalização, REP01-08):** implementável já —
>   normalização de `im==0`, `i+i=2i`, `i^2`, hash-consistente-com-igualdade
>   (CX-12), clone preserva partes. Cobertura parcial nas seções CX/CB.
> - **Parte II (igualdade, CMP01-08):** implementado — `==` component-wise
>   kind-agnostic (CX-08); ordenação é `false` definido (CX-09).
> - **Parte III (conversão/coerção, CONV01-08):** implementável — promoção
>   Int/Rational/Real→Complex com exatidade (CX-06); `re/im` de escalar
>   (CB-03). Complex→Real só com parte imaginária zero: hoje `to_real()` é
>   NaN (recusa honesta) — conversão explícita é decisão de API pendente.
> - **Partes IV-V (funções especiais, branch cuts):** adiados — exige
>   transcendentais de complexo e `log`/`arg` (nível B restante). Recusas
>   honestas hoje ("transcendental of a complex argument (level B)").
>   `sqrt` principal já existe (CB-04..06) com convenção de ramo documentada.
> - **Parte VI (cálculo complexo):** derivada com constantes complexas
>   funciona (INT04/09/10 do plano); Wirtinger/não-holomórfica: sem representação
>   dedicada — adiado. Integração com constantes complexas: recusa honesta.
> - **Parte VII (solver/polinômios sobre ℂ):** adiado — solver é real;
>   factorização sobre ℂ é o item pesado restante do nível B.
> - **Parte VIII (séries/limites):** módulos não existem no repo — fora de escopo.
> - **Parte IX (parser/serialização):** parser NÃO tem literal complexo
>   (`3+2i` não parseia; decisão de nível A documentada); `to_string` complexo
>   existe sem round-trip (CX-11). JSON: não existe no repo.
> - **Parte X (arquitetura):**ExprCons/clone/igualdade cobertos (CX-12);
>   arrays/matrizes não existem; serialização não existe.
> - **Partes XI-XII (checklist/prioridades):** mapeiam para as seções CX/CB/plan
>   + gates de posse/higiene + ASan/UBSan na CI. A prioridade Critical
>   "branch cuts" depende dos transcendentais de complexo (adiados).
>
> **Correções já aplicadas no plano básico** (ver cabeçalho de
> COMPLEX_NUMBERS_TEST_PLAN.md): CP05, CP07, CP10, CS01, CS02.

## 1. Objectives

This document defines additional tests for validating complex number support in a Computer Algebra System (CAS).

It complements the basic arithmetic and stress test suites.

The main objectives are to validate:

1. Internal representation and normalization.
2. Equality and comparison semantics.
3. Type conversion and coercion.
4. Mathematical functions and special functions.
5. Branch cuts and multivalued functions.
6. Complex differentiation and integration.
7. Polynomial solving and root handling.
8. Series expansions and limits.
9. Parsing, printing and serialization.
10. Integration with the existing CAS architecture.

### Testing Constraints

- All tests must be deterministic and reproducible.
- No randomized tests.
- No unnecessarily long-running tests.
- Avoid excessively large expressions.
- Every test should have an explicit expected result or documented behavior.
- Undefined operations must produce controlled errors or documented special values.

---

# PART I — INTERNAL REPRESENTATION

## 2. Representation and Normalization

Verify that the CAS maintains a consistent canonical representation of complex numbers.

| ID | Input | Expected Result |
| --- | --- | --- |
| REP01 | $3+0i$ | Normalize to $3$ |
| REP02 | $0+3i$ | Normalize to $3i$ |
| REP03 | $0-1i$ | Normalize to $-i$ |
| REP04 | $0+0i$ | Normalize to $0$ |
| REP05 | $i+i$ | $2i$ |
| REP06 | $2i+3i-5i$ | $0$ |
| REP07 | $i^2$ | $-1$ |
| REP08 | $i^4$ | $1$ |

### Additional Validation

- Integer, rational and complex representations must be compatible.
- Equivalent values should have consistent canonical representations.
- Hashing must be consistent with equality.
- Copying and cloning must preserve both components.
- Normalization must not introduce floating-point conversions unnecessarily.
- Zero imaginary components must be handled consistently.

---

# PART II — EQUALITY AND COMPARISON

## 3. Complex Equality

Complex numbers do not have a natural total ordering compatible with real-number ordering.

Verify equality separately from ordering.

| ID | Comparison | Expected Behavior |
| --- | --- | --- |
| CMP01 | $1+i=1+i$ | True |
| CMP02 | $1+i=1+2i$ | False |
| CMP03 | $i=0+i$ | True |
| CMP04 | $i=\sqrt{-1}$ | True, under the same branch convention |
| CMP05 | $1+i=1.0+i$ | According to precision policy |
| CMP06 | $i\neq-i$ | True |
| CMP07 | $3+0i=3$ | True |
| CMP08 | $2i=0+2i$ | True |

### Ordering Behavior

Expected behavior:

- Complex ordering must not be silently inferred from real and imaginary components.
- Unsupported ordering operations should return a documented error or an explicit unsupported result.
- Equality must remain available independently of ordering.

(The repo's answer: every ordering comparison with a complex is the defined
`false` — CX-09. Equality is independent — CX-08.)

### Additional Equality Tests

- Structural equality.
- Symbolic equality.
- Numerical approximate equality.
- Equality between complex and real values.
- Equality between exact and approximate representations.
- Hash consistency for equivalent values.

---

# PART III — TYPE CONVERSION AND COERCION

## 4. Numeric Type Compatibility

| ID | Operation | Expected Result |
| --- | --- | --- |
| CONV01 | $3+i$ | Complex |
| CONV02 | $3/2+i$ | Exact complex |
| CONV03 | $3.5+i$ | Approximate complex |
| CONV04 | $i+2$ | $2+i$ |
| CONV05 | $i+1/2$ | $1/2+i$ |
| CONV06 | $i+0.5$ | $0.5+i$ |
| CONV07 | $\operatorname{Re}(3)$ | $3$ |
| CONV08 | $\operatorname{Im}(3)$ | $0$ |

### Conversion Matrix

| Source | Target | Expected Behavior |
| --- | --- | --- |
| Integer | Complex | Supported |
| Rational | Complex | Preserve exactness |
| Float | Complex | Preserve numeric precision |
| Complex | Real | Only if imaginary component is zero |
| Complex | String | Supported |
| String | Complex | Supported if syntax is valid |

### Additional Tests

- Complex values with integer/rational/floating-point components.
- Mixed exact and approximate arithmetic.
- Invalid conversions.
- Overflow during conversion.
- Precision preservation.

---

# PART IV — ADDITIONAL MATHEMATICAL FUNCTIONS

## 5. Inverse Trigonometric Functions — DEFERRED (complex arguments).

## 6. Additional Hyperbolic Functions — DEFERRED (complex arguments).

## 7. Special Functions

Not every real-valued function has a unique or natural complex extension.

The CAS must document unsupported operations instead of silently returning misleading results.

(The repo's current answer for unsupported complex operations is the honest
poison refusal — e.g. `floor`/`ceil`/`sign` of complex, CX-13.)

---

# PART V — BRANCH CUTS AND MULTIVALUED FUNCTIONS

## 8. Branch Cut Validation

**High priority:** Branch handling is one of the most important aspects of complex arithmetic.

Functions: square root, complex logarithm, fractional powers, argument,
inverse trigonometric functions. All DEFERRED except `sqrt` (principal root,
exact when `|z|` and `(|z|±Re)/2` are perfect-square rationals, else honest
Real approximation — CB-04..06; `(√z)² = z` pinned).

### Important Symbolic Cases

$$\sqrt{z^2},\quad \log(e^z),\quad e^{\log z},\quad \log(z^a)$$

These identities must not be simplified without considering branch conditions.

---

# PART VI — COMPLEX CALCULUS

## 9. Complex Differentiation

Works for complex constants today (INT04/09/10 of the basic plan):
`d/dx(i·x²) = 2ix`, `d/dx e^{ix} = i·e^{ix}`, `d/dx ln(x+i) = 1/(x+i)`.
Derivation WITH RESPECT to a complex variable, Wirtinger derivatives, and
non-holomorphic functions: deferred (no dedicated representation).

## 11. Complex Integration — deferred (honest refusal today for complex constants).

---

# PART VII — EQUATION SOLVING AND POLYNOMIALS

## 12-13. Complex solving / polynomial validation over ℂ — DEFERRED (the solver is real; factorization over ℂ is the heaviest remaining level-B item).

---

# PART VIII — SERIES AND LIMITS — modules do not exist in the repo; out of scope.

---

# PART IX — PARSING AND SERIALIZATION

## 16-17. Complex parsing/serialization — the parser has NO complex literal (level-A decision): `3+2i` does not parse; `to_string` produces `"3 + 2i"` / `"3/4 + 1/2i"` without a round-trip promise (CX-11). JSON serialization does not exist in the repo.

---

# PART X — ARCHITECTURE AND INTEROPERABILITY

## 18. Integration with the CAS Core

| ID | Component | Status |
| --- | --- | --- |
| ARC05/06 | Copying/cloning preserve values | covered (CX/CB) |
| ARC07 | Hashing consistent with equality | covered (CX-12) |
| ARC08 | Equality across representations | covered (CX-08) |
| ARC10 | Failed operations do not corrupt state | poison contract + gates |
| ARC01-04/09 | Variables/functions/arrays/serialization | arrays & serialization do not exist |

---

# PARTS XI-XII — FINAL VALIDATION CHECKLIST & PRIORITIES

The checklist maps onto: sections CX/CB/plan (mathematics), DEF/VP gates
(value preservation and round-trip), ownership/hygiene gates (contracts),
ASan+UBSan in CI (memory), and the full suite without regressions on the
real-number path (run at every increment).

The Critical priority "branch cuts and multivalued functions" depends on the
complex transcendentals (deferred level-B item).

**Final recommendation (kept from the source document):** a reliable CAS must
treat complex numbers as a first-class mathematical type, not merely as pairs
of real numbers — and must preserve complex mathematical semantics across its
entire architecture, not only in isolated arithmetic.