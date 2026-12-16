# HeadOf — nome INEXISTENTE → equivalente real: `Head[expr]` (e padrões `_Head` para teste)

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/lvl.wls`, `wls_work/lvl2.wls`, `wls_work/lvl3.wls`, `wls_work/head2.wls`, `wls_work/head3.wls`, `wls_work/hd.wls`, `wls_work/vq4.wls`. Todas as saídas são de execução real.

---

## ⚠ Seção obrigatória: o nome NÃO existe

```mathematica
ValueQ[HeadOf]              (* -> *) False
Context[HeadOf]             (* -> *) "Global`"      (* símbolo vazio criado no momento do uso *)
Names["*HeadOf*"]           (* -> *) {}
MemberQ[Names["System`H*"], "HeadOf"]   (* -> *) False
HeadOf[3 + I]               (* -> *) HeadOf[3 + I]   (* inevaluado e SEM mensagem *)
Attributes[HeadOf]          (* -> *) {}
Head[3 + I]                 (* -> *) Complex         (* o equivalente real funciona *)
```

Diagnóstico importante: chamar `HeadOf[...]` **não gera erro**. O identificador é registrado em `Global`` e a chamada devolve a si mesma silenciosamente. Testes confiáveis de existência neste kernel:

| Teste | Resultado |
|---|---|
| `Context[nome] === "System`"` | `True` para built-ins (`Head`, `Map`, `TrigExpand`) |
| `Context[nome] === "Global`"` | `True` para inexistentes (`HeadOf`, `ReplaceAtLevels`, `MapLevel`) |
| `MatchQ[resultado, _Symbol]` sobre a chamada | indica inevaluação ⇒ função ausente |
| `ValueQ[nome]` | `False` **inclusive** para built-ins (`ValueQ[Head]` → `False`) — não serve como teste de existência |
| `(a = 1; ValueQ[a])` | `True` — `ValueQ` só detecta definições do usuário |

Curiosidade real observada: alguns símbolos existem em `System`` mas **não avaliam** neste build — `Heads[a + b]`, `NameQ[TrigExpand]`, `NegativeQ[-2]`, `DeleteAt[{a,b,c},2]`, `InsertAt[{a,b},z,2]`, `Ei[x]`, `Levels[f[g[a],g[b]], {0, Infinity}, Heads]` todos retornam a chamada intacta sem mensagem. Portanto "existir no contexto System" não garante implementação; confirme sempre com uma chamada de teste.

## O que faz o equivalente real

`Head[expr]` devolve o head (cabeça) da expressão — exatamente o que "HeadOf" sugeriria:

```mathematica
Head[expr]
```

Tipos de resultado verificados:

| Expressão | `Head[...]` | Observação |
|---|---|---|
| `3 + I` | `Complex` | números complexos têm cabeça própria |
| `3` / `2.5` / `1/2` | `Integer` / `Real` / `Rational` | tipos numéricos distintos |
| `"s"` | `String` | |
| `{1, 2}` | `List` | listas e vetores |
| `f[x]` | `f` | cabeças usuárias |
| `x == y` | `Equal` | operadores são funções com cabeça |
| `x === y` | `SameQ` | teste estrutural |
| `Pi` | `Symbol` | constantes matemáticas têm cabeça `Symbol` |
| `Infinity` | `DirectedInfinity` | |
| `Nothing` | `Symbol` | |
| `Hold[1 + 1]` | `Hold` | wrappers preservam sua cabeça |
| `<\|1 -> a\|>` | `Association` | estruturas associativas |
| `Sequence[]` | `Sequence` | |
| `Sin[x]^2` | `Power` | potência tem cabeça própria |

## Sintaxe e tipos

| Forma | Tipo | Retorno |
|---|---|---|
| `Head[expr]` | qualquer expressão | símbolo do head |
| `Head[]` | zero args | `Head::argt: Head called with 0 arguments; 1 or 2 arguments are expected.` |
| `Head[expr, n]` | segundo argumento inteiro | **não recomendado**: comportamento anômalo observado (abaixo) |

Anomalia verificada na forma de 2 argumentos (use apenas `Head[expr]`):

```mathematica
{Head[f[x], 1], Head[x + y, 2], Head[{a, b}, 1], Head[f[g[x]], 0]}
```

**Saídas reais:** `1[f]`, `2[Plus]`, `1[List]`, `0[f]` — isto é, o kernel devolve `n[head]`, padrão sem interpretação útil. Registre como peculiaridade do build e evite a forma binária.

Padrões úteis que combinam com `Head` (verificados):

```mathematica
MatchQ[3 + I, _Complex]                    (* -> *) True
Cases[{f[a], 3, "s", {1}}, x_ :> Head[x]]  (* -> *) {f, Integer, String, List}
Map[Head, {f[a], 3, "s", {1}, x == y}]     (* -> *) {f, Integer, String, List, Equal}
x^2 + y /. h_ :> Head[h]                   (* -> *) Plus
```

## Exemplos verificados

### 1 — Número complexo e strings

```mathematica
{Head[3 + I], Head["s"], Head[{1, 2}], Head[f[x]]}
```

**Saídas:** `Complex`, `String`, `List`, `f`

### 2 — Tipos numéricos distinguem-se

```mathematica
{Head[5], Head[2.5], Head[1/2], Head[Pi]}
```

**Saídas:** `Integer`, `Real`, `Rational`, `Symbol`

Útil ao depurar por que uma expressão deixou de ser exata: um `Real` infiltrado numa lista muda o head dela para... na prática muda os elementos, não a cabeça (`Head[{1, 2.5}]` → `List`).

### 3 — Operadores e igualdades

```mathematica
{Head[x == y], Head[x === y], x^2 + y /. h_ :> Head[h]}
```

**Saídas:** `Equal`, `SameQ`, `Plus`

Isso mostra que `==`/`===` são funções ordinárias: podem ser tratadas por `Map`, `Apply` e padrões `_Equal`, `_SameQ`.

### 4 — Wrappers e hold

```mathematica
{Head[Hold[1 + 1]], Head[Unevaluated[1 + 1]], ReleaseHold[Hold[1 + 1]]}
```

**Saídas reais:** `Hold`, `Plus`, `2`.

Dois fatos importantes: `Head` olha apenas o nó mais externo (por isso devolve `Hold` para wrappers), mas `Unevaluated` **desaparece antes** de `Head` agir — `Head[Unevaluated[1 + 1]]` devolve `Plus`, não  `Unevaluated`. Para inspecionar expressões literalmente seguradas use `HoldForm` ou trabalhe dentro de `HoldComplete`.
### 5 — Varredura de heads por mapa

```mathematica
Map[Head, {f[a], 3, "s", {1}, x == y}]
```

**Saída:** `{f, Integer, String, List, Equal}`

Forma canônica de "HeadOf em lote": `Map[Head, expr]` ou `Map[Head, Level[expr, {-1}]]`. Verificado também `Map[Head, Level[{{a, b}}, {-1}]]` → `{Symbol, Symbol}`.

### 6 — Teste booleano de head (uso mais comum na prática)

```mathematica
{MatchQ[3 + I, _Complex], TrueQ[Head[3 + I] === Complex], MatchQ[Sin[x], _Sin]}
```

**Saídas:** `True`, `True`, `True`

Para despacho condicional, prefira padrões (`_Integer`, `_Symbol`) a comparar heads manualmente: `Switch[Head[e], Integer, …, Real, …]` funciona igualmente.

### 7 — Erro de aridade

```mathematica
Head[]
```

**Mensagem real:** `Head::argt: Head called with 0 arguments; 1 or 2 arguments are expected.` Seguida da devolução de `Head[]`.

### 8 — Heads em expressões transformadas

Executado na série trigonométrica: `Head[TrigExpand[Sin[x + y]]]` → `Plus`, com `LeafCount[TrigExpand[Sin[x+y]]]` = 11. Já `Head[TrigToExp[Cosh[x] + Sinh[x]]]` → `Plus`, embora o valor colapse para `E^x`. Conclusão: **`Head` mede estrutura sintática, não valor** — nunca use head como teste semântico.

### 9 — Profundidade e níveis relacionados

```mathematica
{Depth[f[a]], Depth[{a, {b, c}}], Level[{{a, b}}, {-1}]}
```

**Saídas:** `2`, `3`, `{a, b}`

`Depth` conta níveis; `Level[..., {-1}]` traz as folhas. Ambos complementam `Head` quando se precisa localizar onde aplicar algo (ver `MapAtLevels.md`).

### 10 — Head como chave de despacho

```mathematica
Map[If[MatchQ[#, _Integer], "int", "other"] &, {1, a}]
```

**Saída:** `{int, other}`

Padrão idiomático: substituir `HeadOf(x)` por teste de padrão embutido no `Map`.

## Peculiaridades

1. **Não existe operador postfix.** WL não oferece `x //Head` nem `x.head`; escreva `Head[x]`. (Verificado: qualquer forma alternativa cria um símbolo inexistente.)
2. **Forma binária `Head[e, n]` é enganosa** — devolve `n[head]` (exemplos acima). Use somente `Head[e]`.
3. **`Heads` não está implementado neste build**, apesar de existir em `System``: `Heads[a + b]` → inevaluado. Não conte com ele para obter a cadeia completa de cabeças; construa com `Map[Head, ...]` ou regras de padrão recursivas (`f[x_] :> {Head[x], f @@ Rest[...]}`).
4. **Constantes têm head `Symbol`** (`Pi`, `Nothing`), o que surpreende quem espera `Constant`. Para distinguir use `NumericQ[e]` ou `AtomQ[e]`.
5. **`Head` é `Protected`** (`Attributes[Head]` → `{Protected}`): não dá para redefinir `Head[x_] := ...`.
6. **Head ≠ tipo matemático**: `Abs[x]` tem head `Abs`; `Sqrt[x^2]` tem head `Power`. Checagens semânticas pedem `Refine`/`Simplify` com hipóteses.

## Funções relacionadas (verificadas com `ValueQ` / contexto)

```mathematica
ValueQ[Head]         (* -> *) False     (* built-in *)
ValueQ[Depth]        (* -> *) False
ValueQ[Position]     (* -> *) False
ValueQ[Heads]        (* -> *) False     (* existe em System` mas não avalia *)
ValueQ[HeadOf]       (* -> *) False     (* NÃO existe *)
Context[Head]        (* -> *) "System`"
Context[HeadOf]      (* -> *) "Global`" (* NÃO existe *)
Attributes[Head]     (* -> *) {Protected}
(a = 1; ValueQ[a])   (* -> *) True
ValueQ[FooBar999]    (* -> *) False
```

Vizinhos reais e seus comportamentos medidos:

- `AtomQ`, `NumberQ`, `StringQ`, `IntegerQ` (testes de tipo; note que `NegativeQ`/`PositiveQ`/`ZeroQ`/`SymbolQ` **não avaliam** neste build).
- `Depth[expr]` — número de níveis; `Level[expr, {-1}]` — folhas.
- `Position[expr, patt]`, `Cases[expr, patt]`, `MatchQ[expr, patt]` — inspeção por padrão.
- `Map[Head, expr]`, `Scan`, `Through[(f + g)[x]]` → `f[x] + g[x]`.
- `MessageName` está em `System`` mas **não avalia neste build** (`MessageName[TrigFactor, "argx"]` devolve a chamada intacta); `SpeciesQ`, `FunctionQ` e `SymbolQ` ficam em `Global`` (inexistentes).

Arquivos relacionados: `MapAtLevels.md`, `ReplaceAtLevels.md`, `ApplyAtLevels.md`, `Part.md`, `Substitute.md`.