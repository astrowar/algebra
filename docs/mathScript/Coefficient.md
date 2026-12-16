# Coefficient — referência verificada no kernel

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Dados de `C:/Users/astro/ref_ops/t12/s_collect.wls` e `s_verify.wls`, executados com
`wolframscript.exe -file`; impressos em `InputForm`.

---

## 1. O que faz

`Coefficient[expr, var]` devolve o **coeficiente do termo de grau 1** de `var` em `expr`;
`Coefficient[expr, var, n]` devolve o coeficiente de `var^n`. É a consulta pontual da estrutura polinomial:

* `Coefficient[(1+x)^5, x, 2] -> 10` (binomial C(5,2)).
* `Coefficient[(1+x)^5, x] -> 5` (forma binária: grau 1 por padrão).
* `Coefficient[x + y, {x, y}] -> {1, 1}` — uma lista de coeficientes, um por variável.
* `Coefficient[x^2 + y^2, {x, y}, {1, 2}] -> {0, 1}` — expoentes por variável em lista paralela.

Casos-limite importantes verificados: fora do intervalo devolve `0` (não erro); em expressões não
polinomiais usa a estrutura "formal" (ex.: fração e `E^x`).

---

## 2. Sintaxe e tipos

| Forma | Significado | Verificado |
|-------|-------------|-----------|
| `Coefficient[expr, var]` | coeficiente de `var^1` | sim |
| `Coefficient[expr, var, n]` | coeficiente de `var^n` | sim |
| `Coefficient[expr, {v1,…,vk}]` | lista: grau 1 em cada | sim → `{1, 1}` |
| `Coefficient[expr, {v1,…,vk}, {n1,…,nk}]` | expoentes pareados | sim → `{0, 1}` |
| `Coefficient[]` | inválido | `Coefficient::argt` ("2 or 3 arguments are expected") |
| `Coefficient[expr]` | inválido | idem |

Mensagens reais capturadas:

```
Coefficient::argt: Coefficient called with 0 arguments; 2 or 3 arguments are expected.
```

* **Entrada:** qualquer expressão. Listas funcionam elemento a elemento:
  `Coefficient[{(1 + x)^5, x^2}, x, 2] -> {10, 1}`.
* **Saída:** escalar (inteiro, racional ou simbólico); lista quando a variável é lista.
* **Atributos:** verificado via `Attributes[Coefficient]`; `Options[Coefficient] = {Modulus -> 0}`.
* **Existência:** `ValueQ[Coefficient] -> True`; `Length[DownValues[Coefficient]] -> 0`;
  critério robusto: `MemberQ[Names["System`*"], "Coefficient"] -> True`.

---

## 3. Opções (tabela completa + testes de valores inválidos)

| Opção | Padrão | Aceita | Controla |
|-------|--------|--------|----------|
| `Modulus` | `0` | inteiro ≥ 0 (`0` desliga) | interpretar coeficientes em `IntegerMod n` |

`Options[Coefficient]` devolveu exatamente `{Modulus -> 0}` — há **apenas uma opção**. Consequências
verificadas:

* Não existe opção para "grau por defeito", nem `Trig`, nem `Extension`. Quem precisa de outro comportamento
  deve pré-processar (`Expand`, `Collect`, `Factor`).
* `Coefficient[Expand[(1 + x)^3], x, 2, Modulus -> 2] -> 1` — o coeficiente 3 é exibido como 1 em GF(2).
* Passar uma opção inexistente aciona o mecanismo padrão de opções (`::optx` / `::nonopt`) e a chamada
  devolve a expressão original.

Valores testados para `n`:

| `n` | Exemplo | Resultado | Observação |
|-----|---------|-----------|------------|
| `2` | `(1+x)^5`, n=2 | `10` | normal |
| ausente | `(1+x)^5` | `5` | equivale a n=1 |
| `5` | `(1+x)^5` | `1` | grau máximo |
| `6` | `(1+x)^5` | `0` | fora do intervalo → 0, sem aviso |
| `-1` | `(1+x)^5` | `0` | expoente negativo → 0 |
| `1/2` | `x^(1/2) + x` | `1` | funciona com expoente fracionário |
| símbolo `n` | `a x^n + b x` | `a` | casa com `x^n` simbólico! |
| símbolo `n` em `x + y` | `Coefficient[x+y, x, n]` | `0` | sem correspondência formal → 0 |

Incompatibilidades estruturais verificadas:

```mathematica
Coefficient[x + y, {x, y}, 1]     (* -> {1, 1} : aceita n escalar com vars lista *)
Coefficient[x + y, x, {1, 2}]     (* -> {1, 0} : aceita lista de n com var unica *)
```

Ou seja, o kernel **aceita mistura escalar/lista**, replicando o resultado; não há erro nem aviso. Isso é
útil (permite vetorizar) e perigoso (falhas silenciosas se as listas tiverem comprimentos diferentes).

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* K1  *) Coefficient[(1 + x)^5, x, 2]
(* K2  *) Coefficient[(1 + x)^5, x]
(* K3  *) Coefficient[(1 + x)^5, x, 5]
(* K4  *) Coefficient[(1 + x)^5, x, 6]
(* K5  *) Coefficient[(1 + x)^5, x, -1]
(* K6  *) Coefficient[x + y, {x, y}]
(* K7  *) Coefficient[x^2 + y^2, {x, y}, {1, 2}]
(* K8  *) Coefficient[{x + y, 3 x}, {x, y}]
(* K9  *) Coefficient[a + b, x]
(* K10 *) Coefficient[x^-2 + x, x]
(* K11 *) Coefficient[x^(1/2) + x, x, 1/2]
(* K12 *) Coefficient[a x^n + b x, x, n]
(* K13 *) Coefficient[x y + x, {{x, y}}]
(* K14 *) Coefficient[Sin[2 x] + Cos[x], Sin[x]]
(* CE1 *) Coefficient[{(1 + x)^5, x^2}, x, 2]
(* CE2 *) Coefficient[Expand[(1 + x)^5], x, 0]
(* CE3 *) Coefficient[(x^2 + 1)/x, x, 1]
(* CE5 *) Coefficient[x^2 y^2 + x y, x y]
(* CE6 *) Coefficient[E^(2 x) + E^x, E^x, 1]
```

Saída real:

```
K1  10
K2  5
K3  1
K4  0                 <- grau maior que o polinômio: zero silencioso
K5  0
K6  {1, 1}
K7  {0, 1}
K8  {1, 0}            <- Listable: por elemento
K9  0                 <- variavel ausente
K10 1                 <- x^-2 ignorado; procura x^1
K11 1                 <- expoente fracionario aceito
K12 a                 <- coincide com x^n simbolico
K13 {{1 + y, x}}      <- args aninhados preservam a forma
K14 0                 <- Sin[2x] NAO e tratado como potencia de Sin[x]!
CE1 {10, 1}
CE2 1                 <- n=0 da o termo constante
CE3 1                 <- em (x^2+1)/x = x + 1/x, coef de x^1 e 1
CE5 1                 <- "variavel composta" x*y vale
CE6 1                 <- E^x tratado como base
```

Comparação estrutural (mesma informação por outra via):

```mathematica
CoefficientRules[x^3 + 2 x + 1, x]   (* -> {{3} -> 1, {1} -> 2, {0} -> 1} *)
Coefficient[x^3 + 2 x + 1, x]        (* -> 2 *)
Exponent[x^3 + 2 x + 1, x]           (* -> 3 *)
```

---

## 5. Peculiaridades e armadilhas

1. **Ausência de mensagem para grau inexistente.** `Coefficient[e, x, 6]` → `0`. Você não consegue
   distinguir "coeficiente zero" de "grau fora do alcance". Para isso use
   `MemberQ[Keys[CoefficientRules[e, x]], {...}]` ou `Exponent`.
2. **Funções trigonométricas não são bases de potência.** `Coefficient[Sin[2x] + Cos[x], Sin[x]] -> 0`,
   porque `Sin[2x]` é outro objeto, não `Sin[x]^k`. Trabalhe com `TrigExpand` primeiro.
3. **Expressões compostas funcionam como "variável".** `Coefficient[..., x y]` e `Coefficient[..., E^x]`
   funcionam (CE5, CE6), mas a correspondência é literal-estrutural: qualquer reescrita
   (`Simplify`, `Expand`) pode quebrar o casamento.
4. **Mistura escalar/lista é aceita silenciosamente** (seção 3). Use sempre listas de mesmo tamanho.
5. **Não expande automaticamente**: `Coefficient[(x+y)^4, x, 2]` casa com a forma expandida? Sim, porque
   `Coefficient` opera sobre a expressão expandida internamente para monômios; mas em objetos opacos
   (`Sin[x+y]`, `Mod[...]`) ele não enxerga nada. Prefira `Coefficient[Expand[e], x, n]`.
6. **`n` simbólico casa com potências simbólicas** (`K12`), o que às vezes produz resultados surpreendentes
   em código parametrizado.
7. **`Modulus` muda o valor dos coeficientes** (GF(2): 3 → 1). Compare apenas dentro do mesmo anel.
8. **Listas de entrada produzem listas de saída** — cuidado ao esperar escalar em `Map`/`Table`.
9. **Nota de ambiente:** chamadas `.wls` devem usar colchetes; `Print("x")` gera `ToExpression::sntx`.

---

## 6. Funções relacionadas (existência verificada)

| Função | Status | Papel |
|--------|--------|-------|
| `CoefficientList` | existe; `Options = {Modulus -> 0}` | todos os coeficientes de uma vez, vetorial |
| `CoefficientRules` | existe; `Options = {Modulus -> 0}` | mapa expoentes→coeficiente (multivariável) |
| `MonomialList` | existe; `Options = {Modulus -> 0}` | apenas os monômios, sem coeficientes |
| `Exponent` | existe; `Options = {Modulus -> 0, Trig -> False}` | maior expoente |
| `CoefficientArrays` | existe; devolve `{const, linear SparseArray, quadratic SparseArray, …}` | alternativa esparsa |
| `Collect` | existe; exige 2–4 argumentos | agrupamento por potências |
| `SeriesCoefficient` | existe | coeficientes de série (não de polinômio) |
| `Degree` | existe, mas é a **constante π/180** — não serve para "grau"; grau = `Exponent` | ver `Degree.md` |
| `TermsList` | **não existe** | equivalente: `List @@ expr` |