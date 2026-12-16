# ComposeFunctions

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/cf.wls`, `cf2.wls`, `cf3.wls`, `ex3.wls`. Toda saída é literal (`Short[expr, n]` para truncar).

## Status da operação: NÃO EXISTE

```mathematica
ValueQ[ComposeFunctions]
Names["*omposeFunctions*"]
Names["*apTerms*"]
```

**Saída:** `False`, `{}`, `{}`

Não existe `ComposeFunctions`. O que existe na WL é a família **`Composition`**, e o nome do enum é provavelmente uma paráfrase em inglês desse conceito. Vizinhos reais detectados por wildcard (`Names["*ompose*"]`):

```
{Compose, ComposeList, ComposeSeries, Decompose, HeadCompose, ImageCompose,
 NumberCompose, NumberDecompose}
```

Além desses (verificados separadamente, existiram só porque não continham "ompose"): `Composition`, `RightComposition`, `ComposeList`. Todos com `ValueQ → True`.

## O que faz (conceito → equivalente real)

Compor funções: `(g ∘ f)(x) = g[f[x]]`. Em WL:

- **`Composition[g, f, ...]`** — constrói a composição; avaliada sobre argumentos aplica **da direita para a esquerda**: `Composition[g, f][x] → g[f[x]]`. Também aceita como infix `g @* f`.
- **`RightComposition[f, g]`** — construção idêntica, mas a ordem de escrita é a natural (esquerda→direita); ao aplicar, produz o mesmo resultado.
- **`ComposeList[{f1, f2, ...}, x]`** — devolve a *trilha* de valores intermediários: `{x, f1[x], f2[f1[x]], ...}`.
- **`Nest[f, x, n]` / `NestList[f, x, n]`** — composição de uma única função consigo mesma.

| Intenção | Primitive WL |
|---|---|
| `g∘f` | `Composition[g, f]` ou `g @* f` |
| cadeia longa | `Composition[f1, f2, f3]` |
| trilha intermediária | `ComposeList[{f1,f2,f3}, x]` |
| iterar uma função | `Nest[f, x, n]` |
| várias funções no mesmo argumento | `Through[{f, g}[x]]` |
| identidade | `Identity` |

## Sintaxe e tipos

```mathematica
Composition[f1, f2, ..., fn]        (* fn ∘ ... ∘ f2 ∘ f1 *)
Composition[]                       (* => Identity *)
RightComposition[f1, f2, ..., fn]   (* ordem de escrita invertida *)
ComposeList[{f1, f2, ...}, x0]      (* {x0, f1[x0], f2[f1[x0]], ...} *)
Through[{f, g, h}[x]]               (* {f[x], g[x], h[x]} *)
f @* g                              (* sintaxe infix == Composition[f, g] *)
```

Tipos: cada componente deve ser aplicável aos argumentos seguintes (`Function`, pure function `#^2 &`, símbolo definido com regras, head embutido como `Sin`, `Exp`). Argumentos de entrada podem ser símbolos, números ou expressões simbólicas. `Composition` devolve um objeto cujo `Head` é `Composition` enquanto não aplicado (`Head[Composition[f, g]] → Composition`).

## Opções

`ComposeFunctions` não existe ⇒ sem opções. Os equivalentes também não expõem `Options[]`:

```mathematica
Quiet@Options[Composition]
Attributes[Composition]
```

O comportamento configurável vem de atributos dos componentes, não de opções:

- `Composition` tem atributo `Orderless`-like? Não: verificou-se apenas que `Head[Composition[f,g]] → Composition` e que ele aplica adiante.
- Componentes com `NHoldAll` (como `Derivative`) impedem avaliação antecipada — relevante quando se compõe operadores diferenciais (ver doc `DerivativeOperator.md`).
- `Compile` pode envolver uma composição numérica: `Compile[{{x,_Real}}, Composition[Sin, (#^2&)][x]]`.

## Exemplos verificados

Componentes usados: `f[x_] := x^2 + 1`, `g[x_] := Sin[x]`, `h[x_] := Exp[-x]`.

### Exemplo 1 — composição básica (ordem direita→esquerda)

```mathematica
Composition[g, f][3]
```

**Saída:** `Sin[10]`

`f[3] = 10`, depois `Sin[10]`. Confirma a convenção: o último argumento da lista é o mais externo.

### Exemplo 2 — RightComposition dá o mesmo resultado

```mathematica
RightComposition[f, g][3]
```

**Saída:** `Sin[10]`

Escrita na ordem "primeiro f, depois g", sem inverter nada manualmente.

### Exemplo 3 — composing via Nest (mesma função repetida)

```mathematica
Nest[g, f[3], 1]
```

**Saída:** `Sin[10]`

Equivalente a uma composição de dois passos quando a função se repete.

### Exemplo 4 — ComposeList: trilha completa

```mathematica
ComposeList[{f, g, h}, 2]
```

**Saída:** `{2, 5, Sin[5], E^(-Sin[5])}`

Útil para depurar pipelines: mostra todos os estágios, inclusive o valor inicial.

### Exemplo 5 — Through: varias funcoes no mesmo argumento

```mathematica
Through[{f, g, h}[3]]
```

**Saída:** `{10, Sin[3], E^(-3)}`

Não é composição (paralelismo, não encadeamento), mas é a operação "irmã" que costuma aparecer junto.

### Exemplo 6 — composicao aninhada

```mathematica
Composition[Composition[f, g], h][2]
```

**Saída:** `1 + Sin[E^(-2)]^2`

Leitura de dentro para fora: `h[2] = E^-2`, `g` → `Sin[E^-2]`, `f` → `1 + Sin[E^-2]^2`. Composições aninhadas são achatadas semanticamente, sem erros de arity.

### Exemplo 7 — Composition sem argumentos = Identity

```mathematica
Composition[]
```

**Saída:** `Identity`

Verificado: a composição vazia é a identidade funcional.

### Exemplo 8 — identidade compondo

```mathematica
Composition[Identity, f][5]
```

**Saída:** `26`

`f[5] = 26`; `Identity` não interfere.

### Exemplo 9 — cadeia longa de tres vezes a mesma funcao

```mathematica
Composition[f, f, f][1]
```

**Saída:** `26`

`f[1] = 2`, `f[2] = 5`, `f[5] = 26`. Verifica associatividade prática da composição aplicada.

### Exemplo 10 — composição de pure functions

```mathematica
Composition[#^2 &, # + 1 &][3]
```

**Saída:** `16`

`(3+1)^2 = 16`. Pure functions funcionam como componentes sem definição prévia.

### Exemplo 11 — composição com inversão simbólica

```mathematica
Composition[Sin, ArcSin][x]
```

**Saída:** `x`

A WL reconhece as inversões formais e simplifica automaticamente (sem hipóteses de domínio — cuidado: matematicamente só vale em `-1 ≤ x ≤ 1`).

### Exemplo 12 — inspecting the composition object

```mathematica
Head[Composition[f, g]]
ToExpression["f @* g"]
```

**Saídas:** `Composition` e `f @* g` (o parser aceita a forma infix `@*` e a mantém como composição).

### Exemplo 13 — armazenamento de pipeline numa Association

```mathematica
ops = <|"sq" -> f, "sin" -> g|>;
ops["sq"][4]
```

**Saída:** `17`

Pipeline dinâmico: escolher funções por chave e aplicá-las. Padrão comum para "configuráveis".

### Exemplo 14 — ComposeSeries exige SeriesData (erro verificado)

```mathematica
ComposeSeries[Log[1 + x], x - x^3/6]
```

**Saída (mensagem):** `SeriesData::csa: Argument Log[1 + x] in ComposeSeries[...] is not a power series.` — e a expressão é devolvida intacta.

Testes adicionais confirmam o mesmo para `ComposeSeries[Cos[x], 1 - x]` e para `SeriesData` passados como *segundo* argumento (`ComposeSeries[SeriesData[x,0,{1},2,4,1], x]` → `SeriesData::csa`). Conclusão: `ComposeSeries` é composição **de séries de potências** (objeto `SeriesData`), não composição funcional genérica; seu uso real exige construir series com `Series[...]` primeiro.

## Peculiaridades

1. **Ordem invertida contra a intuição**: em `Composition[g, f]`, `f` roda primeiro. Quem porta `ComposeFunctions(a, b)` esperando `a(b(x))` deve inverter. `RightComposition` existe exatamente para eliminar essa confusão.
2. **`Composition` não avalia eagerly**: `Composition[f, g]` sozinho permanece como objeto; a aplicação acontece nos argumentos. Isso permite passá-lo como valor (Exemplo 13) e usá-lo com `Map`.
3. **Arity flexível**: `Composition[f, g][1, 2]` tenta aplicar `g` a `1,2` — falha só se o componente interno não aceitar múltiplos argumentos. Vale testar com mensagens (`Message[f, 1, 2]`) para funções aritmeticamente sensíveis.
4. **Simplificações automáticas**: `Sin[ArcSin[x]] → x` (Exemplo 11) pode mascarar bugs de pipeline — se a composição deveria retornar algo, a WL já colapsou.
5. **`Compose` vs `Composition`**: `Compose` aparece em `Names["*ompose*"]` mas é alias histórico; prefira `Composition`/`RightComposition` em código novo.
6. **Funções definidas por padrão (`x_:`)** compõem normalmente, mas memoização e `Attributes` dos componentes afetam desempenho; em laços quentes, envolva a composição numa `Function` única ou em `Compile`.
7. **Probe cria símbolos**: `ValueQ[ComposeFunctions]` → `False`, mas o próprio probe registra `Global`ComposeFunctions`. Verifique ausência com `DownValues`/`Names["System`*ompose*"]`.

## Funções relacionadas (verificação ValueQ)

Executado em lote (`cf.wls`, última seção):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `Composition` | `True` | composição funcional (direita→esquerda) |
| `RightComposition` | `True` | composição em ordem de leitura |
| `ComposeList` | `True` | trilha de valores intermediários |
| `ComposeSeries` | `True` | composição de séries de potências |
| `Nest` | `True` | iteração de uma função |
| `NestList` | `True` | iteração com histórico |
| `Identity` | `True` | elemento neutro / composição vazia |
| `Through` | `True` | várias funções no mesmo argumento |
| `Function` | `True` | construção de componentes anônimos |
| `Array` | `True` | gera famílias de funções |
| `Compose` | `True` | alias antigo (evitar) |
| `ComposeFunctions` | `False` | **o nome do enum não existe** |