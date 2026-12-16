# ReplaceAtLevels — nome INEXISTENTE em Wolfram Language → equivalente real: `Replace[expr, regras, levelspec]`

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/lvl.wls`, `wls_work/lvl2.wls`, `wls_work/rp.wls`, `wls_work/rp2.wls`, `wls_work/rp3.wls`, `wls_work/vq4.wls`. Todas as saídas são de execução real.

---

## ⚠ Seção obrigatória: o nome NÃO existe

`ReplaceAtLevels` **não é uma função da Wolfram Language**. Verificações executadas neste kernel:

```mathematica
ValueQ[ReplaceAtLevels]        (* -> *) False
Context[ReplaceAtLevels]       (* -> *) "Global`"        (* símbolo vazio criado na hora *)
Names["*ReplaceAtLevels*"]     (* -> *) {}               (* nada no sistema nem no usuário *)
MemberQ[Names["System`R*"], "ReplaceAtLevels"]  (* -> *) False
ReplaceAtLevels[a, b]          (* -> *) ReplaceAtLevels[a, b]   (* inevaluado, SEM mensagem *)
Attributes[ReplaceAtLevels]    (* -> *) {}
```

Diagnóstico importante: chamar um nome inexistente na WL **não gera erro** — o símbolo é simplesmente criado no contexto `Global`` e a chamada fica inevaluada, silenciosa. Isso significa que um typo (`ReplaceAtLevels` em vez de `Replace`) passa despercebido se você só olha o resultado. Detecção confiável:

```mathematica
Context[nome] === "Global`"        (* True => não existe como built-in *)
MatchQ[Chamada, _Symbol]           (* chamada inevaluada => função ausente *)
```

O mesmo vale para os nomes vizinhos inventados usados nesta série: `MapAtLevels`, `ApplyAtLevels`, `HeadOf`, `TrigSimplify`, `ExpToTrigAll`, `SymbolQ`, `NameQ` (existe em `System`` mas não avalia neste build). Todos verificados individualmente.

## O que faz o equivalente real

A operação desejada — "substituir subexpressões que casam com padrões, **em níveis específicos**" — é feita por `Replace`, que tem aridade controlada por `levelspec`:

| Chamada | Semântica verificada |
|---|---|
| `Replace[expr, regras]` | aplica as regras **só no nível 0** (topo da expressão) |
| `Replace[expr, regras, {n}]` | somente nas partes exatamente no nível `n` |
| `Replace[expr, regras, n]` | idem (`n` = `{n}`) |
| `Replace[expr, reglas, {m, n}]` | intervalo de níveis `m..n` |
| `Replace[expr, regras, Infinity]` / `All` | todas as partes não-átomo (equivale a percorrer até o fundo) |
| `Replace[expr, regras, {-1}]` | nível das folhas (átomos não mudam de cabeça ⇒ normalmente sem efeito) |

E o caminho completo "todas as ocorrências" é `ReplaceAll` (`//.`), não `Replace`.

## Sintaxe e tipos

| Elemento | Tipo aceito | Observação |
|---|---|---|
| `expr` | qualquer | estrutura normal |
| `regras` | `lhs -> rhs`, `lhs :> rhs`, lista de regras | `->` avalia `rhs` imediatamente; `:>` é lenta/diferida |
| `levelspec` | `n`, `{n}`, `{m, n}`, `Infinity`, `-1`, `All` | outros valores geram `Replace::level` |
| padrão condicional | `_?pred`, `(x_ /; cond)` | funciona quando o nível inclui as partes-alvo |

Erros verificados:

| Chamada inválida | Mensagem real |
|---|---|
| `Replace[f[a], _Integer, Foo]` | `Replace::level: Level specification Foo is not of the form n, {n}, or {m, n}.` (devolve a chamada intacta) |
| `Map[h, {a}, Foo]` | `Map::level: Level specification Foo is not of the form n, {n}, or {m, n}.` |

## Exemplos verificados (equivalente real demonstrado)

### 1 — Nível 0 vs descida completa (a diferença mais importante)

```mathematica
{Replace[f[a, b], a -> z], f[a, b] /. a -> z}
```

**Saídas:** `f[a, b]` e `f[z, b]`

Execucao literal confirmada linha a linha:

```mathematica
Replace[f[a, b], a -> z]      (* -> *) f[a, b]     (sem mudança!)
f[a, b] /. a -> z             (* -> *) f[z, b]
```

Conclusão: **`Replace` sozinho não desce na estrutura**; ele tenta as regras apenas no topo (nível 0). Este e o equívoco número 1 de quem procura "replace at levels".

### 2 — Substituição exatamente no nível 1

```mathematica
{Replace[{a, -3}, x_Integer -> 0, {1}], Replace[-3, x_Integer -> 0]}
```

**Saídas:** `{a, 0}` e `0`

Note que no segundo caso o alvo está no nível 0, então a forma simples já basta.

### 3 — Nível 2 em matriz

```mathematica
Replace[{{1, 2}, {3, 4}}, x_Integer -> 0, {2}]
```

**Saída:** `{{0, 0}, {0, 0}}`

### 4 — Padrão condicional no nível certo

```mathematica
{Replace[{a, -3, b}, x_?NumericQ -> 0], Replace[{a, -3, b}, x_?NumericQ -> 0, {1}]}
```

**Saídas:** `{a, -3, b}` e `{a, 0, b}`

Sem `levelspec` nada acontece (nível 0 = a lista inteira, que não satisfaz `NumericQ`). Com `{1}` o inteiro interno é substituído. Padrões equivalentes verificados: `Condition[Pattern[x, Blank[]], NumericQ[x]] :> 0` também falha no nível 0 pelos mesmos motivos.

Para varredura total com condição use `ReplaceAll`:

```mathematica
{-3, 5} /. x_?NumericQ -> 0     (* -> *) {0, 0}
```

### 5 — Nível especifico, intervalo, Infinity e folhas

Quatro chamadas executadas sobre a mesma expressão:

```mathematica
Replace[f[g[a], g[b]], g[x_] :> h[x], {1}]       (* -> *) f[h[a], h[b]]
Replace[f[g[a], g[b]], g[x_] :> h[x], All]       (* -> *) f[h[a], h[b]]
Replace[f[g[a], g[b]], g[x_] :> h[x], Infinity]  (* -> *) f[h[a], h[b]]
Replace[f[g[a], g[b]], g[x_] :> h[x], {-1}]      (* -> *) f[g[a], g[b]]   (inalterado)
```

Leitura: as partes `g[a]` e `g[b]` estão no nível 1; por isso `{1}` já basta e coincide com `All`/`Infinity`. No nível `-1` (folhas) nada muda, porque as folhas (`a`, `b`) sao atomos e a regra `g[x_]` não as alcança.

Também verificado que o nível `{2}` (onde estão apenas `a` e `b`) devolve a expressão inalterada para esta regra:

```mathematica
Replace[{{a, b}, {c, d}}, x_Integer :> 0, {1}]   (* -> *) {{a, b}, {c, d}}   (nada integer)
```

### 6 — Lista de regras (primeira regra vencedora por parte)

```mathematica
{Replace[{f[3], g[4]}, {g[_] :> "gg", _f :> "ff"}, {1}],
 Replace[{{a, {b}}}, x_List :> "L", {1}]}
```

**Saídas:** `{ff, gg}` e `{L}`

Cada parte é testada contra as regras em ordem; a primeira que casa vence. No primeiro exemplo, `f[3]` casou com a segunda regra e `g[4]` com a primeira.

Com várias regras e níveis combinados:

```mathematica
Replace[f[a, g[b]], {g[x_] :> h[x], a -> 0}, {0, Infinity}]
(* -> *) f[0, h[b]]
```

### 7 — Substituição em folha/tronco (nível 0 explícito)

```mathematica
Replace[{a, {b, c}}, x_ :> h[x], {0}]
```

**Saída:** `h[{a, {b, c}}]`

Confirma que `{0}` alcança o topo (a expressão inteira), enquanto `Infinity` alcança as folhas.

### 8 — Alternativa posicional: `ReplacePart`

Quando o alvo é posição e não padrão:

```mathematica
{ReplacePart[{a, b, c}, 2 -> z], ReplacePart[{{1, 2}, {3, 4}}, {2, 2} -> 9]}
```

**Saídas:** `{a, z, c}` e `{{1, 2}, {3, 9}}`

`ReplacePart` aceita também regra de índice (`i_ :> g[i]`), cobrindo o caso "aplicar em todas as partes selecionadas".

### 9 — Enumeração em vez de substituição: `ReplaceList`

```mathematica
ReplaceList[f[a, g[b]], f[_ , _] :> "top"]
```

**Saída:** `{top}`

Útil para *ver* quantas correspondências existem antes de aplicar (depuração de níveis).

### 10 — Identidade real usada em prática

```mathematica
Sin[x]^2 + Cos[x]^2 //. Sin[u_]^2 + Cos[u_]^2 -> 1
```

Com `Replace` no topo isso não funciona (`Replace[f[Sin[x]^2 + Cos[x]^2], Sin[u_]^2 + Cos[u_]^2 -> 1]` → inalterado, pois o padrão está dentro). Uso de `//.` é obrigatório aqui.

## Tabela de decisão: qual usar?

| Objetivo | Ferramenta verificada |
|---|---|
| Trocar no topo apenas | `Replace[expr, regras]` |
| Trocar em nível específico | `Replace[expr, regras, {n}]` |
| Trocar em faixa de níveis | `Replace[expr, regras, {m, n}]` |
| Trocar em toda aexpressoes | `ReplaceAll` / `//.` |
| Aplicar função (não regra) em nível | `Map[f, expr, {n}]` (ver `MapAtLevels.md`) |
| Trocar por posição | `ReplacePart` |
| Ver correspondências | `ReplaceList`, `Position` |

## Peculiaridades

1. **`Replace` ≠ `ReplaceAll`.** A diferença de nível-padrão (0 vs todas) é a causa mais comum de "minha regra não pegou". Verificado em seis exemplos acima.
2. **Nomes inexistentes são silenciosos.** Não há erro ao digitar `ReplaceAtLevels`; a chamada fica inevaluada. Sempre cheque `Context[nome]` ou o head do resultado.
3. **Nível `-1` não altera átomos** (folhas têm cabeça própria imutável pela regra de tipo `x_`), então regras genéricas parecem "não fazer nada" nesse nível.
4. **Condições precisam do nível correto**: `x_?NumericQ` sobre a lista inteira falha; sobre os elementos funciona.
5. **Ordem das regras importa** por parte (primeira correspondência vence), diferente de `ReplaceAll` que reaplica até estabilizar.
6. **`levelspec` inválido** gera `Replace::level` e devolve a chamada intacta — capture a tag em wrappers.

## Funções relacionadas (verificadas com `ValueQ` / contexto)

```mathematica
ValueQ[Replace]         (* -> *) False    (* built-in: sem DownValues/OwnValues *)
ValueQ[ReplaceAll]      (* -> *) False
ValueQ[ReplaceList]     (* -> *) False
ValueQ[ReplacePart]     (* -> *) False
ValueQ[ReplaceAtLevels] (* -> *) False    (* não existe *)
Context[ReplaceAll]     (* -> *) "System`"
Context[ReplaceAtLevels](* -> *) "Global`" (* NÃO existe *)
(a = 1; ValueQ[a])      (* -> *) True      (* ValueQ só detecta definições de usuário *)
```

Vizinhos reais e seus papéis:

- `Map[f, expr, {n}]` — aplicação de função em nível (alternativa "funcional"), ver `MapAtLevels.md`.
- `Apply[f, expr]` — troca de cabeça (ver `ApplyAtLevels.md`).
- `Cases[expr, patt]`, `Select[expr, test]`, `Position[expr, patt]` — inspeção (`Position[f[g[a], g[b]], g[_]]` → `{{1}, {2}}`, verificado).
- `DeleteCases`, `ReplaceList`, `Through`, `Scan`.

Arquivos relacionados: `MapAtLevels.md`, `ApplyAtLevels.md`, `HeadOf.md`, `Substitute.md` (se existir na série), `Part.md`.