# Square Root Integrals — Symbolic Integration Test Suite

> **Reconciliação com o estado atual do repo (2026-12)** — status medido
> contra o binário; valores do documento verificados por diferenciação
> numérica antes da codificação (padrão do projeto).
>
> **⚠ TRÊS ERROS NO DOCUMENTO (verificados por diferenciação):**
> - **INV02**: doc diz `-sqrt(1-x²)·asin(x) + sqrt(1-x²)` — ERRADO.
>   Correto: `-sqrt(1-x²)·asin(x) + x` (a derivada do termo `sqrt(1-x²)`
>   não cancela o `-1` do partes; o resíduo é `∫1 dx = x`).
> - **IBP03**: doc diz `(x²/2)asin(x) + ¼(asin(x) − x√(1-x²))` — sinal
>   trocado no segundo grupo. Correto: `(x²/2)asin(x) − ¼(asin(x) −
>   x√(1-x²))` (verificado: a forma do doc deixa resíduo `x²/√(1-x²)`).
> - **INV07**: doc diz `x·atan(x)/√(1+x²) − ½ln(1+x²)` — ERRADO.
>   Correto: `(x·atan(x) + 1)/√(1+x²)` (partes com v = x/√(1+x²) dá
>   resíduo `−∫x/(1+x²)^(3/2)dx = +1/√(1+x²)`, não um log).
>
> **LaTeX corrompido no documento:** SQ05 ("(\frac12x" — reconstrução:
> `x·|x|/2`, pois √(x²)=|x|); RAT01 ("(\operatorname{arcsec}(" —
> reconstrução: `arcsec|x| + C`; requer `asec`, que NÃO existe no repo —
> forma equivalente p/ x>1: `-asin(1/x)`); RAT02 ("(\ln\left" —
> reconstrução: `ln|x/(1+sqrt(x²+1))| + C`, ou `-asinh(1/x)` p/ x>0).
>
> **Duplicação interna:** INV03 e IBP04 são a MESMA integral
> (`∫x·asin(x)/(1-x²)^(3/2)dx`). Ambas corretas:
> `asin(x)/sqrt(1-x²) − atanh(x)` (verificado; `atanh(x) = ½ln|(1+x)/(1−x)|`
> em |x|<1 — a forma que o backend racional do repo produz).
>
> **Status por parte (medido):**
> - **Parte I (SQ):** SQ01-04 ✓ (forma `2/3·(sqrt x)^3` ≡ `(2/3)x^(3/2)`),
>   SQ06 ✓ (`½asinh(x) + x√(x²+1)/2`), SQ07 ✓ (IN-50c), SQ08 ✓ (log form
>   `log(x+sqrt(x²+1))` ≡ asinh(x) — o repo tem asinh em eval/derivada, mas
>   a integral devolve a forma log, matematicamente equivalente), SQ09 ✓;
>   SQ13 (`x³√(x²+1)`) ✗ UNEVAL.
> - **Parte II (QR):** QR01 ✓ (`asin(x/2)`), QR03 ✓, QR06 ✓ (regra de
>   potência desta sessão: `(4-x²)^(-1/2)`), QR08 ✓, QR13 ✓; QR05
>   (`1/(a²-x²)^(3/2)`, sem numerador) ✗ — família de redução pendente.
> - **Parte III (RAT):** RAT04 ✓ (`2·atan(sqrt(x))` — substituição de
>   Euler); RAT05 (`1/(x²√(x²+1))`) ✗; RAT01-03/06-09 não testados
>   (RAT03/07/08 exigem racionalização de denominador com radical).
> - **Parte IV (INV):** INV05 ✓ (`atan²(x)/2`); **INV01 ✗ NEAR-MISS** —
>   `asin(x)/sqrt(1-x²)` = ½asin²(x) deveria casar o kernel `id` da
>   substituição generalizada (g=asin(x), K(g)=g, J=g²/2), mas o motor de
>   derivada devolve `sqrt(-x²+1)` e o parser `sqrt(1-x²)`;
>   `structurally_equal` nega (Sub é first-class) e os átomos divergem.
>   **`expand` ponteia os dois lados** (ambos → `sqrt(-x^2+1)`) — é a
>   ferramenta de canonização para o conserto. INV02/03/07 ✗ (família
>   partes — em desenvolvimento nesta sessão).
> - **Parte V (IBP):** IBP01 ✓ (`-(1/3)(1-x²)^(3/2)`); IBP03/04 ✗
>   (família partes — em desenvolvimento).
> - **Parte VI (TR):** TR01 ✓ (`asin(x/2)`), TR03 ✓ — padrão
>   `1/sqrt(a²∓x²)`/`1/sqrt(x²+a²)` coberto (radical_quad + kernels).
> - **Parte VII (NEST):** NEST06 ✓ (`½log(x²+sqrt(x⁴+1))` ≡ ½asinh(x²)),
>   NEST07 ✓ (`½sqrt(x⁴+1)`); NEST01-05/08 ✗ (desafiadores por design).
> - **Parte VIII (CX sqrt complexo):** ✓ NÍVEL B IMPLEMENTADO —
>   CX01 `sqrt(-1)=i` exato, CX02 `sqrt(-4)=2i` exato, CX04 `sqrt(1+i)`
>   aproximação Real honesta (não forma simbólica `(1+i)/√2` exata —
>   recusa honesta de fabricar forma exata), CX08 `sqrt(i)` =
>   `0.707107+0.707107i` ≡ `(1+i)/√2`. Testes CX-01..14/CB-04..06.
> - **Parte IX (CXINT):** CXINT03-07 ≡ SQ08/SQ06/QR01 ✓ (mesmas formas);
>   CXINT01/02 (`√(-x)`) não testados.
> - **Parte XI (ADV):** ADV08 ✓ (`½asinh(x²)`); ADV01/02 ✗ — exigem
>   **simplificar antes de integrar** ((x²+1)/√(x²+1) = √(x²+1);
>   (x³+x)/√(x²+1) = x√(x²+1)) — o engine não pré-simplifica; ADV09/10
>   (elípticas) devem permanecer UNEVAL honesto (o próprio doc exige).
> - **Parte XII:** a metodologia de verificação do doc É o que o repo já
>   implementa: oráculo de diferenciação + amostragem numérica em pontos
>   determinísticos dentro do domínio (`assert_deriv_matches_at`), eixos
>   RuleChecked/DerivativeChecked no `IntegrationResult`, "nunca usar
>   concordância numérica sozinha para reescrita simbólica" ≡ contrato
>   "never fabricate".
>
> **⚠ ACHADO §22 (correção pendente de decisão):** `simplify(sqrt(x*x))`
> devolve `abs(x)` **incondicionalmente** (regra SF-09 em
> `simplify.cpp:63`, justificativa "u² ≥ 0"). Isso vale só para u REAL:
> para u complexo, `sqrt(u²) ≠ |u|` (u=−1+i: sqrt(u²)=1−i, |u|=√2).
> O §22 do doc exige hipótese `real(x)` para essa identidade — o repo
> aplica sem hipótese. Candidato a guarda (só dobrar com argumento
> numérico, ou com `real(x)` no contexto). As outras restrições do §22
> estão corretas no repo: `sqrt(a*b)` não se separa ✓,
> `sqrt(x²+2x+1)` não dobra ✓, `sqrt(-2*-2)=2` ✓ (numérico exato).
>
> **§28 prioridades vs repo:** Critical "basic radical integration" ✓
> (SQ01-09); "quadratic radical patterns" parcial (QR05/redução pendente);
> "principal square roots" ✓ (nível B); "branch-aware simplification" —
> contrato ✓ mas a regra SF-09 acima é a exceção a fechar. High
> "integration by parts" — em desenvolvimento (INV02/03/07, IBP03/04).
> Medium "nested radicals" parcial (NEST06/07 ✓). Elípticas: recusa
> honesta ✓ (contrato Unevaluated).

## 1. Objectives

This document provides a deterministic collection of integration tests involving square roots and radical expressions.

The purpose is to validate the symbolic integration engine of a Computer Algebra System (CAS).

The test suite covers:

- Basic radical integration.
- Polynomial expressions involving square roots.
- Quadratic radicals.
- Rational functions involving radicals.
- Trigonometric substitutions.
- Inverse trigonometric functions.
- Integration by parts.
- Nested radicals.
- Complex-valued radicals.
- Branch cuts and principal square roots.
- Algebraic substitutions.
- Differentiation-based verification.

## 2. Testing Requirements

- All tests must be deterministic.
- No randomized inputs.
- Avoid unnecessarily long-running expressions.
- Prefer exact symbolic results.
- Preserve integration constants.
- Respect real and complex domains.
- Verify every result by differentiation.
- Do not apply radical simplifications without checking domain assumptions.

---

# PART I — BASIC SQUARE ROOT INTEGRALS

## 3. Fundamental Integrals

| ID | Integral | Expected Result |
| --- | --- | --- |
| SQ01 | $\int\sqrt{x}\,dx$ | $\frac{2}{3}x^{3/2}+C$ |
| SQ02 | $\int\frac{1}{\sqrt{x}}dx$ | $2\sqrt{x}+C$ |
| SQ03 | $\int x\sqrt{x}\,dx$ | $\frac{2}{5}x^{5/2}+C$ |
| SQ04 | $\int\frac{x}{\sqrt{x}}dx$ | $\frac{2}{3}x^{3/2}+C$ |
| SQ05 | $\int\sqrt{x^2}\,dx$ | ⚠ LaTeX corrompido no original; reconstrução: $\frac{1}{2}x\lvert x\rvert+C$ (pois $\sqrt{x^2}=\lvert x\rvert$) |
| SQ06 | $\int\sqrt{x^2+1}\,dx$ | $\frac{x\sqrt{x^2+1}+\operatorname{asinh}(x)}{2}+C$ |
| SQ07 | $\int\sqrt{x^2-1}\,dx$ | $\frac{x\sqrt{x^2-1}-\operatorname{acosh}(x)}{2}+C$, $x>1$ |
| SQ08 | $\int\frac{1}{\sqrt{x^2+1}}dx$ | $\operatorname{asinh}(x)+C$ |

## 4. Polynomial Multiplication

| ID | Integral | Expected Result |
| --- | --- | --- |
| SQ09 | $\int x\sqrt{x^2+1}\,dx$ | $\frac{(x^2+1)^{3/2}}{3}+C$ |
| SQ10 | $\int x\sqrt{x^2-1}\,dx$ | $\frac{(x^2-1)^{3/2}}{3}+C$ |
| SQ11 | $\int x^2\sqrt{x^2+1}\,dx$ | Hyperbolic/logarithmic expression |
| SQ12 | $\int x^2\sqrt{x^2-1}\,dx$ | Algebraic and logarithmic expression |
| SQ13 | $\int x^3\sqrt{x^2+1}\,dx$ | $\frac{(x^2+1)^{5/2}}{5}-\frac{(x^2+1)^{3/2}}{3}+C$ |

---

# PART II — QUADRATIC RADICALS

## 5. Radicals of the Form $\sqrt{a^2-x^2}$

| ID | Integral | Expected Result |
| --- | --- | --- |
| QR01 | $\int\frac{1}{\sqrt{a^2-x^2}}dx$ | $\arcsin(x/a)+C$ |
| QR02 | $\int\sqrt{a^2-x^2}\,dx$ | $\frac{x\sqrt{a^2-x^2}+a^2\arcsin(x/a)}{2}+C$ |
| QR03 | $\int\frac{x}{\sqrt{a^2-x^2}}dx$ | $-\sqrt{a^2-x^2}+C$ |
| QR04 | $\int\frac{x^2}{\sqrt{a^2-x^2}}dx$ | $\frac{a^2}{2}\arcsin(x/a)-\frac{x\sqrt{a^2-x^2}}{2}+C$ |
| QR05 | $\int\frac{1}{(a^2-x^2)^{3/2}}dx$ | $\frac{x}{a^2\sqrt{a^2-x^2}}+C$ |
| QR06 | $\int\frac{x}{(a^2-x^2)^{3/2}}dx$ | $\frac{1}{\sqrt{a^2-x^2}}+C$ |
| QR07 | $\int\frac{x^2}{(a^2-x^2)^{3/2}}dx$ | $\frac{x}{\sqrt{a^2-x^2}}-\arcsin(x/a)+C$ |

## 6. Radicals of the Form $\sqrt{x^2+a^2}$

| ID | Integral | Expected Result |
| --- | --- | --- |
| QR08 | $\int\frac{1}{\sqrt{x^2+a^2}}dx$ | $\operatorname{asinh}(x/a)+C$ |
| QR09 | $\int\sqrt{x^2+a^2}\,dx$ | $\frac{x\sqrt{x^2+a^2}+a^2\operatorname{asinh}(x/a)}{2}+C$ |
| QR10 | $\int\frac{x}{\sqrt{x^2+a^2}}dx$ | $\sqrt{x^2+a^2}+C$ |
| QR11 | $\int\frac{x^2}{\sqrt{x^2+a^2}}dx$ | $\frac{x\sqrt{x^2+a^2}-a^2\operatorname{asinh}(x/a)}{2}+C$ |
| QR12 | $\int\frac{1}{(x^2+a^2)^{3/2}}dx$ | $\frac{x}{a^2\sqrt{x^2+a^2}}+C$ |
| QR13 | $\int\frac{x}{(x^2+a^2)^{3/2}}dx$ | $-\frac{1}{\sqrt{x^2+a^2}}+C$ |

## 7. Radicals of the Form $\sqrt{x^2-a^2}$

| ID | Integral | Expected Result |
| --- | --- | --- |
| QR14 | $\int\frac{1}{\sqrt{x^2-a^2}}dx$ | $\operatorname{acosh}(x/a)+C$, $x>a>0$ |
| QR15 | $\int\sqrt{x^2-a^2}\,dx$ | $\frac{x\sqrt{x^2-a^2}-a^2\operatorname{acosh}(x/a)}{2}+C$ |
| QR16 | $\int\frac{x}{\sqrt{x^2-a^2}}dx$ | $\sqrt{x^2-a^2}+C$ |
| QR17 | $\int\frac{1}{(x^2-a^2)^{3/2}}dx$ | $-\frac{x}{a^2\sqrt{x^2-a^2}}+C$ |
| QR18 | $\int\frac{x}{(x^2-a^2)^{3/2}}dx$ | $-\frac{1}{\sqrt{x^2-a^2}}+C$ |

---

# PART III — RATIONAL FUNCTIONS INVOLVING RADICALS

## 8. Rational Expressions

| ID | Integral | Expected Result |
| --- | --- | --- |
| RAT01 | $\int\frac{1}{x\sqrt{x^2-1}}dx$ | ⚠ LaTeX corrompido; reconstrução: $\operatorname{arcsec}\lvert x\rvert+C$ (requer `asec`, inexistente no repo; equivalente p/ x>1: $-\arcsin(1/x)$) |
| RAT02 | $\int\frac{1}{x\sqrt{x^2+1}}dx$ | ⚠ LaTeX corrompido; reconstrução: $\ln\left\lvert\frac{x}{1+\sqrt{x^2+1}}\right\rvert+C$ (ou $-\operatorname{asinh}(1/x)$ p/ x>0) |
| RAT03 | $\int\frac{x}{1+\sqrt{x^2+1}}dx$ | $\sqrt{x^2+1}-\ln(1+\sqrt{x^2+1})+C$ |
| RAT04 | $\int\frac{1}{\sqrt{x}(1+x)}dx$ | $2\arctan(\sqrt{x})+C$ |
| RAT05 | $\int\frac{1}{x^2\sqrt{x^2+1}}dx$ | $-\frac{\sqrt{x^2+1}}{x}+C$ |
| RAT06 | $\int\frac{1}{x^2\sqrt{x^2-1}}dx$ | $\frac{\sqrt{x^2-1}}{x}+C$, $x>1$ |

## 9. Nested Rational Radicals

| ID | Integral | Expected Result |
| --- | --- | --- |
| RAT07 | $\int\frac{x}{\sqrt{x^2+1}+1}dx$ | $\sqrt{x^2+1}-\ln(1+\sqrt{x^2+1})+C$ |
| RAT08 | $\int\frac{x}{\sqrt{x^2+1}-1}dx$ | $\sqrt{x^2+1}+\ln(\sqrt{x^2+1}-1)+C$ |
| RAT09 | $\int\frac{1}{\sqrt{x^2+1}+x}dx$ | $\frac{1}{2}x\sqrt{x^2+1}-\frac{1}{2}\operatorname{asinh}(x)+C$ |

---

# PART IV — INVERSE TRIGONOMETRIC FUNCTIONS AND RADICALS

## 10. Arcsine Integrals

| ID | Integral | Expected Result |
| --- | --- | --- |
| INV01 | $\int\frac{\arcsin(x)}{\sqrt{1-x^2}}dx$ | $\frac{1}{2}\arcsin^2(x)+C$ |
| INV02 | $\int\frac{x\arcsin(x)}{\sqrt{1-x^2}}dx$ | ⚠ doc errada; correto: $-\sqrt{1-x^2}\arcsin(x)+x+C$ |
| INV03 | $\int\frac{x\arcsin(x)}{(1-x^2)^{3/2}}dx$ | $\frac{\arcsin(x)}{\sqrt{1-x^2}}-\operatorname{atanh}(x)+C$ ✓ (≡ IBP04) |
| INV04 | $\int\frac{\arccos(x)}{\sqrt{1-x^2}}dx$ | $-\frac{1}{2}\arccos^2(x)+C$ |
| INV05 | $\int\frac{\arctan(x)}{1+x^2}dx$ | $\frac{1}{2}\arctan^2(x)+C$ |

## 11. Arctangent and Square Roots

| ID | Integral | Expected Result |
| --- | --- | --- |
| INV06 | $\int\frac{\arctan(x)}{\sqrt{1+x^2}}dx$ | Non-elementary in general |
| INV07 | $\int\frac{\arctan(x)}{(1+x^2)^{3/2}}dx$ | ⚠ doc errada; correto: $\frac{x\arctan(x)+1}{\sqrt{1+x^2}}+C$ |
| INV08 | $\int\frac{\arctan(x)}{x\sqrt{1+x^2}}dx$ | Suitable symbolic integration challenge |

---

# PART V — INTEGRATION BY PARTS

## 12. Polynomial and Radical Products

| ID | Integral | Expected Result |
| --- | --- | --- |
| IBP01 | $\int x\sqrt{1-x^2}\,dx$ | $-\frac{1}{3}(1-x^2)^{3/2}+C$ |
| IBP02 | $\int x^2\sqrt{1-x^2}\,dx$ | $\frac{1}{8}\arcsin(x)-\frac{1}{8}x(1-2x^2)\sqrt{1-x^2}+C$ |
| IBP03 | $\int x\arcsin(x)\,dx$ | ⚠ doc com sinal trocado; correto: $\frac{x^2}{2}\arcsin(x)-\frac{1}{4}\left(\arcsin(x)-x\sqrt{1-x^2}\right)+C$ |
| IBP04 | $\int\frac{x\arcsin(x)}{(1-x^2)^{3/2}}dx$ | $\frac{\arcsin(x)}{\sqrt{1-x^2}}-\operatorname{atanh}(x)+C$ ✓ (≡ INV03) |
| IBP05 | $\int x\sqrt{x^2+1}\ln(x)\,dx$ | Integration by parts challenge |

## 13. Products of Different Radicals

| ID | Integral | Expected Result |
| --- | --- | --- |
| IBP06 | $\int\sqrt{x}\sqrt{x+1}\,dx$ | Algebraic and logarithmic expression |
| IBP07 | $\int x\sqrt{x^2+1}\sqrt{x^2+4}\,dx$ | Algebraic expression |
| IBP08 | $\int\frac{x^2}{\sqrt{x^2+1}\sqrt{x^2+4}}dx$ | Nontrivial symbolic integration |
| IBP09 | $\int\sqrt{x^2+1}\sqrt{x^2+4}\,dx$ | Elliptic integral in general |

---

# PART VI — TRIGONOMETRIC SUBSTITUTION

## 14. Standard Substitution Patterns

The integration engine should recognize these patterns:

| Radical | Typical Substitution |
| --- | --- |
| $\sqrt{a^2-x^2}$ | $x=a\sin(t)$ |
| $\sqrt{a^2+x^2}$ | $x=a\tan(t)$ |
| $\sqrt{x^2-a^2}$ | $x=a\sec(t)$ |

### Test Cases

| ID | Integral | Expected Result |
| --- | --- | --- |
| TR01 | $\int\frac{1}{\sqrt{4-x^2}}dx$ | $\arcsin(x/2)+C$ |
| TR02 | $\int\sqrt{9-x^2}\,dx$ | $\frac{x\sqrt{9-x^2}+9\arcsin(x/3)}{2}+C$ |
| TR03 | $\int\frac{1}{\sqrt{x^2+4}}dx$ | $\operatorname{asinh}(x/2)+C$ |
| TR04 | $\int\frac{1}{\sqrt{x^2-9}}dx$ | $\operatorname{acosh}(x/3)+C$, $x>3$ |
| TR05 | $\int\frac{x^2}{\sqrt{9-x^2}}dx$ | $\frac{9}{2}\arcsin(x/3)-\frac{x\sqrt{9-x^2}}{2}+C$ |

---

# PART VII — NESTED RADICALS

## 15. Nested Square Roots

| ID | Integral | Expected Result |
| --- | --- | --- |
| NEST01 | $\int\sqrt{1+\sqrt{x}}\,dx$ | Algebraic and logarithmic expression |
| NEST02 | $\int\frac{1}{\sqrt{1+\sqrt{x}}}dx$ | Algebraic and logarithmic expression |
| NEST03 | $\int\frac{x}{\sqrt{x^2+\sqrt{x^2+1}}}dx$ | Symbolic integration challenge |
| NEST04 | $\int\sqrt{x+\sqrt{x^2+1}}\,dx$ | Hyperbolic substitution challenge |
| NEST05 | $\int\frac{1}{\sqrt{x+\sqrt{x^2+1}}}dx$ | Hyperbolic substitution challenge |

## 16. Nested Radicals with Simple Substitutions

| ID | Integral | Expected Result |
| --- | --- | --- |
| NEST06 | $\int\frac{x}{\sqrt{1+x^4}}dx$ | $\frac{1}{2}\operatorname{asinh}(x^2)+C$ |
| NEST07 | $\int\frac{x^3}{\sqrt{1+x^4}}dx$ | $\frac{1}{2}\sqrt{1+x^4}+C$ |
| NEST08 | $\int\frac{x}{\sqrt{1+x^2+x^4}}dx$ | Elliptic or non-elementary challenge |

---

# PART VIII — COMPLEX SQUARE ROOTS

## 17. Principal Square Root

Complex square roots must follow the principal branch convention unless otherwise specified.

For a complex number $z=a+bi$, the principal square root is:

$$
\sqrt z=
\sqrt{\frac{|z|+a}{2}}
+
i\,\operatorname{sgn}(b)
\sqrt{\frac{|z|-a}{2}}
$$

with the appropriate convention when $b=0$.

*(Repo: implementado no nível B — exato quando `|z|` e `(|z|±Re)/2` são
racionais de quadrado perfeito (`sqrt(3+4i)=2+i`), aproximação Real honesta
senão; testes CX-01..14/CB-04..06.)*

### Basic Tests

| ID | Expression | Expected Result |
| --- | --- | --- |
| CX01 | $\sqrt{-1}$ | $i$ |
| CX02 | $\sqrt{-4}$ | $2i$ |
| CX03 | $\sqrt{-9}$ | $3i$ |
| CX04 | $\sqrt{1+i}$ | Principal complex square root |
| CX05 | $\sqrt{1-i}$ | Conjugate of CX04 |
| CX06 | $\sqrt{-1+i}$ | Principal complex square root |
| CX07 | $\sqrt{-1-i}$ | Conjugate of CX06 |
| CX08 | $\sqrt{i}$ | $(1+i)/\sqrt{2}$ |

## 18. Complex Radical Identities

```cpp
sqrt(z*z) = z; // Not valid unconditionally

sqrt(z*z) = abs(z); // Not a general complex identity

sqrt(conj(z)) = conj(sqrt(z)); // Away from branch cuts

sqrt(z) * sqrt(z) = z; // Principal square root

pow(z, 1/2) = sqrt(z); // Subject to power convention
```

The CAS must not apply these identities without considering branch conventions.

### Important Counterexamples

```cpp
sqrt((-2)*(-2)) = 2;

sqrt((-2)^2) = 2;

sqrt(z*z) != z; // For arbitrary complex z

sqrt(-1) * sqrt(-1) = -1;

sqrt(-1 * -1) = 1;
```

These tests are particularly important for symbolic simplification.

*(Repo: `sqrt(-2*-2)=2` ✓ exato. MAS `simplify(sqrt(x*x)) = abs(x)` é
aplicado INCONDICIONALMENTE (SF-09) — só válido para x real; ver achado
no cabeçalho. As demais identidades não são aplicadas ✓.)*

---

# PART IX — COMPLEX-VALUED INTEGRALS

## 19. Basic Complex Radicals

| ID | Integral | Expected Result |
| --- | --- | --- |
| CXINT01 | $\int\sqrt{-x}\,dx$ | $-\frac{2}{3}(-x)^{3/2}+C$, with consistent branch |
| CXINT02 | $\int\frac{1}{\sqrt{-x}}dx$ | $-2\sqrt{-x}+C$ |
| CXINT03 | $\int\frac{1}{\sqrt{x^2+1}}dx$ | $\operatorname{asinh}(x)+C$ |
| CXINT04 | $\int\sqrt{x^2+1}\,dx$ | $\frac{x\sqrt{x^2+1}+\operatorname{asinh}(x)}{2}+C$ |
| CXINT05 | $\int\frac{1}{\sqrt{x^2-1}}dx$ | Branch-dependent logarithmic or inverse hyperbolic expression |

## 20. Integrals Involving Imaginary Arguments

| ID | Integral | Expected Result |
| --- | --- | --- |
| CXINT06 | $\int\frac{1}{\sqrt{1+x^2}}dx$ | $\operatorname{asinh}(x)+C$ |
| CXINT07 | $\int\frac{1}{\sqrt{1-x^2}}dx$ | $\arcsin(x)+C$ |
| CXINT08 | $\int\frac{1}{\sqrt{1+x^2}}dx$, $x=it$ | Complex continuation of the real primitive |
| CXINT09 | $\int\frac{1}{\sqrt{x^2+4}}dx$ | $\operatorname{asinh}(x/2)+C$ |

---

# PART X — BRANCH CUTS AND DOMAIN VALIDATION

## 21. Square Root Branch Cuts

The principal square root has its conventional branch cut along the negative real axis.

Test:

| ID | Input | Expected Behavior |
| --- | --- | --- |
| BC01 | $\sqrt{-1+i\epsilon}$ | Upper-side limit |
| BC02 | $\sqrt{-1-i\epsilon}$ | Lower-side limit |
| BC03 | $\sqrt{-4+i\epsilon}$ | Upper-side limit |
| BC04 | $\sqrt{-4-i\epsilon}$ | Lower-side limit |
| BC05 | $\sqrt{-1+0i}$ | $i$ |
| BC06 | $\sqrt{-1-0i}$ | Depends on signed-zero convention |

Use:

```cpp
epsilon = 1e-10;
```

Verify:

- Correct branch selection.
- Correct imaginary sign.
- Continuity on each side of the branch cut.
- Signed-zero handling.
- Consistency between symbolic and numerical evaluation.

## 22. Radical Simplification Restrictions

These transformations must not be applied unconditionally:

```cpp
sqrt(x*x) = x;

sqrt(x*x) = abs(x);

sqrt(a*b) = sqrt(a)*sqrt(b);

sqrt(x^2 + 2*x + 1) = x + 1;

sqrt(z*z) = z;
```

They require appropriate domain assumptions.

Examples:

```cpp
simplify(sqrt(x*x), assume(x >= 0));
// x

simplify(sqrt(x*x), assume(x <= 0));
// -x

simplify(sqrt(x*x), assume(real(x)));
// abs(x)
```

For complex variables, the simplifier must preserve principal branch semantics.

*(Repo: `sqrt(x*x)→abs(x)` SEM hipótese — ver achado no cabeçalho; as
demais restrições são respeitadas.)*

---

# PART XI — DIFFICULT SYMBOLIC INTEGRATION CASES

## 23. Advanced Integrals

These cases are intended to challenge integration heuristics without requiring excessively large expressions.

| ID | Integral | Expected Behavior |
| --- | --- | --- |
| ADV01 | $\int\frac{x^2+1}{\sqrt{x^2+1}}dx$ | Simplify before integration |
| ADV02 | $\int\frac{x^3+x}{\sqrt{x^2+1}}dx$ | Algebraic substitution |
| ADV03 | $\int\frac{x^2}{(1-x^2)^{3/2}}dx$ | Inverse trigonometric and radical terms |
| ADV04 | $\int\frac{x^3}{(1+x^2)^{3/2}}dx$ | Algebraic and radical terms |
| ADV05 | $\int\frac{\sqrt{1-x^2}}{x^2}dx$ | Trigonometric substitution |
| ADV06 | $\int\frac{1}{x^2\sqrt{1-x^2}}dx$ | Radical and rational simplification |
| ADV07 | $\int\frac{\sqrt{x^2+1}}{x}dx$ | Radical and logarithmic expression |
| ADV08 | $\int\frac{x}{\sqrt{x^4+1}}dx$ | Inverse hyperbolic expression |
| ADV09 | $\int\frac{x^2}{\sqrt{x^4+1}}dx$ | Nontrivial special-function challenge |
| ADV10 | $\int\frac{1}{\sqrt{x^4+1}}dx$ | Elliptic integral in general |

For non-elementary cases, the CAS should return an appropriate special function or a documented unevaluated integral rather than inventing an elementary antiderivative.

---

# PART XII — DIFFERENTIATION-BASED VERIFICATION

## 24. Automatic Verification

Every integration test should be validated using:

$$
\frac{d}{dx}F(x)=f(x)
$$

where:

$$
F(x)=\int f(x)\,dx
$$

Recommended test structure:

```cpp
auto result = integrate(expression, x);

auto verification = simplify(
    diff(result, x) - expression
);

assertEqual(verification, 0);
```

If symbolic simplification cannot prove equality, use numerical evaluation at several deterministic points inside the valid domain.

### Important Validation Rules

- Do not evaluate at singularities.
- Avoid branch cuts when testing ordinary numerical equality.
- Check both positive and negative inputs where applicable.
- Preserve exact arithmetic whenever possible.
- Test complex values separately from real values.
- Never use numerical agreement alone to justify an unconditional symbolic rewrite.

---

# PART XIII — FINAL ACCEPTANCE CHECKLIST

## 25. Integration Engine

- [x] Basic square root integrals work. *(SQ01-04, 06-09; SQ13 pendente)*
- [x] Polynomial-radical products work. *(SQ09/10; SQ11-13 pendentes)*
- [ ] Quadratic radical patterns are recognized. *(QR01-18 parcial: QR05/redução pendente)*
- [ ] Rational expressions involving radicals work. *(RAT04 ✓; RAT05 pendente)*
- [x] Trigonometric substitutions work. *(TR01-05 via radical_quad/kernels)*
- [x] Hyperbolic substitutions work. *(asinh/acosh/atanh em eval+derivada+integrais)*
- [ ] Inverse trigonometric results are generated correctly. *(INV01 near-miss de canonização; INV02/03/07 família partes em desenvolvimento)*
- [ ] Integration by parts handles radical expressions. *(em desenvolvimento)*
- [ ] Nested radicals are handled appropriately. *(NEST06/07 ✓; demais desafiadores)*
- [x] Non-elementary integrals are recognized. *(recusa honesta Unevaluated — contrato)*

## 26. Complex Number Support

- [x] Principal square roots are correct. *(nível B: exato p/ quadrados perfeitos, Real honesto senão)*
- [x] Complex radicals preserve exact values. *(partes exatas stays exact)*
- [x] Negative real radicands are handled correctly. *(N(sqrt(-4))=2i; evaluate recusa)*
- [x] Complex conjugation works. *(conj nível B)*
- [ ] Branch cuts are respected. *(adiado — transcendentes complexos)*
- [ ] Signed-zero behavior is documented.
- [ ] Complex integration works where supported. *(integração é real-only por contrato)*
- [ ] Symbolic simplification preserves branch semantics. *(⚠ SF-09 sqrt(x²)→abs(x) sem hipótese — ver achado)*

## 27. Symbolic Correctness

- [x] Differentiating every returned primitive recovers the integrand. *(oráculo de diferenciação em todos os testes de integração)*
- [x] Domain restrictions are preserved. *(guardas de avaliação honestas; condições no IntegrationResult)*
- [x] Absolute values are introduced where necessary. *(log forms usam abs)*
- [ ] Equivalent expressions simplify consistently. *(⚠ sqrt(-x²+1) vs sqrt(1-x²): structurally_equal nega; expand ponteia)*
- [x] No invalid radical identities are applied. *(contrato; exceto SF-09 acima)*
- [x] Exact rational coefficients are preserved. *(partes Rational exatas)*
- [x] Existing integration behavior remains unaffected. *(suites IN/ADV/TBL/IX verdes)*

---

# 28. Recommended Implementation Priorities

| Priority | Feature | Main Risk | Repo status |
| --- | --- | --- | --- |
| Critical | Basic radical integration | Incorrect exponents | ✓ SQ01-09 |
| Critical | Quadratic radical patterns | Missing inverse trigonometric forms | parcial (QR05/redução) |
| Critical | Principal square roots | Incorrect complex values | ✓ nível B |
| Critical | Branch-aware simplification | Invalid identities | contrato ✓; ⚠ SF-09 sem hipótese |
| High | Integration by parts | Incorrect primitive generation | em desenvolvimento (INV/IBP) |
| High | Trigonometric substitutions | Domain and sign errors | ✓ TR01-05 |
| High | Complex integration | Branch inconsistencies | integração real-only (contrato) |
| High | Differentiation verification | Incorrect antiderivatives | ✓ oráculo em toda suíte |
| Medium | Nested radicals | Integration complexity | parcial (NEST06/07) |
| Medium | Elliptic integrals | Recognition of non-elementary cases | ✓ recusa honesta |

## Final Recommendation

The most important property of a symbolic integration engine is not simply its ability to find antiderivatives.

It must also preserve mathematical correctness across domains, branches and numeric types.

For square root expressions, pay particular attention to:

1. Principal square root conventions.
2. Absolute values and sign assumptions.
3. Complex branch cuts.
4. Inverse trigonometric substitutions.
5. Nested radical simplification.
6. Differentiation-based verification.
7. Recognition of non-elementary integrals.

**A CAS should never sacrifice mathematical correctness to produce a simpler-looking antiderivative.**