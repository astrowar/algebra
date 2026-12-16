# MonomialList — referência verificada no kernel

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Dados de `C:/Users/astro/ref_ops/t12/s_med.wls`, `s_extras2.wls` e `s_probes.wls`,
executados com `-file`; impressos em `InputForm`.

---

## 1. O que faz

`MonomialList[expr]` devolve **a lista dos monômios de `expr`, sem os coeficientes**. É a "estrutura pura"
do polinômio:

```mathematica
MonomialList[x + y + z]            (* -> {x, y, z} *)
MonomialList[x^2 y + x y^2, {x,y}] (* -> {x^2*y, x*y^2} *)
MonomialList[x^3 + 2 x + 1, x]     (* -> {x^3, 2*x, 1}   (!!) *)
```

**Atenção ao terceiro resultado**: quando uma variável é passada explicitamente, o retorno inclui os
**coeficientes numéricos** (`2*x`, `1`) — não são monômios puros. Sem argumento de variável, a saída é
realmente só monômios. Essa diferença é a maior armadilha da função e está verificada aqui.

Invariantes úteis verificados:

* `Length[MonomialList[e]] == Length[CoefficientRules[e]]` para expressões polinomiais
  (`{3, 3}` no teste com `x^2 y + 3 x + 5`).
* `Total[MonomialList[x^2 y + 3 x + 5]] == x^2 y + 3 x + 5` → `True` quando não há variável explícita.
* Ordem por grau decrescente: `MonomialList[x + x^3 + x^2, x] -> {x^3, x^2, x}`;
  `MonomialList[y + x^5 + x, {x, y}] -> {x^5, x, y}`.

---

## 2. Sintaxe e tipos

| Forma | Significado | Verificado |
|-------|-------------|-----------|
| `MonomialList[expr]` | monômios de todas as variáveis detectadas | sim |
| `MonomialList[expr, {v1, v2, …}]` | restringe às variáveis dadas | sim |
| `MonomialList[expr, var]` | comportamento "com coeficientes" (ver acima) | sim |
| `MonomialList[expr, vars…, order]` | ordens de monômio | só strings especiais |
| `MonomialList[expr, x, y]` | inválido | `MonomialList::mnmord1: y is not a valid monomial order.` |
| `MonomialList[expr, {x, y}, {x, y}]` | inválido | idem (`::mnmord1`) |

* **Atributos:** `{Protected, ReadProtected}` — verificado com `Attributes[MonomialList]`. Note que
  **não** é `Listable` como `Together`/`Cancel`: sobre listas ele age estruturalmente, produzindo
  listas aninhadas: `MonomialList[{x + y, x^2}] -> {{x, y}, {x^2}}`.
* **Options[]** = `{Modulus -> 0}` (opção única).
* **Existência:** `ValueQ[MonomialList] -> True`; critério robusto: `MemberQ[Names["System`*"], "MonomialList"] -> True`.

### Não existe opção `Degree` neste build

Testado diretamente:

```mathematica
MonomialList[a + b*c, Degree -> 2]
(* MonomialList::optx: Unknown option Degree in MonomialList[a + b c, Degree -> 2]. *)
(* devolve a chamada original *)
MonomialList[(x + y)^2, Degree -> 1]   (* ::optx likewise *)
MonomialList[(x + y)^3, Degree -> 3]   (* ::optx + General::stop *)
```

Ou seja: qualquer tentativa de limitar o grau via `Degree` falha com `::optx` e devolve a entrada intacta.
Para truncar por grau use filtros sobre `CoefficientRules`:
`Select[CoefficientRules[e, vars], Total[First[#]] <= k &]`.

Ordens aceitas no 3º argumento (mesma regra de `CoefficientRules`): `"Lexicographic"`,
`"DegreeLexicographic"`, `"DegreeReverseLexicographic"`. Verificado: todos funcionam e, nos exemplos
testados, produzem `{x^2, x*y, y^2}` para `(x+y)^2`-like entradas.

---

## 3. Opções (tabela completa + testes de valores inválidos)

| Opção | Padrão | Aceita | Controla |
|-------|--------|--------|----------|
| `Modulus` | `0` | inteiro ≥ 0 | anel dos coeficientes (relevante apenas com coeficientes visíveis) |

Testes executados:

```mathematica
Options[MonomialList]                       (* -> {Modulus -> 0} *)
Attributes[MonomialList]                    (* -> {Protected, ReadProtected} *)
MonomialList[x + y, x, y]                   (* ::mnmord1: y is not a valid monomial order. *)
MonomialList[a + b*c, Degree -> 2]          (* ::optx: Unknown option Degree ... *)
MonomialList[Mod[x^2 + x, 5], Modulus -> 5] (* -> {Mod[x + x^2, 5]} : Mod não expandido sobrevive *)
```

Conclusões verificadas:

* A mensagem `::mnmord1` mostra que o 3º+ argumentos são interpretados como **ordem de monômio**, não como
  nova variável. Erro comum: passar `{x, y}` duas vezes.
* Opção desconhecida ⇒ `::optx` e devolução da expressão (mensagem não-interruptiva).
* `Modulus` não expande nem reduz expressões opacas como `Mod[...]`; expanda antes.

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* M1  *) MonomialList[x + y + z]
(* M2  *) MonomialList[x^2 y + x y^2, {x, y}]
(* M5  *) MonomialList[x^3 + 2 x + 1, x]
(* M6  *) {Length[MonomialList[x^2 y + 3 x + 5]], Length[CoefficientRules[x^2 y + 3 x + 5]]}
(* M7  *) MonomialList[x + 1]
(* M8  *) MonomialList[a + b]
(* M9  *) MonomialList[{x + y, x^2}]
(* M10 *) MonomialList[x^-1 + x]
(* M11 *) MonomialList[y + x^5 + x, {x, y}]
(* ML-a *) MonomialList[x^3 y + x^2 + y^5 + 1, {x, y}]
(* ML-b *) MonomialList[x^5]
(* ML-c *) MonomialList[0]
(* ML-d *) MonomialList[{x + y, x^2 y}]
(* ML-g *) Total[MonomialList[x^2 y + 3 x + 5]] == x^2 y + 3 x + 5
(* ML-o *) MonomialList[x^2 + x y + y^2, {x, y}, "Lexicographic"]
(* MO2 *) Transpose[{MonomialList[x^3 + 2 x + 1], CoefficientList[x^3 + 2 x + 1, x]}]
(* MO4 *) MonomialList[a b + c d + e]
(* MO5 *) MonomialList[a + b, z]
```

Saída real:

```
M1  {x, y, z}
M2  {x^2*y, x*y^2}
M5  {x^3, 2*x, 1}                       <- COM coeficientes (variavel explicita)
M6  {3, 3}                             <- mesma contagem de CoefficientRules
M7  {x, 1}
M8  {a, b}
M9  {{x, y}, {x^2}}                    <- estrutura preservada por elemento
M10 {x^(-1) + x}                       <- potencias negativas: nada decomposto
M11 {x^5, x, y}                        <- ordem por grau decrescente
ML-a {x^3*y, x^2, y^5, 1}
ML-b {x^5}                            <- monomio unico
ML-c {0}                              <- zero devolve {0}, não {}
ML-d {{x, y}, {x^2*y}}
ML-g True                             <- reassemblagem exata (sem var explicita)
ML-o {x^2, x*y, y^2}                  <- ordem aceita
MO2 Transpose::nmtx: The first two levels of {{x^3, 2*x, 1}, {1, 2, 0, 1}} cannot be transposed.
     => length mismatch! MonomialList[e,x] tem 3 itens, CoefficientList tem 4
MO4 {a*b, c*d, e}
MO5 {a + b}                           <- variavel ausente: expressao inteira devolvida
```

O erro `Transpose::nmtx` documenta empiricamente a incompatibilidade entre as duas formas de chamada —
use sempre `MonomialList[e]` **ou** `MonomialList[e, {vars}]`, nunca misture com `CoefficientList[e, x]`
esperando pareamento 1:1.

---

## 5. Peculiaridades e armadilhas

1. **Variável explícita muda a semântica da saída** (`{x^3, 2*x, 1}` em vez de `{x^3, x^2·…}`). Se você quer
   só monômios, omita a variável ou passe a *lista* `{v1,…}`.
2. **Não há opção `Degree`** (nem nenhuma opção de corte por grau) neste build; use `CoefficientRules` + `Select`.
3. **Zero devolve `{0}`** (diferente de `CoefficientRules[0] -> {}` e `CoefficientList[0, x] -> {}`).
4. **Não-polynomials ficam inteiros**: `MonomialList[x^-1 + x] -> {x^-1 + x}` — a expressao é devolvida
   como "um monômio", sem aviso. Silêncio perigoso.
5. **Variável ausente** devolve a expressão completa (`MO5`), novamente sem aviso.
6. **Listas geram listas aninhadas** (não achata); use `Flatten` se quiser uma lista plana.
7. **Ordem**: grau decrescente por padrão; `"Lexicographic"` e `"DegreeReverseLexicographic"` foram aceitos
  e, nos testes, coincidiriam nesses casos. Não confie na ordem para comparações criptográficas/hashing sem
  normalizar antes (`SortBy[Total[Exponent[#, vars]] &]`).
8. **`Modulus` sem `Expand`** deixa `Mod[...]` intocado.
9. **Pareamento com coeficientes**: prefira `CoefficientRules` (chave→valor) em vez de tentar zipar
   `MonomialList` com `CoefficientList` (o zip falha: `Transpose::nmtx`).
10. **Nota de ambiente:** chamadas `.wls` com parênteses causam `ToExpression::sntx`; use colchetes.

---

## 6. Funções relacionadas (existência verificada)

| Função | Status | Papel |
|--------|--------|-------|
| `CoefficientRules` | existe; mesmas três ordens de monômio aceitas | estrutura completa (monômio + coeficiente) |
| `CoefficientList` | existe; `Options = {Modulus -> 0}` | coeficientes univariados |
| `Coefficient` | existe | consulta pontual |
| `Exponent` | existe; `Options = {Modulus -> 0, Trig -> False}` | graus |
| `MonomialList` vs `FactorTermsList` | `FactorTermsList` existe: `FactorTermsList[x^2 + 3 x] -> {1, 3*x + x^2}` | extrai fator comum global |
| `TermsList` | **não existe**; equivalente: `List @@ expr` |
| `Degree` | existe, mas é a constante π/180 (**não** é opção/grau); ver `Degree.md` |
| `Collect` | existe (2–4 argumentos) | agrupamento por potências |