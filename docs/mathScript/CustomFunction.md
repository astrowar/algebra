# CustomFunction

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/cfn.wls`, `cfn2.wls`, `ex2.wls`. Toda saída é literal (`Short[expr, n]` para truncar).

## Status da operação: NÃO EXISTE

```mathematica
ValueQ[CustomFunction]
Names["*ustomFunction*"]
Names["Custom*"]        (* kernel limpo *)
```

**Saídas:** `False`, `{}`, `{}` (para `Custom*` num kernel antes de qualquer probe).

Não há símbolo `CustomFunction`. A WL cobre o conceito com um conjunto rico de primitives: `Function` (formas explícita e pura), padrões com `SetDelayed` (`:=`), memoização, closures/currying via `Function` aninhada, e funções compiladas com `Compile`.

## O que faz (conceito → equivalente real)

Definir uma função personalizada — parâmetros, corpo, e opcionalmente otimização:

| Intenção | Primitive WL |
|---|---|
| função anônima | `Function[x, corpo]` ou pure function `(corpo &)` com slots `#`, `#2`, `#3` |
| função nomeada com padrão | `f[x_] := corpo` |
| função nomeada sem padrão | `f = Function[x, corpo]` / `f[x] := corpo` |
| memoização | `f[n_] := f[n] = corpo` |
| closure / curry | `Function` retornando `Function` |
| função compilada | `Compile[{{x, _Real}}, corpo]` |
| família de funções | `Array[f, n]`, `Table[f[i], {i, n}]` |
| múltiplos valores de retorno | `Function` devolvendo lista / `Values` |

## Sintaxe e tipos

```mathematica
Function[x, body]                    (* explicita, um parametro *)
Function[{x, y}, body]               (* multiplos parametros *)
Function[{x}, body, Listable]        (* com option Listable/Mutable/... *)
(#^2 + 1 &)                         (* pure function; # == #1 *)
(#2 + 2 #1 &)                       (* slots numerados *)
f[x_] := body                        (* SetDelayed com padrao *)
f[n_] := f[n] = body                 (* memoization *)
Compile[{{x, _Real}}, body]          (* funcao compilada *)
Compile[{{x, _Real, 1}}, body]       (* argumento vetorial *)
Curry: curry[a_, b_] := Function[x, a x + b]
```

Tipos: em `Function`, os parâmetros são símbolos; no corpo valem as regras normais de avaliação (com `HoldAllProperties` interno que protege slots). Em `Compile`, cada parâmetro precisa de especificação de tipo (`_Real`, `_Integer`, `_Complex`, `_Real, 1` para vetor rank-1). Pure functions usam `Slot` (`#`) — atenção: dentro de `Function` aninhada os slots se referem à função mais interna.

## Opções

`CustomFunction` não existe. Os equivalentes têm opções verificáveis:

```mathematica
Options[Compile]
```

**Saída (verificada):**

```
{CompilationOptions -> Automatic, CompilationTarget :> $CompilationTarget,
 Parallelization -> Automatic, RuntimeAttributes -> {}, RuntimeOptions -> Automatic}
```

- **`RuntimeAttributes -> {}`**: atributos runtime da função compilada (ex.: `Listable`). Verificado: `Compile[{{x,_Real}}, x^2, RuntimeAttributes -> Listable][{2., 3.}]` → `{4., 9.}`.
- **`CompilationTarget -> $CompilationTarget`**: `"WVM"` (bytecode) ou `"C"` (requer compilador externo; indisponível em alguns ambientes wolframscript).
- **`Parallelization`**, **`RuntimeOptions`**, **`CompilationOptions`**: controle de execução.

Para `Function` como objeto, as "opções" são flags posicional/final: `Function[{x}, x^2, Listable]` (verificado: aplicado a `{1,2,3}` → `{1, 4, 9}`).

## Exemplos verificados

### Exemplo 1 — Function explícita

```mathematica
Function[x, x^2 + 1][3]
```

**Saída:** `10`

### Exemplo 2 — pure function com slot

```mathematica
(#^2 + 1 &)[3]
```

**Saída:** `10`

Equivalente ao Exemplo 1, sintaxe mínima.

### Exemplo 3 — definição nomeada com padrão

```mathematica
myf[x_] := x^2 + 1;
myf[4]
```

**Saída:** `17`

Forma clássica: `x_` (`Blank`) casa com qualquer valor.

### Exemplo 4 — memoização

```mathematica
mf[n_] := mf[n] = Fibonacci[n];
Last@{mf[10], mf[25]}
```

**Saída:** `75025`

Inspeção das regras criadas:

```mathematica
Definition[mf]
```

**Saída:**

```
mf[10] = 55
mf[25] = 75025
mf[n_] := mf[n] = Fibonacci[n]
```

Note a ordem: as regras memoizadas (com valores concretos) ficam **antes** da regra geral — é assim que a memoização funciona.

### Exemplo 5 — Compile básico

```mathematica
cf = Compile[{{x, _Real}}, Sin[x]^2 + x];
cf[1.5]
```

**Saída:** `2.4949962483002226`

### Exemplo 6 — inspeção do objeto compilado

```mathematica
Head[cf] // InputForm
```

**Saída:** `InputForm[CompiledFunction]`

Funções compiladas têm head próprio, distinguíveis das interpretadas.

### Exemplo 7 — múltiplos parâmetros e slots numerados

```mathematica
Function[{a, b, c}, a + 2 b + 3 c][1, 2, 3]
```

**Saída:** `14` (`1 + 4 + 9`)

Com pure functions os equivalentes são `#1`, `#2`, `#3`.

### Exemplo 8 — flag Listable em Function

```mathematica
Function[{x}, x^2, Listable][{1, 2, 3}]
```

**Saída:** `{1, 4, 9}`

Distribuição automática sobre listas — sem precisar de `Map`.

### Exemplo 9 — composição de duas custom functions

```mathematica
Composition[(#^2 &), (# + 1 &)][3]
```

**Saída:** `16`

Ver também `ComposeFunctions.md`: custom functions compõem normalmente.

### Exemplo 10 — closure / currying

```mathematica
curry[a_, b_] := Function[x, a x + b];
curry[2, 3][10]
```

**Saída:** `23` (`2·10 + 3`)

A closure captura `a` e `b` do ambiente de definição — comportamento verificado.

### Exemplo 11 — Compile com variável local tipada incorretamente (erro verificado)

```mathematica
Compile[{{n, _Integer}}, Module[{{s, _Integer, 0}, i}, Do[s += i, {i, n}]; s]][10]
```

**Mensagens registradas:** `Module::lvsym` ("Local variable specification {{s, _Integer, 0}, i} contains {s, _Integer, 0}, which is not a symbol or an assignment to a symbol") e depois `CompiledFunction::cfse` / `cfex` (não conseguiu terminar a avaliação compilada, voltando à interpretada).

Lição prática: dentro de `Compile`, variáveis locais devem ser **símbolos simples** (tipagem vai na lista de parâmetros, não em `Module`). Formas corretas: `Module[{s = 0, i}, ...]` ou declarar o acumulador como parâmetro auxiliar.

### Exemplo 12 — Compile vetorial

```mathematica
Compile[{{x, _Real, 1}}, Sin[x], Listable][{0., Pi/2}]
```

**Saída:** `{0., 1.}`

Peculiaridade verificada: passar `Listable` como terceiro argumento *de compile* gerou `Compile::ctyps` ("Invalid subexpression type specification Listable"), mas o resultado vetorial saiu correto porque `_Real, 1` já torna a função vetorizada. Para atributos runtime use `RuntimeAttributes -> Listable`.

### Exemplo 13 — timing trivial

```mathematica
First@Timing[Nest[Identity, 1, 1]]
```

**Saída:** `0.`

Base mínima para benchmarking de funções personalizadas vs compiladas (`AbsoluteTiming` é a variante recomendada em código real).

## Peculiaridades

1. **Slots e escopo aninhado** (verificado): `Function[x, Function[y, x + y]][1, 2]` → `Function[y$, 1 + y$]` — o `x` externo foi resolvido para `1`, enquanto `y` virou a local `y$`. Já `(Function[y, # + 1 &])[5]` → `#1 + 1 &`: dentro da função interna o slot `#` pertence à ela, não à externa. Use nomes explícitos ou `With`/`Block` quando aninhar.
2. **`:=` vs `=`**: `f[x_] = corpo` avalia o corpo **uma vez** (bom quando o corpo não depende do parâmetro simbólico); `f[x_] := corpo` reavalia sempre. Memoização usa `:=` com atribuição interna.
3. **Padrões muito gerais custam caro**: `f[x_] := ...` combina com tudo; use padrões restritos (`f[n_Integer]`, `f[x_?(NumericQ)]`) para despacho mais rápido.
4. **`Compile` exige tipos**; sem eles a função cai para avaliação interpretada com mensagens (`cfse`/`cfex`). Em ambientes wolframscript sem compilador C, `"C"` target pode falhar — o default `"WVM"` funciona.
5. **Memoização polui o namespace global**: `Definition[f]` acumula regras; em scripts longos, envolva em `Block[{f}, ...]` ou limpe com `ClearAll[f]`.
6. **Probe cria símbolos**: escrever `ValueQ[CustomFunction]` registra `Global`CustomFunction`. Ausência provada por `DownValues[CustomFunction] === {}` e `Names["System`Custom*"] → {}`.

## Funções relacionadas (verificação ValueQ)

Executado em lote (`cfn.wls`):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `Function` | `True` | construção formal de funções |
| `Compile` | `True` | funções compiladas, com opções reais |
| `SetDelayed` | `True` | operador `:=` |
| `Slot` | `True` | head de `#` nas pure functions |
| `SlotSequence` | `True` | head de `##` |
| `PureFunction` | `True` | head genérico de pure functions |
| `Composition` | `True` | compor custom functions |
| `Nest` / `NestList` | `True` | iterar funções personalizadas |
| `Through` | `True` | aplicar várias funções ao mesmo argumento |
| `Array` / `Table` | `True` | gerar famílias de funções |
| `ClearAll` | `True` | limpeza de regras memoizadas |
| `CustomFunction` | `False` | **o nome do enum não existe** |