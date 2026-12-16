# Map — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64 (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts reais: `wls_work/map_a.wls`, `map_b.wls`, `t2.wls`…`t30.wls`, todos executados com `-file`. Saídas copiadas literalmente da execução (nenhum valor inferido da documentação web).

Nota de captura: `ToString[{"a","b"}]` imprime `{a, b}` (aspas somem); `InputForm` preserva. Onde aparecer `<|x -> …|>`, a chave é a string `"x"`.

---

## O que faz

`Map[f, expr]` aplica `f` **a cada parte não-atômica de nível 1** de `expr` e devolve expressão de **mesma cabeça e mesma forma**. É o "mapear argumento" do WL — não troca cabeças (isso é `Apply`).

```mathematica
Map[h, {a, b, c}]              (* -> {h[a], h[b], h[c]} *)
Map[f, {{a, b}, {c, d}}]       (* -> {f[{a, b}], f[{c, d}]}   <- padrao = nivel 1 *)
Map[h, {{a, b}, {c, d}}, {2}]  (* -> {{h[a], h[b]}, {h[c], h[d]}} *)
```

O nível padrão é **1**, confirmado: mapear `{{a,b},{c,d}}` sem levelspec envolve cada *linha*, não os símbolos soltos.

Consequências:

- Átomos intocados: `Map[h, 5]` → `5`; `Map[h, {}]` → `{}`.
- Forma preservada: `Head[Map[h, <|x -> 1|>]]` → `Association`; `Map[h, Node[1, Node[2]]]` → `Node[h[1], h[Node[2]]]`.
- `Map` nunca combina resultados (reduzir = `Total`, `Inner`, `Fold`).
- `Attributes[Map]` → `{Protected}` (nem `Listable`, nem `HoldFirst`, nem `ReadProtected`); idem `MapAll`, `MapAt`.

---

## Sintaxe e formas

### Formas completas

```
Map[f]                          (* -> Map[f] : inerte, SEM mensagem *)
Map[f, expr]
Map[f, expr, levelspec]
Map[f, expr, levelspec, opts]
```

Verificado: `Map[f]` → `Map[f]`; aridade insuficiente **não** avisa. O 4º argumento só aceita regras (`Heads -> …`).

### Shorthand `/@`

| Forma | Resultado real |
|---|---|
| `h /@ {a, b, c}` | `{h[a], h[b], h[c]}` |
| `(#+1 &) /@ {1,2,3}` | `{2, 3, 4}` — parênteses obrigatórios |
| `/# + 1 & /@ lst` | **recusado**: `ToExpression::sntx: Invalid syntax` (função posfixa colada ao operador não parseia) |
| `MatchQ[Map[h, mat, 1], (h /@ mat)]` | `True` |
| `h @@@ {{a,b},{c,d}}` | `{h[a, b], h[c, d]}` — isto é `Apply[h, mat, {1}]`, **não** Map |
| `h //@ f[g[a,b]]` | `h[f[h[g[h[a], h[b]]]]]` — ≡ `MapAll` |
| `h //* expr`, `h //@* expr` | operadores inexistentes (syntax error) |

Ou seja: `//@` existe e equivale a `MapAll`; `//*` e `//@*` não existem. `/@` não aceita levelspec nem options.

### levelspec completo (medido em `t = {a, {b, {c}}}`, profundidade 3)

| levelspec | Saída real | Leitura |
|---|---|---|
| omitido / `1` / `{1}` | `{f[a], f[{b, {c}}]}` | exatamente o nível 1 |
| `2` | `{f[a], f[{f[b], f[{c}]}]}` | **não** é `{2}` (armadilha #1) |
| `{2}` | `{a, {f[b], f[{c}]}}` | só o nível 2 |
| `{3}` | `{a, {b, {f[c]}}}` | só o nível 3 |
| `{4}` | `{a, {b, {c}}}` | nível inexistente → inalterado, **sem aviso** |
| `Infinity` | `{f[a], f[{f[b], f[{f[c]}]}]}` | níveis abaixo do 0 |
| `{1, Infinity}` | idem `Infinity` | `===` → `True` |
| `All` / `{0, Infinity}` | `f[{f[a], f[{f[b], f[{f[c]}]}]}]` | inclui o nível 0; `===` → `True` |
| `{2, Infinity}` | `{a, {f[b], f[{f[c]}]}}` | do nível 2 às folhas |
| `{1, -1}` | `{f[a], f[{f[b], f[{f[c]}]}]}` | ≡ `Infinity` aqui |
| `{0, 0}` sobre `mat` | `h[{{a, b}, {c, d}}]` | só a expressão inteira |
| `{2, 1}` (m>n) | `{{a, b}, {c, d}}` | intervalo vazio, sem aviso |
| `{-1}`, `{-2}`, `{-3}`, `{-4}` | `{f[a], {f[b], {f[c]}}}`, `{a, {b, f[{c}]}}`, `{a, f[{b, {c}}]}`, `f[{a, {b, {c}}}]` | contam das folhas, um nó por ramo; `-4` alcança o nível 0 |
| `-1`, `-2`, `-3`, `-4` | `{f[a], f[{f[b], f[{f[c]}]}]}`, `{a, f[{b, f[{c}]}]}`, `{a, f[{b, {c}}]}`, `{a, {b, {c}}}` | inteiros simples: **todos ≠ os correspondentes `{n}`** |
| `2.5`, `{1,2,3}`, `"x"` | inalterado + `Map::level` | ver Opções |

---

## Família completa — mesma expressão, saídas reais

Expressão comum: `ex = {{a, b}, {c, d}}`. Tudo executado no mesmo kernel.

| Chamada | Saída literal |
|---|---|
| `Map[f, ex]` | `{f[{a, b}], f[{c, d}]}` |
| `f /@ ex` | `{f[{a, b}], f[{c, d}]}` |
| `Map[f, ex, {2}]` | `{{f[a], f[b]}, {f[c], f[d]}}` |
| `MapAt[f, ex, 1]` | `{f[{a, b}], {c, d}}` |
| `MapAt[f, ex, {2, 2}]` | `{{a, b}, {c, f[d]}}` |
| `MapIndexed[f, ex]` | `{f[{a, b}, {1}], f[{c, d}, {2}]}` |
| `MapIndexed[f, ex, {2}]` | `{{f[a, {1, 1}], f[b, {1, 2}]}, {f[c, {2, 1}], f[d, {2, 2}]}}` |
| `MapAll[f, ex]` | `f[{f[{f[a], f[b]}], f[{f[c], f[d]}]}]` |
| `Map[h, {{a}, {b}}, Heads -> True]` | `h[List][h[{a}], h[{b}]]` |
| `MapThread[f, {ex, {{1, 2}, {3, 4}}}]` | `{f[{a, b}, {1, 2}], f[{c, d}, {3, 4}]}` |
| `Thread[f[ex]]` | `{f[{a, b}], f[{c, d}]}` |
| `Apply[f, ex]` | `f[{a, b}, {c, d}]` |
| `h @@@ ex` | `{h[a, b], h[c, d]}` |
| `Outer[List, {a, b}, {c, d}]` | `{{{a, c}, {a, d}}, {{b, c}, {b, d}}}` |
| `Inner[f, {a, b}, {c, d}]` | `f[a, c] + f[b, d]` |
| `Inner[Plus, {a, b}, {c, d}]` | `a + b + c + d` |
| `Fold[Plus, 0, {1, 2, 3}]` | `6` |

Leituras: **Map** desce uma dimensão aplicando ao *conteúdo*; **MapAll** reescreve todos os níveis (inclusive o 0); **MapAt** toca só posições dadas; **MapIndexed** entrega `(parte, posição)`; **MapThread** alinha várias listas. **Apply** troca cabeças; **Outer** faz produto cartesiano; **Inner** = Outer + redução pela segunda função; **Thread** distribui uma lista dentro de uma chamada única (primo de MapThread). Em `MapIndexed` o índice vem **como lista** (`{1}`, `{1,1}`): para aritmética use `#2[[1]]`.

---

## Opções

```mathematica
Options[Map]        (* -> {Heads -> False} *)
Options[MapIndexed] (* -> {Heads -> False} *)
Options[MapAll]     (* -> {Heads -> False} *)
Options[MapAt]      (* -> {} *)
Options[MapThread]  (* -> {} *)
```

`Map` tem **uma única opção, `Heads`** (padrão `False`). Não há option para profundidade: isso é o 3º argumento posicional.

### Heads

```mathematica
Map[h, f[g[a, b]], Heads -> True]   (* -> h[f][h[g[a, b]]] *)
Map[h, f[g[a, b]], Heads -> False]  (* -> f[f[g[a, b]]]  (padrao) *)
Map[h, {{a}, {b}}, Heads -> True]   (* -> h[List][h[{a}], h[{b}]] *)
Map[h, <|"a" -> 1|>, Heads -> True] (* -> h[Association][{a -> h[1]}] *)
```

Com `Heads -> True` as cabeças também são mapeadas, gerando estrutura dupla (a cabeça antiga aparece aplicada a `h` e as partes também). Serve para inspeção/reescrita estrutural; é raro querer.

Erros e valores inválidos (mensagens reais):

| Chamada | Mensagem |
|---|---|
| `Map[f, ex, Heads -> 5]` | `Map::opttf: Value of option Heads -> 5 should be True or False.` |
| `Map[f, ex, Infinity, extra]` | `Map::nonopt: Options expected (instead of extra) beyond position 3 in …` |
| `MapAt[h, mat, {1, 1}, Heads -> True]` | `MapAt::argrx: MapAt called with 4 arguments; 3 arguments are expected.` |
| `Map[f, ex, 2.5]` | `Map::level: Level specification 2.5 is not of the form n, {n}, or {m, n}.` |
| `Map[f, ex, {1, 2, 3}]`, `Map[f, ex, "x"]`, `MapIndexed[h, mat, BadLevel]` | `<Map|MapIndexed>::level: Level specification <X> is not of the form n, {n}, or {m, n}.` (`"x"` também dispara `General::stop`) |
| `MapAt[h, ex, 5]` | `MapAt::partw: Part {5} of {{a, b}, {c, d}} does not exist.` |
| `MapAt[h, ex, {3, 1}]` | `MapAt::partw: Part {3, 1} of {{a, b}, {c, d}} does not exist.` |

Todos devolvem a chamada inalterada (`$Failed` sob `Check`). Já specs válidas porém vazias (`{4}`, `{2,1}`, `-4`) **não avisam nada**.

Nota de versão: `ValueMap` **não existe** em 12.3 — `NameQ["System`ValueMap"]` → `False`, `Names["*ValueMap*"]` → `{KeyValueMap}`, `Context[ValueMap]` → `Global``. Chamar `ValueMap[f, ass]` deixa a expressão inevaluada.

---

## Slots e funções puras

Aceitas (executadas):

| Forma | Saída | Observação |
|---|---|---|
| `Map[# + 1 &, {1, 2, 3}]` | `{2, 3, 4}` | `#`/`#1` |
| `(# + 1 &) /@ {1, 2, 3}` | `{2, 3, 4}` | shorthand com parênteses |
| `Map[Function[x, x^2], {1, 2, 3}]` | `{1, 4, 9}` | Function explícita |
| `Map[Function[{x}, x^2], {1, 2, 3}]` | `{1, 4, 9}` | lista de args = idem |
| `Map[First[#] &, {{a, b}, {c, d}}]` | `{a, c}` | slot dentro de `[[ ]]` |
| `Map[Last[#] &, {{1, 2}, {3}}]` | `{2, 3}` | |
| `Map[Function[x, If[x > 1, "big", "small"]], {0, 5}]` | `{small, big}` | corpo multiclausulado |
| `MapIndexed[(#1 -> #2) &, {a, {b, {c}}}]` | `{a -> {1}, {b, {c}} -> {2}}` | dois slots |
| `Map[f[#] &, {a, b}]` | `{f[a], f[b]}` | |
| `Map[f[##] &, {1, 2, 3}]` | `{f[1], f[2], f[3]}` | `##` entra como um arg |
| `Map[#0 &, {1, 2, 3}]` | `{#0 &, #0 &, #0 & }` | `#0` **não** é o elemento |

Recusadas ou erradas (real):

| Forma | Resultado |
|---|---|
| `/# + 1 & /@ lst` | `ToExpression::sntx: Invalid syntax` (parser) |
| `Map[#1 + #2 &, {1, 2}]` | `Function::slotn: Slot number 2 in #1 + #2 & cannot be filled from (#1 + #2 &)[1].` → `$Failed` |
| `Map[##2 &, {1, 2, 3}]` | `{}` — **lista vazia**, sem mensagem |
| `Map[h[[1]] &, {{f[a]}, {g[b]}}]` | `Part::partd: Part specification h[[1]] is longer than depth of object.` → `{h[[1]], h[[1]]}` |
| `Map[First, {1, 2, 3}]` | `First::normal: Nonatomic expression expected at position 1 in First[1].` (×3, com `General::stop`) → `{First[1], First[2], First[3]}` |

O caso `Map[First, …]` é o clássico: passar o **símbolo** em vez de função pura faz o kernel chamá-lo em átomos. Corrija com `First[#] &`.

Funções nomeadas funcionam e são invocadas uma vez por parte: `cnt = 0; g[x_] := (cnt++; h[x]); Map[g, {1, 2}]` → `{h[1], h[2]}` com `cnt == 2`. Currying produz funções aninhadas: `Map[Function[x, Function[y, x + y]], {1, 2}]` → `{Function[y$, 1 + y$], Function[y$, 2 + y$]}`.

---

## Map sobre estruturas aninhadas

### Associations (chaves intocadas)

```mathematica
A1 = <|abc -> {1, 2}, de -> {3, 4}|>;
A2 = <|"abc" -> 1, "de" -> 2|>;
Map[f, A1]                                  (* -> <|abc -> f[{1, 2}], de -> f[{3, 4}]|> *)
KeyMap[StringTake[#1, 2] &, A2]             (* -> <|ab -> 1, de -> 2|> *)
KeyValueMap[h, A2]                         (* -> {h[abc, 1], h[de, 2]} *)
Map[h, Association[{1, 2} -> "x"]]          (* -> <|{1, 2} -> h[x]|> : chave composta intacta *)
Map[h, <|a -> <|b -> 1|>|>]               (* -> <|a -> h[<|b -> 1|>|> *)
Head[Map[h, A2]]                           (* -> Association *)
```

Chaves **nunca** são mapeadas: use `KeyMap` (só chaves) ou `KeyValueMap` (par completo). Em Association aninhada só os valores externos são tocados; o nível interno exige levelspec (`All`/`{2}`).

Registros (`Rule`) são partes comuns, não pares chave-valor: `Map[h, {a -> 1, b -> 2}]` → `{h[a -> 1], h[b -> 2]}`. Para operar em `lhs`/`rhs`, use `KeyValueMap` ou `Map[Map[h], rules]`.

### Listas de listas, árvores, expressões seguras

```mathematica
Map[h, Node[1, Node[2], Node[3])]      (* -> Node[h[1], h[Node[2]], h[Node[3]]] *)
Map[h, Hold[a, Hold[b]]]               (* -> Hold[h[a], h[Hold[b]]] : Hold nao bloqueia Map *)
Map[f, {"s", Symbol["t"], 3}]          (* -> {f[s], f[t], f[3]} : strings e simbolos sao partes de nivel 1 *)
Map[h, a + b*c]                        (* -> h[a] + h[b c] : continua sendo soma *)
Map[f, SparseArray[{1,1} -> 5, {2,2}]] (* -> lista de linhas esparsas, ver armadilha 13 *)
```

- **Atom preservation**: só subexpressões não-atômicas *naquele nível* recebem `f`. Em `t = {a,{b,{c}}}` o `a` é átomo mas é parte de nível 1, então recebe `f`; o que fica intacto é o que está além da profundidade pedida (`Map[h, t, {4}]` → `t`).
- Map atua sobre o conteúdo de qualquer head (`Node`, `Hold`, …), mas em `Plus` o resultado segue somando — o exemplo que mais surpreende quem espera uma lista.

---

## Exemplos verificados (todos executados no kernel 12.3)

**1.** `Map[h, {a, b, c}]` → `{h[a], h[b], h[c]}`

**2.** `h /@ {a, b, c}` → `{h[a], h[b], h[c]}` (shorthand idêntico)

**3.** `Map[f, {{a, b}, {c, d}}]` → `{f[{a, b}], f[{c, d}]}` (nível padrão = 1)

**4.** `Map[Total, {{a, b}, {c, d}}, {1}]` → `{a + b, c + d}` — idêntico a `Total[{{a, b}, {c, d}}, {2}]`

**5.** `Map[h, {{1, 2}, {3, 4}}, {2}]` → `{{h[1], h[2]}, {h[3], h[4]}}`

**6.** `Map[h, a + b * c]` → `h[a] + h[b c]` (continua sendo soma; expressão que mais surpreende)

**7.** `MapIndexed[h, {{a, b}, {c, d}}]` → `{h[{a, b}, {1}], h[{c, d}, {2}]}`

**8.** `MapAt[h, {{a, b}, {c, d}}, {2, 1}]` → `{{a, b}, {h[c], d}}`

**9.** Com `mat = {{a, b}, {c, d}}`: `MapAll[h, mat]` e `Map[h, mat, All]` → `h[{h[{h[a], h[b]}], h[{h[c], h[d]}]}]`, enquanto `Map[h, mat, Infinity]` → `{h[{h[a], h[b]}], h[{h[c], h[d]}]}`. Logo `MapAll[h, e] === Map[h, e, All]` ≠ `Map[h, e, Infinity]`.

**10.** `MapThread[List, {{"a", "b"}, {1, 2}}]` → `{{a, 1}, {b, 2}}`

**11.** `Map[h, <|"x" -> 1, "y" -> 2|>]` → `<|x -> h[1], y -> h[2]|>` (chaves intactas)

**12.** `KeyMap[StringTake[#1, 2] &, <|"abc" -> 1, "de" -> 2|>]` → `<|ab -> 1, de -> 2|>`; `KeyValueMap[h, …]` → `{h[abc, 1], h[de, 2]}`

**13.** `Map[h, Node[1, Node[2], Node[3]]]` → `Node[h[1], h[Node[2]], h[Node[3]]]`

**14.** `{Map[h, 5], Map[h, {}]}` → `5` e `{}`

**15.** `Map[#^2 &, {1, 2, 3}]` → `{1, 4, 9}`

**16.** Armadilha `Listable`: `{Attributes[Sqrt], Sqrt[{1, 2}], Sqrt /@ {{1, 2}, {3, 4}}}` → `{Listable, NumericFunction, Protected}`, `{1, Sqrt[2]}`, `{{1, Sqrt[2]}, {Sqrt[3], 2}}`; e em profundidade `Map[Sqrt, {{1,2},{3,4}}, All]` → `{{1, 2^(1/8)}, {3^(1/8), 2^(1/4)}}` (`FullForm`: `Power[2, Rational[1, 8]]`).

**17.** Símbolo vs função pura: `Map[First, {1, 2, 3}]` → `{First[1], First[2], First[3]}` + `First::normal` ×3 e `General::stop`.

**18.** `Map[h, f[g[a, b]], Heads -> True]` → `h[f][h[g[a, b]]]`

**19.** `MapIndexed[h, {{a, b}, {c, d}}, {-1}]` → `{{h[a, {1, 1}], h[b, {1, 2}]}, {h[c, {2, 1}], h[d, {2, 2}]}}` (equivale a `{2}` aqui)

**20.** SparseArray: `r = Map[f, SparseArray[{1, 1} -> 5, {2, 2}]]` dá `{Head[r], Normal[r]}` → `List`, `{f[{5, 0}], f[{0, 0}]}`; mapeando após `Normal` obtém-se o mesmo `{f[{5, 0}], f[{0, 0}]}`.

## Map vs Apply vs MapThread: tabela decisória

| Intenção | Ferramenta | Exemplo verificado | Saída |
|---|---|---|---|
| Transformar o **conteúdo** dos elementos | `Map` | `Map[h, {a, b, c}]` | `{h[a], h[b], h[c]}` |
| Trocar a **cabeça** / combinar elementos | `Apply` | `Apply[h, {a, b, c}]` | `h[a, b, c]` |
| Aplicar por linha em matriz | `Map[..., {1}]` | `Map[h, mat, {1}]` | `{h[{a, b}], h[{c, d}]}` |
| Somar produtos internos | `Inner` | `Inner[Plus, {a, b}, {c, d}]` | `a + b + c + d` |
| Produto cartesiano | `Outer` | `Outer[List, {a, b}, {c, d}]` | `{{{a,c},{a,d}},{{b,c},{b,d}}}` |
| Alinhar N listas por posição | `MapThread` | `MapThread[List, {{"a","b"},{1,2}}]` | `{{a,1},{b,2}}` |
| Distribuir UMA lista numa chamada | `Thread` | `Thread[f[{a, b}]]` | `{f[a], f[b]}` |
| Tocar só algumas posições | `MapAt` | `MapAt[h, mat, {2, 1}]` | `{{a, b}, {h[c], d}}` |
| Precisar da posição | `MapIndexed` | `MapIndexed[h, mat]` | `{h[{a,b},{1}], …}` |
| Reescrever toda a árvore, inclusive cabeças | `MapAll` | `MapAll[h, f[g[a]]]` | `h[f[h[g[h[a]]]]]` |
| Reduzir a escalar | `Fold`/`Total` | `Fold[Plus, 0, {1, 2, 3}]` | `6` |
| Reescrever por padrões | `ReplaceAll` | ver `ReplaceAll.md` | — |

Regra rápida: mesma forma ⇒ `Map`; outra cabeça/aridade ⇒ `Apply`; cruzar estruturas ⇒ `MapThread`/`Outer`/`Inner`.

Erros típicos de `MapThread` (mensagens reais): comprimentos diferentes → `MapThread::mptc: Incompatible dimensions of objects at positions {2, 1} and {2, 2} …; dimensions are 2 and 1.`; átomos sem envoltório → `MapThread::mptd: Object a at position {2, 1} … has only 0 of required 1 dimensions.`; levelspec não-inteiro → `MapThread::intnm: Non-negative machine-sized integer expected at position 3 …`.

---

## Peculiaridades e armadilhas

1. **`n` ≠ `{n}`.** Em `t = {a,{b,{c}}}`: `Map[f, t, 2]` → `{f[a], f[{f[b], f[{c}]}]}` mas `Map[f, t, {2}]` → `{a, {f[b], f[{c}]}}`; e `Map[f, t, -1]` → `{f[a], f[{f[b], f[{f[c]}]}]}` mas `Map[f, t, {-1}]` → `{f[a], {f[b], {f[c]}}}`. Integer simples percorre faixas de níveis; `{n}` é cirúrgico. **Use sempre chaves** (ou `All`/`Infinity`).
2. **Specs vazias são silenciosas.** `Map[f, t, {4}]`, `Map[f, mat, {2, 1}]`, `Map[f, t, -4]` devolvem a entrada sem mensagem — fácil confundir com sucesso.
3. **`MapAll` ≠ `Map[..., Infinity]`**: só falta o nível 0, mas a forma muda (`h[{…}]` vs `{h[…]}`).
4. **Funções `Listable`** (`Sqrt`, `Power`, …) fazem o serviço sozinhas e mascaram erros de levelspec; cheque `Attributes[f]`.
5. **Símbolo em vez de função pura** (`Map[First, {1,2,3}]`) gera erros em cascata e resultado inevaluado.
6. **`Map[##2 &, lst]` → `{}`** sem mensagem: slots mal numerados podem colapsar a lista.
7. **Nível 0**: `Map[h, 5]` → `5`. Para transformar a expressão inteira use `Map[h, e, {0}]` → `h[e]`.
8. **Chaves de Association não são mapeadas**; use `KeyMap`/`KeyValueMap`. E `ValueMap` não existe em 12.3.
9. **`Hold` não protege contra Map**: `Map[h, Hold[a, Hold[b]]]` → `Hold[h[a], h[Hold[b]]]`.
10. **Efeitos colaterais disparam N vezes** (verificado: contador `== 2` para 2 partes).
11. **`MapAt` não tem options nem levelspec**: só índices/posições; 4 argumentos → `MapAt::argrx`. Mapear cabeças exige `Map[…, Heads -> True]` ou `MapAll`.
12. **Shorthands distintos**: `/@` (Map), `@@@` (Apply nível 1), `//@` (MapAll); `//*` e `//@*` não existem.
13. **SparseArray perde esparsidade**: o resultado é `List` de linhas (`Head` → `List`). Aplique `Normal` antes.
14. **Captura de texto**: `ToString` derruba aspas de strings neste pipeline; use `InputForm` se precisar de fidelidade (`InputForm[{"a","b"}]` → `{"a", "b"}`).

---

## Funções relacionadas

| Função | Papel | Existe em 12.3 |
|---|---|---|
| `Apply` (`@@`, `@@@`) | troca cabeças | sim |
| `MapAll` (`//@`) | mapeia a árvore inteira | sim |
| `MapAt` | posições escolhidas | sim |
| `MapIndexed` | passa a posição | sim |
| `MapThread` | alinha várias listas | sim |
| `Thread` | distribui dentro de uma chamada | sim |
| `KeyMap`, `KeyValueMap` | chaves / pares de Association | sim |
| `ValueMap` | valores de Association | **não** (`NameQ` → `False`) |
| `Nest`/`NestList`/`NestWhile`, `Fold`/`FoldLeft` | iteração na expressão inteira; reduções | sim (`Nest.md`, `FoldLeft.md`) |
| `Inner`, `Outer` | combinadores binários | sim |
| `Total[expr, levelspec]`, `ReplaceAll`, `Replace`, `DeleteCases`, `Position`, `Level` | soma por nível; reescrita/acesso | sim |
