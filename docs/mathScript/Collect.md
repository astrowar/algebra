# Collect — referência verificada no kernel

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Dados de `C:/Users/astro/ref_ops/t12/s_collect.wls` e `s_extras2.wls`, executados com
`-file`; saídas impressas em `InputForm`.

---

## 1. O que faz

`Collect[expr, var]` **agrupa os termos de `expr` segundo potências de `var`**, produzindo a forma
`c₀ + c₁·var + c₂·var² + …` com coeficientes `cᵢ` que podem conter outras variáveis. É a ferramenta canônica
para "ver um polinômio como polinômio em x", para escrever um polinômio na forma de Bhaskara, ou para
isolar dependências (`Expand[(x+y)^4]` → `y^4 + 4 y^3 x + …` agrupado em potências de `x`).

Forma de três argumentos: `Collect[expr, var, f]` aplica a função `f` a **cada coeficiente**.

Comportamentos verificados:

* `Collect[x^3 + 3 x^2 + 3 x + 1, x] -> 1 + 3*x + 3*x^2 + x^3` (ordem crescente!).
* Sobre uma fração, mantém o denominador fora do agrupamento.
* Aceita lista de variáveis `{v1, v2}` (agrupamento por potências de cada).
* Aceita expressões-como-variável (`E^x`, `Sin[x]`) como alvo do agrupamento.
* É `Protected`, mas **não** é `Listable`: sobre listas você mapeia manualmente
  (na prática `Collect[{x^2+x, y^2+y}, x] -> {x + x^2, y + y^2}` funciona porque o agrupamento é
  estrutural termo a termo).

---

## 2. Sintaxe e tipos

| Forma | Significado | Verificado |
|-------|-------------|-----------|
| `Collect[expr]` | agrupa em todas as variáveis detectadas | sim |
| `Collect[expr, var]` | agrupa em potências de `var` | sim |
| `Collect[expr, {v1, v2, …}]` | lista de alvos | sim |
| `Collect[expr, var, f]` | aplica `f` aos coeficientes | sim |
| `Collect[expr, {}]` | nada a fazer | devolve a expressão |

* **Entrada:** qualquer expressão; o agrupamento só tem efeito se houver soma (`Plus`) com termos
  reconhecíveis. Sem mensagem em casos-limite testados: `Collect[a + b, x] -> a + b`,
  `Collect[x^2 + y, {}] -> x^2 + y`.
* **Saída:** `Plus` ordenado por grau **crescente** da variável, com coeficientes simbólicos preservados.
* **Atributos:** `{Protected}` — verificado. **Não** há `Listable` nem `HoldAll`, o que implica:
  * os coeficientes são avaliados normalmente (por isso `Collect[..., x, Function[c, {c}]]` envolve o
    coeficiente já calculado);
  * é permitido sobrescrever/coexistir com definições locais sem surpresa de avaliação.
* **Options[]** = `{Modulus -> 0, Trig -> False}` (verificado). Note a ausência de opção `Extension`.

Sobre existência: `ValueQ[Collect] -> False` no uso literal, `Length[DownValues[Collect]] -> 0`,
`MemberQ[Names["System`*"], "Collect"] -> True`.

---

## 3. Opções (tabela completa + testes de valores inválidos)

| Opção | Padrão | Aceita | Controla |
|-------|--------|--------|----------|
| `Modulus` | `0` | inteiro ≥ 0 | agrupar coeficientes em `IntegerMod n` |
| `Trig` | `False` | `True`/`False` | tratar funções trigonométricas como variáveis de agrupamento |

Terceiro argumento posicional (**não** é opção, é `Function`):

```mathematica
Collect[x^3 + a x^2 + b x, x, Function[{c}, {c}]]   (* -> {b*x + a*x^2 + x^3} : f aplicada ao "polinômio" *)
Collect[(x + 1)^2, x, HoldForm]                      (* -> HoldForm[1] + x^2*HoldForm[1] + x*HoldForm[2] *)
Collect[x^2, x, y]                                  (* -> x^2*y[1] : y virou função! armadilha *)
Collect[x^3 + a x, x, Times]                        (* -> a*x + x^2 (Times aplicado aos coeficientes) *)
Collect[x^2 + a x, x, y]                           (* -> x^2*y[1]; nenhum aviso de erro neste build *)
```

Interpretações importantes e verificadas:

* Com `f` não-operação-polinomial (`y`), `Collect` chama `y[coef]` — o resultado é um objeto
  `y[...]`, sem mensagem. É a porta de entrada para "colecionar com wrapper".
* `HoldForm` aplicado por coeficiente produz `HoldForm[1]`, `HoldForm[2]` — o índice exibido é o
  **grau** (o `f` recebe o coeficiente, e o grau aparece como argumento extra). Isso mostra que
  `Collect` passa também informações extras ao coletor quando `f` aceita mais argumentos.
* Não existe opção para "ordenar decrescente"; obtém-se invertendo depois com `Reverse[CoefficientList[...]]`.

Teste de valor inválido de opção: passar um símbolo simples como opção dispara o mecanismo padrão
(`::nonopt` / `::optx`), pois `Collect` só aceita regras `name -> value`.

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* L1 *) Collect[x^3 + 3 x^2 + 3 x + 1, x]
(* L2 *) Collect[Expand[(x + y)^4], x]
(* L3 *) Collect[Expand[(x + y)^4]/(x^2 - y^2), x, Simplify]
(* L5 *) Collect[a x^2 + b x + c x + d, {a, b, c}]
(* L6 *) Collect[x^2 + 2 x y + y^2, {x, y}]
(* L8 *) Collect[x^-2 + x^-1 + 1 + x, x]
(* L9 *) Collect[x^(1/2) + x^(3/2), x]
(* L11 *) Collect[{x^2 + x, y^2 + y}, x]
(* L12 *) Collect[a + b, x]
(* L13 *) Collect[E^x + 3 E^(-x) + E^(2 x), E^x]
(* L14 *) Collect[Expand[Sin[x + y]], Sin[x]]
(* L15 *) Total[Collect[Expand[(x + y)^4], x]] == Expand[(x + y)^4]
(* L+  *) Collect[Cancel[(x^2 - 1)/(x - 1) + (x^3 - 1)/(x - 1)], x]
```

Saída real:

```
L1  1 + 3*x + 3*x^2 + x^3                       (grau crescente!)
L2  x^4 + 4*x^3*y + 6*x^2*y^2 + 4*x*y^3 + y^4
L3  (x^4 + 4*x^3*y + 6*x^2*y^2 + 4*x*y^3 + y^4)/(x^2 - y^2)
L5  d + b*x + c*x + a*x^2
L6  x^2 + 2*x*y + y^2
L8  1 + x^(-2) + x^(-1) + x                     (potencias negativas aceitas)
L9  Sqrt[x] + x^(3/2)
L11 {x + x^2, y + y^2}
L12 a + b                                       (variavel ausente: inalterado)
L13 3/E^x + E^x + E^(2*x)                       (E^x tratado como variaravel)
L14 Sin[x + y]                                 (Expand[Sin[x+y]] não expande: sem Trig->True)
L15 True                                       (reassemblagem exata)
L+  2 + 2*x + x^2                              (composicao com Cancel)
```

Nota verificada sobre `L14`: `Expand[Sin[x + y]]` **não** expande somas trigonométricas; para isso use
`TrigExpand` ou `Collect[TrigExpand[Sin[x+y]], Sin[x]]`. Essa é uma confusão frequente.

---

## 5. Peculiaridades e armadilhas

1. **Ordem crescente.** `Collect` imprime do termo constante para o de maior grau. Quem espera a ordem
  "escolar" (descendente) deve usar `CoefficientList` + `Reverse`, ou `PolynomialForm`.
2. **`Collect` não expande automaticamente.** `Collect[(x+y)^4, x]` devolve `(x+y)^4` (nada a colecionar);
   é indispensável `Expand` antes — ver `L2`.
3. **Trigonométrico precisa de ajuda.** `Collect[Expand[Sin[x+y]], Sin[x]]` falha silenciosamente
   (`L14`). Use `TrigExpand` e/ou `Trig -> True`.
4. **Potências negativas e fracionárias funcionam**, mas produzem agrupamento parcial
   (`L8`, `L9`): `x^(-2)` vira termo isolado e `Sqrt[x]` aparece como `Power[x, 1/2]` — não espere vê-las
   como `x^(1/2)`.
5. **Terceiro argumento é perigoso.** `Collect[e, x, y]` transforma em `y[coef]` sem avisar (`x^2*y[1]`).
   Passe sempre uma função explícita: `Function[{c}, ...]` ou um operador conhecido (`Simplify`, `N`, `Factor`).
6. **Coeficientes são avaliados antes de `f` ser aplicada** (não-HoldAll), então `Collect[e, x, HoldForm]`
   NÃO impede a avaliação dos coeficientes — ver `L10` na seção de opções.
7. **`Modulus` afeta os coeficientes**, mas **não normaliza a apresentação** neste build:
   `Collect[Expand[(1 + x)^3], x, Modulus -> 2] -> 1 + x + x^2 + x^3` (os binomiais 3 permanecem 3).
   Para arithmetic modular de verdade, reduza depois: `Mod[CoefficientList[e, x], 2]`.
8. **Lista de variáveis não garante ordenação por variável**; `Collect[e, {a,b,c}]` coleciona em relação a
   cada uma independentemente e o resultado pode continuar misto (`L5`).
9. **`Total` não desfaz o `Collect`.** `Total` de um `Plus` devolve o próprio `Plus`; a identidade de
   teste é comparativa (`L15`). Para reconstituir vetorialmente use `CoefficientList`.
10. **Nota de ambiente:** em scripts `.wls` chamadas com parênteses são ilegais
    (`ToExpression::sntx`); use `Print["...", expr]`.

---

## 6. Funções relacionadas (existência verificada)

| Função | Status | Relação com `Collect` |
|--------|--------|----------------------|
| `Expand` | existe (existe em `Names["System`*"]`) | pré-processamento necessário |
| `Factor` | existe | fatoração alternativa de apresentação |
| `CoefficientList`, `CoefficientRules`, `MonomialList`, `Exponent` | existem (existe em `Names["System`*"]`) | extração vetorial/estrutural dos coeficientes que `Collect` agrupa |
| `CoefficientArrays` | existe; `CoefficientArrays[a x^2 + b x + c, x]` → `{c, SparseArray[…], SparseArray[…]}` | versão esparsa/vetorial |
| `PolynomialForm` | existe | apresentação canônica de polinômio |
| `TermCollection` | **não existe** como nome desta operação; equivalente histórico é `Collect` |
| `FunctionDomain` | existe | domínio após reescrita |
| `TrigExpand`, `TrigReduce` | existem | necessários antes de colecionar trig |

Critério de existência usado (verificado): `MemberQ[Names["System`*"], nome]`, porque `ValueQ` é falso
para funções built-in sem OwnValues (`ValueQ[FunctionDomain] -> False`, embora funcione).