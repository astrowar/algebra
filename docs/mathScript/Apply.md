# Apply (`@@`) — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021), cwd `C:/Users/astro`. Scripts reais: `wls_work/ap1.wls` … `ap24.wls`, rodados com `-file`. Formato: expressão → saída literal; tudo medido, inclusive os casos surpreendentes.

---

## O que faz

`Apply[f, expr]` substitui a **cabeça** de `expr` por `f`, preservando os argumentos — *head replacement*. A forma infix-precedida é `f @@ expr`.

```mathematica
h @@ {a, b, c}          (* -> h[a, b, c]   : a cabeça List vira h *)
Apply[h, {a, b, c}]     (* -> h[a, b, c]   : idêntico ao operador *)
Plus @@ {1, 2, 3}       (* -> 6            : cabeça Plus sobre args 1, 2, 3 *)
Apply[List, f[a, b, c]] (* -> {a, b, c}    : direção inversa ("unapply") *)
```

### Map vs Apply lado a lado

| Chamada | Saída medida | O que aconteceu |
|---|---|---|
| `Map[h, {a, b, c}]` | `{h[a], h[b], h[c]}` | desce nos **elementos** e chama `h` em cada um |
| `Apply[h, {a, b, c}]` | `h[a, b, c]` | troca a única cabeça da expressão |
| `Map[Plus, {1, 2, 3}]` | `{1, 2, 3}` | `Plus[x]` colapsa em `x` → parece "não fazer nada" |
| `Plus @@ {1, 2, 3}` | `6` | redução real |
| `Map[f, {a+b, c*d}]` / `Apply[f, ...]` | `{f[a + b], f[c d]}` / `f[{a+b, c d}]` | elementos separados vs args únicos |
| `Apply[f, {a + b, c*d}, {1}]` | `{f[a, b], f[c, d]}` | cabeça de cada parte; `Map[Apply[f], ..., {1}]` dá o mesmo |

Regra mental: **`Map` percorre os argumentos de dentro para fora; `Apply` troca o rótulo do nó.** `Map[f, list]` sempre devolve algo com cabeça `List`; `Apply[f, list]` nunca devolve `List`.

Composições usuais: `Plus @@ (Times @@@ {{2, 3}, {4, 5}})` → `26` (`2*3 + 4*5`) e `(f @@ # &) /@ {{1, 2}, {3}}` → `{f[1, 2], f[3]}`.

---

## Sintaxe e formas

```
f @@ expr                            (* Apply imediato *)
f @@@ expr                           (* = Map[Apply[f], expr] : "apply mapado" *)
Apply[f, expr]  /  Apply[f, expr, levelspec]  /  Apply[f, expr, levelspec, opts]
                                     (* opções SEMPRE depois do levelspec *)
```

Metadados medidos: `Options[Apply]` → `{Heads -> False}`; `Attributes[Apply]` → `{Protected}` (**não** segura argumentos); `Context[Apply]` → `"System`"`; `ValueQ[Apply]` → `False` (built-in sem own-values).

### Levelspec medido

| Chamada | Saída | Leitura |
|---|---|---|
| `Apply[h, {{1,2},{3,4}}, {1}]` | `{h[1, 2], h[3, 4]}` | cabeça de cada linha trocada |
| `Apply[h, {{1,2},{3,4}}, {2}]` | `{{1, 2}, {3, 4}}` | nível 2 = átomos → nada |
| `Apply[h, {{1,2},{3,4}}, Infinity]` | `{h[1, 2], h[3, 4]}` | varre até o fundo |
| `Apply[h, {{1,2},{3}}, {0, Infinity}]` | `h[h[1, 2], h[3]]` | faixa incluindo a raiz |
| `Apply[h, {f[a], b}, {1}]` | `{h[a], b}` | só as partes não atômicas mudam |
| `Apply[h, {a+b, c*d}, {1}]` | `{h[a, b], h[c, d]}` | somas/produtos têm args próprios |

### Opção `Heads` (padrão `False`) — efeito praticamente nulo em `Apply`

`Heads -> True` foi testado em ~12 chamadas e **não mudou nada**:

```mathematica
Apply[h, f[a, b, c], Heads -> True]              (* -> h[a, b, c] : igual sem a opção *)
Apply[h, f[g[a]], Heads -> True]                 (* -> h[g[a]]    : igual *)
Apply[h, {{1, 2}, {3}}, Infinity, Heads -> True] (* -> {h[1, 2], h[3]} : igual *)
```

Onde funciona é em `Map`: `Map[h, {a, b}, Heads -> True]` → `h[List][h[a], h[b]]` (a cabeça também é alvo). Conclusão prática: para alcançar cabeças use `Apply[f, expr, {n}]` + `Map`, não `Apply[..., Heads -> True]`.

Quirk de levelspec: **zero escalar é no-op** — `Apply[h, {a,b}, 0]` → `{a, b}`, enquanto `Apply[h, {a,b}, {0}]` → `h[a, b]`.

### Erros medidos

| Chamada | Mensagem real | Resultado |
|---|---|---|
| `Apply[h, {a,b}, c]` | `Apply::level: Level specification c is not of the form n, {n}, or {m, n}.` | chamada inalterada (capturável com `Check`) |
| `Apply[h, {a,b,c}, Thru[List]]` | `Apply::level: ...` | inalterado (`Thru` não existe: `MemberQ[Names["System`*"], "Thru"]` → `False`) |
| `Apply[h, {a,b}, Heads -> True, {1}]` | `Apply::nonopt: Options expected (instead of {1}) beyond position 3 ...` | `$Failed` sob `Check` |

Nomes vizinhos **inexistentes** (`MemberQ[Names["System`*"], nome]` → `False`): `ApplyAt`, `ArgsPattern`, `ApplyArgs`, `ArgApply`, `Unapply`, `MapApply`, `CallPairs`, `Arguments`, `FoldRight`, `Thru`. `Splice` existe, mas solto `Splice[{1,2}]` volta intacto; só dentro de chamada age (`{Splice[{1,2}]}` → `{1,2}`).

### Precedência e associatividade (via `FullForm`)

| Chamada | Resultado | Fato |
|---|---|---|
| `Plus @@ Range[5] + 1` | `16` (idem `Times @@ {2,3} * 10` → `60`) | `@@` gruda **mais forte** que aritmética |
| `Total[{5, 6}][[1]]` | erro `Part::partd: Part specification 11[[1]] is longer than depth of object.` | `Part` gruda **mais forte** que `@@`: parse é `(Total @@ {5,6})[[1]]` |
| `f @@ g @@ h @@ {i, j}` | `f[i, j]` | cadeia à **direita**: cada `@@` troca só a cabeça corrente |
| `a @@ b` | `b` | átomo não tem args → sai ele mesmo |
| `Apply[a, b[c]]` | `a[c]` | troca `b` por `a`, mantém o arg `c` |
| `a[b] @@ {c}` | `a[b][c]` | cabeça composta aceita mais um arg |
| `(#^2 &) @@ {3}` | `9` (idem `(#1 + #2 &) @@ {3, 4}` → `7`) | função pura **não** precisa de parênteses externos |

---

## Famílias

### ApplyAtLevels → `Apply[f, expr, {n}]`

Nomes inventados da série estão mapeados em `ApplyAtLevels.md` / `ApplyToArgs.md`. Âncora medida aqui:

```mathematica
{Apply[h, {a+b, c*d}, {1}], Map[Total, {{1,2},{3,4}}, {1}], Total[{{1,2},{3,4}}, {2}]}
(* -> {{h[a, b], h[c, d]}, {3, 7}, {3, 7}} *)
```

Com `{1}` cada parte é uma linha: `Map[Total, mat, {1}]` soma de fato, igual a `Total[mat, {2}]`. Erro clássico: descer um nível a mais (`{2}`, partes atômicas).

### MapThread vs Apply vs Thread vs Fold — tabela de decisão

Com `l1 = {1, 2, 3}`, `l2 = {10, 20, 30}` (todas medidas):

| Intenção | Ferramenta | Chamada | Saída |
|---|---|---|---|
| Somar pares alinhados | `MapThread` | `MapThread[Plus, {l1, l2}]` | `{11, 22, 33}` |
| idem via `@@@` / `Thread` | `Apply`, `Thread` | `Plus @@@ Transpose[{l1, l2}]`; `Thread[Plus[l1, l2]]` | `{11, 22, 33}` ambos |
| Produto interno genérico | `Inner` | `Inner[Plus, l1, l2, List]` | `{11, 22, 33}` |
| Reduzir acumulando / parciais | `Fold`, `FoldList` | `Fold[#1 + #2 &, 0, {1,2,3}]`; `FoldList[...]` | `6`; `{0, 1, 3, 6}` |
| Pares chave→valor | `@@@` | `Rule @@@ {{"a",1},{"b",2}}` | `{a -> 1, b -> 2}` |
| Produtos por posição | `@@@` | `Times @@@ Transpose[{l1, l2}]` | `{10, 40, 90}` |
| Produto escalar real | `Dot` | `Dot[{1, 2}, {3, 4}]` | `11` |

Detalhe medido: `Plus @@ {l1, l2}` → `{11, 22, 33}`, pois `Plus` threada listas; com cabeça arbitrária seria `h @@ {l1, l2}` → `h[{1, 2, 3}, {10, 20, 30}]`. Detalhes em `MapThread.md`.

### Primos: Fold / FoldList / Inner / Scan

Medido: `Fold[#1 #2 &, {1,2,3,4}]` → `24` (sem inicial, semente = 1º elemento); `Fold[Subtract, 10, {3, 2}]` → `5`; `Scan[Sin, {0, Pi}]` → `Null`; `Inner[Times, {1,2}, {3,4}, Plus]` → `11`. `FoldRight` **não existe** (fica mudo); right folds em `FoldLeft.md`.

---

## Operadores como heads

```mathematica
Max @@ {3, 7, 2}               (* -> 7 ; Min @@ Range[5] -> 1 ; If @@ {True,1,2} -> 1 *)
Mod @@ {10, 3}                 (* -> 1 : operador binário ok *)
StringJoin @@ {"a", "b", "c"}  (* -> "abc" ; StringJoin @@@ {{"a","b"},{"c","d"}} -> {ab, cd} *)
Plus @@ Flatten[{{1,2},{3,4}}] (* -> 10 : soma total exige Flatten *)
```

Neutros em lista vazia (medidos):

```mathematica
{Plus @@ {}, Times @@ {}, Or @@ {}, And @@ {}, Max @@ {}, Min @@ {}, StringJoin @@ {}}
(* -> {0, 1, False, True, -Infinity, Infinity, ""} *)
```

Nem todo operador aceita zero args: `Product @@ {}` → `Product::argm: Product called with 0 arguments; ...`.

### `Total` vs `Plus @@` em matrizes — resultados distintos

Com `mat = {{1,2},{3,4}}`:

| Chamada | Saída | Significado |
|---|---|---|
| `Plus @@ mat` / `Total[mat]` | `{4, 6}` | soma por **coluna** (`Plus` threada) |
| `Plus @@@ mat` / `Total[mat, {2}]` | `{3, 7}` | soma por **linha** |
| `Total[mat, Infinity]` | `10` | soma total |
| `Total @@ Flatten[mat]` | erro `Total::nonopt: Options expected (instead of 4) beyond position 2 in Total[1, 2, 3, 4].` | o reducer recebeu 4 args em vez de 1 lista |

Para soma total: `Total[Flatten[mat]]`, `Total[mat, Infinity]` ou `Apply[Plus, Flatten[mat]]` (todos → `10`).

Desempenho medido com `Timing[]` sobre `RandomReal[{0,1}, 2*^6]`: `Total` → `0.` e `Plus @@` → `0.21875`. Nota: os tempos deste build saem em ticks potências de 2 (~1/64 s), logo `0.` quer dizer "abaixo do primeiro tick". Para listas longas de números prefira `Total`; reserve `@@` quando o operador tem semântica estrutural (`StringJoin`, formatadores).

### Strings e cabeças literais

```mathematica
"f"[a, b]           (* -> "f"[a, b]    : string como cabeça NÃO vira símbolo *)
"Plus" @@ {1, 2}    (* -> "Plus"[1, 2] : NÃO é 3 — a cabeça é a string *)
Apply["h", {a, b}]  (* -> "h"[a, b] *)
ToExpression["f"][a, b]  (* -> f[a, b] : caminho certo p/ head dinâmico *)
```

Extrair cabeças: `Head @@ {a + b}` → `Plus` funciona para um item, mas `Apply[Head, {a + b, Sin[x]}]` → `Sin[x][Plus]` (lixo: `Head` recebe 2 args); o certo é `Head /@ {a + b, Sin[x]}` → `{Plus, Sin}`.

---

## Slots e funções puras aplicadas

`@@` é a forma canônica de "chamar esta função com os argumentos guardados numa lista":

```mathematica
(#1 + #2 &) @@ {3, 4}         (* -> 7  *)
#[[1]] & @@ {{10, 20}, {30}}  (* -> 10 : 1º elemento da 1ª sublista *)
(ff = Function[x, x^2]; ff @@ {5})  (* -> 25 : função em variável *)
Last[{Sin, Cos}] @@ {0}       (* -> 1  : head vindo de lista *)
({#[[1]], #[[2]]} &) @@ {{k, v}}  (* -> {k, v} : desestruturar *)
h @@ (a -> b)                 (* -> h[a, b] : @@ explode os dois lados de Rule *)
```

Em definições, `@@` passa argumentos: `f[args_List] := g @@ args` dá `f[{1, 2, 3}]` → `g[1, 2, 3]`.

### `Derivative[n][f]` como head funcional

Derivadas são cabeças legítimas, aceitas por `@@`/`@@@`:

```mathematica
Derivative[1][Sin]                 (* -> Cos[#1] & : vira função pura *)
(Derivative[1][Sin])[Pi/2]         (* -> 0 ; (Derivative[2][Sin])[0] -> 0 *)
Derivative[1][#^2 &]               (* -> 2 #1 & ; aplicado em 3: -> 6 *)
(ff = Function[x, x^2]; (Derivative[1][ff])[x])  (* -> 2 x *)
(#[[1]] &) @@@ {{Derivative[1][Sin], Pi/2}}      (* -> {Cos[#1]} : entregue como ARG, não chamado *)
```

O último caso é instrutivo: `@@@` passa a derivada como **argumento**, logo nada é avaliado; para chamar, extraia a função e invoque-a à parte.

---

## Exemplos verificados (executados no kernel 12.3)

Formato: `chamada` → saída literal; todos executados.

1. **Troca básica de cabeça** — `h @@ {a, b, c}` → `h[a, b, c]` (idem `Apply[h, {a, b, c}]`).
2. **Redução por operador** — `Plus @@ Range[5]` → `15`; `Times @@ {2, 3, 4}` → `24`.
3. **Aninhamento `@@@` dentro de `@@`** — `Plus @@ (Times @@@ {{2, 3}, {4, 5}})` → `26` (`2*3 + 4*5`).
4. **Regras geradas e usadas** — `{x + y} /. Rule @@@ {{x, 1}, {y, 2}}` → `{3}`.
5. **Funções vindas de pares** — `(#1[#2] &) @@@ {{Sin, 0}, {Cos, Pi}}` → `{0, -1}`.
6. **Args espalhados** — `Length[{Sequence @@ Range[4]}]` → `4`; `StringJoin @@ {"Wolfram", "|", "Lang"}` → `"Wolfram|Lang"`.
7. **Associações: apply só sobre valores** — `{f @@ <|a->1, b->2|>, Apply[h, <|a->1, b->2|>]}` → `{f[1, 2], h[1, 2]}`: **as chaves desaparecem**; para manter os casais use `AssociationThread` ou `Rule @@@`.
8. **Estruturas funcionais em nível 1** — `{Apply[h, {f[a], g[b, c]}], Apply[h, {f[a], b}, {1}]}` → `h[f[a], g[b, c]]` e `{h[a], b}`.
9. **Faixa de níveis incluindo a raiz** — `Apply[h, {{1, 2}, {3}}, {0, Infinity}]` → `h[h[1, 2], h[3]]`.
10. **Átomos: apply é inócuo** — `{h @@ a, h @@ 5, h @@ "abc", Total @@ {5, 6}}` → `{a, 5, abc, 5}` (átomos não têm args; `Total` de átomo devolve o átomo).
11. **Operadores não associativos exigem `Fold`** — `Check[Subtract @@ {10,3,2}, $BAD]` falha com `Subtract::argrx`; `Fold[Subtract, 10, {3, 2}]` → `5`. Idem `Divide @@ {12, 4, 3}`.
12. **Agregação por linha de matriz** — `Plus @@@ {{1, 2}, {3, 4}}` → `{3, 7}`, contra `Plus @@ {{1, 2}, {3, 4}}` → `{4, 6}`.
13. **Função pura de aridade 3** — `(#1 * #2 + #3 &) @@ {2, 3, 4}` → `10`; derivada como head aplicado: `(Derivative[1][#^2 &])[3]` → `6`.
14. **Expressões seguradas perdem a contenção** — `Apply[h, Hold[1 + 1]]` → `h[2]`; `Apply[h, Unevaluated[1 + 1]]` → `h[1, 1]` (args literais); em definição `HoldAll` (`gf[args_] := h @@ args`), `gf[1+1]` → `2`, pois `h @@ 2` cai no caso-átomo.
15. **`List @@` como "unapply"** — `{List @@ Sin[x^2 + y], List @@ f[1, 2, 3]}` → `{x^2 + y}` e `{1, 2, 3}`.

---

## Armadilhas clássicas

1. **`First @@@` e o problema do fallback** (detalhado em `First.md`). `Apply` passa TODOS os elementos como argumentos:

`First @@@ {{1,2},{3,4}}` → `{2, 4}` (virou `First[1,2]`, `First[3,4]` → fallbacks!), enquanto `First /@ {{1,2},{3,4}}` → `{1, 3}`, que era a intenção. Antes de trocar `/@` por `@@`, confira se a função tem segundo argumento útil (fallbacks em `First`, `Last`, `Take`, `StringTake`, `Part`…).

2. **Funções que exigem ≥1 argumento quebram em lista vazia**: `First @@ {}` → `First::argt` + chamada inalterada; `Product @@ {}` → `Product::argm`. Operadores com neutro sobrevivem (`Plus @@ {}` → `0`, `Max @@ {}` → `-Infinity`).

3. **Operadores binários não aceitam N argumentos.** `Subtract @@ {10,3,2}` e `Divide @@ {12,4,3}` falham; para cadeias use `Fold[Subtract, 10, {3, 2}]` → `5`.

4. **`@@` vs `@@@` em matrizes muda a grandeza**: coluna (`{4,6}`) vs linha (`{3,7}`); o total exige `Total[mat, Infinity]` → `10`.

5. **`Part` vence `@@` na precedência**: `Total[{5,6}][[1]]` é `(Total @@ {5,6})[[1]]` → `11[[1]]` + erro `Part::partd`. Use parênteses quando quiser aplicar sobre um elemento extraído.

6. **`Total @@ lst`** dispara `Total::nonopt` (o reducer recebe os elementos como args separados); prefira `Total[lst]`.

7. **Levelspec `0` escalar é no-op**: `Apply[h, {a,b}, 0]` → `{a,b}`; use `{0}` → `h[a,b]`.

8. **Levelspec inválido ou opções fora de ordem** dão `Apply::level` / `Apply::nonopt` e devolvem a chamada intacta (capturável com `Check[..., $Failed]`).

9. **`Sequence @@ ...` derrete `Print`.** `Print["rotulo: ", Sequence @@ {1, 2}]` espalha os valores como args soltos e `ToString[Sequence @@ {1,2}]` gera `ToString::fmtval: 2 is not a valid format type.`; envolva em lista: `ToString[{Sequence @@ {1, 2}}]` → `{1, 2}`.

10. **Átomos e strings engolem o apply em silêncio** (`h @@ 5` → `5`; `"h"[a,b]` segue string), sem aviso.

11. **`Apply[Head, lst]` com mais de um elemento é lixo** (`Sin[x][Plus]`); use `Head /@ lst`.

12. **Símbolos inventados ficam mudos** (`ArgsPattern[...]`, `Unapply[...]`). Teste de existência: `MemberQ[Names["System`*"], nome]` — nunca `ValueQ`, que dá `False` até para built-ins (`ValueQ[Apply]` → `False`).

---

## Peculiaridades

1. **Associações aplicam só valores**: `f @@ <|a->1, b->2|>` → `f[1,2]`; já `Apply[h, assoc, {1}]` e `{..., Infinity}` a deixam intacta (o caso especial de `Association` ignora o levelspec).
2. **`h @@ (a -> b)`** → `h[a, b]`: `@@` explode os dois lados de `Rule` (chamada binária).
3. **Operadores herdam threading**: `Plus @@ {l1, l2}` → `{11, 22, 33}`.
4. **`Heads -> True` é opção praticamente morta em `Apply`** (~12 chamadas testadas, todas idênticas sem a opção), enquanto em `Map` funciona (`h[List][h[a], h[b]]`).
5. **A raiz sobrevive a `Infinity` em cadeias funcionais**: `Apply[h, f[g[a]], Infinity]` → `f[h[a]]`, enquanto `MapAll[h, f[g[a]]]` → `h[f[h[g[h[a]]]]]`.
6. **Cadeia `@@` à direita colapsa cabeças**: `f @@ g @@ h @@ {i,j}` → `f[i, j]` — não é composição funcional; para compor use `Composition`/`@*`.
7. **`Apply` avalia seus argumentos** (`Attributes` → `{Protected}`; nada de `HoldFirst`).
8. **`Splice` existe mas é opaco** fora de chamadas; espalhe com `Sequence @@`.
9. **`Timing[]` tem resolução grosseira** neste build (ticks potências de 2): comparar `Total` vs `@@` exige listas grandes (usamos 2×10⁶).

---

## Funções relacionadas

Existência via `MemberQ[Names["System`*"], ...]`:

| Nome | Existe | Relação com `Apply` |
|---|---|---|
| `Map`, `MapAll`, `MapAt`, `MapIndexed` | sim | percorrem elementos (`Apply` troca cabeças) |
| `MapThread`, `Thread`, `Outer`, `Transpose` | sim | alinhamento/threading (`MapThread.md`) |
| `Fold`, `FoldList`, `Inner`, `Scan` | sim | reduções/produto interno (`FoldLeft.md`) |
| `Total`, `Plus`, `Times`, `StringJoin`, `Max`, `Min` | sim | operadores usados como head |
| `Sequence`, `Splice` | sim | espalhamento de args |
| `Head`, `Depth`, `Level`, `Position` | sim | inspeção estrutural (`HeadOf.md`) |
| `Rule`, `AssociationThread`, `Function` | sim | chamada dinâmica |
| `Through`, `Composition`, `ApplyTo` | sim | composição/aplicação (`ApplyTo` não documentado; `Attributes` → `{HoldFirst, Protected}`) |
| `ApplyAt`, `ArgsPattern`, `ApplyArgs`, `ArgApply`, `Unapply`, `MapApply`, `FoldRight`, `Thru` | **não** | ver equivalentes acima |

Arquivos relacionados: `ApplyAtLevels.md`, `ApplyToArgs.md`, `MapThread.md`, `MapAtLevels.md`, `FoldLeft.md`, `HeadOf.md`, `First.md`, `Part.md`, `ReplaceAll.md`.

### Nota metodológica

Scripts `.wls` rodados com `wolframscript.exe -file`, sempre com colchetes (parênteses em chamadas geram `ToExpression::sntx` e linhas perdidas em silêncio). Resultados potencialmente `Sequence` foram envolvidos em listas antes de impressos.

### Resumo operacional

- `f @@ lst` = `f[arg1, arg2, …]`; `Map` = `f` em cada elemento. Decida pela árvore, não pelo olho.
- Nível? `Apply[f, expr, {n}]` (sempre em chaves; `0` escalar é no-op) ou `Map[Apply[f], expr, {n}]`.
- Listas longas de números → `Total`/`Times` (medido: `Plus @@` levou 0,22 s em 2×10⁶ itens).
- Função com 2º argumento útil (`First`, `Take`, …)? Confira `First.md` antes.
- Cadeias acumuladas ou operadores binários (`Subtract`, `Divide`) → `Fold`, não `@@`.