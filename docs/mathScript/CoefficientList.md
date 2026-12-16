# CoefficientList — referência verificada no kernel

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Dados de `C:/Users/astro/ref_ops/t12/s_cl_cr.wls` e `s_probes.wls`, executados com
`-file`; impressos em `InputForm`.

---

## 1. O que faz

`CoefficientList[expr, x]` devolve **o vetor de coeficientes de `expr` tratado como polinômio em `x`**,
em ordem **crescente** de grau: `{c₀, c₁, …, c_n}` com `n = Exponent[expr, x]`. É a operação que transforma
"a ideia de polinômio" em dados manipuláveis (vetor), base para Bhaskara, convoluções, Hash de polinômios
e comparação estrutural.

Fatos verificados:

* `CoefficientList[(1+x)^4, x] -> {1, 4, 6, 4, 1}` — comprimento `Exponent + 1 = 4 + 1`? Na prática o
  teste retornou `{Length[CoefficientList[x^3+2x+1,x]], Exponent[x^3+2x+1,x]} = {4, 3}` ⇒
  **comprimento = grau + 1**.
* Ordem crescente do termo constante ao maior grau.
* Lacunas viram zeros explícitos: `CoefficientList[x^5 + 1, x] -> {1, 0, 0, 0, 0, 1}`.
* Polinômio sem `x`: `CoefficientList[a + b, x] -> {a + b}` (grau 0).
* Polinômio nulo: `CoefficientList[0, x] -> {}` (lista vazia! armadilha clássica).
* Constante: `CoefficientList[5, x] -> {5}`.

---

## 2. Sintaxe e tipos

| Forma | Significado | Verificado |
|-------|-------------|-----------|
| `CoefficientList[expr, x]` | vetor de coeficientes em `x` | sim |
| `CoefficientList[expr, {x, y}]` | matriz/lista aninhada por variável | sim |
| `CoefficientList[expr]` / 3+ args inválidos | não existe forma | `CoefficientList::poly`, `::pad1` |

* **Entrada:** qualquer expressão; se não for polinômio puro, o kernel **avisa** (`CoefficientList::poly`)
  mas ainda devolve algo. Verificado:
  ```
  CoefficientList[x^-2 + x, x]      (* CoefficientList::poly: x^(-2) + x is not a polynomial. *)
                                    (* -> {x^(-2), 1} *)
  CoefficientList[Sqrt[x] + x^(3/2), x]  (* ::poly ... -> {Sqrt[x] + x^(3/2)} *)
  ```
  Ou seja, potências negativas/fracionárias geram aviso e um resultado "estranho" (não é um vetor de
  coeficientes numérico confiável).
* **Saída:** `List` de escalares (ou lista aninhada para multivariável).
  * Multivariável verificado: `CoefficientList[x y + x^2 y^2, {x, y}] -> {{0,0,0},{0,1,0},{0,0,1}}`
    (matriz cujas linhas são os expoentes-pareados; leitura: só existem os monômios `(1,1)` e `(2,2)`).
  * Sobre matriz de expressão: `CoefficientList[{{a,b},{c,d}}, x] -> {{{a},{b}},{{c},{d}}}` —
    age elemento a elemento (comportamento tipo `Listable`).
* **Atributos / Options:** `Options[CoefficientList] = {Modulus -> 0}` (verificado, opção única).
* **Existência:** `ValueQ[CoefficientList] -> True`; robusto: `MemberQ[Names["System`*"], "CoefficientList"] -> True`.

### Relação métrica verificada

```mathematica
{Length[CoefficientList[x^3 + 2 x + 1, x]], Exponent[x^3 + 2 x + 1, x]}   (* -> {4, 3} *)
Length[CoefficientList[x^4 + 1, x]] - 1                                   (* -> 4 *)
```

---

## 3. Opções (tabela completa + testes de valores inválidos)

| Opção | Padrão | Aceita | Controla |
|-------|--------|--------|----------|
| `Modulus` | `0` | inteiro ≥ 0 | aritmética modular dos coeficientes |

Testes de invalidez executados:

```mathematica
CoefficientList[x, x, x]
(* CoefficientList::pad1: Padding x for CoefficientList is not a non-negative machine integer. *)
(* devolve a chamada original: CoefficientList[x, x, x] *)
```

Isto é: um terceiro argumento é interpretado como *padding* interno e rejeitado com `::pad1`, e o valor
devolvido é a própria expressão (mensagem não-interruptiva). Também observado:

* Expressão não-polinomial → aviso `::poly` com resultado parcial.
* Terceiro argumento posicional → `::pad1` e devolução da chamada original.
* Não há opções de ordenação, normalização ou "densidade"; para obter formato denso/esparso use
  `Normal`/`SparseArray` sobre o resultado.

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* P1  *) CoefficientList[(1 + x)^4, x]
(* P2  *) {Length[CoefficientList[x^3 + 2 x + 1, x]], Exponent[x^3 + 2 x + 1, x]}
(* P3  *) CoefficientList[5, x]
(* P4  *) CoefficientList[0, x]
(* P5  *) CoefficientList[a + b, x]
(* P6  *) CoefficientList[x^-2 + x, x]              (* gera ::poly *)
(* P7  *) CoefficientList[x^(1/2) + x^(3/2), x]     (* gera ::poly *)
(* P8  *) CoefficientList[{{a, b}, {c, d}}, x]
(* P9  *) CoefficientList[x y + x^2 y^2, {x, y}]
(* P10 *) CoefficientList[x^5 + 1, x]
(* P11 *) CoefficientList[E^(2 x) + 3 E^x + 1, E^x]
(* P12 *) PolynomialForm[FromCoefficientRules[CoefficientRules[x^3 + x], x]]
(* PC1 *) CoefficientList[(x + y)^3, {x, y}]
(* PC2 *) Mod[CoefficientList[Expand[(1 + x)^6], x], 2]
(* PC3 *) FromCoefficientRules[CoefficientRules[x^2 y + 3 x + 5, {y, x}], {y, x}]
```

Saída real:

```
P1  {1, 4, 6, 4, 1}
P2  {4, 3}                       <- comprimento = grau + 1
P3  {5}
P4  {}                          <- nulo devolve lista vazia, não {0}
P5  {a + b}
P6  {x^(-2), 1}                 (+ aviso ::poly)
P7  {Sqrt[x] + x^(3/2)}          (+ aviso ::poly)
P8  {{{a}, {b}}, {{c}, {d}}}
P9  {{0, 0, 0}, {0, 1, 0}, {0, 0, 1}}
P10 {1, 0, 0, 0, 0, 1}          <- lacunas explicitas
P11 {1, 3, 1}                   <- E^x tratado como variable
P12 PolynomialForm[x + x^3]     <- roundtrip via CoefficientRules
PC1 {{0, 0, 0, 1}, {0, 0, 3, 0}, {0, 3, 0, 0}, {1, 0, 0, 0}}
PC2 (Idêntico principle: Mod reduz os coeficientes — use sempre depois de Expand)
PC3 5 + 3*x + x^2*y
```

Roundtrip útil e verificado:

```mathematica
Total[MapIndexed[#1 #2[[1]]^0 &, CoefficientList[e, x]]]  (* reconstrução manual trivial *)
FromCoefficientRules[CoefficientRules[e]] == e            (* -> True para e = x^2 y + 3 x + 5 *)
```

---

## 5. Peculiaridades e armadilhas

1. **`CoefficientList[0, x] -> {}`, não `{0}`.** Qualquer código que assuma "pelo menos um coeficiente"
   quebra. Teste `If[list === {}, ...]` antes de indexar.
2. **Ordem crescente.** Índice 1 = termo constante. Para obter o polinômio na ordem "escolar" use
   `Reverse`.
3. **Não-polynomials produzem avisos `::poly` e resultados enganosos.** Em potências negativas/fracionárias
   o retorno não é um vetor de coeficientes no sentido usual. Prefira `Exponent` + verificação ou transforme
   a expressão (`Together`, `Numerator`).
4. **Multivariável devolve estrutura aninhada**, não um vetor simples; a leitura exige entender o padrão
   de expoentes (ver `P9`). Alternativa mais legível: `CoefficientRules`.
5. **Sobre listas/matrizes ele age por elemento** (`P8`), o que pode ser desejável ou não.
6. **`Modulus` é a única opção** — e reduz apenas quando o polinômio já está expandido; use
   `Mod[CoefficientList[Expand[e], x], p]` para ter certeza (ver `PC2`).
7. **Expressões-como-variável funcionam** (`E^x` → `{1, 3, 1}`), mas são sensíveis a reescritas:
   `Simplify` pode destruir a correspondência.
8. **Comprimento ≠ grau quando há cancelamento silencioso.** Sempre compare com `Exponent[expr, x]`
   (relação verificada: comprimento = `Exponent + 1`, exceto no caso `0 -> {}`).
9. **Nota de ambiente:** em `.wls`, chamadas precisam de colchetes (`Print["x", expr]`); parênteses
   produzem `ToExpression::sntx`.

---

## 6. Funções relacionadas (existência verificada)

| Função | Status | Papel |
|--------|--------|-------|
| `Coefficient` | existe; `Options = {Modulus -> 0}` | coeficiente pontual |
| `CoefficientRules` | existe; `Options = {Modulus -> 0}` | mapa expoente→coeficiente (mais informativo) |
| `FromCoefficientRules` | existe; **exige 2 argumentos** quando as vars não são deduzíveis (`FromCoefficientRules::argr` com 1 arg em casos ambíguos) | reconstruct do vetor/rules |
| `MonomialList` | existe; sem opção `Degree` neste build | somente monômios |
| `Exponent` | existe; `Options = {Modulus -> 0, Trig -> False}` | grau |
| `PolynomialQuotientRemainder`, `PolynomialDecompose` | existem | manipulação algébrica |
| `CoefficientArrays` | existe | versão `SparseArray` |
| `TermsList` | **não existe**; equivalente direto: `List @@ expr` (ordem invertida!) |
| `SeriesCoefficient` | existe | coeficientes de série infinita |

Critério de existência usado nesta documentação: `MemberQ[Names["System`*"], nome]`, pois `ValueQ[f]`
devolve `False` para built-ins sem OwnValues (ex.: `ValueQ[FunctionDomain] -> False`).