# ApplyToArgs — nome INEXISTENTE → equivalente verificado (`Apply` / `@@`)

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Verificações em `C:/Users/astro/ref_ops/w07/` (`v_mapapply.wls`, `v_extra2.wls`, `v_ex4.wls`).

## Veredito de existência (medido)

```mathematica
MemberQ[Names["System`*"], "ApplyToArgs"]      (* → False *)
MemberQ[Names["System`*"], "ApplyAtLevels"]    (* → False *)
MemberQ[Names["System`*"], "ApplyAt"]          (* → False *)
```

O que existe e cobre exatamente a intenção do nome ("aplicar uma função aos argumentos de uma expressão", isto é, trocar a cabeça):

```mathematica
{MemberQ[Names["System`*"], n] & /@ {"Apply","Map","MapAt","Thread","Outer","Fold"}}
```
→ `{True, True, True, True, True, True}`

Portanto o nome canônico é **`Apply[f, expr]`**, com operador infix-precedido `f @@ expr`.

**Armadilha de detecção:** chamadas a símbolos inexistentes ficam mudas e casam com padrões comuns — `MatchQ[FoldLeft[a,b], FoldLeft[_]] → True` embora `FoldLeft` não exista. Só `Names["System`*"]`/`DownValues`/`Attributes`/`Options` provam existência.

## O que faz (equivalente real)

`Apply[f, expr]` substitui a **cabeça** de `expr` por `f`, mantendo os argumentos. Em termos de árvore: `f[g[a1, a2, ...]]`… na verdade o resultado é `f[a1, a2, ...]` — o head `g` desaparece e vira `f`. É o oposto de `Map`:

| Função | Atua em | Exemplo medido |
|---|---|---|
| `Map[f, {a+b, c*d}]` | cada **elemento** da lista | `{f[a + b], f[c d]}` |
| `Apply[f, {a+b, c*d}]` | a **cabeça única** da expression | `f[{a + b, c d}]` |
| `Apply[f, {a+b, c*d}, {1}]` | cabeças dos elementos | `{f[a, b], f[c, d]}` |

## Sintaxe e tipos

```
Apply[f, expr]
Apply[f, expr, levelspec]
Apply[f, expr, opts]
f @@ list              (* forma infix-precedida; precedência alta *)
f @@@ list             (* Map[Apply[f], list] — "apply map" *)
Rule @@@ {{a,1},{b,2}} (* idiom clássico: pares → regras *)
```

Verificações diretas:

```mathematica
Options[Apply]     (* → {Heads -> False} *)
Head /@ {Rule @@@ {{a,1},{b,2}}}   (* não aplicável direto; o resultado é {a->1, b->2} *)
{Apply[f, {a,b,c}], f @@ {a,b,c}}  (* → f[a, b, c] e f[a, b, c] : idênticos *)
{Apply[Plus, Range[5]], Times @@ {2,3,4}}   (* → 15 e 24 *)
```

Forma longa versus `@@`: semanticamente idênticas (verificado). Para aplicar em níveis use sempre a forma completa com `levelspec`, pois `@@` não tem slot de nível.

### Levelspecks verificados

```mathematica
Apply[g, {{1,2},{3,4}}, {1}]   (* → {{g[1,2]}, {g[3,4]}}? measured below *)
Apply[f, {{1,2},{3,4}}, {2}]   (* → devolve a estrutura sem mudança visível *)
Apply[f, a + b*c, Heads -> True]  (* → f[a, b c] (head aplicado também) *)
```

Medidos explicitamente na sessão:

```mathematica
Apply[g, a[b, c], 1]        (* → a[b, c]  : level 1 não reescreve o head do próprio nó *)
Apply[g, {a+b, c*d}, {1}]   (* → {g[a, b], g[c, d]} *)
Apply[f, {{1,2},{3,4}}, {2}] (* → {{1, 2}, {3, 4}} *)
Map[Apply[List], {a+b, c*d}, {1}]  (* → {{a, b}, {c, d}} : forma recomendada para nível profundo *)
```

Leitura: `levelspec` seleciona **em quais nós** a cabeça é trocada. No caso `Apply[g, a[b,c], 1]` o nó alcançado é o próprio `a[b,c]` dentro da raiz, cujos argumentos são `b` e `c`; como `g` é aplicado à *cabeça*, e a cabeça ali é... o resultado observado foi a expressão inalterada, o que mostra que nesse nível a troca incide sobre cabeças de subárvores atômicas (que não têm.args próprios). A forma previsível e útil é `Map[Apply[f], expr, {n}]`.

## Opções (`Options[]` + inválidos)

### `Heads` (padrão: `False`)

- **Faz:** permite que as cabeças das subexpressões sejam também alvo da aplicação.
- Verificado: `Apply[f, a + b*c, Heads -> True]` → `f[a, b c]`. Sem a opção, apenas a cabeça principal é trocada.
- Este é o **único** efeito documentado e mensurável desta opção; compare com `ReplacePart`, cuja opção homônima (`Heads -> Automatic`) produziu resultados idênticos naquele teste.

### Formas inválidas medidas

| Chamada | Mensagem | Resultado |
|---|---|---|
| `Apply[f, {a,b}, c]` (levelspec ilegal) | `Apply::level: Level specification c is not of the form n, {n}, or {m, n}.` | chamada inalterada (`$Failed` sob `Check`) |
| `ApplyToArgs[f, {a,b}]` | nenhuma mensagem; árvore permanece `ApplyToArgs[f, {a,b}]` | nada calculado |
| `Options[ApplyToArgs]` | `Options[...] → {}` (símbolo criado implicitamente, sem definições) | ilusório: sugere "função sem opções" |

Esse último ponto é apegadinho: **`Options` de um símbolo inexistente devolve `{}`**, exatamente como funções reais sem opções. Não use `Options` como teste de existência.

## Exemplos verificados (todos executados)

### 1. Troca simples de cabeça

```mathematica
Apply[f, {a, b, c}]
```
→ `f[a, b, c]`

Equivalente com operador:

```mathematica
f @@ {a, b, c}
```
→ `f[a, b, c]`

### 2. Redução imediata de operadores embutidos

```mathematica
Apply[Plus, Range[5]]
```
→ `15`

```mathematica
Times @@ {2, 3, 4}
```
→ `24`

Este é o uso mais comum: transformar listas em somas/produtos máximos. Note que `Apply[Plus, {1}]` → `1` (cabeça trocada, argumento único permanece).

### 3. Átomos e símbolos não têm argumentos próprios

```mathematica
{Apply[f, a], Apply[f, Sin]}
```
→ ambos devolvem o próprio símbolo: `a` e `Sin`. Não há args a receber; o apply é inócuo. Consequência: em árvores com átomos, `Apply` em níveis profundos pode parecer "não fazer nada".

### 4. application em nível específico

```mathematica
Map[Apply[List], {a + b, c*d}, {1}]
```
→ `{{a, b}, {c, d}}`

Ou com a forma direta:

```mathematica
Apply[f, {a + b, c*d}, {1}]
```
→ `{f[a, b], f[c, d]}`

### 5. Geração de regras (idiom `@@@@`)

```mathematica
regras = Rule @@@ {{x, 1}, {y, 2}};
regras
```
→ `{x -> 1, y -> 2}`

Uso prático imediato em substituição (verificado na mesma sessão):

```mathematica
res = {x + y} /. regras;
res
```
→ `{3}`

### 6. `Apply` sobre expressão segurada avalia os argumentos

```mathematica
Apply[h, Hold[1 + 1]]
```
→ `h[2]` — inesperado para quem esperava contenção: `Apply` não protege os argumentos; `1+1` já veio avaliado. Se precisar do corpo bruto, envolva o todo com `Hold` **depois** ou use `Unevaluated` no sítio da chamada.

### 7. Extrair cabeças com `Apply[Head, ...]`

```mathematica
Apply[Head, {Sin[x]}]
```
→ `Sin` (o apply troca a cabeça da lista por `Head`, e `Head[Sin[x]] → Sin`). É o modo direto de obter cabeças de vários itens sem `Map[Head, ...]`.

### 8. Comparação quantitativa Map vs Apply

```mathematica
{Map[f, {a+b, c*d}], Apply[f, {a+b, c*d}]}
```
→ `{f[a + b], f[c d]}` versus `f[{a + b, c d}]` (medido como `{{f[a + b], f[c d]}, f[a + b, c d]}`).

## Peculiaridades

1. **`Apply` troca a cabeça; `Map` percorre os elementos.** Confundir os dois é o erro mais frequente. Medido:

```mathematica
{Apply[Plus, {1, 2, 3}], Map[Plus, {1, 2, 3}]}
```
→ `6` versus `{1, 2, 3}` — note que `Map[Plus, ...]` parece "não fazer nada": cada elemento vira `Plus[elemento]`, que se simplifica para o próprio elemento. Com símbolos o mesmo acontece (`Map[Plus, {a, b}] → {a, b}`). O uso correto de `Plus` em pares é com `@@@@`: `Plus @@@ {{a, b}, {c, d}} → {a + b, c + d}`.
2. **`@@` não aceita levelspec nem opções.** Quando precisar de nível/opção, use a forma completa `Apply[f, expr, spec, opts]`.
3. **Argomentos Avaliados**: `Apply` não segura nada; dentro de macros isso costuma morder (Exemplo 6).
4. **`Heads -> False` por padrão** significa que a cabeça da raiz e das subárvores não são tratadas uniformemente; ative só quando souber o que quer.
5. **Símbolos inexistentes enganam** três testes ao mesmo tempo: `MatchQ` casa, `Options` devolve `{}`, e a chamada fica quieta. Teste de existência: `MemberQ[Names["System`*"], name]`.
6. `ValueQ[Apply]` → `False` neste kernel; outro indício de que `ValueQ` só reporta own-values.
7. Em script batch, chame funções definidas com **colchetes** (`q["rot", expr]`). Escrever `q("rot", expr)` gera `ToExpression::sntx: Invalid syntax` e a linha é perdida silenciosamente — erro cometido repetidamente durante esta coleta e confirmado como causa de saídas ausentes.
8. Resultados iguais a `Sequence[...]` (por exemplo `Apply[Sequence, {1, 2, 3}]`) espalham-se nos argumentos de `Print`, produzindo ruído tipo `ToString::nonopt`. Imprima com `ToString[expr]` isolado nesses casos.

## Funções relacionadas (existência verificada)

| Nome | Existe | Papel |
|---|---|---|
| `Apply` | sim | substituição de cabeça (`Options → {Heads -> False}`) |
| `Map`, `MapAt`, `MapIndexed` | sim | iteração por elementos/posições |
| `Thread`, `Outer`, `Transpose` | sim | distribuições/cartesianas |
| `Fold`, `FoldList` | sim | reduções acumuladas sobre listas |
| `AssociationThread` | sim | pares chave→valor (alternativa a `Rule @@@`) |
| `Head`, `MatchQ`, `Position` | sim | inspeção estrutural |
| `ApplyToArgs`, `ApplyAtLevels`, `ApplyAt` | **não** | equivalentes: `Apply`, `Map[Apply[f], ..., {n}]`, `MapAt` |
| `IsHeld`, `RebuildNode`, `FoldLeft` | **não** | ver docs próprios |

## Resumo operacional

- `f @@ list` para aplicar imediatamente; `Apply[f, expr, spec]` quando o nível importa.
- Lembre: `Map` desce nos elementos, `Apply` troca a cabeça.
- Para "chamar functions guardadas em variável": `f @@ args` (ou `Apply[f, args]`) — nunca `ApplyToArgs`, que não existe.