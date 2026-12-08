# Complex Numbers Implementation — Test Plan

> **Reconciliação com o estado atual do repo (2026-12)** — ver também
> `TODO_COMPLEXOS.md`. Resumo:
> - §2, §3, §7 (raízes principais), §10: **Nível A** (NumValue complexo na
>   avaliação numérica) — seção CX nos testes.
> - §4–§6, §8, §9, §11: **Nível B** (constante `I`, `conj/re/im/abs`,
>   regras de simplify, factorização sobre ℂ) — depois de A sólido.
> - Limits e Series (§9): **não existem no repo** — fora de escopo até
>   esses módulos existirem.
> - §13: o repo não mede line/branch coverage; a métrica praticada é a
>   **semântica** (oráculos de valor, DEF/VP, gates) — que é exatamente o
>   que §13 chama de "semantic coverage".

## 1. Objectives

This document defines a comprehensive test suite to validate the implementation of complex numbers in the Computer Algebra System (CAS).

The tests aim to verify three main aspects:

1. **Mathematical correctness:** Ensure that complex number operations produce mathematically correct results.
2. **Integration:** Ensure that existing mathematical functions correctly support complex numbers whenever applicable.
3. **Robustness:** Verify edge cases, symbolic simplification, error handling, and combinations of complex expressions.

---

## 2. Basic Complex Arithmetic

Consider the following complex numbers:

$$
z_1 = 3 + 2i
$$

$$
z_2 = 1 - 4i
$$

| Operation | Expression | Expected Result |
| --- | --- | --- |
| Addition | $z_1 + z_2$ | $4 - 2i$ |
| Subtraction | $z_1 - z_2$ | $2 + 6i$ |
| Multiplication | $z_1 \cdot z_2$ | $11 - 10i$ |
| Division | $z_1 / z_2$ | $-5/17 + 14i/17$ |
| Negation | $-z_1$ | $-3 - 2i$ |
| Power | $z_1^2$ | $5 + 12i$ |

### Additional Arithmetic Tests

- $i^2 = -1$
- $i^3 = -i$
- $i^4 = 1$
- $i^{10} = -1$
- $0 + i = i$
- $5 + 0i = 5$
- $0 + 0i = 0$
- $(2 + 3i) + (-2 - 3i) = 0$

---

## 3. Algebraic Properties

These tests verify whether complex arithmetic follows the expected algebraic properties.

For arbitrary complex numbers $a$, $b$, and $c$:

| Property | Test |
| --- | --- |
| Addition commutativity | $a + b = b + a$ |
| Multiplication commutativity | $ab = ba$ |
| Addition associativity | $(a+b)+c = a+(b+c)$ |
| Multiplication associativity | $(ab)c = a(bc)$ |
| Distributivity | $a(b+c) = ab+ac$ |
| Additive identity | $a+0=a$ |
| Multiplicative identity | $a\cdot1=a$ |
| Additive inverse | $a+(-a)=0$ |
| Multiplicative inverse | $a(1/a)=1,\ a\neq0$ |

These properties should also be tested with randomly generated complex numbers using property-based testing.

---

## 4. Trigonometric Functions

**Fundamental tests:**

| Expression | Expected Result |
| --- | --- |
| $\sin(i)$ | $i\sinh(1)$ |
| $\cos(i)$ | $\cosh(1)$ |
| $\tan(i)$ | $i\tanh(1)$ |
| $\sin(\pi+i)$ | $-i\sinh(1)$ |
| $\cos(\pi+i)$ | $-\cosh(1)$ |
| $\sin(2i)$ | $i\sinh(2)$ |

### Additional Tests

- Verify trigonometric identities with complex arguments.
- Verify that trigonometric functions accept symbolic complex expressions.
- Verify simplification of expressions involving complex trigonometric functions.
- Verify behavior near singularities.

---

## 5. Hyperbolic Functions

| Expression | Expected Result |
| --- | --- |
| $\sinh(i)$ | $i\sin(1)$ |
| $\cosh(i)$ | $\cos(1)$ |
| $\tanh(i)$ | $i\tan(1)$ |
| $\sinh(0)$ | $0$ |
| $\cosh(0)$ | $1$ |

Verify the following identity:

$$
\cosh^2(z)-\sinh^2(z)=1
$$

---

## 6. Exponential and Logarithmic Functions

| Expression | Expected Result |
| --- | --- |
| $e^i$ | $\cos(1)+i\sin(1)$ |
| $e^{i\pi}$ | $-1$ |
| $e^{2i\pi}$ | $1$ |
| $\ln(i)$ | $i\pi/2$ |
| $\ln(-1)$ | $i\pi$ |
| $\ln(-i)$ | $-i\pi/2$ |
| $e^{2+3i}$ | $e^2(\cos(3)+i\sin(3))$ |

**Important:** Logarithms of complex numbers are multivalued. The expected results above assume the principal branch of the complex logarithm.

### Additional Tests

- Verify $e^{z+w}=e^ze^w$.
- Verify $e^ze^{-z}=1$.
- Verify that logarithms support complex arguments.
- Verify branch-cut behavior.
- Verify symbolic simplification involving exponential and logarithmic expressions.

---

## 7. Complex Powers and Roots

These tests are particularly important because complex exponentiation and square roots often introduce implementation edge cases.

| Expression | Expected Result |
| --- | --- |
| $\sqrt{-1}$ | $i$ |
| $\sqrt{-4}$ | $2i$ |
| $\sqrt{-9}$ | $3i$ |
| $\sqrt{3+4i}$ | $2+i$ |
| $\sqrt{3-4i}$ | $2-i$ |
| $(-1)^{1/2}$ | $i$ |
| $i^{1/2}$ | $(1+i)/\sqrt{2}$ |
| $(1+i)^2$ | $2i$ |

### Additional Tests

- Complex numbers raised to integer powers.
- Complex numbers raised to rational powers.
- Complex numbers raised to symbolic powers.
- Negative integer exponents.
- Principal square roots.
- Multiple roots of complex numbers.
- Consistency between power and root operations.

**Important:** Distinguish between principal roots and the complete set of mathematically valid roots.

---

## 8. Modulus, Conjugate, and Argument

Consider:

$$
z=3+4i
$$

| Operation | Expected Result |
| --- | --- |
| Real part | $\operatorname{Re}(z)=3$ |
| Imaginary part | $\operatorname{Im}(z)=4$ |
| Conjugate | $\overline z=3-4i$ |
| Modulus | $\|z\|=5$ |
| Conjugate product | $z\overline z=25$ |
| Argument | $\arg(z)=\arctan(4/3)$ |
| Reciprocal | $1/z=(3-4i)/25$ |

### Additional Properties

- $\overline{z+w}=\overline z+\overline w$
- $\overline{zw}=\overline z\overline w$
- $|zw|=|z||w|$
- $|z|^2=z\overline z$
- $\arg(zw)=\arg(z)+\arg(w)\pmod{2\pi}$

Also test argument behavior in all four quadrants and on the real and imaginary axes.

---

## 9. Integration with Existing CAS Functions

This section is essential to ensure that complex number support is not isolated from the rest of the CAS.

| Functionality | Test | Expected Result |
| --- | --- | --- |
| Simplification | $i+i$ | $2i$ |
| Simplification | $i\cdot i$ | $-1$ |
| Expansion | $(2+i)(3+2i)$ | $4+7i$ |
| Factorization | $x^2+1$ | $(x-i)(x+i)$ |
| Substitution | $x^2+1,\ x=2i$ | $-3$ |
| Differentiation | $\frac{d}{dx}(ix^2)$ | $2ix$ |
| Integration | $\int ix\,dx$ | $ix^2/2+C$ |
| Limits | $\lim_{x\to0}(1+i)x$ | $0$ |
| Equation solving | $x^2+1=0$ | $x=\pm i$ |
| Polynomial roots | $x^2+2x+5$ | $-1\pm2i$ |

### Additional Integration Tests

- Complex coefficients in polynomial expressions.
- Symbolic expressions containing complex constants.
- Substitution of complex values into symbolic expressions.
- Simplification of nested complex expressions.
- Expansion and factorization involving complex coefficients.
- Differentiation and integration of expressions with complex constants.
- Solving polynomial equations with complex roots.
- Evaluation of limits involving complex constants.

### Series Support (If Available)

- Taylor expansion of $e^{ix}$.
- Taylor expansion of $\sin(ix)$.
- Series with complex coefficients.
- Simplification of complex power series.
- Convergence tests for complex series.

---

## 10. Edge Cases and Error Handling

The implementation should also be tested against invalid inputs and special values.

| Input | Expected Behavior |
| --- | --- |
| $1/0$ | Error or infinity, according to CAS semantics |
| $0/0$ | Undefined or indeterminate |
| $1/i$ | $-i$ |
| $\sqrt{-0}$ | $0$ |
| $\ln(0)$ | Undefined |
| $1/(1+i)$ | $(1-i)/2$ |
| $i/\infty$ | According to infinity support |
| $i+i\cdot0$ | $i$ |

### Additional Edge Cases

- Complex numbers with rational real and imaginary components.
- Complex numbers with symbolic coefficients.
- Very large complex values.
- Very small complex values.
- Arbitrary-precision complex arithmetic.
- Conversion between exact and approximate representations.
- Negative zero handling.
- NaN and infinity propagation, if supported.

---

## 11. Advanced Symbolic Tests

These tests verify whether the CAS can manipulate complex expressions symbolically.

### Euler's Identity

$$
e^{ix}=\cos(x)+i\sin(x)
$$

### Complex Trigonometric Identity

$$
\sin^2(z)+\cos^2(z)=1
$$

### Exponential Identity

$$
e^ze^{-z}=1
$$

### Conjugate Identity

$$
z+\overline z=2\operatorname{Re}(z)
$$

### Hyperbolic Identity

$$
\cosh^2(z)-\sinh^2(z)=1
$$

### Polynomial Equation

$$
x^4+1=0
$$

The CAS should find all four complex roots.

### Additional Symbolic Tests

- Simplification of expressions involving $i^n$.
- Reduction of powers of the imaginary unit.
- Simplification of nested complex fractions.
- Symbolic conjugation.
- Symbolic modulus expressions.
- Complex polynomial factorization.
- Equivalence checking between different complex expressions.

---

## 12. Suggested Automated Test Structure

A possible test directory organization:

```text
tests/
├── complex/
│   ├── complex_arithmetic
│   ├── complex_comparison
│   ├── complex_simplification
│   ├── complex_power
│   ├── complex_roots
│   ├── complex_conjugate
│   ├── complex_modulus
│   ├── complex_argument
│   └── complex_polar
│
├── complex_integration/
│   ├── complex_trigonometry
│   ├── complex_hyperbolic
│   ├── complex_exponential
│   ├── complex_logarithm
│   ├── complex_derivative
│   ├── complex_integral
│   ├── complex_limits
│   ├── complex_polynomials
│   ├── complex_substitution
│   └── complex_simplification_integration
│
└── complex_edge_cases/
    ├── complex_zero
    ├── complex_infinity
    ├── complex_precision
    ├── complex_rational
    └── complex_symbolic
```

---

## 13. Coverage Goals

The following matrix can be used to track implementation completeness.

| Area | Priority | Target |
| --- | --- | --- |
| Arithmetic | Critical | 100% |
| Powers and roots | Critical | 100% |
| Simplification | Critical | 100% |
| Trigonometry | High | 100% |
| Exponential and logarithmic functions | High | 100% |
| Conjugate and modulus | High | 100% |
| Differentiation | High | 100% |
| Integration | High | 100% |
| Polynomials | High | 100% |
| Limits | Medium | 100% |
| Series | Medium | 100% |

These targets refer to the defined test cases, not complete execution-path coverage.

### Recommended Coverage Metrics

Track three different metrics:

1. **Line Coverage:** Percentage of source code lines executed during testing.
2. **Branch Coverage:** Percentage of conditional branches executed.
3. **Semantic Coverage:** Percentage of defined mathematical behaviors and edge cases covered by tests.

Semantic coverage is particularly important for a Computer Algebra System.

---

## 14. Final Validation Checklist

Use the following checklist before considering complex number support complete.

- [ ] Basic complex arithmetic works correctly.
- [ ] Algebraic properties hold.
- [ ] Complex powers and roots work correctly.
- [ ] Modulus and conjugate operations work.
- [ ] Argument calculation works in all quadrants.
- [ ] Trigonometric functions accept complex arguments.
- [ ] Hyperbolic functions accept complex arguments.
- [ ] Exponential functions accept complex arguments.
- [ ] Logarithms handle complex arguments and branch cuts.
- [ ] Symbolic simplification supports complex expressions.
- [ ] Polynomial factorization supports complex roots.
- [ ] Substitution works with complex values.
- [ ] Differentiation supports complex coefficients.
- [ ] Integration supports complex coefficients.
- [ ] Limits handle expressions containing complex values.
- [ ] Exact and approximate representations work.
- [ ] Edge cases and invalid operations are handled correctly.
- [ ] Existing real-number functionality has no regressions.
- [ ] Property-based tests pass.
- [ ] Line and branch coverage targets are achieved.

---

## 15. Final Recommendation

The most important aspect of this implementation is not simply making complex arithmetic work. It is ensuring that complex numbers are treated as first-class mathematical objects throughout the entire CAS.

Pay particular attention to:

1. **Expression evaluation:** Every relevant operator should correctly handle complex operands.
2. **Simplification:** Complex expressions should simplify consistently and preserve mathematical equivalence.
3. **Function compatibility:** Existing functions should support complex inputs where mathematically defined.
4. **Symbolic manipulation:** Complex constants should work with differentiation, integration, factorization, substitution, and equation solving.
5. **Regression testing:** Existing real-number operations must continue working exactly as before.

A complex number implementation should only be considered complete when it works consistently across the entire symbolic and numerical computation pipeline, rather than only in isolated arithmetic operations.