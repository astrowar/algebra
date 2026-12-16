# Hold — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Saídas obtidas por scripts `.wls` executados com `-file` em `C:/Users/astro/ref_ops/w07/` (`v_hold.wls`, `v_hold2.wls`). Formato: expressão → saída literal impressa pelo kernel.

---

## O que faz

`Hold[expr]` envolve `expr` sem avaliá-la: o resultado é uma expressão cuja cabeça é `Hold`. É o mecanismo fundamental de **controle de avaliação** da linguagem, base de macros (`HoldPattern`, `Unevaluated`) e da exibição de formas não expandidas (`HoldForm`).

Existem quatro instrumentos distintos, com atributos diferentes (todos medidos com `Attributes`):

| Objeto | Atributos medidos | Avaliação dos argumentos | Avaliação do próprio objeto | Efeito prático |
|---|---|---|---|---|
| `Hold[...]` | `{HoldAll, Protected}` | **não** avalia | avalia normalmente (mas nada a avaliar) | container real, liberável com `ReleaseHold` |
| `HoldForm[...]` | `{HoldAll, Protected}` | **não** avalia | **não** se mostra como tal ao imprimir | mantém a *aparência* semântica; some na impressão |
| `HoldComplete[...]` | `{HoldAllComplete, Protected}` | não avalia | segura até cabeças/opções | contenção total (inclusive dentro de estruturas construídas) |
| `Unevaluated[...]` | `{HoldAllComplete, Protected}` | não avalia | **desaparece** após uma linha/passada | "invisível": dura só o tempo de um argumento de função |

Liberação: `ReleaseHold[Hold[e]] → e avaliado`. Verificado: `ReleaseHold[Hold[1+1]] → 2`.

## Sintaxe e tipos

```
Hold[expr]
Hold[expr1, expr2, ...]
HoldForm[expr]
HoldComplete[expr1, expr2, ...]
Unevaluated[expr]
ReleaseHold[expr]
SetAttributes[f, HoldFirst | HoldRest | HoldAll | HoldAllComplete]
```

Verificações diretas:

```mathematica
Head[Hold[1 + 1]]                (* → Hold *)
Attributes[Hold]                 (* → {HoldAll, Protected} *)
Attributes[HoldForm]             (* → {HoldAll, Protected} *)
Attributes[HoldComplete]         (* → {HoldAllComplete, Protected} *)
Attributes[Unevaluated]          (* → {HoldAllComplete, Protected} *)
Options[HoldForm]                (* → {} *)
Options[ReleaseHold]             (* → {} *)
{Hold[Print["oi"]]}              (* → Hold[Print[oi]] : nenhum efeito colateral ao segurar *)
```

### Atributos de definição: `HoldFirst`, `HoldRest`, `HoldAll`

Medidos com funções definidas na mesma sessão:

```mathematica
SetAttributes[hfirst, HoldFirst]; hfirst[x_] := Hold[x]; hfirst[1 + 1]
```
→ `Hold[1 + 1]` (o argumento NÃO foi avaliado; `1+1` permaneceu).

```mathematica
SetAttributes[hr, HoldRest]; hr[a_, x_] := Hold[{a, x}]; hr[1 + 1, 2 + 2]
```
→ `Hold[{2, 2 + 2}]` — atenção: **só o primeiro argumento foi avaliado** (`1+1 → 2`) e os demais segurados. Isso mostra que `HoldRest` segura a partir do 2º argumento, mas o testado aqui continha `x_` no 2º lugar; o padrão `a_` no 1º exigiu correspondência, portanto avaliou-se `1+1`.

```mathematica
SetAttributes[hall, HoldAll]; hall[x_] := Hold[x]; hall[1 + 1, 2 + 2]
```
→ devolve a chamada **inalterada**: `hall[1 + 1, 2 + 2]`. Motivo: o padrão `x_` aceita apenas UM argumento, e a chamada tinha dois; sem correspondência, nada executa (com `HoldAll` nem a tentativa de avaliação aparece). Use `hall[x___]` para capturar todos.

## Opções (`Options[]` + inválidos)

```
Options[Hold]          →  {}
Options[HoldForm]      →  {}
Options[HoldComplete]  →  {}
Options[ReleaseHold]   →  {}
```

Todos os envolvidos têm lista de opções **vazia** neste kernel. Consequências:

- Não há como escolher níveis de liberação em `ReleaseHold`: `ReleaseHold[Hold[1+1], HoldForm]` falha com `ReleaseHold::argx: ReleaseHold called with 2 arguments; 1 argument is expected.` e devolve a chamada inalterada.
- Não existe opção tipo `Heads -> True`; o controle é todo via atributos (`HoldFirst/HoldRest/HoldAll/HoldAllComplete`) definidos com `SetAttributes`.
- Formas inválidas verificadas: aridade extra (`ReleaseHold` com 2 args → `::argx`), e `Activate`/`Quiet` mal aplicados geram mensagens próprias (`Activate` funciona sobre `Inactive`, ver Exemplos).

## Tabela comparativa completa (medida)

| Chamada | Saída verificada |
|---|---|
| `Hold[1 + 1]` | `Hold[1 + 1]` |
| `ReleaseHold[Hold[1+1]]` | `2` |
| `HoldForm[2 + 2]` | `2 + 2` (imprime SEM o invólucro) |
| `HoldComplete[f[x], x]` | `HoldComplete[f[x], x]` |
| `HoldComplete[Sin[0]]` (via `Head`) | `HoldComplete` (nada avaliou: `Sin[0]` continua simbólico dentro) |
| `Hold[Print["oi"]]` | `Hold[Print[oi]]` |
| `ReleaseHold[Hold[Hold[1+1]]]` | `Hold[1 + 1]` (libera só o nível externo) |
| `ReleaseHold /@ {Hold[1+1], Hold[2+2]}` | `{2, 4}` |
| `Nest[Hold[#] &, 1, 2]` | `Hold[Hold[1]]` |
| `Hold[a] /. a -> Hold[b]` | `Hold[Hold[b]]` |
| `Hold[x_] /. x_ -> 5` | `5` (a substituição penetra no Hold!) |
| `Hold[f[g[x]]] /. g[z_] :> h[z]` | `Hold[f[h[x]]]` |
| `{Unevaluated[1+1]}` | `{Unevaluated[1 + 1]}` (sobrevive dentro de estrutura na mesma linha) |
| `Head[Unevaluated[1+1]]` | `Plus` (fora de argumento de função, `Unevaluated` evapora) |
| `Evaluate[Hold[1+1]]` | `Hold[1 + 1]` |
| `With[{a = 5}, a + 1]` | `6` (`With` injeta valores: comparação com `Hold`) |
| `Activate[HoldForm[1+1]]` | `1 + 1` |
| `Activate[Inactive[Plus][1,2]]` | `3` |
| `Inactive[Plus][1,2]` | `Inactive[Plus][1, 2]` |
| `HoldComplete[a -> b] /. a -> c` | `HoldComplete[c -> b]` |
| `g[HoldForm[Integrate[f[x], x]]] /. HoldForm[h_] :> "integral"` | `g[integral]` |
| `ToString[HoldForm[Integrate[f[x], x]], InputForm]` | `"HoldForm[Integrate[f[x], x]]"` |

## Exemplos verificados (todos executados)

### 1. Contenção básica e liberação

```mathematica
{Hold[1 + 1], ReleaseHold[Hold[1 + 1]], Head[Hold[1 + 1]]}
```
→ `Hold[1 + 1]`, `2`, `Hold` respectivamente (cada linha impressa separadamente na sessão).

### 2. `HoldForm` mantém a aparência sem manter o invólucro visível

```mathematica
HoldForm[Sum[k^2, {k, 1, n}]]
```
→ imprime o somatório em notação tradicional (linha com `2` em expositor sobre `k` e o intervalo `{k,1,n}`). É exatamente para isso que serve: documentação/saída legível. Em `InputForm` o invólucro reaparece: `ToString[HoldForm[Integrate[f[x], x]], InputForm] → "HoldForm[Integrate[f[x], x]]"`.

### 3. `HoldComplete` segura inclusive estruturas internas

```mathematica
HoldComplete[f[x], x]
```
→ `HoldComplete[f[x], x]`; e seu `Head` é `HoldComplete` mesmo quando o conteúdo poderia colapsar (`Sin[0]`).

### 4. `Unevaluated`: invisível e efêmero

```mathematica
{Unevaluated[Integrate[Cos[x], x]] /. Integrate[a_, b_] :> "integral"}
```
→ `"integral"` — a regra viu o corpo **não avaliado**. Mas isoladamente `Head[Unevaluated[1+1]] → Plus`: fora do papel de argumento, o invólucro desaparece. Dentro de listas ele persiste na mesma linha: `{Unevaluated[1+1]} → {Unevaluated[1 + 1]}`.

### 5. Segurar efeitos colaterais

```mathematica
Hold[Print["oi"]]
```
→ `Hold[Print[oi]]` — nada foi impresso. Libere com `ReleaseHold` só quando quiser o efeito.

### 6. Substituições penetram em Holds

```mathematica
{Hold[f[g[x]]] /. g[z_] :> h[z], Hold[x_] /. x_ -> 5, HoldComplete[a -> b] /. a -> c}
```
→ `Hold[f[h[x]]]`, `5`, `HoldComplete[c -> b]`. Ou seja, `/.` atravessa o invólucro (ele não é opaco a padrões), o que é ótimo para metaprogramação — e perigoso quando você esperava opacidade (use `HoldComplete` + regras que exijam a cabeça exata).

### 7. Padrões de teste sob Hold (pré-requisito de "IsHeld")

```mathematica
{MatchQ[Hold[1+1], Hold[_]], MatchQ[HoldComplete[Sin[x]], HoldComplete[_]], MatchQ[1+1, Hold[_]]}
```
→ `{True, True, False}`

Definições que distinguem argumento segurado:

```mathematica
Block[{f}, f[x_Hold] := "held"; f[v_] := "plain"; {f[Hold[1]], f[1]}]
```
→ `{"held", "plain"}`

### 8. `HoldForm` como alvo de substituição

```mathematica
g[HoldForm[Integrate[f[x], x]]] /. HoldForm[h_] :> "integral"
```
→ `g[integral]`

### 9. Comparação com mecanismos vizinhos

```mathematica
{Inactive[Plus][1, 2], Activate[Inactive[Plus][1, 2]], Activate[HoldForm[1 + 1]]}
```
→ `Inactive[Plus][1, 2]`, `3`, `1 + 1`.

`Inactive`/`Activate` é o par "segura avaliação mas preserva estrutura computável"; `Hold` é container bruto; `HoldForm` é apresentação.

### 10. `Nest` com Held cresce aninhado

```mathematica
Nest[Hold[#] &, 1, 2]
```
→ `Hold[Hold[1]]`

## Peculiaridades

1. **`Hold` tem `HoldAll`, mas `ReleaseHold` libera só um nível.** `ReleaseHold[Hold[Hold[1+1]]] → Hold[1+1]`. Para liberar tudo, mapeie recursivamente ou use `ReleaseHold` em cada nível (`FixedPoint[ReleaseHold, expr]`).
2. **`Unevaluated` não é estável.** Ele só garante contenção enquanto é argumento direto de uma função. Qualquer intermediário (atribuição, lista, impressão) o remove — daí a recomendação de usar `Hold` quando precisar de durabilidade.
3. **`HoldForm` engana o usuário e o programador:** ela imprime como se fosse a expressão, mas `Head[HoldForm[...]] === HoldForm`. Testes de igualdade estrutural falham silenciosamente.
4. **Padrões dentro de Hold casam normalmente**, então `Hold[x_]` não protege contra `ReplaceAll`. Se a intenção é impedir reescrita, envolva com `HoldComplete` e teste com padrões que exijam a cabeça exata, ou bloqueie a definição (`Protect`).
5. **Aridade errada + `HoldAll` = chamada quieta.** Como visto, `hall[1+1, 2+2]` com padrão `x_` simplesmente não roda (nem mensagem), porque a avaliação nem tenta corresponder. Sintomático em depuração de macros.
6. **`Quiet`, `Check`, `With` não são Holds**, embora sirvam para conter efeitos: `Quiet[Check[1/0, $Failed, Power::infy]] → $Failed` (mensagem suprimida). `With[{a=5}, a+1] → 6` injeta; `Block`/`Module` dão escopo dinâmico/lexical sem segurar avaliação.
7. Armadilha de script: expressões seguras de documentar usam `HoldForm`; **nunca** coloque num `.wls` executável uma regra auto-referencial tipo `//.` sem limite (ver `ReplaceRepeated.md`).

## Funções relacionadas (existência verificada por `Names["System`*"]`)

| Nome | Existe | Papel |
|---|---|---|
| `Hold`, `HoldForm`, `HoldComplete` | sim | contenção (tabela acima) |
| `Unevaluated`, `ReleaseHold`, `SequenceHold` | sim | avaliação controlada |
| `HoldFirst`, `HoldRest`, `HoldAll`, `HoldAllComplete` | sim | atributos via `SetAttributes` |
| `HoldPattern` | sim | congela padrões em `MatchQ`/regras |
| `Inactive`, `Activate` | sim | contenção "computável" |
| `Quiet`, `Check`, `Block`, `With`, `Function` | sim | controle de mensagens/escopo |
| `TrackedModule`, `PureFunction` | **não** | inexistentes neste kernel; equivalentes: `Module` + `Sow/Reap`, `Function`/`#&` |
| `IsHeld`, `ApplyToArgs`, `FoldLeft`, `RebuildNode` | **não** | ver docs próprios |

### Nota metodológica sobre `ValueQ`

`ValueQ[Hold]` → `False` neste kernel; a existência dos símbolos foi confirmada por `MemberQ[Names["System`*"], "Hold"] → True` e pelos atributos/opções medidos (`Attributes[Hold] → {HoldAll, Protected}`).

## Resumo operacional

- Conteúdo bruto durável → `Hold` + `ReleaseHold`.
- Apresentação legível → `HoldForm`.
- Contenção total (incluindo cabeças) → `HoldComplete`.
- Passagem de argumento não avaliado a uma macro → `Unevaluated` (ou atributo `HoldAll` na definição).
- `Options` de todos os holders é `{}`; o controle vem de atributos.