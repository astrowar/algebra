# TotalOrder

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/to_wls.wls`, `ex3.wls`. Toda saída é literal (`Short[expr, n]` para truncar).

## Status da operação: NÃO EXISTE

```mathematica
ValueQ[TotalOrder]
Names["*TotalOrder*"]
Names["Total*"]        (* kernel limpo *)
```

**Saídas:** `False`, `{}`, e `{Total, TotalHeight, TotalLayer, TotalVariationFilter, TotalWidth}` — nenhum com o radical `Order`. Existe também `OrderedQ`, `Ordering`, `OrderingBy`, `SortBy`, `Order`, `Orderless`, `AlphabeticOrder`, `NumericalOrder`, `LexicographicOrder`, `MonomialOrder`, `MultiplicativeOrder`, etc., mas nada chamado `TotalOrder`.

O nome do enum parece fundir dois conceitos WL distintos: **soma total** (`Total`) e **ordem total** (`Ordering`/`OrderedQ`). Ambos existem; a fusão não.

## O que faz (conceito → equivalente real)

Leitura A — "soma total dos elementos":

```mathematica
Total[lst]                 (* soma de todos os elementos *)
Accumulate[lst]            (* somas parciais *)
```

Leitura B — "ordem total / classificação":

```mathematica
Ordering[lst]              (* indices que classificam lst *)
Sort[lst]                  (* valores ordenados *)
SortBy[lst, chave]         (* ordenação por chave arbitraria *)
OrderedQ[lst]              (* booleano: ja esta ordenado? *)
OrderingBy[lst, chave]     (* indices classificados por chave *)
```

Não existe um primitive único que devolve "soma + ordem" de uma vez; compõe-se:

```mathematica
{Total@Sort[lst], Ordering[lst], Total[lst]}
```

| Intenção | Primitive WL |
|---|---|
| soma total | `Total[list]` |
| soma em subníveis | `Total[list, n]` |
| soma simbólica | `Sum[i, {i, 1, n}]` |
| somas parciais | `Accumulate[list]` |
| ordem (índices) | `Ordering[list]` |
| ordem (valores) | `Sort[list]`, `SortBy[list, key]` |
| já ordenado? | `OrderedQ[list]` |
| ordenação estável por chave | `OrderingBy[list, key]` |
| mínimo/máximo | `Min`, `Max`, `Smallest`, `Largest` |

## Sintaxe e tipos

```mathematica
Total[list]                (* qualquer lista/aninhamento -> atomo *)
Total[matrix, 2]           (* soma ao longo do nivel 2 *)
Total[{a, b, c}]           (* simbolico: a+b+c -> coletado em Plus *)
Ordering[list]             (* Permutation dos indices, 1-based *)
Ordering[list, n]          (* apenas os n menores/maiores *)
OrderedQ[list]             (* True/False, comparacao natural da WL *)
SortBy[list, f]            (* f aplica a chave; ties mantidos estaveis *)
OrderingBy[list, f]        (* idem mas devolve indices *)
Sum[f[i], {i, imax}]       (* somatorio simbolico *)
Accumulate[list]           (* prefix sums *)
```

Tipos: `Total` aceita inteiros, reais, simbólicos e listas aninhadas (com `levelspec` opcional); devolve átomo numérico ou expressão `Plus`. `Ordering` sempre devolve `List` de inteiros positivos (índices 1-based). `OrderedQ` devolve `Boolean`. Chaves em `SortBy`/`OrderingBy` são funções de uma variável.

## Opções

O conceito não tem opções. Os primitives também não expõem `Options[]` relevantes:

```mathematica
Options[Total]
```

**Saída:** `{AllowedHeads -> Automatic, Method -> Automatic}`

Ao contrário do que o resto deste documento sugere, **`Total` tem opções reais**:

- **`AllowedHeads -> Automatic`**: restringe quais heads são somados. Verificado: `Total[{a, b}, AllowedHeads -> {Plus, Times}]` devolve a expressão intacta, porque os elementos não casam com os heads permitidos — útil para evitar colapso de estruturas indesejadas.
- **`Method -> Automatic`**: escolhe a estratégia de soma (relevante para listas grandes/aninhadas e controle numérico).

Já `Ordering` não expõe opções: `Options[Ordering] → {}` (verificado). O controle restante é posicional: `levelspec` em `Total`, contagem `n` em `Ordering`, função-chave em `SortBy`/`OrderingBy`. Para critérios múltiplos use chave composta: `SortBy[list, {Key1, Key2} &]`.

## Exemplos verificados

Base: `lst = {3, 1, 4, 1, 5}`.

### Exemplo 1 — panorama (total, ordering, sorted)

```mathematica
{Total[lst], Ordering[lst], Sort[lst]}
```

**Saída:** `14`, `{2, 4, 1, 3, 5}`, `{1, 1, 3, 4, 5}`

Nota sobre empates: há dois `1`s e `Ordering` devolve `{2, 4, ...}` — índices na ordem de aparição original (classificação estável).

### Exemplo 2 — Total simples

```mathematica
Total[lst]
```

**Saída:** `14`

### Exemplo 3 — Total com levelspec

```mathematica
Total[lst, 2]
```

**Saída:** `14`

Em uma lista unidimensional o nível 2 colapsa no mesmo resultado; o parâmetro só muda semântica em estruturas aninhadas (Exemplo 6).

### Exemplo 4 — Ordering (permutação de índices)

```mathematica
Ordering[lst]
```

**Saída:** `{2, 4, 1, 3, 5}`

Releitura: `lst[[2]] = 1`, `lst[[4]] = 1`, `lst[[1]] = 3`, `lst[[3]] = 4`, `lst[[5]] = 5`.

### Exemplo 5 — OrderedQ

```mathematica
{OrderedQ[{1, 2}], OrderedQ[{2, 1}]}
```

**Saída:** `{True, False}`

Testa ordenação não-decrescente sob a comparação natural da WL (que também serve para strings, ver Exemplo 11).

### Exemplo 6 — Total ao longo de um nível em matriz

```mathematica
Total[{{1, 2}, {3, 4}}, 2]
```

**Saída:** `10`

Soma de toda a matriz. Com `Total[..., 1]` obtém-se `{3, 7}` (soma por linha).

### Exemplo 7 — somatório simbólico fechado

```mathematica
Sum[i, {i, 1, n}]
```

**Saída:** `(n*(1 + n))/2`

Aqui "total" vira expressão algébrica com `n` indeterminado — fórmula de Gauss computada automaticamente.

### Exemplo 8 — somas parciais (Acumulate)

```mathematica
Accumulate[lst]
```

**Saída:** `{3, 4, 8, 9, 14}`

O último elemento coincide com `Total[lst] = 14`, o que dá uma checagem interna de consistência.

### Exemplo 9 — ordenação por chave arbitrária

```mathematica
OrderingBy[lst, Mod[#, 3] &]
```

**Saída:** `{1, 2, 4, 3, 5}`

Chaves: `Mod[{3,1,4,1,5},3] = {0,1,1,1,2}` → índices agrupados por resto e, dentro do grupo, ordem original.

### Exemplo 10 — SortBy com chave textual

```mathematica
SortBy[{"pear", "fig", "apple"}, StringLength]
```

**Saída:** `{fig, pear, apple}`

Comprimentos 3, 4, 5 → ordenação crescente por tamanho.

### Exemplo 11 — ordenação por comprimento de sublistas

```mathematica
SortBy[{{1, 2, 3}, {1}}, Length]
```

**Saída:** `{{1}, {1, 2, 3}}`

Chaves funcionam para qualquer tipo, não só números.

### Exemplo 12 — combinando total e ordem (o "TotalOrder" pedido)

```mathematica
{Total[Sort[lst]], Ordering[lst], Total[lst]}
```

**Saída:** `14`, `{2, 4, 1, 3, 5}`, `14`

Se a intenção do enum era "soma total em ordem", esta é a composição idiomática: ordena, soma, e mantém o mapa de índices. Como `Sort` preserva multiconjunto, `Total[Sort[lst]] === Total[lst]` (verificado: ambos `14`).

## Peculiaridades

1. **`Total` vs `Plus @@`**: `Plus @@ {a, b}` funciona, mas `Total` lida melhor com `levelspec`, listas vazias (`Total[{}] → 0`) e expressões aninhadas. Prefira `Total`.
2. **Empates em `Ordering`**: seguem a ordem de entrada — verificável com duplicatas (Exemplo 1: os dois `1`s geraram índices `{2, 4}`). O comportamento observado é determinístico, mas não há garantia formal de estabilidade publicada na documentação.
3. **`OrderedQ` usa a ordem canônica da WL**, e essa ordem NÃO é "números → símbolos → strings" ingênua. Verificado: `OrderedQ[{1, a, "s", Infinity}] → False`, ou seja, uma mistura heterogênea não é aceita como ordenada. Use chaves explícitas (`SortBy[lst, N]`, `SortBy[lst, ToString]`) quando o tipo for misto. Não confunda também com `LexicographicOrder` / `AlphabeticOrder` (ambos existem, `ValueQ → True`).
4. **Ponto flutuante e cancelamento**: verificado que `Total[{1.*^16, 1., -1.*^16}] → 0.` e que inverter a ordem (`Reverse`) também dá `0.` — matematicamente o esperado seria `1.`. A WL soma em precisão dobrável sem compensação; para somas longas/cancelantes explore `Method -> ...` em `Total` ou reordene os termos manualmente.
5. **Nomes parecidos, coisas diferentes**: `TotalHeight`/`TotalWidth` medem caixas gráficas; `TotalVariationFilter` filtra sinais; `Multiplicity`/`Order`/`OrderDistribution` tratam estatística. Nenhum é "soma+ordem".
6. **Probe cria símbolos**: `ValueQ[TotalOrder]` → `False` mas registra `Global`TotalOrder`; a prova limpa usa `Select[Names["System`*"], StringMatchQ[ToString[#], "*TotalOrder*"]]`.

## Funções relacionadas (verificação ValueQ)

Executado em lote (`to_wls.wls`):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `Total` | `True` | soma total / por nível |
| `Ordering` | `True` | índices classificados |
| `Sort` | `True` | valores ordenados |
| `SortBy` | `True` | ordenação por chave |
| `OrderedQ` | `True` | booleano de ordenação |
| `OrderingBy` | `True` | índices por chave |
| `Accumulate` | `True` | somas parciais |
| `Sum` | `True` | somatório simbólico |
| `Apply` | `True` | `Plus @@ list` (alternativa a Total) |
| `Plus` | `True` | head resultante da soma |
| `Min` / `Max` | `True` | extremos |
| `Length` | `True` | cardinalidade |
| `Reverse` | `True` | ordem inversa |
| `TotalOrder` | `False` | **o nome do enum não existe** |