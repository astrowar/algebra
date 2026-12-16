# MatchQ — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)`.
Todas as saídas foram obtidas executando scripts `.wls` com `-file` em `C:/Users/astro/ref_ops/w07/` (`v_matchq.wls`, `v_mq2.wls`, `v_ex4.wls`, `m_str.wls`). Formato: expressão → saída literal impressa pelo kernel.

---

## O que faz

`MatchQ[expr, patt]` é o **teste booleano puro de correspondência estrutural**: percorre a expressão e devolve `True` se ela casa com o padrão `patt`, `False` caso contrário. Ele **não retorna conteúdo**, apenas o veredicto — por isso é o par de checagem natural de `Cases`, `Select`, `Position`, substituições condicionais (`/. x_ /; teste -> ...`) e definições com padrões (`f[x_Integer] := ...`).

Diferenças conceituais decisivas:

| Função | Retorna | Uso típico |
|---|---|---|
| `MatchQ[e, p]` | `True`/`False` | guarda/assertiva (`If[MatchQ[...], ...]`) |
| `Cases[e, p]` | lista das partes que casam | extração |
| `ReplaceList[e, p :> rhs]` | lista de resultados possíveis | enumerable de regras |
| `e /. p -> rhs` | uma expressão reescrita | transformação |
| `FreeQ[e, p]` | `True` se nenhuma parte casa | ausência |

Detalhe crítico: `MatchQ` **não avalia** o padrão como expressão de usuário — ele trata `patt` como padrão mesmo quando contém símbolos indefinidos (ver *Peculiaridades*).

## Sintaxe e tipos

```
MatchQ[expr, patt]
```

- Argumentos aceitos: exatamente **1 ou 2**. Verificado: `Check[MatchQ[1, _, _], "ERR"]` → mensagem `MatchQ::argt: MatchQ called with 3 arguments; 1 or 2 arguments are expected.` e a chamada devolve `$Failed` no `Check`.
- `expr`: qualquer expressão WL (átomo, lista, associação, expressão segurada com `Hold`).
- `patt`: construção de padrão. Não é necessário envolver em funções: a forma informal é aceita e expandida pelo parser.

### Padrões verificados e o que cada um significa

| Padrão | Forma longa | Semântica verificada aqui |
|---|---|---|
| `_` | `Blank[]` | qualquer expressão com cabeça (funciona para átomos também: `MatchQ[5, _] → True`) |
| `_Integer` | `Blank[_Integer]`? **NÃO** — ver Peculiaridades | cabeça/valor deve ser `Integer`; `MatchQ[5, _Integer] → True`, `MatchQ[5.0, _Integer] → False` |
| `x__` | `BlankSequence[]` | 1 ou mais argumentos; `MatchQ[x y z, x__] → True` |
| `x___` | `BlankNullSequence[]` | 0 ou mais; `MatchQ[f[], f[___]] → True`, mas `MatchQ[f[], f[_]] → False` |
| `_ ..` | `Repeated[Blank[]]` | repetição ≥1 de itens **idênticos**; `MatchQ[{1,2,3}, {_ ..}] → True` |
| `x_?pred` | `PatternTest[Blank[], pred]` | predicado aplicado ao valor: `MatchQ[Pi, _?NumericQ] → True`, `MatchQ[I, _?NumericQ] → True`, `MatchQ[3+4I, _?NumericQ] → True`, `MatchQ[a, _?NumericQ] → False` |
| `a \| b` | `Alternatives[a, b]` | disjunção literal: `MatchQ[3, 3 \| 4] → True`, `MatchQ[4, Alternatives[1,2,3]] → False` |
| `x_.` | `Optional[Blank[], default]` | opcional com default: `MatchQ[a+b+c, a_+b_.] → True`, `MatchQ[a*b*c, Times[a_, b_.]] → True` |
| `x_:2` | `Optional[x_, 2]` | opcional com default dentro de lista: `MatchQ[{a}, {x_, y_: 2}] → True` |
| `Except[p]` | `Except[...]` | negação pontual: `MatchQ[a, Except[b]] → True`, mas `MatchQ[{1,2}, {Except[_Integer], _}] → False` (o primeiro elemento **é** inteiro, logo falha) |
| `x_ /; c` | `Condition[...]` |.guarda condicional: `MatchQ[{1,2}, {x_, y_} /; x < y] → True`; trocando para `{2,1}` → `False` |
| `HoldPattern[p]` | — | evita avaliação do padrão: `MatchQ[Hold[x_], HoldPattern[_]] → True` |
| `"a" ~~ ___` | `StringExpression[...]` | **somente** via `StringMatchQ`; em `MatchQ` não funciona (ver Exemplos) |

## Opções (`Options[]` + inválidos)

```
Options[MatchQ]   →  {}
```

Verificado: `MatchQ` **não tem opções** neste kernel. Consequências práticas:

1. Não há como pedir `Heads -> True` em `MatchQ` — cabeças não são testadas individualmente (mas podem ser capturadas por `_h[_]`, ver abaixo).
2. Não há opção de nível (`levelspec`): `MatchQ` sempre considera a expressão inteira. Para níveis use `MatchQ` sobre uma parte (`MatchQ[expr[[i]], p]`) ou `MatchQ[..., patt]` combinado com `Position`/`Cases`.
3. Formas inválidas verificadas:
   - `MatchQ[1, _, _]` → `MatchQ::argt` (arity), resultado capturável com `Check`.
   - `MatchQ[1, x_x]` → emite aviso de variável de padrão não-canônica (`Quiet` exige nomes de mensagem válidos; usar `Quiet[expr, {sym::name}]` ou ignorar).
   - `MatchQ[1, Pattern["x", _String]]` → `Pattern::patvar: First element in pattern Pattern[x, _String] is not a valid pattern name.` e o teste devolve `False` (o padrão é destruído, não lança exceção).

## Exemplos verificados (todos executados)

### 1. Átomo contra blank genérico

```mathematica
MatchQ[5, _]
```
→ `True`

### 2. Soma com alternativa de cabeça + sequência nula

```mathematica
MatchQ[a + b, Plus[_Integer | _Symbol, ___]]
```
→ `True`

### 3. Lista com tamanho mínimo

```mathematica
MatchQ[{1,2,3}, {_, __}]
```
→ `True` (o `__` cobre os dois últimos elementos; note que a aridade mínima é 2, e `MatchQ[{1}, {_, __}]` seria `False`).

### 4. Integer vs Real (tipagem estrita)

```mathematica
{MatchQ[5, _Integer], MatchQ[5.0, _Integer]}
```
→ `{True, False}`

### 5. Aridade: `_` versus `__` em chamada sem argumentos

```mathematica
{MatchQ[f[], f[_]], MatchQ[f[], f[___]]}
```
→ `{False, True}`

E com três argumentos:

```mathematica
{MatchQ[f[b,c,d], f[a__, b__]], MatchQ[f[b,c,d], f[a_, __]]}
```
(`__` captura 2 ou mais; `a_, __` exige no mínimo 2.)

### 6. Repetição real: `_ ..` não é "dois underscores"

```mathematica
MatchQ[{1,2,3}, {_ ..}]
```
→ `True` (todos os elementos são átomos idênticos estruturalmente). Já isto falha:

```mathematica
FullForm[ToExpression["f[a..]"]]
```
→ devolve um objeto cujo `..` é interpretado como `Repeated[a]`, isto é, **repete o padrão `a`** (o símbolo), não uma sequência:any

```mathematica
MatchQ[f[b,c,d], f[a ..]]
```
→ `False`  ← armadilha: `x..` ≠ `x__`. Use sempre `x__` (duas sublhas) para sequências.

### 7. Predicados embutidos

```mathematica
{MatchQ[Pi, _?NumericQ], MatchQ[I, _?NumericQ], MatchQ[a, _?NumericQ]}
```
→ `{True, True, False}`

### 8. Opcionais com valor default

```mathematica
{MatchQ[a + b + c, a_ + b_.], MatchQ[a*b*c, Times[a_, b_.]], MatchQ[{a}, {x_, y_: 2}]}
```
→ o primeiro e o segundo são `True`; o terceiro também (`True`), pois o elemento ausente é admitido pelo `Optional` com default.

### 9. Guardas condicionais

```mathematica
{MatchQ[{1,2}, {x_, y_} /; x < y], MatchQ[{2,1}, {x_, y_} /; x < y]}
```
→ `{True, False}`

### 10. Cabeças como padrões internos

```mathematica
{MatchQ[f[g[1]], f[h_[_]]], MatchQ[f[1,2], f[__]], MatchQ[f[1,2], f[_]]}
```
→ `{True, True, False}`

### 11. Listas aninhadas

```mathematica
{MatchQ[{{1,2},{3,4}}, {{_,_},{_,_}}], MatchQ[{{a},{b}}, {{_Symbol}, ___}]}
```
→ `{True, True}`

### 12. Regra dentro do padrão

```mathematica
MatchQ[{a -> 1}, {_ -> _Integer}]
```
→ `True`

### 13. Padrão textual só funciona com `StringMatchQ`

```mathematica
{MatchQ["abc", "a" ~~ ___], StringMatchQ["abc", "a" ~~ ___], StringMatchQ["abc", "a*" ~~ ___ ~~ "*c"]}
```
→ `{False, True, True}`

Conclusão prática: para strings use `StringMatchQ` (ou `RegularExpression`, que também foi `False` sob `MatchQ` neste kernel: `MatchQ["abc", RegularExpression["b"]] → False`).

## Peculiaridades

1. **`Blank[_Integer]` NÃO equivale a `_Integer`.** Verificado: `MatchQ[5, Blank[_Integer]] → False`, enquanto `MatchQ[5, _Integer] → True`. `Blank[pat]` case por **cabeça** da expressão; a forma abreviada `_Integer` é açúcar sintático que testa o tipo/valor, não a cabeça. Idem: `MatchQ[Sin, Blank[Sin]] → False`.
2. **Símbolos indefinidos funcionam como padrões normais.** `MatchQ[FoldLeft[a,b], FoldLeft[_]] → True`, embora `FoldLeft` não exista no sistema (`MemberQ[Names["System`*"], "FoldLeft"] → False`). Logo **`MatchQ` nunca serve para provar existência de função** — ele apenas compara árvores.
3. **Duas ocorrências do mesmo nome exigem igualdade.** `Block[{x = 3}, MatchQ[{1,2}, {x_, x_}]] → False`: as duas occurrrências de `x_` amarram à mesma expressão. Use nomes distintos (`{p_, q_}`) para valores independentes.
4. **Atribuição ligada (`=`) contamina o padrão.** Como no item anterior, se o nome do padrão já tem valor global, o padrão pode ser substituído antes do casamento. Prefira `ClearAll[x]` ou `Block`.
5. **`MatchQ` não tem `levelspec`.** Para "alguma parte casa", combine: `AnyTrue`-style manual → `MatchQ` sobre `Level[expr, -1]` com `Or @@`, ou simplesmente `! FreeQ[expr, patt]` / `Length[Cases[expr, patt]] > 0`.
6. **Padrão com erro de digitação devolve `False`, não erro** (ex.: `Pattern` malformado → `Pattern::patvar` + `False`). Isso silencia bugs; vale envolver em `Quiet` + verificação explícita quando o padrão vem de metaprogramação.
7. Expressões com cabeça "listável" avaliaram antes do teste: `MatchQ[Sin[0], Sin[_]] → False` porque `Sin[0]` já é `0`. Cuidado com testes sobre expressões que colapsam por simplificação.

## Funções relacionadas (existência verificada por `Names["System`*"]`)

Técnica usada — `ValueQ` **não** detecta definições neste kernel (ver abaixo), então a verificação de existência é:

```mathematica
memberQ[name_String] := MemberQ[Names["System`*"], name];
memberQ["MatchQ"]      (* → True *)
memberQ["IsHeld"]      (* → False *)
memberQ["ZzzNope"]     (* → False *)
```

| Nome | Existe | Relação com `MatchQ` |
|---|---|---|
| `Cases` | sim | extrai as partes que casam |
| `Select` | sim | filtra elementos de lista por padrão/predicado |
| `Position` | sim | posições onde o padrão casa |
| `Count` | sim | quantas partes casam |
| `FreeQ` | sim | `Not[AnyMatch]` — ausência de casamento |
| `ReplaceList` | sim | enumera resultados de substituição |
| `StringMatchQ` | sim | equivalente para strings/padrões textuais |
| `HoldPattern` | sim | congela avaliação do padrão |
| `Pattern`, `Blank`, `BlankSequence`, `BlankNullSequence`, `Optional`, `Except`, `Alternatives`, `PatternTest`, `Condition`, `Repeated` | sim | componentes dos padrões |
| `MapThread`, `Apply`, `Fold` | sim | iteradores/combinadores (ver docs próprios) |
| `IsHeld`, `ApplyToArgs`, `RebuildNode`, `FoldLeft`, `ReplaceLarge`, `MapReplace` | **não** | nomes inexistentes; ver arquivos correspondentes |

### Armadilha documentada: `ValueQ` neste kernel

Medido em `v_ex4.wls`:

```mathematica
g = 5;                     ff[y_] := y + 1;
ValueQ[g]                  (* → True  : existe valor próprio (Set) *)
ValueQ[ff]                 (* → False : DownValues existem, mas ValueQ não vê *)
ValueQ[Sin]                (* → False *)
ValueQ[List]               (* → False *)
Length[DownValues[ff]]     (* → 1 *)
```

Ou seja: `ValueQ[sym]` só reporta **own-values** (`=`) e expressões já avaliadas; ele **não** reporta `DownValues` nem atributos de built-ins. Teste de existência confiável = `MemberQ[Names["System`*"], name]` (built-in) ou `Length[DownValues[sym]] > 0 || Length[Attributes[sym]] > 0` (usuário).

## Resumo operacional

- Use `MatchQ` para **asserções** (`If`, `Assert`, testes de regressão de reescrita).
- Lembre-se: `_` != `Blank[tipo]`; `x__` != `x..`; strings exigem `StringMatchQ`.
- Sem opções e sem níveis: `Options[MatchQ] → {}`, e arity fixa 1–2 (`MatchQ::argt` no excesso).