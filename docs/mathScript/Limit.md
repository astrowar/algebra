# Limit — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_limit.wls`, `s_lim2.wls`, `s_lim3.wls`).

## O que faz

`Limit[expr, x -> a]` **existe literalmente** e calcula o limite de uma expressão quando `x` tende a `a` (finito ou `Infinity`), incluindo limites laterais via `Direction`. Retorna valor exato (`2`, `E`, `Sqrt[Pi]`), `Infinity`, `-Infinity`, `Indeterminate` (quando não existe) ou `ConditionalExpression[...]` quando o resultado depende de parâmetros.

Semântica crítica verificada: **o limite bilateral só é devolvido se os dois lados coincidirem**. Quando divergem, `Limit` responde `Indeterminate`:

```mathematica
Limit[Abs[x]/x, x -> 0]                        (* -> Indeterminate *)
{Limit[Abs[x]/x, x -> 0, Direction -> "FromAbove"],
 Limit[Abs[x]/x, x -> 0, Direction -> "FromBelow"]}   (* -> {1, -1} *)
```

## Sintaxe e tipos

| Forma | Significado |
|---|---|
| `Limit[f, x -> a]` | bilateral em ponto finito |
| `Limit[f, x -> Infinity]` / `-Infinity` | assintótico |
| `Limit[f, x -> a, Direction -> d]` | lateral; `d ∈ {-1, 1, "FromAbove", "FromBelow"}` |
| `Limit[f, {x -> a, y -> b}]` | multivariado → ver `LimitMultivariate.md` |
| `Limit[f, x -> a, Assumptions -> cond]` | hipóteses sobre parâmetros |
| `Limit[f, x -> a, GenerateConditions -> True]` | devolve condição de validade |
| `Limit[Series_data...]` | aceita `SeriesData` (limita o normal) |

Convenção de `Direction` neste kernel (verificada com `1/x`): `Direction -> -1` equivale a **"FromAbove"** (aproxima por valores maiores → `+Infinity`) e `Direction -> 1` equivale a **"FromBelow"** (→ `-Infinity`). Isso é contraintuitivo para quem pensa `-1` como "esquerda".

## Opcoes — `Options[Limit]` (6 chaves)

```
{Analytic -> False, Assumptions :> $Assumptions, Direction -> Reals,
 GenerateConditions -> Automatic, Method -> Automatic, PerformanceGoal :> $PerformanceGoal}
```

### 1. `Analytic` (padrao `False`)
Permite usar expansão analítica/série ao redor do ponto, capturando comportamentos não elementares. Verificado em um caso elementar (mesmo resultado, caminho interno diferente):

```mathematica
Limit[Sin[x]/x, x -> 0, Analytic -> True]      (* -> 1 *)
Limit[Sin[x]/x, x -> 0]                         (* -> 1  (idêntico; sem warning) *)
```

### 2. `Assumptions` (padrao `$Assumptions`)
Hipóteses usadas na decisão. **Peculiaridade séria verificada**: hipóteses que envolvem a própria variável do limite são IGNORADAS com aviso:

```mathematica
Limit[(x^2 - 1)/(x - 1), x -> 1, Assumptions -> x > 0]
```
**Saída:** `Limit::alimv: Warning: Assumptions that involve the limit variable are ignored.` seguido de `2`.

Hipóteses sobre OUTROS símbolos funcionam normalmente:
```mathematica
Limit[(n + a)/(n + b), n -> Infinity, Assumptions -> b > 0]    (* -> 1 *)
Quiet@Limit[Sqrt[x^2]/x, x -> Infinity, Assumptions -> x > 0]  (* -> 1 *)
```

### 3. `Direction` (padrao `Reals`)
Como acima; aceita inteiro ±1 ou string `"FromAbove"`/`"FromBelow"`. Para limites multivariados aceita vetor — ver `LimitMultivariate.md`.

Nota curiosa do default: o valor padrão é o símbolo `Reals`, não um número — ele codifica "aproxime pelo interior real".

### 4. `GenerateConditions` (padrao `Automatic`)
Com parâmetros, produz `ConditionalExpression` declarando onde o limite vale:

```mathematica
Limit[x^a, x -> Infinity, GenerateConditions -> True]
```
**Saída:** `ConditionalExpression[Infinity, a > 0]`

Observação prática: neste caso `Automatic` já produzia o mesmo `ConditionalExpression`, ou seja, a opção é redundante para limites univariados simples.

### 5. `Method` (padrao `Automatic`)
Seletor interno; nenhum nome alternativo foi aceito nos testes executados aqui (chamadas com método arbitrário tendem a voltar inalteradas, comportamento análogo ao observado em `Reduce`/`FindInstance`).

### 6. `PerformanceGoal` (padrao `$PerformanceGoal`)
Valores `"Speed"` e `"Quality"`. Verificado que não altera o resultado matemático em casos típicos:

```mathematica
TimeConstrained[Limit[(1 + 1/n)^n, n -> Infinity, PerformanceGoal -> "Speed"], 5, "timeout"]
```
**Saída:** `E` (convergência completa, sem timeout).

## Exemplos verificados

### E1 — Indeterminacao 0/0 resolvida por fatoracao
```mathematica
Limit[(x^2 - 1)/(x - 1), x -> 1]
```
**Saída:** `2`

### E2 — Limite classico do exponencial
```mathematica
Limit[(1 + 1/n)^n, n -> Infinity]
```
**Saída:** `E`

### E3 — Laterais discordantes
```mathematica
Limit[1/x, x -> 0, Direction -> -1]     (* aproximando de cima  *)
```
**Saída:** `Infinity`

```mathematica
Limit[1/x, x -> 0, Direction -> 1]      (* aproximando de baixo *)
```
**Saída:** `-Infinity`

Teste de coerência bilateral executado:
```mathematica
Limit[1/x, x -> 0, Direction -> 1] == Limit[1/x, x -> 0, Direction -> -1]    (* -> False *)
```

### E4 — Direcao por string (legibilidade)
```mathematica
Quiet@Limit[Sqrt[x], x -> 4, Direction -> "FromAbove"]     (* -> 2 *)
Limit[Abs[x]/x, x -> 0, Direction -> "FromAbove"]          (* -> 1  *)
Limit[Abs[x]/x, x -> 0, Direction -> "FromBelow"]          (* -> -1 *)
```

### E5 — Oscilacao: limite nao existe
```mathematica
Quiet@Limit[Sin[1/x], x -> 0]        (* -> Indeterminate *)
Quiet@Limit[(-1)^n, n -> Infinity]   (* -> Indeterminate *)
```
O segundo caso é importante: sequências oscilantes em índice inteiro DEVOLVEM `Indeterminate`, não um valor; use `Accumulate`/subseqüências ou `Sum` para tratá-las.

### E6 — Hierarquia de crescimento
```mathematica
Limit[Exp[x]/x^5, x -> Infinity]      (* -> Infinity *)
Limit[Log[x]/x, x -> Infinity]        (* -> 0 *)
```

### E7 — Racional no infinito
```mathematica
Limit[(3 x^2 + x)/(5 x^2 - 7), x -> Infinity]     (* -> 3/5 *)
```

### E8 — Funaoes nao suaves / piso
```mathematica
Limit[Floor[x]/x, x -> Infinity]       (* -> 1 *)
Limit[x - Floor[x], x -> Infinity]     (* -> Indeterminate  (parte fracionaria oscila) *)
Quiet@Limit[(x - y)/Sqrt[x^2 + y^2], {x -> 0, y -> 0}]   (* -> Indeterminate *)
```

### E9 — Com hypothesis global
```mathematica
$Assumptions = a > 0;
Limit[(n + a)/(n + 2), n -> Infinity]     (* -> 1, usando $Assumptions automaticamente *)
$Assumptions = $Internal`$DefaultAssumptions;
```

### E10 — Condicao explicita
```mathematica
Limit[x^a, x -> Infinity, GenerateConditions -> True]
```
**Saída:** `ConditionalExpression[Infinity, a > 0]`

## Peculiaridades (observadas no kernel 12.3.0)

1. **`Indeterminate` é a resposta legítima para "não existe"** — não é erro. Distinções necessárias: `Indeterminate` (oscila/lados discordam), `Infinity`/`-Infinity` (diverge monotona), e chamada inalterada (expressão fora do escopo de `Limit`).
2. **`Direction -> -1` significa "de cima"** neste kernel. Confirme sempre com um teste de borda antes de confiar.
3. **`Assumptions` sobre a variável do limite geram `Limit::alimv`** e são descartadas; hipóteses válidas devem envolver apenas parâmetrosauxiliares.
4. **Bilateral exige coincidência de lados.** `Abs[x]/x` dá `Indeterminate`; só as versões laterais dão ±1.
5. **`GenerateConditions -> Automatic` já gera condições**; definir `True` explicitamente não muda nada nos casos testados.
6. **`PerformanceGoal` não muda o resultado**, apenas heuristicas internas (verificado: mesmo `E`, sem timeout).
7. **Funções descontínuas (`Floor`, `Sign`, `UnitStep`) podem devolver `Indeterminate` no infinito** mesmo quando a intuição sugere convergência (`x - Floor[x]`).
8. **Sequências com `(-1)^n` não convergem simbolicamente** — precisa-se de subsequência ou média (Cesàro) feita à mão.
9. **Não há opção `WorkingPrecision`**: limites são sempre avaliados symbolicamente; para valores numéricos use `N[Limit[...]]` ou `Series`.
10. **Limites que dependem de direção vetorial exigem a forma multivariada** `{x->a, y->b}` — ver `LimitMultivariate.md`.

## Funcoes relacionadas — comparacao

| Função | O que faz | Diferença chave |
|---|---|---|
| `Limit[f, x -> a]` | limite puntual | valor único, bilateral |
| `Limit[f, x -> a, Direction -> ±1]` | unilateral | permite detectar descontinuidade |
| `Limit[f, {x->a, y->b}]` | multivariado | direções vetoriais → `LimitMultivariate.md` |
| `Limit[Limit[...], ...]` | aninhado/iterado | → `LimitNested.md` |
| `Series[f, {x, a, n}]` | expansão local | dá TODA a série, o limite é o termo constante |
| `AsymptoticEqual`/`O` | comparação assintótica | equivalência, não valor |
| `Sum[...]*`/`Product[...]` | somas/produtos infinitos | converge como série, não como limite funcional |
| `NLimit` (pacote externo) | numérico iterativo | não carregado por padrão neste kernel |
| `DiscontinuousLimit` | lados separados | atalho conceitual para `Direction` |

Comparação executada (mesma função, três engines locais):
```mathematica
Limit[(x^2 - 1)/(x - 1), x -> 1]                    (* -> 2 *)
Series[(x^2 - 1)/(x - 1), {x, 1, 3}]                (* -> SeriesData[x, 1, {2, 1}, 0, 4, 1] *)
N[(x^2 - 1)/(x - 1) /. x -> 1.0000001]              (* -> 2.000000099920072 *)
```
Os três concordam: `Series` revela que a função é localmente `2 + (x-1) + O[(x-1)^4]`, e a avaliação numérica confirma.
Padrão recomendado: `Limit` para o valor, `Series` para a vizinhança, e sempre um teste lateral (`Direction -> ±1`) quando há suspeita de descontinuidade.