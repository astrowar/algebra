# Inverse Trigonometric Functions — Identity and Validation Reference

> **Reconciliação com o estado atual do repo (2026-12)** — status por parte,
> medido contra o binário (no ar, `derivative`/`integrate`/`simplify`/`N`).
>
> **Notação:** `asin`/`acos`/`atan`/`asinh`/`acosh`/`atanh` existem
> (derivada + avaliação com guardas de domínio honestos); `pi`/`e`/`i` são
> constantes reservadas. **`acot`/`asec`/`acsc` NÃO existem** (nenhuma regra —
> Prioridade Medium do §27 pendente). `atan2` não existe (§7).
>
> **Parte I (§2-4) — parcial.** Valores exatos em 0/±1 dobram
> (`asin(0)=0`, `acos(0)=pi/2`, `asin(1)=pi/2`, `acos(1)=0`, `acos(-1)=pi`,
> `asin(-1)=-pi/2`; `simplify_elementary.cpp`). Relações complementares
> (`asin+acos=pi/2`), composições (`sin(asin(x))=x`) e argumentos negativos
> **não** dobram — o simplificador não as conhece. Nota: `sin(asin(x))→x` é
> válida em TODO o domínio de `asin` (rewrite seguro); `asin(sin(x))→x`
> **não** pode dobrar sem hipóteses — o repo acerta em não dobrar (§24).
>
> **Partes II-III (§5-10) — não implementadas.** Relações entre inversas,
> adição/ângulo duplo/meio-ângulo: ausentes (correto: exigem correções de
> ramo que o repo não tem; nenhuma regra incorreta existe para "detectar").
>
> **Parte IV (§11-13) — implementada (real).** Derivadas `asin`/`acos`/`atan`
> batem a tabela §11; `asinh/acosh/atanh` também. Derivadas 2ª (§12) via
> derivação iterada: `d²[atan] = -2x/(x²+1)²` limpo; `d²[asin]` correto mas
> não totalmente simplificado. **As 5 integrais de §13 funcionam**:
> `∫asin = x·asin(x)+sqrt(1-x²)`, `∫acos = x·acos(x)-sqrt(1-x²)`,
> `∫atan = x·atan(x)-½·log|x²+1|`, `∫1/sqrt(1-x²) = asin(x)`,
> `∫1/(1+x²) = atan(x)` (testes IN-14, IN-47/48 da suite de integração).
>
> **Partes V-VIII (§14-20) — NÃO implementadas (recusa honesta).**
> `N[asin(i)]`, `N[acos(2)]`, `N[atan(i)]` → poison (transcendentais de
> complexo = nível B restante). O keystone ausente é **log de complexo**
> (sqrt de complexo já existe — nível B); `asin(z) = -i·log(iz+sqrt(1-z²))`
> precisa dele. Branch cuts (§20) e conjugação (§19) dependem disso.
>
> **⚠ VERIFICAÇÃO — CAS02 e CAC02 do documento são mutuamente
> inconsistentes.** Medido: a fórmula logarítmica com log/sqrt principais dá
> `asin(2) = pi/2 - i·acosh(2)` (CAS02 do doc), mas a libm C/Python dá
> `asin(2) = pi/2 + i·acosh(2)`. O critério de consistência é a própria
> identidade §15 do doc, `acos(z)+asin(z) = pi/2`: com os valores do Python
> (`acos(2) = -i·acosh(2)` = CAC02 ✓, `asin(2) = pi/2 + i·acosh(2)`) a soma
> dá `pi/2` ✓; com CAS02+CAC02 do doc a soma dá `pi/2 - 2i·acosh(2)` ✗.
> Ou seja: **CAS02 tem erro de sinal** sob a convenção que satisfaz §15
> (e CAC02/CAC03 estão corretos sob ela; CAS01 `asin(i)=i·asinh(1)` ✓,
> simetria de conjugação fora do corte ✓ verificada). CAT06 (`atan(2i)`)
> é caso de borda: `2i` está NO corte de `atan` e `atanh(2)` também — exige
> convenção de lado explícita. Implementar as Partes V-VIII exige escolher
> UMA convenção de ramo, testá-la e documentá-la — exatamente a lição do
> §27 do próprio documento.
>
> **Parte IX (§21-24) — parcial/correto.** Dobras básicas em 0/±1 ✓;
> `asin(x)+acos(x)` não dobra (falta a regra); `asin(sin(x))` não dobra
> ✓ correto (§24 exige hipóteses); `atan(x)+atan(1/x)` não dobra ✓ correto
> (exige `x>0`). Simplificação com hipóteses de intervalo: não suportada
> para estas funções.
>
> **Parte X (§25):** a suíte `assertEqual` como está falharia hoje nas
> identidades que não dobram; o fallback do próprio doc ("validar
> numericamente nos domínios válidos") é o caminho viável — o repo já tem o
> padrão de oráculo numérico (`assert_deriv_matches_at`).
>
> **§27 prioridades vs repo:** Critical "asin/acos/atan core" ✓ (real);
> "complex log and sqrt" — sqrt ✓ (nível B), log ✗ (keystone); "principal
> branch definitions" ✗; "composition and domain handling" — guardas de
> domínio de avaliação ✓, regras de composição ✗. Medium "acot/asec/acsc" ✗.

## 1. Objectives

This document provides a comprehensive collection of mathematical identities and relationships involving inverse trigonometric functions, including their extensions to complex numbers.

It is intended for implementing and validating a Computer Algebra System (CAS).

The main objectives are to:

- Validate symbolic simplification.
- Validate inverse function composition.
- Test domain and range restrictions.
- Validate complex-valued inverse trigonometric functions.
- Verify principal branch conventions.
- Test relationships with hyperbolic functions.
- Validate derivatives and integration rules.
- Detect incorrect simplifications caused by missing assumptions.

### Notation

| Mathematical notation | CAS representation |
| --- | --- |
| $\arcsin(x)$ | `asin(x)` |
| $\arccos(x)$ | `acos(x)` |
| $\arctan(x)$ | `atan(x)` |
| $\operatorname{arccot}(x)$ | `acot(x)` |
| $\operatorname{arcsec}(x)$ | `asec(x)` |
| $\operatorname{arccsc}(x)$ | `acsc(x)` |

Unless otherwise specified, real-valued identities assume principal values.

---

# PART I — FUNDAMENTAL IDENTITIES

## 2. Complementary Relationships

```cpp
asin(x) + acos(x) = pi / 2;

atan(x) + acot(x) = pi / 2;

asec(x) = acos(1 / x);

acsc(x) = asin(1 / x);
```

### Domain Restrictions

| Identity | Valid Domain |
| --- | --- |
| `asin(x) + acos(x) = pi/2` | `-1 <= x <= 1` |
| `atan(x) + acot(x) = pi/2` | Real x, principal acot convention |
| `asec(x) = acos(1/x)` | `abs(x) >= 1` |
| `acsc(x) = asin(1/x)` | `abs(x) >= 1` |

## 3. Inverse Function Composition

```cpp
sin(asin(x)) = x;

cos(acos(x)) = x;

tan(atan(x)) = x;
```

The reverse compositions require interval restrictions:

```cpp
asin(sin(x)) = x; // -pi/2 <= x <= pi/2

acos(cos(x)) = x; // 0 <= x <= pi

atan(tan(x)) = x; // -pi/2 < x < pi/2
```

## 4. Negative Arguments

```cpp
asin(-x) = -asin(x);

acos(-x) = pi - acos(x);

atan(-x) = -atan(x);

acot(-x) = pi - acot(x);

asec(-x) = pi - asec(x);

acsc(-x) = -acsc(x);
```

These identities use the conventional real principal branches.

---

# PART II — RELATIONSHIPS BETWEEN INVERSE FUNCTIONS

## 5. Relationships Between asin, acos and atan

```cpp
acos(x) = pi/2 - asin(x);

asin(x) = pi/2 - acos(x);

atan(x) = asin(x / sqrt(1 + x*x));

atan(x) = acos(1 / sqrt(1 + x*x)); // x >= 0

asin(x) = atan(x / sqrt(1 - x*x)); // -1 < x < 1
```

Additional identities:

```cpp
asin(x) = acos(sqrt(1 - x*x)); // 0 <= x <= 1

asin(x) = pi - acos(-x);       // -1 <= x < 0
```

## 6. Reciprocal Relationships

```cpp
atan(x) + atan(1/x) = pi/2;  // x > 0

atan(x) + atan(1/x) = -pi/2; // x < 0
```

Additional identities:

```cpp
asec(x) = acos(1/x);

acsc(x) = asin(1/x);
```

## 7. Relationships with Trigonometric Functions

```cpp
asin(x) = atan2(x, sqrt(1 - x*x));

acos(x) = atan2(sqrt(1 - x*x), x);

atan(x) = atan2(x, 1);
```

These representations are useful because `atan2` preserves quadrant information.

---

# PART III — ANGLE ADDITION AND MULTIPLE ANGLES

## 8. Addition Formulas

```cpp
atan(x) + atan(y)
    = atan((x + y) / (1 - x*y));
```

This identity requires branch corrections depending on the values of `x` and `y`.

For example:

```cpp
atan(1) + atan(1) = pi/2;
```

The naive right-hand side contains division by zero.

A more general implementation should use:

```cpp
atan2(x + y, 1 - x*y);
```

with the appropriate branch convention.

### Arcsine Addition

```cpp
asin(x) + asin(y)
    = asin(
        x*sqrt(1-y*y) +
        y*sqrt(1-x*x)
    );
```

This requires appropriate domain and branch restrictions.

## 9. Double-Angle Relationships

```cpp
asin(2*x*sqrt(1-x*x)) = 2*asin(x);
// -1/sqrt(2) <= x <= 1/sqrt(2)

acos(1 - 2*x*x) = 2*asin(x);
// 0 <= x <= 1

atan(2*x / (1-x*x)) = 2*atan(x);
// -1 < x < 1
```

## 10. Half-Angle Relationships

```cpp
atan(x) / 2 = atan(
    x / (1 + sqrt(1 + x*x))
);
```

For real `x`, this uses the principal branch.

---

# PART IV — DERIVATIVES AND INTEGRALS

## 11. First Derivatives

| Function | Derivative |
| --- | --- |
| `asin(x)` | `1 / sqrt(1-x*x)` |
| `acos(x)` | `-1 / sqrt(1-x*x)` |
| `atan(x)` | `1 / (1+x*x)` |
| `acot(x)` | `-1 / (1+x*x)` |
| `asec(x)` | `1 / (abs(x)*sqrt(x*x-1))` |
| `acsc(x)` | `-1 / (abs(x)*sqrt(x*x-1))` |

For `asec` and `acsc`, the formulas apply on their real domains away from the endpoints.

*(Repo: asin/acos/atan/asinh/acosh/atanh ✓; acot/asec/acsc sem regra.)*

## 12. Second Derivatives

```cpp
diff(asin(x), x, 2)
    = x / pow(1-x*x, 3/2);

diff(acos(x), x, 2)
    = -x / pow(1-x*x, 3/2);

diff(atan(x), x, 2)
    = -2*x / pow(1+x*x, 2);

diff(acot(x), x, 2)
    = 2*x / pow(1+x*x, 2);
```

## 13. Common Integrals

```cpp
integrate(asin(x), x)
    = x*asin(x) + sqrt(1-x*x);

integrate(acos(x), x)
    = x*acos(x) - sqrt(1-x*x);

integrate(atan(x), x)
    = x*atan(x) - log(1+x*x)/2;

integrate(1/sqrt(1-x*x), x)
    = asin(x);

integrate(1/(1+x*x), x)
    = atan(x);
```

*(Repo: as cinco funcionam — verificado.)*

---

# PART V — COMPLEX INVERSE TRIGONOMETRIC FUNCTIONS

*(Repo: NÃO implementadas — poison honesto. Keystone: log de complexo.
CAS02/CAC02 inconsistentes entre si — ver cabeçalho.)*

## 14. Complex Arcsine

The principal complex arcsine can be represented as:

$$
\arcsin(z)=-i\log\left(iz+\sqrt{1-z^2}\right)
$$

```cpp
asin(z) =
    -i * log(i*z + sqrt(1-z*z));
```

### Important Identities

```cpp
asin(i*z) = i*asinh(z);

sin(asin(z)) = z;
```

The second identity holds for the principal inverse with consistent branches.

### Tests

| ID | Expression | Expected Result |
| --- | --- | --- |
| CAS01 | `asin(i)` | `i*asinh(1)` |
| CAS02 | `asin(2)` | `pi/2 - i*acosh(2)` ⚠ ver cabeçalho |
| CAS03 | `asin(-2)` | `-pi/2 + i*acosh(2)` |
| CAS04 | `asin(0)` | `0` |
| CAS05 | `asin(i/2)` | `i*asinh(1/2)` |

## 15. Complex Arccosine

The principal complex arccosine can be represented as:

$$
\arccos(z)=\frac{\pi}{2}-\arcsin(z)
$$

```cpp
acos(z) = pi/2 - asin(z);
```

Another representation is:

```cpp
acos(z) =
    -i * log(z + i*sqrt(1-z*z));
```

### Important Identities

```cpp
acos(i*z) = pi/2 - i*asinh(z);

acos(z) + asin(z) = pi/2;

cos(acos(z)) = z;
```

### Tests

| ID | Expression | Expected Result |
| --- | --- | --- |
| CAC01 | `acos(i)` | `pi/2 - i*asinh(1)` |
| CAC02 | `acos(2)` | `-i*acosh(2)` |
| CAC03 | `acos(-2)` | `pi - i*acosh(2)` |
| CAC04 | `acos(0)` | `pi/2` |
| CAC05 | `acos(1)` | `0` |
| CAC06 | `acos(-1)` | `pi` |

## 16. Complex Arctangent

The principal complex arctangent is:

$$
\arctan(z)=\frac{1}{2i}
\left[\log(1+iz)-\log(1-iz)\right]
$$

```cpp
atan(z) =
    (log(1+i*z) - log(1-i*z)) / (2*i);
```

### Important Identities

```cpp
atan(i*z) = i*atanh(z);

tan(atan(z)) = z;
```

### Tests

| ID | Expression | Expected Result |
| --- | --- | --- |
| CAT01 | `atan(i/2)` | `i*atanh(1/2)` |
| CAT02 | `atan(i)` | Undefined finite principal value |
| CAT03 | `atan(0)` | `0` |
| CAT04 | `atan(1)` | `pi/4` |
| CAT05 | `atan(-1)` | `-pi/4` |
| CAT06 | `atan(2*i)` | `i*atanh(2)`, principal branch ⚠ caso de borda (2i está no corte) |

---

# PART VI — COMPLEX HYPERBOLIC RELATIONSHIPS

## 17. Relationships Between Trigonometric and Hyperbolic Functions

```cpp
sin(i*z) = i*sinh(z);

cos(i*z) = cosh(z);

tan(i*z) = i*tanh(z);

asin(i*z) = i*asinh(z);

acos(i*z) = pi/2 - i*asinh(z);

atan(i*z) = i*atanh(z);
```

## 18. Inverse Hyperbolic Functions

```cpp
asinh(z) = log(z + sqrt(z*z + 1));

acosh(z) = log(z + sqrt(z*z - 1));

atanh(z) = log((1+z)/(1-z)) / 2;
```

These are principal-branch representations and must use consistent branch conventions.

### Useful Identities

```cpp
asinh(i*z) = i*asin(z);

acosh(z) = i*acos(z); // Not a general identity

atanh(i*z) = i*atan(z);
```

For the `acosh` case, do not use the displayed expression as a general rewrite rule. Its validity depends on branches and domains.

*(Repo: confirma — `acosh(z) = i*acos(z)` falha em `z=-2` sob a convenção
padrão; a ressalva do documento é exatamente a disciplina do repo.)*

---

# PART VII — COMPLEX CONJUGATION AND SYMMETRY

## 19. Conjugation Properties

For principal branches, the following identities hold away from branch cuts and singularities:

```cpp
conj(asin(z)) = asin(conj(z));

conj(acos(z)) = acos(conj(z));

conj(atan(z)) = atan(conj(z));
```

### Additional Identities

```cpp
asin(-z) = -asin(z);

acos(-z) = pi - acos(z);

atan(-z) = -atan(z);
```

These identities also extend to complex arguments under the corresponding principal-branch conventions.

### Validation Tests

| ID | Expression | Expected Result |
| --- | --- | --- |
| CONJ01 | `conj(asin(1+i))` | `asin(1-i)` |
| CONJ02 | `conj(acos(1+i))` | `acos(1-i)` |
| CONJ03 | `conj(atan(1+i))` | `atan(1-i)` |
| CONJ04 | `asin(-z)+asin(z)` | `0` |
| CONJ05 | `acos(-z)+acos(z)` | `pi` |
| CONJ06 | `atan(-z)+atan(z)` | `0` |

Branch cuts and singularities must be handled explicitly.

---

# PART VIII — BRANCH CUTS AND PRINCIPAL VALUES

## 20. Branch Cut Validation

Complex inverse trigonometric functions have branch cuts.

Important branch points include:

| Function | Branch Points |
| --- | --- |
| `asin(z)` | `-1`, `1` |
| `acos(z)` | `-1`, `1` |
| `atan(z)` | `-i`, `i` |

For conventional principal branches, the cuts are:

- `asin`: real axis outside `[-1,1]`.
- `acos`: real axis outside `[-1,1]`.
- `atan`: imaginary axis outside the segment `[-i,i]`.

### Boundary Tests

Use:

```cpp
epsilon = 1e-10;
```

| ID | Expression | Expected Behavior |
| --- | --- | --- |
| BC01 | `asin(1 + i*epsilon)` | Upper-side boundary behavior |
| BC02 | `asin(1 - i*epsilon)` | Lower-side boundary behavior |
| BC03 | `asin(-1 + i*epsilon)` | Upper-side boundary behavior |
| BC04 | `asin(-1 - i*epsilon)` | Lower-side boundary behavior |
| BC05 | `acos(2 + i*epsilon)` | Upper-side boundary behavior |
| BC06 | `acos(2 - i*epsilon)` | Lower-side boundary behavior |
| BC07 | `atan(i*(1+epsilon))` | Upper imaginary branch cut |
| BC08 | `atan(i*(1-epsilon))` | Near branch point |

Verify:

- Principal branch consistency.
- Correct behavior on both sides of each cut.
- Continuity where mathematically expected.
- Correct signs of imaginary components.
- No accidental branch changes during simplification.

---

# PART IX — SYMBOLIC SIMPLIFICATION TESTS

## 21. Basic Simplification

```cpp
asin(x) + acos(x) - pi/2 = 0;

atan(x) + acot(x) - pi/2 = 0;

sin(asin(x)) = x;

cos(acos(x)) = x;

tan(atan(x)) = x;
```

## 22. Nested Composition

```cpp
asin(sin(3*pi/4)) = pi/4;

asin(sin(5*pi/6)) = pi/6;

acos(cos(4*pi/3)) = 2*pi/3;

atan(tan(3*pi/4)) = -pi/4;
```

## 23. Complex Simplification

```cpp
asin(i*x) - i*asinh(x) = 0;

atan(i*x) - i*atanh(x) = 0;

acos(i*x) - (pi/2 - i*asinh(x)) = 0;

asin(z) + acos(z) - pi/2 = 0;
```

For these complex identities, preserve branch and domain assumptions.

## 24. Simplification with Assumptions

Test each identity under three modes:

1. No assumptions.
2. Real-variable assumptions.
3. Explicit interval or sign assumptions.

Example:

```cpp
simplify(asin(sin(x)));

simplify(asin(sin(x)), assume(real(x)));

simplify(
    asin(sin(x)),
    assume(-pi/2 <= x && x <= pi/2)
);
```

The CAS should not automatically simplify `asin(sin(x))` to `x` without sufficient assumptions.

---

# PART X — AUTOMATED REGRESSION TESTS

## 25. Recommended Test Cases

```cpp
// Fundamental relationships
assertEqual(
    simplify(asin(x) + acos(x)),
    pi/2
);

assertEqual(
    simplify(atan(x) + acot(x)),
    pi/2
);

// Composition
assertEqual(
    simplify(sin(asin(x))),
    x
);

assertEqual(
    simplify(cos(acos(x))),
    x
);

// Negative arguments
assertEqual(
    simplify(asin(-x) + asin(x)),
    0
);

// Hyperbolic relationships
assertEqual(
    simplify(asin(i*x) - i*asinh(x)),
    0
);

assertEqual(
    simplify(atan(i*x) - i*atanh(x)),
    0
);

// Complex conjugation
assertEqual(
    simplify(conj(asin(z)) - asin(conj(z))),
    0
);

// Derivatives
assertEqual(
    simplify(diff(asin(x), x) - 1/sqrt(1-x*x)),
    0
);

assertEqual(
    simplify(diff(atan(x), x) - 1/(1+x*x)),
    0
);
```

These assertions assume the simplifier supports the relevant assumptions and branch semantics. Otherwise, validate the identities numerically on their valid domains.

---

# PART XI — FINAL VALIDATION CHECKLIST

## 26. Acceptance Criteria

### Real-Valued Functions

- [ ] Fundamental inverse trigonometric identities work.
- [ ] Composition identities respect principal intervals.
- [ ] Negative argument identities work.
- [ ] Reciprocal identities work.
- [ ] Addition formulas handle branch corrections.
- [x] Derivatives are correct. *(asin/acos/atan/asinh/acosh/atanh; acot/asec/acsc pendentes)*
- [x] Integration rules are correct. *(§13 completo)*

### Complex-Valued Functions

- [ ] `asin` supports complex arguments.
- [ ] `acos` supports complex arguments.
- [ ] `atan` supports complex arguments.
- [ ] Inverse hyperbolic relationships work.
- [ ] Complex conjugation identities work.
- [ ] Branch cuts are respected.
- [ ] Principal values are consistent.
- [ ] Singularities are handled correctly.

### Symbolic Engine

- [ ] Simplification respects assumptions.
- [x] Invalid identities are not applied unconditionally. *(contrato "never fabricate")*
- [x] Complex expressions remain exact where possible.
- [ ] Nested compositions simplify correctly.
- [ ] Branch information is not lost.
- [ ] Numerical and symbolic results are consistent.

---

# 27. Recommended Implementation Priorities

| Priority | Feature | Importance | Repo status |
| --- | --- | --- | --- |
| Critical | Principal branch definitions | Correct complex semantics | ✗ (depende de log complexo) |
| Critical | `asin`, `acos`, `atan` | Core inverse functions | ✓ real; ✗ complexo |
| Critical | Composition and domain handling | Avoid incorrect simplification | guardas de avaliação ✓; regras ✗ |
| Critical | Complex logarithm and square root | Correct implementation of inverse functions | sqrt ✓ (nível B); log ✗ |
| High | Conjugation identities | Symbolic consistency | ✗ |
| High | Hyperbolic relationships | Function interoperability | reais ✓; complexas ✗ |
| High | Derivatives and integration | Calculus support | ✓ (reais) |
| High | Branch cut handling | Numerical stability | ✗ |
| Medium | `acot`, `asec`, `acsc` | Extended function support | ✗ (não existem) |
| Medium | Automated regression tests | Long-term reliability | parcial (CX/CB/IN + oráculos) |

## Final Engineering Recommendation

Inverse trigonometric functions are particularly challenging in a CAS because many familiar identities are only valid under specific real-domain restrictions or complex branch conventions.

A robust implementation should distinguish between:

- Algebraically valid identities.
- Real-domain identities.
- Identities requiring assumptions.
- Principal-value identities.
- Complex identities requiring branch restrictions.

**Never treat inverse trigonometric identities as unconditional rewrite rules.**

The CAS should preserve mathematical correctness even when this means leaving an expression partially simplified.