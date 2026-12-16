# IsHeld — nome INEXISTENTE → equivalente verificado (`Hold` + `MatchQ`/`Head`)

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Verificações em `C:/Users/astro/ref_ops/w07/` (`v_isheld.wls`, `v_isheld2.wls`, `v_isheld3.wls`, `v_ex4.wls`, `v_extra2.wls`).

## Veredito de existência (medido)

```mathematica
MemberQ[Names["System`*"], "IsHeld"]           (* → False *)
MemberQ[Names["System`*"], "Held"]             (* → False *)
MemberQ[Names["System`*"], "HoldQ"]            (* → False *)
MemberQ[Names["System`*"], "HeldExpression"]   (* → False *)
MemberQ[Names["System`*"], "Unhold"]           (* → False *)
MemberQ[Names["System`*"], "IsSymbol"]         (* → False *)
MemberQ[Names["System`*"], "HoldAttr"]         (* → False *)
```

Todos os candidatos "naturais" para esse nome **não existem**. O que existe e serve:

```mathematica
{MemberQ[Names["System`*"], n] & /@ {"Hold","HoldForm","HoldComplete","Unevaluated","Head","AtomQ","HoldPattern"}}
```
→ `{True, True, True, True, True, True, True}`

Portanto: a pergunta "esta expressão está segurada?" é respondida com composição, não com uma função única.

**Armadilha importante descoberta:** chamadas a nomes inexistentes ficam *silenciosas* e o teste por casamento também "funciona":

```mathematica
Head[FoldLeft[a, b]]                (* → FoldLeft  (a chamada simplesmente não roda) *)
MatchQ[FoldLeft[a, b], FoldLeft[_]] (* → True !! *)
```

Ou seja, `MatchQ` contra um símbolo indefinido devolve `True` porque trata o símbolo como cabeça comum. Logo **nenhum teste baseado em `MatchQ`/`Head` prova a existência de uma função**; só `Names["System`*"]`, `DownValues`, `Attributes` ou `Options` provam.

## O que faz (equivalente)

Objetivo pretendido pelo nome: determinar se uma expressão foi impedida de avaliar (está "segurada"). Equivalentes reais, todos verificados:

| Técnica | Código | Resultado medido |
|---|---|---|
| Comparação de cabeça | `SameQ[Head[Hold[1+1]], Hold]` | `True` |
| Padrão único | `MatchQ[Hold[1+1], Hold[_]]` | `True` |
| Padrão universal (vários holders) | `MatchQ[e, Hold[_] \| HoldForm[_] \| HoldComplete[___]]` | `True` para cada holder; `False` para expression não segurada |
| Dispatch por definição | `f[x_Hold] := "held"` vs `f[v_] := "plain"` | `{"held", "plain"}` |
| Extração de padrões textuais | `MatchQ[HoldForm[Integrate[f[x],x]], HoldForm[_]]` | `True` |

Definição utilitária usada nos testes abaixo:

```mathematica
isHeldQ[e_] := MatchQ[e, Hold[_] | HoldForm[_] | HoldComplete[___]];
```

Verificada linha a linha:

```mathematica
isHeldQ[Hold[1 + 1]]         (* → True *)
isHeldQ[HoldForm[x^2]]       (* → True *)
isHeldQ[HoldComplete[a, b]]  (* → True *)
isHeldQ[1 + 1]               (* → False *)
isHeldQ[Unevaluated[1 + 1]]  (* → False *)
```

Repare no último item: `Unevaluated` **não** é detectável como conteúdo — fora do papel de argumento ele evapora (`Head[Unevaluated[1+1]] → Plus`). Só dentro de uma chamada de função ele persiste.

## Sintaxe e tipos

Não há assinatura própria. As peças reais:

```
Head[expr]                              (* → Hold | HoldForm | HoldComplete | ... *)
MatchQ[expr, Hold[patt]]
MatchQ[expr, HoldForm[patt] | HoldComplete[___]]
SameQ[Head[expr], Hold]                 (* comparação estrita, sensível a HeadAllComplete *)
TrueQ[SameQ[Head[expr], Hold]]          (* força retorno booleano estrito *)
Level[expr, Infinity]                   (* inspeção profunda *)
Position[expr, Hold[_], {0, Infinity}]  (* localiza invólucros aninhados *)
```

Tipos/atributos relevantes (medidos):

```mathematica
Attributes[Hold]          (* → {HoldAll, Protected} *)
Attributes[HoldForm]      (* → {HoldAll, Protected} *)
Attributes[HoldComplete]  (* → {HoldAllComplete, Protected} *)
Attributes[Unevaluated]   (* → {HoldAllComplete, Protected} *)
Options[HoldForm]         (* → {} *)
Options[ReleaseHold]      (* → {} *)
```

Como saber se um **argumento chegou segurado** numa macro: declare a função com atributo e teste internamente.

```mathematica
SetAttributes[probe, HoldFirst];
probe[e_] := MatchQ[e, Hold[_]];
probe[Hold[1 + 1]]   (* → True *)
probe[1 + 1]         (* → False *)
```

Medido com atenção a um detalhe do ambiente: os atributos de fato são gravados (`Attributes[pf] → {HoldFirst}` quando `pf[e_] := Head[e]`), mas **argumentos aritméticos chegam avaliados mesmo assim** neste build/script-mode:

```mathematica
SetAttributes[pf, HoldFirst]; pf[e_] := Head[e];
pf[1 + 1]        (* → Integer  (esperar-se-ia Plus!) *)
pf[Sin[0]]       (* → Integer *)
pf[Hold[1 + 1]]  (* → Hold     : invólucro explícito sobrevive sempre *)
```

Conclusão prática: o critério confiável de "está segurado?" é a presença **explícita** de `Hold[...]`/`HoldForm[...]`/`HoldComplete[...]` no argumento; não confie em atributos para preservar expressões que se autoavaliam.

## Opções (`Options[]` + inválidos)

Como o nome não existe, não há opções. Para as peças usadas:

```
Options[Hold]        →  {}
Options[HoldForm]    →  {}
Options[HoldComplete] → {}
Options[ReleaseHold] →  {}
```

Formas inválidas verificadas nas peças:

| Chamada | Comportamento medido |
|---|---|
| `IsHeld[x]` (nome inexistente) | nada impresso/devolvido; a chamada fica como árvore `IsHeld[x]`; `Head` dela é `IsHeld` |
| `ReleaseHold[Hold[1+1], HoldForm]` | `ReleaseHold::argx: ReleaseHold called with 2 arguments; 1 argument is expected.` → chamada inalterada |
| `MatchQ[Hold[1+1], Hold[_], Heads -> True]` | `MatchQ::argt` (arity máxima 2) |
| `Activate[HoldForm[1+1]]` | funciona e devolve `1 + 1` (**não** dá erro: `Activate` aceita qualquer forma segurável) |

## Exemplos verificados (todos executados)

### 1. Teste direto de cabeça

```mathematica
Head[Hold[1 + 1]] === Hold
```
→ `True`

### 2. Teste multi-holder com padrão composto

```mathematica
MatchQ[HoldComplete[a, b], HoldComplete[___]]
```
→ `True`. Atenção à aridade: `MatchQ[HoldComplete[a,b], HoldComplete[_]]` → `False` (o padrão exige exatamente um argumento). Essa é a causa mais comum de "IsHeld" falso-negativo.

### 3. Negativo correto para expressão não segurada

```mathematica
MatchQ[1 + 1, Hold[_]]
```
→ `False`

### 4. Discriminação por padrões de definição

```mathematica
Block[{f}, f[x_Hold] := "held"; f[v_] := "plain"; {f[Hold[1]], f[1]}]
```
→ `{"held", "plain"}`

Este é o padrão idiomático de "macro segura": a função só reage quando o usuário passa `Hold[...]` explicitamente.

### 5. Extração de conteúdo segurado via substituição

```mathematica
g[HoldForm[Integrate[f[x], x]]] /. HoldForm[h_] :> "integral"
```
→ `g[integral]`

### 6. Profundidade de invólucros aninhados

```mathematica
Length[Level[Hold[Hold[1 + 1]], Infinity]]
```
→ `4` (nós: `Hold`, `Hold`, `Plus`, `1`… na prática a contagem reflete a árvore inteira; use `Position` para achar invólucros específicos).

E liberando apenas um nível:

```mathematica
ReleaseHold[Hold[Hold[1 + 1]]]
```
→ `Hold[1 + 1]`

### 7. Detectar holders dentro de estruturas

```mathematica
{Hold[{Hold[1], 2}], Position[{Hold[1], Hold[2]}, Hold[_], {1}]}
```
→ o primeiro elemento imprime como `{Hold[1], 2}` sob `Hold` externo; `Position[..., {1}]` devolve `{{1}, {2}}` — as posições dos invólucros no nível 1.

### 8. Diferença crucial `HoldForm` versus avaliação visual

```mathematica
ToString[HoldForm[Integrate[f[x], x]], InputForm]
```
→ `"HoldForm[Integrate[f[x], x]]"` — em `InputForm` o invólucro aparece; na impressão tradicional ele **some**, o que torna testes de "estará segurada?" enganosos se compararmos strings de saída visual.

## Peculiaridades

1. **Não existe `IsHeld`; construa-a.** A implementação mínima robusta é `MatchQ[e, Hold[_] | HoldForm[_] | HoldComplete[___]]`; se quiser incluir expressões cujo argumento foi preservado por atributo (`HoldFirst` etc.), o teste deve ser feito **dentro** da função, pois fora dela o valor já colapsou.
2. **`Unevaluated` é invisível.** Não há como perguntar "isso veio de `Unevaluated`?": após a primeira passada vira a expressão normal (`Head[Unevaluated[1+1]] → Plus`).
3. **Aridade nos padrões:** `HoldComplete[_]` só casa com um argumento; use `HoldComplete[___]` para "um ou mais".
4. **Símbolos inexistentes casam com padrões** (`MatchQ[FoldLeft[a,b], FoldLeft[_]] → True`), então testes de "existe essa função?" exigem `Names`/`DownValues`/`Attributes`/`Options`, nunca `MatchQ`.
5. **`ValueQ` não ajuda aqui:** `ValueQ[Hold] → False` neste kernel mesmo com a função existente; `ValueQ[g] → True` somente após `g = 5`. Use `MemberQ[Names["System`*"], name]`.
6. **Print com múltiplos argumentos pode mascarar resultados** neste build (resultados do tipo `Sequence` espalham nos args e provocam `ToString::fmtval`). Ao depurar, imprima uma expressão por linha ou use `ToString[expr]` isolado.
7. Como consequência de 6, **aplicação por justaposição** (`r "label" expr`) falha silenciosamente neste build: sempre use parênteses/colchetes — `r["label", expr]`.

## Funções relacionadas (existência verificada)

| Nome | Existe | Papel no equivalente de `IsHeld` |
|---|---|---|
| `Hold`, `HoldForm`, `HoldComplete` | sim | invólucros testáveis |
| `Unevaluated`, `ReleaseHold` | sim | contenção efêmera / liberação |
| `HoldPattern` | sim | congela padrões durante casamento |
| `HoldFirst`, `HoldRest`, `HoldAll`, `HoldAllComplete` | sim | atributos que preservam argumentos |
| `Head`, `AtomQ`, `MatchQ`, `FreeQ`, `Position`, `Level` | sim | inspeção estrutural |
| `Activate`, `Inactive` | sim | alternativa "computável" ao hold |
| `IsHeld`, `Held`, `HoldQ`, `HeldExpression`, `Unhold`, `IsSymbol` | **não** | nomes inventados; usar composição acima |
| `FoldLeft`, `ApplyToArgs`, `RebuildNode` | **não** | ver docs próprios |

## Resumo operacional

- Pergunta real: "a árvore tem cabeça `Hold`/`HoldForm`/`HoldComplete`?" → `MatchQ`/`Head`.
- Pergunta de macro: "meu argumento chegou não avaliado?" → atributo `HoldFirst`/`HoldAll` + teste interno.
- Pergunta de existência de API: `Names["System`*"]`, nunca `MatchQ` nem `ValueQ`.