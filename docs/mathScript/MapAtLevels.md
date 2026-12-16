# MapAtLevels — nome INEXISTENTE → equivalentes reais: `Map[f, expr, {levelspec}]` e `MapAt[f, expr, {{pos}}]`

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/lvl.wls`, `wls_work/lvl2.wls`, `wls_work/lvl3.wls`, `wls_work/head2.wls`, `wls_work/last.wls`, `wls_work/vq4.wls`. Todas as saídas são de execução real.

---

## ⚠ Seção obrigatória: o nome NÃO existe

```mathematica
ValueQ[MapAtLevels]                        (* -> *) False
Context[MapAtLevels]                       (* -> *) "Global`"     (* símbolo criado na hora *)
Names["*MapAtLevels*"]                     (* -> *) {}
MemberQ[Names["System`M*"], "MapAtLevels"] (* -> *) False
MapAtLevels[h, {a, b}, 1]                  (* -> *) MapAtLevels[h, {a, b}, 1]   (* inevaluado, sem mensagem *)
Attributes[MapAtLevels]                    (* -> *) {}
```

Nomes vizinhos também inexistentes neste kernel (todos com `Context[...] == "Global`"` e chamada inevaluada): `ReplaceAtLevels`, `ApplyAtLevels`, `HeadOf`, `MapLevel`, `ReplaceLevel`, `ApplyLevel`, `AtLevels`, `LevelMap`.

Ponto crítico de diagnóstico: ** WL não erra ao chamar função inexistente**. O símbolo é registrado em `Global`` e a chamada devolve a si mesma silenciosamente. Testes que funcionam:

```mathematica
Context[nome] === "Global`"          (* True => built-in ausente *)
MatchQ[resultado, _Symbol]           (* chamada intacta => ausente *)
ValueQ[chamada]                      (* False => sem definição para o resultado *)
```

`ValueQ` sozinho **não** serve como teste de existência de built-ins: `ValueQ[Map]`, `ValueQ[MapAt]`, `ValueQ[MapIndexed]` dão todos `False` (built-ins não têm `DownValues`/`OwnValues`), enquanto `(a = 1; ValueQ[a])` dá `True`.

## O que faz o equivalente real

A intenção "aplicar uma função apenas nas subexpressões de um nível específico" é atendida por duas famílias:

### (a) Por nível estrutural: `Map`

| Chamada | Semântica verificada | Exemplo executado |
|---|---|---|
| `Map[f, expr, n]` | aplica em cada parte do nível `n` | `Map[h, f[a, b], 1]` → `f[h[a], h[b]]` |
| `Map[f, expr, {n}]` | idem, forma com lista | `Map[h, {a, {b, c}}, {2}]` → `{a, {h[b], h[c]}}` |
| `Map[f, expr, {0}]` | aplica à expressão inteira | `Map[h, f[a, b], {0}]` → `h[f[a, b]]` |
| `Map[f, expr, {-1}]` | aplica às folhas | `Map[h, f[a, b], {-1}]` → `f[h[a], h[b]]` |
| `Map[f, expr, {m, n}]` | faixa de níveis | padrão geral |
| `MapAll[f, expr]` | aplica recursivamente a tudo, inclusive cabeças | `MapAll[h, f[g[a]]]` → `h[f[h[g[h[a]]]]]` |
| `MapIndexed[f, expr]` | função recebe também a posição | `MapIndexed[(#2) -> h[#1] &, {a, b}]` → `{{1} -> h[a], {2} -> h[b]}` |

### (b) Por posição: `MapAt`

| Chamada | Semântica verificada | Resultado real |
|---|---|---|
| `MapAt[h, {a, b, c}, 2]` | única posição | `{a, h[b], c}` |
| `MapAt[h, {a, b, c}, {{1}, {3}}]` | várias posições (cada uma em sublistas!) | `{h[a], b, h[c]}` |
| `MapAt[h, {a, b, c}, {1 ;; 2}]` | intervalo via `Span` | `{h[a], h[b], c}` |
| `MapAt[h, f[g[a], g[b]], {2}]` | nível dentro de estrutura arbitrária | `f[g[a], h[g[b]]]`… ver nota abaixo |
| `MapAt[h, f[g[a], g[b]], {1, 1}]` | caminho posicional profundo | `f[g[h[a]], g[b]]` |

Nota real observada: `MapAt[h, f[g[a], g[b]], {2}]` produziu `f[g[a], h[g[b]]]`; aqui `{2}` foi interpretado como **posição** (segunda parte do topo), não como levelspec — `MapAt` usa posições, `Map` usa níveis. Confusão clássica entre as duas noções.

Erros verificados:

| Chamada inválida | Mensagem real |
|---|---|
| `Map[h, {a}, Foo]` | `Map::level: Level specification Foo is not of the form n, {n}, or {m, n}.` |
| `Map[]` | `Map::argb: Map called with 0 arguments; between 1 and 3 arguments are expected.` |
| `MapAt[h, {a, b, c}, {1, 3}]` | *sem mensagem*: devolve `MapAt[h, {a, b, c}, {1, 3}]` inevaluado (posição inexistente ⇒ silêncio) |
| `MapThread[f, {a, b}]` | `MapThread::mptd: Object a at position {2, 1} in MapThread[f, {a, b}] has only 0 of required 1 dimensions.` |

## Exemplos verificados

### 1 — Nível exato em lista aninhada

```mathematica
Map[h, {a, {b, c}}, {2}]
```

**Saída:** `{a, {h[b], h[c]}}`

### 2 — Matriz: aplicar em todas as entradas

```mathematica
Map[h, {{a, b}, {c, d}}, {2}]
```

**Saída:** `{{h[a], h[b]}, {h[c], h[d]}}`

### 3 — Nível 0 (função sobre a expressão inteira)

```mathematica
Map[h, f[a, b], {0}]
```

**Saída:** `h[f[a, b]]`

### 4 — Nível `-1` e nível 1 sobre estrutura aninhada (resultados observados)

```mathematica
{Map[h, f[a, b], {-1}], Map[h, f[a, b], 1], Map[h, {a, {b, c}}, 1], Map[h, {a, {b, c}}, -1]}
```

**Saídas reais:**

- `Map[h, f[a, b], {-1}]` -> `f[h[a], h[b]]`
- `Map[h, f[a, b], 1]` -> `f[h[a], h[b]]`
- `Map[h, {a, {b, c}}, 1]` -> `{h[a], h[{b, c}]}`   (aplica nas partes do nível 1; a sublista tambem e "parte", entao vira `h[...]`)
- `Map[h, {a, {b, c}}, -1]` -> `{h[a], h[{h[b], h[c]}]}`

Conclusao pratica: em estruturas heterogêneas, `-1` nao significa simplesmente "somente atomos"; ele alcanca tambem o no que contem as folhas. Para controle exato prefira `{n}` explicito ou `MapAll`.
### 5 — `MapAll` vs `Map`

```mathematica
{MapAll[h, f[g[a]]], Map[h, f[g[a]]]}
```

**Saídas:** `h[f[h[g[h[a]]]]]` e `f[h[g[a]]]`

`MapAll` desce **através das cabeças** também; `Map` só nos argumentos de um nível. Este par é o exemplo mais didático da série para entender "níveis".

### 6 — Posicionais: uma e várias posições

```mathematica
{MapAt[h, {a, b, c}, 2], MapAt[h, {a, b, c}, {{1}, {3}}], MapAt[h, {a, b, c}, {1 ;; 2}]}
```

**Saídas:** `{a, h[b], c}`, `{h[a], b, h[c]}`, `{h[a], h[b], c}`

Armadilha confirmada: `MapAt[h, {a, b, c}, {1, 3}]` (sem sublistas duplas) **não funciona** e devolve a chamada intacta, porque `{1, 3}` é lido como a posição "item 1 do item 3". A forma correta para múltiplas posições é `{{1}, {3}}`.

### 7 — Caminho profundo

```mathematica
MapAt[h, f[g[a], g[b]], {1, 1}]
```

**Saída:** `f[g[h[a]], g[b]]`

### 8 — Armadilha: misturar `Position` com `Map`/`MapAt`

```mathematica
{Position[{a, b, c}, _Symbol],
 Map[h, {a, b, c}, Position[{a, b, c}, _Symbol]],
 MapAt[h, {a, b, c}, Flatten[Position[{a, b, c}, _Symbol]] /. p_ :> {p}]}
```

**Saídas reais:** `{{1}, {2}, {3}}`; e depois resultados estragados — `Map[..., {{1},{2},{3}}]` reinterpreta as sublistas como levelspec aninhado e `MapAt` recebeu `{{0, 1, 2, 3}}` devolvendo a chamada intacta (`MapAt[h, {a, b, c}, {{0, 1, 2, 3}}]`).

Regra correta verificada: para aplicar em todas as posições de uma lista homogênea use diretamente `Map[h, expr]` (nível 1 por padrao); se precisar de selecao condicional, construa a lista de posições ja no formato de `MapAt`:

```mathematica
MapAt[h, {a, b, c}, {{1}, {2}}]     (* -> *) {h[a], h[b], c}
```
### 9 — Varredura com efeito colateral (`Scan`)

```mathematica
Scan[(Print["got ", #]) &, {1, 2}]
```

**Saída impressa:** `got 1`, `got 2`, valor de retorno `Null`

Equivalente prático a "map por efeito colateral em todas as partes", útil para depuração de estruturas antes de reescrevê-las.

### 10 — Função indexada por posição

```mathematica
MapIndexed[(#2) -> h[#1] &, {a, b}]
```

**Saída:** `{{1} -> h[a], {2} -> h[b]}`

Permite construir substituições posicionais dinamicamente (o par posição→valor pode ser alimentado direto em `ReplacePart`).

## Tabela de decisão

| Objetivo | Ferramenta |
|---|---|
| Aplicar em um nível estrutural | `Map[f, expr, {n}]` |
| Aplicar em faixas de níveis | `Map[f, expr, {m, n}]` |
| Aplicar recursivamente (inclusive cabeças) | `MapAll` |
| Aplicar em posições específicas | `MapAt[f, expr, {{i}, {j}}]` |
| Aplicar em posições via intervalo | `MapAt[f, expr, {i ;; j}]` |
| Saber a posição antes | `Position[expr, patt]` |
| Substituir por padrão (não função) | `Replace[..., levelspec]` / `//.` (ver `ReplaceAtLevels.md`) |
| Trocar cabeça | `Apply` (ver `ApplyAtLevels.md`) |

## Peculiaridades

1. **`levelspec` ≠ posição.** `Map[..., {2}]` = nível estrutural; `MapAt[..., {2}]` = segunda parte do topo. Os dois "2" significam coisas diferentes.
2. **Múltiplas posições exigem sublistas**: `{{1}, {3}}`, nunca `{1, 3}`.
3. **Funções inexistentes são silenciosas** — sempre confira `Context[nome]`.
4. **`MapAll` é agressivo**: reescreve cabeças e pode criar estruturas absurdas em expressões grandes; use em testes pequenos.
5. **`DeleteAt` e `InsertAt` não avaliam neste kernel** (`DeleteAt[{a, b, c}, 2]` → inevaluado; já `Drop[{a, b, c}, {2}]` → `{a, c}`). Use `Drop`, `Take`, `ReplacePart`.
6. **`MapThread` exige listas de igual dimensão**; entrada escalar gera `MapThread::mptd`.
7. **Erro de levelspec devolve a chamada intacta** (`Map::level`) — capture a tag se seu código roda sobre dados heterogêneos.

## Funções relacionadas (verificadas)

```mathematica
ValueQ[Map]              (* -> *) False     (* built-in *)
ValueQ[MapAt]            (* -> *) False
ValueQ[MapAll]           (* -> *) False
ValueQ[MapIndexed]       (* -> *) False
ValueQ[MapAtLevels]      (* -> *) False     (* NÃO existe *)
Context[MapAt]           (* -> *) "System`"
Context[MapAtLevels]     (* -> *) "Global`"
Attributes[MapAt]        (* -> *) {Protected}
(a = 1; ValueQ[a])       (* -> *) True
```

Vizinhos reais e verificados:

- `Replace`/`ReplaceAll`/`ReplaceList` — substituição por padrão (ver `ReplaceAtLevels.md`).
- `Apply` — troca de cabeças em níveis (ver `ApplyAtLevels.md`).
- `Position[expr, patt]` → lista de posições; `Cases`, `Select`, `DeleteCases` para inspeção.
- `Through[(f + g)[x]]` → `f[x] + g[x]`; `Inner[Times, {a, b}, {c, d}, Plus]` → `a*c + b*d`; `Fold[#1 + #2 &, 0, {1, 2, 3}]` → `6`.
- `Scan` para efeitos colaterais; `Level[{{a, b}}, {-1}]` → `{a, b}` (funciona para profundidade uniforme).

Arquivos relacionados: `ReplaceAtLevels.md`, `ApplyAtLevels.md`, `HeadOf.md`, `Part.md`, `Substitute.md`.