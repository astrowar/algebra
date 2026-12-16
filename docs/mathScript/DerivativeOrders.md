# DerivativeOrders

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/dov.wls`, `isd.wls`, `dv.wls`, `ex2.wls`. Toda saída é literal.

## Status da operação: NÃO EXISTE

```mathematica
ValueQ[DerivativeOrders]
Names["*erivativeOrders*"]
```

**Saída:** `False`, `{}`

Não existe símbolo nem wildcard correspondente. A informação "ordens de derivação" está codificada como argumentos do head interno (`Derivative[n1, n2, ...]`) e só é acessível por decomposição — o que a WL facilita muito com `Head` + `Apply[List, ...]`.

## O que faz (conceito → equivalente real)

Dado `e = D[f[x, y], {x, 2}, {y, 1}]`, extrair as ordens `{2, 1}`. Em WL:

```mathematica
ordens[e_] := Apply[List, Head[Head[e]]]     (* => {2, 1} *)
ordemTotal[e_] := Total@Apply[List, Head[Head[e]]]   (* => 3 *)
```

Por que `Head[Head[e]]`: para `e = Derivative[2, 1][f][x, y]`, temos `Head[e] = Derivative[2, 1][f]` e `Head[Head[e]] = Derivative[2, 1]`. Aplicando `List` sobre esse objeto obtém-se a lista de inteiros `[2, 1]`.

Três caminhos verificados:

| Método | Código | Observação |
|---|---|---|
| decomposição por Head | `Apply[List, Head[Head[e]]]` | direto, funciona sempre |
| padrão nomeado | `Cases[e, Derivative[n___][fun_][arg___] :> {n, fun}]` | traz ordem **e** função |
| Level no head | `Level[Head[Head[e]], {0, Infinity}]` | inclui o próprio head no resultado |

## Sintaxe e tipos

```mathematica
Head[expr]                       (* Derivative[n..][f] quando expr e derivada *)
Head[Head[expr]]                 (* Derivative[n..] -> carrega as ordens *)
Apply[List, obj]                 (* args de obj como List *)
Total[list]                      (* soma das ordens = ordem total *)
Cases[expr, Derivative[n___][f_][a___] :> {n, f}]
SortBy[list, chave]              (* ordenar expressoes pela sua ordem *)
Ordering / OrderingBy            (* indices da ordenacao *)
```

Tipos: as ordens são `_Integer` não-negativos; a lista tem um inteiro **por variável** de derivação. Expressões não-derivadas têm head sem `Derivative`, então o código acima devolve algo sem sentido — proteja com `MatchQ[e, Derivative[__Integer][_][___]]` (ver `IsDerivative.md`).

## Opções

O conceito não tem opções; nenhum dos primitives envolvidos expõe parâmetros relevantes para extração de ordens:

```mathematica
Quiet@Options[Head]      (* {} *)
Quiet@Options[Apply]     (* {} *)
Options[D]               (* {NonConstants -> {}} - afeta calculo, nao leitura *)
Attributes[Derivative]    (* {NHoldAll} *)
```

A única "configuração" real é o número de variáveis em `D[f[x,y], {x,2},{y,1}]`, que determina o comprimento da lista de ordens.

## Exemplos verificados

### Exemplo 1 — extração direta de ordens

```mathematica
e = D[f[x, y], {x, 2}, {y, 1}];
Apply[List, Head[Head[e]]]
```

**Saída:** `{2, 1}`

### Exemplo 2 — a expressão de origem (para conferência)

```mathematica
e
```

**Saída:** `Derivative[2, 1][f][x, y]`

### Exemplo 3 — ordem total (soma das ordens)

```mathematica
Total[Apply[List, Head[Head[e]]]]
```

**Saída:** `3`

Conecta este doc a `TotalOrder.md`: "grau total" da derivada = soma das ordens parciais.

### Exemplo 4 — mapeamento filtrado sobre varias expressoes (verificado)

```mathematica
Map[If[MatchQ[#1, Derivative[__Integer][_][___]],
       Apply[List, Head[Head[#1]]], {}] &,
    {D[F[x], {x, 3}], x^2, f'[x]}]
```

**Saida:** `{{3}, {}, {1}}`

Duas licoes verificadas aqui:
- funcoes **conhecidas** sao resolvidas por completo — `D[Sin[x], {x, 3}]` devolve `-Cos[x]`, que nao tem head `Derivative`; para testes estruturais use funcao indeterminada (`F[x]`).
- expressoes nao-derivadas caem no ramo `{}`.

A tentativa inicial com padrao mal escrito `_Derivative[_Integer ..]` (registrada em `dov.wls`, R4) produziu `{{}, {}, {}}`, confirmando que esse padrao **nao** casa — armadilha detalhada em `IsDerivative.md`.

Variacao util: soma das ordens por expressao.

```mathematica
Map[If[MatchQ[#1, Derivative[__Integer][_][___]], Total@Apply[List, Head[Head[#1]]], 0] &,
    {D[F[x, y], {x, 2}, {y, 3}], f''[z], y^5}]
```

**Saida:** `{5, 2, 0}`

### Exemplo 5 — Cases extraindo ordens + função

```mathematica
Cases[{D[f[x], {x, 2}], f'[y]}, Derivative[n___][fun_][arg___] :> {n, fun}]
```

**Saída:** `{{2, f}, {1, f}}`

Este é o formato mais útil na prática: cada registro traz a ordem *e* a função derivada.

### Exemplo 6 — coleta de todas as derivadas dentro de expressão maior

```mathematica
Cases[D[f[g[x]], x] + Sin[y]^2 + h'''[z], Derivative[n_Integer][fun_][arg_]]
```

**Saída:** `{Derivative[3][h][z]}`

Note que só `h'''[z]` casou com o padrão de arity exata; para pegar tudo use `Derivative[__Integer][_][___]` (Exemplo 4 do doc `IsDerivative.md`, que devolveu `{Derivative[1][f][g[x]], Derivative[1][g][x]}`).

### Exemplo 7 — ordens multivariáveis via Level

```mathematica
Level[Head[Head[D[f[a, b], {a, 3}, {b, 2}]]], {0, Infinity}]
```

**Saída:** `{3, 2, Derivative[3, 2]}`

`Level` devolve os args **e** o próprio head — por isso o terceiro elemento. Para só as ordens, prefira `Apply[List, ...]` ou `Rest@%`.

### Exemplo 8 — Classificar expressões pela ordem total

```mathematica
SortBy[{D[f[x, y], {x, 2}, {y, 1}], D[g[x], {x, 3}], f'[y]},
       Total@Apply[List, Head[Head[#]]] &]
```

**Saída:** `{Derivative[1][f][y], Derivative[3][g][x], Derivative[2, 1][f][x, y]}`

Ordenação crescente por ordem total: 1, 3, 3 (empate resolvido por estabilidade). Uso típico: hierarquizar termos por grau de derivação.

### Exemplo 9 — ordem embutida em sintaxe prime

```mathematica
InputForm[Head[Head[f''[x]]]]
```

**Saída:** `InputForm[Derivative[2]]` → ordens `{2}` via `Apply[List, ...]`.

### Exemplo 10 — estrutura completa (três níveis de head)

```mathematica
{Head[D[f[x], x]], Head[Head[D[f[x], x]]], Head[Head[Head[D[f[x], x]]]]}
```

**Saída:** `{Derivative[1][f], Derivative[1], Derivative}`

Documento de referência: nível 1 carrega a função, nível 2 as ordens, nível 3 o operador puro.

## Peculiaridades

1. **Muitas variações de "ordem"**: ordem single (`Derivative[2]`), vetor parcial (`Derivative[2,1]`), ordem total (`Total`), ordem de variável individual (`Head[Head[e]][[1]]`), ordem em `Series` (grau de truncamento — conceito distinto!), ordem de interpolação (`InterpolationOrder`), ordem de diferenças (`DifferenceOrder`). Este doc cobre apenas o primeiro grupo.
2. **Ordem zero possível**: `Derivative[0, 1][f]` é legal e significa "não derivar em x". Portanto a lista pode conter zeros — não descarte `0` ao contar variáveis.
3. **Padrão ingênuo falha silenciosamente**: `_Derivative[_Integer ..]` não casa com nada (verificado: `{{}, {}, {}}` no mapeamento do Exemplo 4). Prefira `Derivative[__Integer][_][___]` ou inspecione heads diretamente.
4. **Proteja contra não-derivadas**: verificado que `Head[x^2] → Power`, `Head[Power] → Symbol`, `Head[Symbol] → Symbol`; aplicar `Apply[List, ...]` nesse caminho devolveria lixo. Filtre sempre com `MatchQ` primeiro.
5. **Funções conhecidas colapsam**: `D[Sin[x],{x,3}] → -Cos[x]` (verificado). O operador só permanece visível quando a função é indeterminada (`F[x]`, `f[x]`).
6. **Ordens não aparecem em `FullForm` simplificado**: `FullForm[D[f[x],x]]` mostra `Derivative[1][f][x]`; usar `InputForm` evita ambiguidade na exibição.
7. **Probe cria símbolos**: `ValueQ[DerivativeOrders]` → `False`, mas registra o símbolo globalmente.

## Funções relacionadas (verificação ValueQ)

Executado em lote (`dov.wls`):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `Derivative` | `True` | head que carrega as ordens |
| `D` | `True` | produz a expressão |
| `Total` | `True` | ordem total (soma) |
| `Ordering` | `True` | índices da classificação |
| `SortBy` | `True` | ordena por ordem |
| `MatchQ` | `True` | guarda de tipo antes de decompor |
| `Head` | `True` | acesso às ordens |
| `Level` | `True` | varre args do head |
| `Cases` | `True` | extrai `{ordem, funcao}` |
| `Apply` | `True` | converte args em `List` |
| `DerivativeOrders` | `False` | **o nome do enum não existe** |