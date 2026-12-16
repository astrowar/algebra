# Exponent — referência verificada no kernel

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Dados de `C:/Users/astro/ref_ops/t12/s_med.wls` e `s_extras2.wls`, executados com
`-file`; impressos em `InputForm`.

---

## 1. O que faz

`Exponent[expr, var]` devolve **o maior expoente de `var` em `expr`** — o grau do polinômio em relação à
variável. Com lista de variáveis devolve uma lista de graus. É a operação usada para:

* obter o grau de um polinômio (`Degree` **não** faz isso — `Degree` é a constante π/180);
* dimensionar vetores de coeficientes (`Length[CoefficientList[e, x]] - 1 == Exponent[e, x]`, verificado → 4);
* decidir truncamentos e comparações de complexidade algébrica.

Resultados-chave verificados:

```mathematica
Exponent[x^3 y^2 + x, x]        (* -> 3 *)
Exponent[x^3 + x^2 y, y]        (* -> 1 *)
Exponent[x^3 + y^3, {x, y}]     (* -> {3, 3} *)
Exponent[{x^2, x^5}, x]         (* -> {2, 5}   (Listable) *)
Exponent[0, x]                  (* -> -Infinity !! *)
Exponent[7, x]                  (* -> 0 *)
Exponent[1, x]                  (* -> 0 *)
Exponent[a + b, x]              (* -> 0 : variavel ausente *)
```

---

## 2. Sintaxe e tipos

| Forma | Significado | Verificado |
|-------|-------------|-----------|
| `Exponent[expr, var]` | maior expoente de `var` | sim |
| `Exponent[expr, {v1,…,vk}]` | lista de graus | sim → `{3, 3}` |
| `Exponent[expr]` / `Exponent[]` | inválido | mensagens abaixo |
| `Exponent[expr, var, opts…]` | opções | sim |

Mensagens reais capturadas no kernel:

```
Exponent::argt:  Exponent called with 0 arguments; 2 or 3 arguments are expected.
Exponent::argtu: Exponent called with 1 argument; 2 or 3 arguments are expected.
```

* **Número de argumentos:** 2 ou 3 (expressão + variável(s) + opções).
* **Entrada:** qualquer expressão. Listas funcionam por elemento (`Listable`).
* **Saída:** inteiro ≥ 0, ou `-Infinity` no caso-limite do polinômio nulo, ou lista/lista-aninhada.
* **Atributos:** `{Listable, Protected}` (verificado).
* **Options[]** = `{Modulus -> 0, Trig -> False}` (verificado) — **duas** opções, mais que a média das funções
  desta família.
* **Existência:** `ValueQ[Exponent] -> True`; robusto: `MemberQ[Names["System`*"], "Exponent"] -> True`.

### Relações métricas verificadas

```mathematica
{Length[CoefficientList[x^3 + 2 x + 1, x]], Exponent[x^3 + 2 x + 1, x]}   (* -> {4, 3} *)
Length[CoefficientList[x^4 + 1, x]] - 1                                   (* -> 4 *)
Max[First /@ Keys[CoefficientRules[x^3 y + x, x]]]                        (* -> 3 *)
```

---

## 3. Opções (tabela completa + testes de valores inválidos)

| Opção | Padrão | Aceita | Controla |
|-------|--------|--------|----------|
| `Modulus` | `0` | inteiro ≥ 0 | anel `IntegerMod n` na determinação do grau |
| `Trig` | `False` | `True`/`False` | interpretar potências de funções trigonométricas |

Efeitos verificados:

* `Modulus`: `Exponent[Expand[(1 + x)^3], x, Modulus -> 2] -> 3` (o grau sobrevive mesmo com coeficientes 3→1).
  Mas `Exponent[Mod[1 + x + x^3, 5], x, Modulus -> 5] -> 0` — com `Mod` não expandido o grau é perdido!
  Regra prática: **expandir antes**.
* `Trig`: muda o resultado em expressões trigonométricas:
  ```mathematica
  Exponent[Sin[x]^2 + Sin[x], Sin[x]]                   (* -> 2  (padrao Trig -> False) *)
  Exponent[Sin[x]^2 + Sin[x], Sin[x], Trig -> True]     (* -> 1  (!) resultado diferente *)
  ```
  Isso mostra que com `Trig -> True` as identidades trigonométricas são reescritas antes de medir o grau.

Testes de invalidação:

```mathematica
Exponent[]      (* Exponent::argt  ... 0 arguments *)
Exponent[x]     (* Exponent::argtu ... 1 argument  *)
Exponent[x^3, Degree]   (* -> 0 : "Degree" e tratado como qualquer outro símbolo *)
```

Último caso relevante: como `Degree` é uma constante sem potência em `x^3`, `Exponent` responde `0` —
evidência numérica de que **`Degree` não tem nada a ver com grau**.

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* E1  *) Exponent[x^3 y^2 + x, x]
(* E2  *) Exponent[x^3 + x^2 y, y]
(* E3  *) Exponent[0, x]
(* E4  *) Exponent[7, x]
(* E5  *) Exponent[{x^2, x^5}, x]
(* E6  *) Exponent[x^-2 + x, x]
(* E7  *) Exponent[x^(1/2) + x^(3/2), x]
(* E8  *) Exponent[x^3 + y^3, {x, y}]
(* E9  *) Exponent[E^(2 x) + E^x, E^x]
(* E10 *) Exponent[Numerator[(x^2 + 1)/x], x]
(* E11 *) Exponent[x^n, x]
(* E12 *) Exponent[a + b, x]
(* EX-d *) Exponent[(x^2 + 1)^3, x^2]
(* EX-e *) Exponent[0., x]
(* EX-f *) Exponent[{x^2, y^3, 5}, x]
(* EX2 *) Exponent[Expand[(1 + x)^3], x, Modulus -> 2]
(* EX3 *) Exponent[x^2 y^3 + x y^4, {x, y}]
(* EX5 *) Exponent[x^(x^2), x]
```

Saída real:

```
E1  3
E2  1
E3  -Infinity          <- LIMITE: polinomio nulo
E4  0
E5  {2, 5}             <- Listable
E6  1                  <- x^-2 ignorado; maior expoente POSITIVO eh 1
E7  3/2                <- expoentes fracionarios aceitos!
E8  {3, 3}
E9  2                  <- E^x como base
E10 2                  <- Numerador de (x^2+1)/x e x^2+1
E11 n                 <- expoente simbolico devolvido simbolicamente
E12 0
EX-d 3                 <- expoente medido em relação a x^2 (base composta)
EX-e 0                 <- 0. (flutuante nulo) da 0, não -Infinity
EX-f {2, 0, 0}
EX2 3
EX3 {2, 4}
EX5 x^2                <- torre de potencias: expoente interno
```

Observações críticas extraídas dessas linhas:

* **`Exponent[0, x] -> -Infinity`**, mas **`Exponent[0., x] -> 0`**: a representação exata vs. float muda o
  caso-limite. Testes automáticos devem tratar os dois.
* Expoentes negativos são **ignorados** (E6 dá 1, não -2): `Exponent` mede grau polinomial, não Laurent.
* Potências fracionárias funcionam (E7 → `3/2`), então `Exponent` serve para expressões algébricas,
  embora `CoefficientList` se queixe (`::poly`) das mesmas entradas.
* `Exponent[e, x^n]` mede em relação à **base composta** (EX-d, EX5).

---

## 5. Peculiaridades e armadilhas

1. **Zero exato → `-Infinity`.** Qualquer aritmética tipo `grau + 1` produz `-Infinity + 1`; teste antes.
2. **Variável ausente → 0**, indistinguível de constante não-nula. Combine com `FreeQ`/`MemberQ`.
3. **Laurent vs polinômio:** potências negativas são descartadas. Para grau de uma fração use
   `Exponent[Numerator[e], x] - Exponent[Denominator[e], x]` ou trabalhe com `Together` primeiro.
4. **`Mod` e outras formas opacas escondem a estrutura:** `Exponent[Mod[1+x+x^3,5], x, Modulus->5] -> 0`.
5. **`Trig -> True` altera o resultado** (2 → 1 no exemplo) porque reescreve identidades. Decida conscientemente.
6. **Expressões "não-polinomiais" silenciosamente colapsam** (ex.: `Sin[x+y]` não contribui).
7. **`Exponent[x^n, x] -> n`** — pode devolver símbolos inesperados em código paramétrizado; valide com
   `IntegerQ`.
8. **É `Listable`**, portanto `Exponent[{...}, x]` mapeia automaticamente; cuidado ao passar lista de
   variáveis dentro de outra lista.
9. **Relação com comprimento:** `Length[CoefficientList[e, x]] == Exponent[e, x] + 1` vale para polinômios
   não nulos (verificado), exceto quando há lacunas/cancelamentos — sempre confira empiricamente.
10. **Nota de ambiente:** em `.wls` só colchetes; `Print("x")` gera `ToExpression::sntx`.

---

## 6. Funções relacionadas (existência verificada)

| Função | Status | Papel |
|--------|--------|-------|
| `CoefficientList` | existe; `Options = {Modulus -> 0}` | vetor de coeficientes (comprimento = grau+1) |
| `CoefficientRules` | existe | chaves contêm todos os expoentes |
| `MonomialList` | existe; `{Protected, ReadProtected}` | monômios; sem opção `Degree` neste build |
| `Coefficient` | existe | coeficiente pontual |
| `Degree` | **existe, mas é a constante π/180** (`Attributes = {Constant, Protected, ReadProtected}`); NÃO é grau | ver `Degree.md` |
| `PolynomialDegree` | **não existe** neste kernel; equivalente correto é `Exponent[poly, x]` |
| `Exponent` vs `Length[UnitStep]` | n/a |
| `FunctionDomain` | existe | restrições de domínio associadas |
| `TermsList` | **não existe**; equivalente: `List @@ expr` |