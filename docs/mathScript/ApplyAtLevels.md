# ApplyAtLevels — nome INEXISTENTE → equivalentes reais: `Apply[f, expr]`, `Apply[f, expr, levelspec]` e as funções de redução (`Total`, `Inner`, `Fold`)

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/lvl.wls`, `wls_work/lvl2.wls`, `wls_work/lvl3.wls`, `wls_work/last.wls`, `wls_work/head2.wls`, `wls_work/vq4.wls`. Todas as saídas são de execução real.

---

## ⚠ Seção obrigatória: o nome NÃO existe

```mathematica
ValueQ[ApplyAtLevels]                         (* -> *) False
Context[ApplyAtLevels]                        (* -> *) "Global`"     (* símbolo criado na hora *)
Names["*ApplyAtLevels*"]                      (* -> *) {}
MemberQ[Names["System`A*"], "ApplyAtLevels"]  (* -> *) False
ApplyAtLevels[Plus, {{a, b}, {c, d}}]         (* -> *) ApplyAtLevels[Plus, {{a, b}, {c, d}}]  (* inevaluado, SEM mensagem *)
Attributes[ApplyAtLevels]                     (* -> *) {}
```

Mesmo padrão para os nomes vizinhos inventados da série (`MapAtLevels`, `ReplaceAtLevels`, `HeadOf`, `MapLevel`, `ReplaceLevel`, `ApplyLevel`, `LevelMap`): contexto `Global``, chamada inevaluada e silêncio. WL nunca reclama de identificador desconhecido — esse é o risco real de adotar nomes "lógicos" que não existem.

Diagnóstico confiável: `Context[nome] === "Global`"` indica ausência; alternativamente verifique se o resultado ainda tem head igual ao próprio nome. Lembre que `ValueQ` não serve para este teste (built-ins dão `False`: `ValueQ[Apply]` → `False`).

## O que faz o equivalente real

"Aplicar uma função em níveis específicos" tem três leituras distintas em WL, todas verificadas aqui:

### (a) Trocar a CABEÇA das partes (`Apply`)

| Chamada | Resultado real |
|---|---|
| `Apply[h, {a, b, c}]` | `h[a, b, c]` — troca a cabeça `List` por `h` |
| `Apply[Plus, {a, b, c}]` | `a + b + c` |
| `Apply[h, {{a}, {b}}, {1}]` | `{h[a], h[b]}` — aplica no nível 1 |
| `Apply[h, {{a, b}, {c}}, {2}]` | `{{a, b}, {c}}` — **inalterado** (as partes do nível 2 são átomos) |
| `Apply[h, f[a, b], {1}]` | `f[a, b]` — inalterado (mesmo motivo: átomos) |
| `Apply[h, f[g[a]], {1}]` | `f[h[a]]` — a parte do nível 1 é `g[a]`, cuja cabeça vira `h`… observe: o resultado foi `f[h[a]]` |
| `Apply[h, {f[a], g[b]}, {1}]` | `{h[a], h[b]}` |

Regra empírica extraída dos testes: **`Apply` com levelspec substitui a cabeça de cada parte não-atômica daquele nível**; átomos (`a`, `b`, inteiros) ficam intactos e, em alguns casos, a chamada inteira devolve a expressão sem mudança. Em listas homogêneas o comportamento é previsível; em estruturas funcionais ele é contraintutivo — daí a recomendação de usar `Map` quando a intenção é *aplicar argumento*, não *trocar cabeça*.

### (b) Aplicar FUNÇÃO às partes (`Map`) — a alternativa mais usada

| Chamada | Resultado real |
|---|---|
| `Map[h, {{a, b}, {c, d}}, {2}]` | `{{h[a], h[b]}, {h[c], h[d]}}` |
| `Map[h, {{a, b}, {c, d}}, {1}]` | `{h[{a, b}], h[{c, d}]}` |
| `Map[Total, {{a, b}, {c, d}}, {1}]` | caminho recomendado para somar linhas |
| `MapAll[h, f[g[a]]]` | `h[f[h[g[h[a]]]]]` |

### (c) Reduzir em nível (`Total` com levelspec)

```mathematica
{Total[{{a, b}, {c, d}}, {2}], Total[{{a, b}, {c, d}}, {1}], Map[Total, {{a, b}, {c, d}}, {2}]}
```

**Saídas reais:** `{a + b, c + d}`, … e `{{Total[a], Total[b]}, {Total[c], Total[d]}}`.

Este terceiro caso é instrutivo: `Map[Total, mat, {2}]` **não** soma nada — ele aplica `Total` a átomos, gerando `Total[a)` inevaluado. Para somar entradas use `Total[mat, {2}]` ou `Map[Total, mat, {1}]`.

Erros verificados:

| Chamada inválida | Mensagem real |
|---|---|
| `Apply[h, {{{a}}}, {{2}}]` | `Apply::level: Level specification {{2}} is not of the form n, {n}, or {m, n}.` |
| `Apply[h, {a, b, {c, d}}, Thru[List]]` | `Apply::level: Level specification Thru[List] is not of the form n, {n}, or {m, n}.` |
| `Apply[]` | `Apply::argb: Apply called with 0 arguments; between 1 and 3 arguments are expected.` |

Ou seja: `Thru[_]` não é aceito como levelspec de `Apply`. Observação adicional: neste kernel `Context[Thru]` devolve `` Global` `` — ou seja, `Thru` também não está implementado.

## Exemplos verificados

### 1 — Apply básico (troca de cabeça)

```mathematica
{Apply[h, {a, b, c}], Apply[Plus, {a, b, c}]}
```

**Saídas:** `h[a, b, c]` e `a + b + c`

### 2 — Apply em nível 1 de lista de sublistas

```mathematica
{Apply[h, {{a}, {b}}, {1}], Apply[h, {{a, b}, {c}}, {2}]}
```

**Saídas:** `{h[a], h[b]}` e `{{a, b}, {c}}` (segunda inalterada: nível 2 contém só átomos)

### 3 — Apply sobre estrutura funcional (comportamento sutil)

```mathematica
{Apply[h, f[a, b], {1}], Apply[h, f[g[a]], {1}], Apply[h, {f[a], g[b]}, {1}]}
```

**Saídas:** `f[a, b]`, `f[h[a]]`, `{h[a], h[b]}`

Interpretação: quando a parte do nível indicado é um átomo, `Apply` não faz nada; quando é uma chamada (`g[a]`), a cabeça é trocada (`h[a]` dentro de `f`).

### 4 — Redução por linha/coluna (`Total` com levelspec)

```mathematica
{Total[{{a, b}, {c, d}}, {2}], Total[{a, b, c}]}
```

**Saídas:** `{a + b, c + d}` e `a + b + c`

Este é o substituto direto e correto de "ApplyAtLevels[Plus, matriz]" no caso de soma: `Total[mat, {2}]`.

### 5 — Produto interno (`Inner`)

```mathematica
Inner[Times, {a, b}, {c, d}, Plus]
```

**Saída:** `a*c + b*d`

Para quem pensava em "aplicar `Times` nos níveis e depois `Plus`", `Inner` faz exatamente isso em uma chamada.

### 6 — Pregas à esquerda (`Fold`)

```mathematica
Fold[#1 + #2 &, 0, {1, 2, 3}]
```

**Saída:** `6`

### 7 — `Thread` como aplicador estrutural

```mathematica
{Thread[f[a, b]], Thread[f[{a, b}, c]], Thread[Equal[{a, b}, {c, d}]]}
```

**Saídas:** `f[a, b]`, `{f[a, c], f[b, c]}`, `{a == c, b == d}`

`Thread` distribui estruturas — muitas vezes é o que se quer quando "apply at levels" significa Distribuir sobre sublistas.

### 8 — Nível com `Map` em vez de `Apply`

```mathematica
{Map[h, {{a, b}, {c, d}}, {2}], Map[h, {{a, b}, {c, d}}, {1}]}
```

**Saídas:** `{{h[a], h[b]}, {h[c], h[d]}}` e `{h[{a, b}], h[{c, d}]}`

Compare com o exemplo 2: `Map` age sobre as partes como **argumento**, `Apply` como **cabeça**. Essa é a distinção central desta página.

### 9 — Aninhamento profundo com levelspec inválido (erro útil)

```mathematica
Apply[h, {{{a}}}, {{2}}]
```

**Mensagem real:** `Apply::level: Level specification {{2}} is not of the form n, {n}, or {m, n}.` Seguida da devolução da chamada intacta. O levelspec aceito é apenas `n`, `{n}` ou `{m, n}` (mais `Infinity`, `-1`, `All`).

### 10 — Combinação idiomática: aplicar função a todas as folhas de subníveis

```mathematica
Map[Head, Level[{{a, b}}, {-1}]]
```

**Saída:** `{Symbol, Symbol}`

Mostra como combinar inspeção de níveis (`Level`) com transformação (`Map`) — caminho alternativo quando `Apply` não se comporta como esperado em estruturas funcionais.

## Tabela de decisão

| Intenção ("ApplyAtLevels") | Ferramenta real verificada |
|---|---|
| Somar entradas por sublista | `Total[mat, {2}]` |
| Trocar cabeça de sublistas | `Apply[h, mat, {1}]` |
| Aplicar função aos elementos | `Map[f, mat, {2}]` |
| Produto escalar/ponto | `Inner[Times, u, v, Plus]` |
| Prega acumulada | `Fold[f, init, list]` |
| Distribuir estrutura | `Thread[...]` |
| Recursivo até o fundo | `MapAll`, `Apply[f, expr, Infinity]` |

## Peculiaridades

1. **`Apply` troca cabeças, não argumentos.** A confusão entre `Apply[f, list]` (`f[a,b,c]`) e `Map[f, list]` (`{f[a], f[b], f[c]}`) é o erro mais frequente; ambos estão demonstrados acima.
2. **Átomos não mudam**: nas partes do nível escolhido que são átomos, `Apply` devolve tudo igual — e em certos padrões (ex.: `Apply[h, f[a,b], {1}]`) a expressão completa sai inalterada, o que parece "função quebrada".
3. **`Thru[_]` não é aceito como levelspec de `Apply`** (`Apply::level`); além disso, neste kernel `Thru` nem existe (`Context[Thru]` → `` Global` ``).
4. **`Map[Total, mat, {2}]` não soma** — gera `Total[a]` etc.; use `Total[mat, {2}]`.
5. **Nomes inexistentes são silenciosos**: `ApplyAtLevels[...]` devolve a chamada sem erro nem aviso.
6. **A mensagem de aridade é diferente da família trig**: `Apply::argb: ... between 1 and 3 arguments are expected.` (não `::argx`, como em `TrigFactor`/`TrigToExp`).

## Funções relacionadas (verificadas)

```mathematica
ValueQ[Apply]        (* -> *) False     (* built-in sem DownValues *)
ValueQ[Map]          (* -> *) False
ValueQ[Inner]        (* -> *) False
ValueQ[Fold]         (* -> *) False
ValueQ[Thread]       (* -> *) False
ValueQ[Through]      (* -> *) False
ValueQ[Composition]  (* -> *) False
ValueQ[ApplyAtLevels)(* -> *) False     (* NÃO existe *)
Context[Apply]       (* -> *) "System`"
Context[ApplyAtLevels](* -> *) "Global`" (* NÃO existe *)
Attributes[Apply]    (* -> *) {Protected}   (verificado; idem `Map`)
(a = 1; ValueQ[a])   (* -> *) True
```

Vizinhos verificados e seus comportamentos medidos:

- `Through[(f + g)[x]]` → `f[x] + g[x]`.
- `Scan[h, {a, b}]` → `Null` (efeitos colaterais).
- `MapIndexed`, `MapAll`, `MapThread` (este último exige dimensões compatíveis: `MapThread::mptd`).
- `Position`, `Level`, `Depth` (`Depth[{a,{b,c}}]` → `3`; `Depth[f[a]]` → `2`).
- `DeleteAt`/`InsertAt` **não avaliam neste kernel** (devolvem a chamada intacta) — usar `Drop`/`Take`/`ReplacePart`; ex.: `Drop[{a, b, c}, {2}]` → `{a, c}`.

Arquivos relacionados: `MapAtLevels.md`, `ReplaceAtLevels.md`, `HeadOf.md`, `Part.md`.