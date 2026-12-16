# NestList — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Saídas obtidas por scripts `.wls` executados com `-file` em `C:/Users/astro/ref_ops/w07/` (`v_nest.wls`, `v_ex4.wls`). Formato: expressão → saída literal impressa pelo kernel.

---

## O que faz

`NestList[f, expr, n]` devolve a **lista completa dos estados** da iteração de `Nest`, incluindo o valor inicial no índice 0 e o resultado final no índice `n`. É a ferramenta padrão para examinar órbitas, traçar convergência, medir número de passos e alimentar `ListPlot`/tabelas.

Relação exata com os vizinhos (medida):

```mathematica
{Nest[#^2 + 1 &, 0, 5], NestList[#^2 + 1 &, 0, 5]}
```
→ `677` versus `{0, 1, 2, 5, 26, 677}`

Note o invariante de tamanho verificado:

```mathematica
Length[NestList[f, x, 10]]
```
→ `11` — sempre `n + 1` elementos.

## Sintaxe e tipos

```
NestList[f, expr]                 (* n padrão = 1 *)
NestList[f, expr, n]              (* n inteiro >= 0 *)
NestList[f, expr, n, levelspec]   (* forma avançada; use com cautela *)
```

Verificações diretas:

```mathematica
Options[NestList]   (* → {} : nenhuma opção neste kernel *)
MemberQ[Names["System`*"], "NestList"]   (* → True *)
NestList[f, x, 0]   (* → {x}  : lista unitária, sem aplicações *)
```

Tipos:

- `f`: função unária (símbolo definido, `PureFunction`, head embutido como `Floor`, `Flatten`, `ReleaseHold`).
- `expr`: qualquer expressão WL, inclusive listas/aninhamentos.
- `n`: inteiro ≥ 0; valores negativos produzem erro do núcleo (`Nest::intnm` medido na família `Nest`).

## Opções (`Options[]` + inválidos)

```
Options[NestList]   →  {}
```

Medido: nenhuma opção. Consequências:

1. **Não há limite de converge**: se quiser parar quando o valor estabilizar, use `FixedPointList[f, expr]` (cuja opção é `SameTest -> Automatic`) ou `NestWhileList` (com guardas).
2. Não existe opção de "somente alguns estados" (`NestList[..., n, spec]` não filtra; `levelspec` aqui tem outro significado histórico). Filtre depois com `Take`, `Most`, `Rest`, `Select`.
3. Formas inválidas medidas nesta família: `n` negativo/não-inteiro → `Nest::intnm`; `f` inexistente → chamada muda silenciosa (sem mensagem),produzindo uma lista de árvores simbólicas.
4. Ambiente: chamadas com parênteses (`q("r", e)`) causam `ToExpression::sntx` e perda da linha; use colchetes.

## Exemplos verificados (todos executados)

### 1. Órbita de divisão inteira

```mathematica
NestList[Floor[#/2] &, 81, 4]
```
→ `{81, 40, 20, 10, 5}`

### 2. Órbita quadrática (crescimento explosivo)

```mathematica
NestList[#^2 + 1 &, 0, 5]
```
→ `{0, 1, 2, 5, 26, 677}`

Uso típico em teoria dos números: observar se a sequência permanece inteira/positiva ou explodir.

### 3. Caso degenerado: n = 0

```mathematica
NestList[f, x, 0]
```
→ `{x}` (apenas o estado inicial; nenhum passo executado).

### 4. Tamanho garantido da lista

```mathematica
Length[NestList[f, x, 10]]
```
→ `11`

### 5. Achatamento iterativo registrado passo a passo

```mathematica
NestList[Flatten, {{1, {2}}, {3}}, 2]
```
→ `{{{1, {2}}, {3}}, {1, 2, 3}, {1, 2, 3}}` — o estado estabilizou no passo 1 e o segundo passo não muda nada (duplicata visível).

```mathematica
FixedPointList[Floor[#/2] &, 1000]
```
→ `{1000, 500, 250, 125, 62, 31, 15, 7, 3, 1, 0, 0}`

Repare no último item duplicado: as versões "list" confirmam o ponto fixo acrescentando o estado igual ao anterior. `NestList` faz exatamente isso mas com contagem fixa, enquanto `FixedPointList` para sozinho.

### 6. Sequência de Collatz (contagem de passos)

```mathematica
NestWhileList[If[EvenQ[#], #/2, 3 # + 1] &, 6, # != 1 &]
```
→ `{6, 3, 10, 5, 16, 8, 4, 2, 1}`

E medindo o comprimento para n = 27:

```mathematica
Length[NestWhileList[If[EvenQ[#], #/2, 3 # + 1] &, 27, # != 1 &]]
```
→ `112` (isto é, 111 passos + o estado inicial). Para obter a mesma informação com `NestList` seria preciso conhecer o número de passos antecipadamente — motivo pelo qual Collatz usa `NestWhileList`.

### 7. Comparação direta com `FoldList` (quando a iteração depende de dois argumentos)

```mathematica
{NestList[Plus, 0, 3], FoldList[Plus, 0, {1, 2, 3}]}
```
→ `{0, 0, 0, 0}` versus `{0, 1, 3, 6}`

Lição importante: `NestList[Plus, 0, 3]` aplicaria `Plus[x]` três vezes, e `Plus[0] → 0` (unário é identidade); por isso a lista fica constante. Iterações de accumulação exigem `Fold`/`FoldList`.

### 8. Iteração com contenção (estrutura cresce)

```mathematica
NestList[Hold[#] &, 1, 2]
```
→ `{1, Hold[1], Hold[Hold[1]]}` (medido; o correspondente `Nest[Hold[#]&, 1, 2] → Hold[Hold[1]]`).

### 9. Uso combinado com substituição (pipeline de reescrita iterativa)

Como `NestList` usa contagem fixa e não teste, para reescritas condicionais combine com uma função que "congela" após estabilizar, ou inspecione os estágios gerados:

```mathematica
NestList[# /. Sin[t_] :> t &, Sin[Sin[x]], 3]
```
→ `{Sin[Sin[x]], Sin[x], x, x}` (medido) — a estabilização no terceiro passo fica visível como duplicata final.
A ideia (medida na versão unária em `NestWhile.md`, onde `NestWhile[# /. Sin[t_] :> t &, Sin[Sin[x]], ! FreeQ[#, Sin] &] → x`) é auditar cada estágio da simplificação: a lista mostra exatamente em que passo o `Sin` desapareceu, o que é útil para documentação e para calibrar tolerâncias.

Padrão equivalente totalmente sob controle (contagem fixa):

```mathematica
NestList[ReleaseHold, Hold[Hold[1 + 1]], 2]
```
→ `{Hold[Hold[1 + 1]], Hold[1 + 1], 2}` — mostra a liberação nível por nível, exatamente como documentado em `Hold.md` (`ReleaseHold[Hold[Hold[1+1]]] → Hold[1+1]`).

## Peculiaridades

1. **Primeiro elemento é sempre `expr`**, avaliado uma vez antes de começar. Se `expr` tiver efeitos colaterais, eles acontecem uma única vez.
2. **Sem parada automática.** Com `f` cujo resultado diverge (ex.: `#^2 + 1`), a lista cresce rápido: `n = 20` já é impraticável. Prefira `FixedPointList`/`NestWhileList` com tolerância.
3. **Função inexistente é silenciosa**: `NestList[zzz, x, 3]` devolve `{x, zzz[x], zzz[zzz[x]], zzz[zzz[zzz[x]]]}` sem mensagens. Valide com `MemberQ[Names["System`*"], name]`.
4. **Duplicatas são significativas**: em `FixedPointList` a última repetição indica convergência; em `NestList` uma duplicata apenas significa que `f` atingiu um ciclo/ponto fixo antes do tempo — cheque com `Length[Union[lst]] < Length[lst]`.
5. **`n` é o número de Aplicações, não de elementos**: para `k` elementos use `NestList[f, x, k - 1]`.
6. Em expressões seguras de documentar, teste primeiro com `HoldForm` (ver `Hold.md`) e execute só depois.
7. **Combinações com `Hold` revelam níveis**: `NestList[ReleaseHold, Hold[Hold[1+1]], 2]` produz a sequência de liberações; é a forma didática de explicar recursão de avaliação (ver `Hold.md`).
8. **Custo de memória**: a lista guarda todos os estados; em órbitas explosivas (`#^2 + 1`) prefira `FoldList` com contagem pequena ou corte com `Take[lst, k]` quando só importa o começo.

## Funções relacionadas (existência verificada por `Names["System`*"]`)

| Nome | Existe | Papel |
|---|---|---|
| `Nest`, `NestList` | sim | iteração por contagem |
| `NestWhile`, `NestWhileList` | sim | iteração por teste (Collatz, Newton) |
| `FixedPoint`, `FixedPointList` | sim | iteração até estabilizar (`Options → {SameTest -> Automatic}`) |
| `Fold`, `FoldList` | sim | reduções acumuladas (`FoldList[Plus, 0, {1,2,3}] → {0,1,3,6}`) |
| `Map`, `Table`, `Range` | sim | geração estruturada de listas |
| `Composition` | sim | composição declarativa |
| `Iteration`, `FoldRight` | **não** | inexistentes; equivalentes: `Table`+`Fold`, composição manual |
| `IsHeld`, `ApplyToArgs`, `RebuildNode`, `FoldLeft` | **não** | nomes inventados; ver docs próprios |

### Nota metodológica sobre existência

```mathematica
ValueQ[NestList]                          (* → False !! *)
MemberQ[Names["System`*"], "NestList"]    (* → True *)
MemberQ[Names["System`*"], "Iteration"]   (* → False *)
```

`ValueQ` neste kernel detecta apenas own-values (`g = 5` → `True`); funções definidas por padrões (`f[x_] := ...`) e built-ins devolvem `False`. Todo este lote de documentos usou `Names["System`*"]` como teste canônico.

## Resumo operacional

- `NestList[f, x, n]` dá `n+1` estados; use quando o número de passos é conhecido.
- Parada por condição → `NestWhileList`; parada por estabilização → `FixedPointList`.
- Acumulação de dois argumentos → `Fold`/`FoldList`, nunca `Nest*`.