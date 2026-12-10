# Complex Numbers — Validação unificada do módulo

> **Unificação 2026-12**: fusão de `COMPLEX_NUMBERS_TEST_PLAN.md` (testes
> funcionais/stress, IDs C*) com `COMPLEX_ADVANCED_VALIDATION.md` (validação
> avançada, IDs REP/CX/CB…e afins) num único documento canônico do módulo —
> eram complementares e cada um declarava o outro como companheiro. O tracker
> vivo do nível A/B continua em `TODO_COMPLEXOS.md`; os preâmblos originais
> (correções matemáticas verificadas e status por parte) seguem intactos abaixo.

# Complex Numbers — Comprehensive Test & Stress Test Suite

> **Reconciliação com o estado atual do repo (2026-12)** — ver também
> `TODO_COMPLEXOS.md`.
>
> **Correções matemáticas verificadas independentemente** (antes de codar
> qualquer teste; valores confirmados contra `std::complex<double>` e contra
> a biblioteca):
> - CP05: `(1+i)^10 = 32i`, **não** `-16i` ((1+i)^8 = 16, ×(1+i)² = ×2i)
> - CP07: `(1+i)^-10 = -i/32`, **não** `i/32` (1/(32i) = -i/32)
> - CP10: `(2+3i)^5 = 122 - 597i`, **não** `-597 - 122i` (componentes trocadas)
> - CS01: `i²+i⁴+i⁶+i⁸ = 0`, **não** `-1` (-1+1-1+1)
> - CS02: `(1+i)² - 2i = 0`, **não** `1` (2i - 2i)
>
> **Status por seção:**
> - §2 CA, §3, §4 CD, §5 CP (inteiros), §6 CR, §7 CM (parcial), §11 CS,
>   §13 INT (parcial), §14 EA (exato), boundary de §20: **implementados**
>   (seção de testes `run_complex_plan`, IDs do plano nos labels).
> - §8 CT, §9 HF, §10 CE (transcendentais de complexo): **adiados** —
>   recusa honesta hoje ("transcendental of a complex argument (level B)").
> - §5 CP08/CP09 (expoentes fracionários), §7 CM08-10 (`arg`), §11 CS03/04/
>   08-10 (símblicos com conj), §12 (alguns), §13 INT02/05/06/07/08
>   (factorization over ℂ, integration/solve com constantes complexas,
>   limits): **adiados** — exige features ainda não construídas.
> - §15 EM, §17 EX, §18 NP, §19 TR, §21 PS: estress — o repo já tem tetos
>   honestos (limits.hpp, too_deep, budgets); os testes do plano usam
>   versões pequenas e determinísticas (§16 DR reduzido).
> - §20 HI (bigint 10^500): **fora de escopo** — NumValue é int64/Rational/
>   double; o teste pinado é a degradação honesta (overflow → poison).
> - §22 resource limits: o repo já os tem (core/limits.hpp + RewriteStop +
>   Equal budget) — não há "ComplexityLimitExceeded" novo a criar.

## 1. Objectives

This test suite validates the complex number implementation in a Computer Algebra System (CAS).

The objectives are to verify:

1. Mathematical correctness.
2. Integration with existing mathematical functions.
3. Symbolic simplification.
4. Numerical precision and stability.
5. Expression tree management.
6. Memory consumption.
7. Handling of pathological expressions.
8. Protection against excessive computational complexity.

**Testing constraints:**

- No randomized tests.
- No long-running benchmarks.
- No tests requiring millions of operations.
- Every test must be deterministic and reproducible.
- Resource-intensive tests must have configurable limits and execution timeouts.

---

# PART I — FUNCTIONAL TESTS

## 2. Basic Complex Arithmetic

| ID | Expression | Expected Result |
| --- | --- | --- |
| CA01 | $(3+2i)+(1-4i)$ | $4-2i$ |
| CA02 | $(3+2i)-(1-4i)$ | $2+6i$ |
| CA03 | $(3+2i)(1-4i)$ | $11-10i$ |
| CA04 | $(3+2i)/(1-4i)$ | $-5/17+14i/17$ |
| CA05 | $-(3+2i)$ | $-3-2i$ |
| CA06 | $(3+2i)^2$ | $5+12i$ |
| CA07 | $i+i$ | $2i$ |
| CA08 | $i^2$ | $-1$ |
| CA09 | $1/i$ | $-i$ |
| CA10 | $(1+i)(1-i)$ | $2$ |
| CA11 | $5+0i$ | $5$ |
| CA12 | $0+0i$ | $0$ |
| CA13 | $(2+3i)+(-2-3i)$ | $0$ |

(CA01–CA06 are pinned by section CX-01; the plan suite adds CA07 onward.)

## 3. Algebraic Properties

Verify the following identities using symbolic complex expressions:

$$a+b=b+a,\ ab=ba,\ (a+b)+c=a+(b+c),\ (ab)c=a(bc),\ a(b+c)=ab+ac,$$
$$a+0=a,\ a\cdot1=a,\ a+(-a)=0,\ a(1/a)=1\ (a\neq0).$$

(Pinned by section CX-07 on fixed values; property-based/randomized variants
are excluded by the testing constraints above.)

## 4. Complex Multiplication and Division

| ID | Expression | Expected Result |
| --- | --- | --- |
| CD01 | $(a+bi)(c+di)$ | $(ac-bd)+(ad+bc)i$ |
| CD02 | $(a+bi)/(c+di)$ | Correct rationalized result |
| CD03 | $(1+i)/(1-i)$ | $i$ |
| CD04 | $(1-i)/(1+i)$ | $-i$ |
| CD05 | $(3+4i)/(3-4i)$ | $(-7+24i)/25$ |
| CD06 | $(a+bi)/(a-bi)$ | Correct symbolic result |
| CD07 | $(10^{20}+i)/(10^{20}-i)$ | Numerically stable result |
| CD08 | $(10^{-20}+i)/(10^{-20}-i)$ | Numerically stable result |

Test division by zero separately and verify the CAS's documented error semantics.

## 5. Complex Powers

| ID | Expression | Expected Result |
| --- | --- | --- |
| CP01 | $i^{1000}$ | $1$ |
| CP02 | $i^{1001}$ | $i$ |
| CP03 | $i^{1002}$ | $-1$ |
| CP04 | $i^{1003}$ | $-i$ |
| CP05 | $(1+i)^{10}$ | $32i$ *(plano original dizia -16i; corrigido)* |
| CP06 | $(1+i)^{20}$ | $-1024$ |
| CP07 | $(1+i)^{-10}$ | $-i/32$ *(plano original dizia i/32; corrigido)* |
| CP08 | $(-1)^{1/2}$ | $i$, principal value *(adiado: expoente fracionário)* |
| CP09 | $i^{1/2}$ | $(1+i)/\sqrt{2}$ *(adiado: expoente fracionário)* |
| CP10 | $(2+3i)^5$ | $122-597i$ *(plano original dizia -597-122i; corrigido)* |

Additional cases: positive/negative integer exponents (implemented; fractional
exponents deferred), negative real bases, zero powers.

## 6. Complex Roots

| ID | Expression | Expected Result |
| --- | --- | --- |
| CR01 | $\sqrt{-1}$ | $i$ |
| CR02 | $\sqrt{-4}$ | $2i$ |
| CR03 | $\sqrt{-9}$ | $3i$ |
| CR04 | $\sqrt{3+4i}$ | $2+i$ |
| CR05 | $\sqrt{3-4i}$ | $2-i$ |
| CR06 | $\sqrt{-16-30i}$ | $3-5i$ |
| CR07 | $\sqrt{100i}$ | $\sqrt{50}(1+i)$ *(Real approximation: 50 is not a perfect square)* |
| CR08 | $\sqrt{-100}$ | $10i$ |

Verify $(\sqrt z)^2=z$ and principal-root conventions.

## 7. Conjugate, Modulus and Argument

| ID | Test | Expected Behavior |
| --- | --- | --- |
| CM01 | $\overline{\overline z}$ | $z$ *(symbolic: adiado; numérico: implementado)* |
| CM02 | $z\overline z$ | $a^2+b^2$ |
| CM04 | $\overline{z+w}$ | $\overline z+\overline w$ *(symbolic: adiado)* |
| CM05 | $\overline{zw}$ | $\overline z\overline w$ *(symbolic: adiado)* |
| CM08 | $\arg(1+i)$ | $\pi/4$ *(adiado: sem função arg)* |
| CM09 | $\arg(-1+i)$ | $3\pi/4$ *(adiado)* |
| CM10 | $\arg(-1-i)$ | $-3\pi/4$ *(adiado)* |

Modulus works (|3+4i| = 5, CX-14); argument deferred (no function).

## 8. Complex Trigonometric Functions — DEFERRED (level B): honest refusal today.

## 9. Hyperbolic Functions — DEFERRED (level B): honest refusal today.

## 10. Complex Exponential and Logarithm — DEFERRED (level B): honest refusal today.

---

# PART II — SYMBOLIC INTEGRATION

## 11. Complex Symbolic Simplification

| ID | Expression | Expected Result |
| --- | --- | --- |
| CS01 | $i^2+i^4+i^6+i^8$ | $0$ *(plano original dizia -1; corrigido)* |
| CS02 | $(1+i)^2-2i$ | $0$ *(plano original dizia 1; corrigido)* |
| CS05 | $(x+i)(x-i)$ | $x^2+1$ |
| CS06 | $(x+i)^2$ | $x^2+2ix-1$ |
| CS03/04/07/08/09/10 | symbolic conj/Re/Im | adiado (sem regras estruturais de conj) |

## 12–21. Nested/Stress/Precision/Bigint/Pathological

Executed at reduced, deterministic sizes where feasible (see
`run_complex_plan`); bigint (§20 HI) is out of scope (int64/Rational/double —
the pinned behaviour is the honest overflow refusal). The repo's existing
ceilings (core/limits.hpp, too_deep, rewrite budgets) are the §22 protection.

## 13. Integration with Other CAS Functions

| ID | Functionality | Status |
| --- | --- | --- |
| INT01 | Expansion $(2+i)(3+2i)$ | implemented (CX/plan) |
| INT03 | Substitution $x=2i$ into $x^2+1$ → $-3$ | implemented (plan) |
| INT04 | $\frac{d}{dx}(ix^2) = 2ix$ | implemented (plan, numeric check) |
| INT09 | $\frac{d}{dx}e^{ix} = ie^{ix}$ | implemented (plan, structural) |
| INT10 | $\frac{d}{dx}\ln(x+i) = 1/(x+i)$ | implemented (plan, structural) |
| INT02/05/06/07/08 | factorization over ℂ, complex integration, limits, complex solving | deferred |

---

# PARTS III–V (stress, resource protection, validation)

O repo já implementa a proteção de recursos (§22): tetos em
`core/limits.hpp` (nós, grau, profundidade, termos de expansão), `too_deep()`
nos entry points, budgets de rewrite com `RewriteStop` honesto e budgets do
equality engine. Os testes do plano usam versões pequenas e determinísticas;
não há benchmarks de longa duração nem testes randomizados (§1 constraints).

A checklist de regressão (§23) e os critérios de aceitação (§25) mapeiam para:
suítes CX/CB/plan (matemática), DEF/VP (preservação de valor e round-trip),
gates de posse/higiene (contratos), ASan/UBSan na CI (memória), e a suite
completa sem regressão em real (rodada a cada incremento).

---

# PARTE B — validação avançada (original COMPLEX_ADVANCED_VALIDATION)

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
> **Correções já aplicadas no plano básico** (ver o preâmblo da Parte A
> acima): CP05, CP07, CP10, CS01, CS02.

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