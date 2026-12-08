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
