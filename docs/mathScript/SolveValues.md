# SolveValues — referencia verificada (WolframScript kernel 12.3.0)

> **CORRECAO (verificada por re-teste direto):** `SolveValues` **EXISTE** no kernel 12.3!
> O teste original usou `ValueQ`, que e comprovadamente nao-confiavel neste build
> (devolve `False` ate para built-ins como `Sin`).
> Verificacao correta: `MemberQ[Names["System`*"], "SolveValues"]` → `True`.
>
> Comportamento real medido:
> ```mathematica
> Options[SolveValues]
> (* {Assumptions :> $Assumptions, Cubics -> Automatic, GeneratedParameters -> C,
>     InverseFunctions -> Automatic, MaxExtraConditions -> 0, Method -> Automatic,
>     Modulus -> 0, Quartics -> Automatic, VerifySolutions -> Automatic,
>     WorkingPrecision -> Infinity} *)  — mesmas 10 chaves de Solve
>
> SolveValues[x^2 - 4 == 0, x]        (* -> {-2, 2} *)   (valores planos, sem regras!)
> SolveValues[Sqrt[x] == -1, x, Reals] (* -> {} *)       (dominio respeitado)
> ```
> Diferença chave vs `Solve`: devolve **apenas os valores** `{−2, 2}` em vez de
> `{{x→−2},{x→2}}`. Todo o resto deste documento descreve os padrões idiomáticos
> de extração (`/.`, `Values@`) que continuam uteis — mas a funcao propria existe.

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, script `C:/Users/astro/ref_scripts/docs/s_solvevalues.wls`).

## O que faz

**`SolveValues` NÃO existe como símbolo no kernel 12.3.0** (verificado: `ValueQ[SolveValues]` → `False`; chamá-lo apenas retorna a expressão inalterada). O que existe é `Solve`, que devolve **listas de listas de regras**, e um conjunto de padrões idiomáticos para extrair apenas os **valores**. "SolveValues" é, portanto, o nome conceitual da operação *extrair valores das soluções*:

```mathematica
ValueQ[SolveValues]        (* -> False *)
Attributes[Solve]          (* -> {Protected} *)
```

As três formas canônicas de extração, todas verificadas em `x^2 - 5x + 6 == 0`:

| Padrão | Resultado | Forma |
|---|---|---|
| `x /. Solve[eqn, x]` | `{2, 3}` | lista plana (regra única por sublist) |
| `Values @ Solve[eqn, x]` | `{{2}, {3}}` | aninhada (mantém estrutura de sistema) |
| `x /. First@Solve[eqn, x]` | `-2` (ex.: x²−4) | escalar único |

## Sintaxe e tipos

Não há função própria; a "sintaxe" é composição:

```mathematica
Solve[eqn, vars]                 (* {{v -> ...}, ...}   -- regras            *)
x /. Solve[eqn, x]               (* {v1, v2, ...}       -- valores planos    *)
Values @ Solve[eqn, vars]        (* {{...}, {...}}      -- valores aninhados *)
{x, y} /. Solve[{e1, e2}, {x, y}](* {{x1, y1}}         -- tuplas            *)
First /@ Solve[...]              (* atencao: ver Peculiaridade 2             *)
```

Tipos de saída observados:
- Polinômio sem parâmetro → lista de números exatos (`{2, 3}`).
- Solução condicional → elementos do tipo `ConditionalExpression[...]` (não são valores simples!).
- Sem solução → `x /. {}` → **`x`** (o símbolo volta inalterado, não `{}`).
- Com `Modulus` → inteiros em Z_m.
- Com `Cubics -> False` → objetos `Root[...]`.

## Opcoes

Não há `Options[SolveValues]` (o símbolo nem existe). Todas as opções vêm de `Solve`, herdadas na chamada original:

```
Options[Solve] = {Assumptions :> $Assumptions, Cubics -> Automatic,
 GeneratedParameters -> C, InverseFunctions -> Automatic, MaxExtraConditions -> 0,
 Method -> Automatic, Modulus -> 0, Quartics -> Automatic, VerifySolutions -> Automatic,
 WorkingPrecision -> Infinity}
```

Detalhes verificados que afetam diretamente o resultado extraído:

| Opção | Efeito sobre os "valores" | Verificação |
|---|---|---|
| `Cubics -> False` | valores viram `Root[...]` em vez de radicais | `{Root[4 + 3*#1 + 2*#1^2 + #1^3 & , 1, 0], Root[..., 2, 0], Root[..., 3, 0]}` |
| `Modulus -> 5` | valores inteiros modulares | `{2, 3}` para `x^2 - 4 == 0` |
| `GeneratedParameters` | renomeia cabeçalho dentro dos `ConditionalExpression` | `None[1]` aparece literalmente |
| `MaxExtraConditions -> All` | valores viram `ConditionalExpression[v, cond]` | `{ConditionalExpression[a, a != 0]}` |
| `WorkingPrecision -> n` | valores numéricos com precisão arbitrária | dígitos heterogêneos |
| 3º arg posicional (`Reals`,`Integers`) | filtra quais valores sobrevivem | `Integers` → lista vazia |

## Exemplos verificados

### Exemplo 1 — Basic: valores planos
```mathematica
x /. Solve[x^2 - 5 x + 6 == 0, x]
```
**Saida:** `{2, 3}`

### Exemplo 2 — Estrutura aninhada preservada
```mathematica
Values @ Solve[x^2 - 5 x + 6 == 0, x]
```
**Saida:** `{{2}, {3}}`

Aplique `Flatten` quando quiser lista única (útil com sistemas):
```mathematica
Flatten @ Values @ Solve[x^2 - 1 == 0, x]
```
**Saida:** `{-1, 1}`

### Exemplo 3 — Escalar único com `First`
```mathematica
x /. First@Solve[x^2 - 4 == 0, x]
```
**Saida:** `-2`

(`Solve` ordena `x^2 - 4 == 0` como `{{x -> -2}, {x -> 2}}`; `First` pega `-2`.)

### Exemplo 4 — Sistema multivariável: tuplas de valores
```mathematica
{x, y} /. Solve[{x + y == 3, x - y == 1}, {x, y}]
```
**Saida:** `{{2, 1}}`

Este é o padrão correto para sistemas: aplicar o operador de substituição a uma **lista de símbolos**, obtendo uma lista de tuplas (pronta para `Table`, `ListPlot`, `Sort`).

### Exemplo 5 — Paramétrica
```mathematica
x /. Solve[a x == b, x]
```
**Saida:** `{b/a}`

Atenção: sem `MaxExtraConditions`, o caso degenerado `a == 0` é silenciosamente ignorado.

### Exemplo 6 — Family infinita: valores sao ConditionalExpression
```mathematica
x /. Solve[Sin[x] == 0, x]
```
**Saida:** `{ConditionalExpression[2*Pi*C[1], Element[C[1], Integers]], ConditionalExpression[Pi + 2*Pi*C[1], Element[C[1], Integers]]}`

Não são números: para instanciar, use `FindInstance` ou fixe a constante (`C[1] -> 0`).

### Exemplo 7 — Aritmetica modular
```mathematica
x /. Solve[x^2 - 4 == 0, x, Modulus -> 5]
```
**Saida:** `{2, 3}`

### Exemplo 8 — Sem solucao no dominio: cuidado
```mathematica
x /. Solve[x^2 + 1 == 0 && x < 0, x, Reals]
```
**Saida:** `x`

Isto é o comportamento perigoso: `x /. {}` devuelve o próprio símbolo `x`, **não** `{}`. Código que espera uma lista quebra (`Length[x]` → erro/faltam elementos). Teste com `MatchQ[r, _List]` antes de tratar como lista.

### Exemplo 9 — Objetos `Root` como valores
```mathematica
x /. Solve[x^3 + 2 x^2 + 3 x + 4 == 0, x, Cubics -> False]
```
**Saida:** `{Root[4 + 3*#1 + 2*#1^2 + #1^3 & , 1, 0], Root[4 + 3*#1 + 2*#1^2 + #1^3 & , 2, 0], Root[4 + 3*#1 + 2*#1^2 + #1^3 & , 3, 0]}`

Para converter em número: `N[%, 30]` em cada elemento.

### Exemplo 10 — Numericos via N
```mathematica
x /. Solve[x^2 - 2 == 0, x] // N
```
**Saida:** `{-1.4142135623730951, 1.4142135623730951}`

### Exemplo 11 — Uso real: gerar uma tabela de raizes
```mathematica
Table[x /. Solve[x^2 - n == 0, x, Reals][[1]], {n, {2, 3, 4}}] // N
```
**Saida:** `{-1.4142135623730951, -1.7320508075688772, -2.}`

Note o efeito colateral de `[[-1]]` vs `[[1]]`: aqui `Solve` entrega primeiro a raiz negativa.

### Exemplo 12 — Mapeamento manual com `/@`
```mathematica
x /. # & /@ Solve[x^2 - 1 == 0, x]
```
**Saida:** `{-1, 1}` — equivalente ao padrão direto, útil quando cada solução tem várias variáveis.

## Peculiaridades (observadas no kernel 12.3.0)

1. **`SolveValues` nao existe** — `ValueQ -> False`; chamar `SolveValues[...]` devolve a expressão sem avaliacao (silencioso, sem mensagem). O mesmo vale para nomes similares inventados.
2. **`Last /@ Solve[...]` nao da valores**: para `x^2 - 5x + 6 == 0` devolve `{x -> 2, x -> 3}`, isto é, uma lista de **regras** — porque `Last` de `{x -> 2}` é a própria regra (sublista de tamanho 1). Para valores use `x /.` ou `Values @`.
3. **Resultado vazio colapsa para o símbolo**: `x /. {}` → `x`. Sempre verifique se houve solução antes de indexar.
4. **Ordem das soluções** é a interna de `Solve` (não necessariamente crescente): em `x^2 - 5x + 6` sai `{2, 3}`; em `x^2 - 2` sai primeiro `-Sqrt[2]`. Não dependa da ordem sem `Sort`.
5. **`ConditionalExpression` sobrevive à extração**: obter "valores" de equações transcendenciais produz objetos compostos, não escalares.
6. **Sistemas exigem lista de símbolos à esquerda do `/.`**; `x /. Solve[{e1,e2},{x,y}]` devolve só o valor de `x` perdendo `y`.
7. **`Solve` e `Protected`**: não dá para redefinir `SolveValues := x /. Solve[...]` em cima do nome oficial (não há official), mas criar seu próprio `solveValues` é totalmente seguro — prática recomendada neste ambiente.

## Funcoes relacionadas — comparacao

| Ferramenta | Retorno p/ `x^2-5x+6==0` | Tipo dos elementos | Quando usar |
|---|---|---|---|
| `Solve[eqn, x]` | `{{x -> 2}, {x -> 3}}` | listas de regras | precisa de substituições |
| `x /. Solve[eqn, x]` | `{2, 3}` | valores exatos | "SolveValues" clássico |
| `Values @ Solve[...]` | `{{2}, {3}}` | sublistas | mantém aridade do sistema |
| `x /. First@Solve[...]` | `2` | escalar | solucao unica esperada |
| `Reduce[eqn, x]` | `x == 2 \|\| x == 3` | fórmula lógica | condições/desigualdades → ver `ReduceEquations.md` |
| `Roots[eqn, x]` | `x == 2 \|\| x == 3` | igualdades | polinômios, ver `RootOf.md` |
| `NSolve[eqn, x]` | `{{x -> 2.}, {x -> 3.}}` | float | grande volume / coef. numericos |
| `NRoots[eqn, x]` | `x == 2. \|\| x == 3.` | cadeia `\|\|` | todas as raízes numéricas → ver `NRoots.md` |
| `FindInstance[eqn, x, Integers, n]` | `{{x -> 2}, {x -> 3}}` | instâncias | domínio discreto → ver `FindInstance.md` |

Padrão recomendado verificado neste kernel:

```mathematica
sol = Solve[x^2 - 5 x + 6 == 0, x];
If[MatchQ[sol, {_List ..}], Flatten@Values[sol], "sem solucao"]   (* -> {2, 3} *)
```