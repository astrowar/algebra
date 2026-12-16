# ComplexExpand — separação em partes real e imaginária assumindo variáveis reais

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/ce.wls`, `wls_work/ce2.wls`, `wls_work/ce3.wls`, `wls_work/ce4.wls`, `wls_work/ce5.wls`, `wls_work/vq4.wls`. Todas as saídas são de execução real; formas exatas foram obtidas com `ToString[expr, InputForm]` para não perder sobrescritos da formatação 2D.

---

## O que faz

`ComplexExpand[expr]` reescreve expressões contendo `Re`, `Im`, `Abs`, `Arg`, `Conjugate`, `Sign` e funções trigonométricas/exponenciais de argumento complexo em termos das **partes real e imaginárias** das variáveis — assumindo, por padrão, que **todos os símbolos são reais**.

É a ferramenta usada quando você tem algo como `Abs[x + I y]` ou `Conjugate[a + I b]` e quer a forma algébrica `Sqrt[x^2+y^2]`, `a - I b`. Sem ela, o kernel devolve essas construções intactas (pois não conhece domínio).

Contraste verificado: `Simplify[Conjugate[x + I y]]` → `Conjugate[x] - I*Conjugate[y]` (preserva conjugados), enquanto `ComplexExpand[Conjugate[x + I y]]` assume realidade e produz a forma expandida correspondente.

## Sintaxe e tipos

| Forma | Semântica | Retorno |
|---|---|---|
| `ComplexExpand[expr]` | todos os símbolos considerados **reais** | expressão em Re/Im/Abs/… resolvida |
| `ComplexExpand[expr, TargetFunctions -> {…}]` | restringe o conjunto de funções alvo | idem (ou inalterada, vide abaixo) |
| `ComplexExpand[expr, {v1, v2, …}]` | marca `v1,…` como **potencialmente complexas** (não reais) | forma completa com `Re[vi]`, `Im[vi]` |
| `ComplexExpand[]` | — | `General::argct: ComplexExpand called with 0 arguments.` + devolve `ComplexExpand[]` |

O segundo argumento posicional é uma **lista de variáveis**, não uma opção — daí a diferença de mensagens de erro entre as formas inválidas (tabela adiante).

## Opções — `Options[]` + invalidos

```mathematica
Options[ComplexExpand]
(* -> *) {TargetFunctions -> {Re, Im, Abs, Arg, Conjugate, Sign}}
```

### `TargetFunctions`

Valor padrão é a lista completa acima. Verificações reais:

```mathematica
ComplexExpand[Abs[x + I y], TargetFunctions -> {Re, Im}]   (* -> *) Sqrt[x^2 + y^2]
ComplexExpand[Abs[x + I y], TargetFunctions -> {Abs}]      (* -> *) Abs[x + I*y]   (inalterada!)
ComplexExpand[Sin[x + I y], TargetFunctions -> {Re, Im}]   (* -> *) Cosh[y]*Sin[x] + I*Cos[x]*Sinh[y]
```

Ou seja: restringir o alvo pode **impedir** a expansão (o caso `{Abs}` devolve a entrada). Isso não é um erro, apenas uma restrição respeitada — cuidado em pipelines que fixam `TargetFunctions`.

Invalidos verificados (mensagens literais):

| Chamada | Mensagem real | Resultado |
|---|---|---|
| `ComplexExpand[]` | `General::argct: ComplexExpand called with 0 arguments.` | `ComplexExpand[]` |
| `ComplexExpand[Sin[x], TargetFunctions -> {Foo}]` | `ComplexExpand::exf: Value of option TargetFunctions -> {Foo} does not contain any of the allowed functions {Re, Im, Abs, Arg, Conjugate, Sign}.` | expressão devolvida sem mudança |
| `ComplexExpand[e, Foo -> 1]` | tratado como 2º argumento posicional (lista de variáveis) ⇒ símbolo `Foo->1` é ignorado na prática | expr inalterada, sem mensagem observada |

Note a assimetria: `TrigExpand`/`FunctionExpand`/`PowerExpand` emitem `::optx` para opções desconhecidas; aqui a posição 2 é posicional, logo não há `::optx`.

## Exemplos verificados

### 1 — Módulo de número complexo simbólico

```mathematica
ComplexExpand[Abs[x + I y]]
```

**Saída:** `Sqrt[x^2 + y^2]`

### 2 — Conjugado

```mathematica
ComplexExpand[Conjugate[a + I b]]
```

**Saída:** `a - I*b`

E aninhamento cancela: `ComplexExpand[Conjugate[Conjugate[x + I y]]]` → `x + I*y`.

### 3 — Potência: parte real e imaginária separadas

```mathematica
{ComplexExpand[Re[(a + I b)^2]], ComplexExpand[Im[(a + I b)^2]], ComplexExpand[Re[(a + I b)^3]]}
```

**Saídas:** `a^2 - b^2`, `2*a*b`, `a^3 - 3*a*b^2`

Este é o uso canônico (De Moivre algébrico). Note que expoente inteiro funciona; para expoente simbólico veja o exemplo 6.

### 4 — Módulo de potência

```mathematica
{ComplexExpand[Abs[(x + I y)^3]], ComplexExpand[Abs[(x + I y)^n]]}
```

**Saídas:** `x^2*Sqrt[x^2 + y^2] + y^2*Sqrt[x^2 + y^2]` e `(x^2 + y^2)^(n/2)`

Curiosidade: com expoente 3 o resultado vem *expandido* (`x^2 Sqrt[...] + y^2 Sqrt[...]`) e não fatorado como `(x²+y²)^(3/2)`; use `Simplify` para compactar.

### 5 — Trigonométrica de argumento complexo

```mathematica
ComplexExpand[Sin[x + I y]]
```

**Saída:** `Cosh[y]*Sin[x] + I*Cos[x]*Sinh[y]`

```mathematica
ComplexExpand[Tan[x + I y]]
```

**Saída:** `Sin[2*x]/(Cos[2*x] + Cosh[2*y]) + (I*Sinh[2*y])/(Cos[2*x] + Cosh[2*y])`

Aqui a função usa arco-duplo internamente (aparecem `2x`, `2y`) — comportamento único, nenhuma outra função da série produz essa forma.

### 6 — Funções que NÃO se expandem (silêncio intencional)

```mathematica
{ComplexExpand[Arg[a + I b]], ComplexExpand[Sign[a + I b]], ComplexExpand[Sign[x]],
 ComplexExpand[Abs[f[w]]], ComplexExpand[Conjugate[f[x] + g[I y]]]}
```

**Saídas:** `Arg[a + I*b]`, `Sign[x + I*y]`, `Sign[x]`, `Sqrt[f[w]^2]`, `f[x] + g[I*y]`

Três conclusões práticas:

- `Arg` e `Sign` nunca são resolvidos sem hipóteses (ficam intactos);
- `Abs[f[w]]` → `Sqrt[f[w]^2]`: a função troca `Abs` por raiz **sem** garantia de valideade (mesma família de risco de `PowerExpand`);
- funções opacas (`f`, `g`) bloqueiam a expansão do `Conjugate`.

### 7 — Variáveis marcadas como complexas

```mathematica
{ComplexExpand[Abs[z]], ComplexExpand[Abs[z], {z}], ComplexExpand[Sin[x + I y], {y}]}
```

**Saídas:**

- `Sqrt[z^2]` — `z` assumido real, então `Abs[z] = Sqrt[z^2]`
- `Sqrt[Im[z]^2 + Re[z]^2]` — com `{z}` o símbolo passa a ser tratado como potencialmente complexo
- `Cosh[Re[y]]*Sin[x - Im[y]] + I*Cos[x - Im[y]]*Sinh[Re[y]]` — `y` complexa, `x` segue real

Este é o ponto semanticamente mais importante da função: a **lista posicional identifica variáveis que NÃO devem ser assumidas reais**. Comparação adicional verificada:

```mathematica
ComplexExpand[Exp[x + I y], {x}]
(* -> *) E^Re[x]*Cos[y + Im[x]] + I*E^Re[x]*Sin[y + Im[x]]
ComplexExpand[Exp[x + I y], {x, y}]
(* -> *) E^(-Im[y] + Re[x])*Cos[Im[x] + Re[y]] + I*E^(-Im[y] + Re[x])*Sin[Im[x] + Re[y]]
```

### 8 — Expressões já contendo Re/Im

```mathematica
ComplexExpand[Re[x] + Im[y]]
```

**Saída:** `x`

Porque `Re[x] → x` e `Im[y] → 0` sob a hipótese padrão de realidade. É uma forma rápida de "limpar" projeções redundantes.

### 9 — Numérico permanece numérico

```mathematica
ComplexExpand[Abs[1. + 2. I]]
```

**Saída:** `2.23606797749979`

Sem surpresa, mas útil como sanidade: números flutuantes não ganham `Re`/`Im`.

### 10 — Combinações úteis

```mathematica
{ComplexExpand[TrigToExp[Cos[a + I b]]], ComplexExpand[Sqrt[x^2 + y^2]]}
```

**Saídas:** `Cos[a]/(2*E^b) + (E^b*Cos[a])/2 + I*(Sin[a]/(2*E^b) - (E^b*Sin[a])/2)` e `Sqrt[x^2 + y^2]` (intacta).

O primeiro mostra o padrão recomendado para separar partes real/imaginárias de soluções de EDO: exponencial → complex-expand.

## Peculiaridades

1. **A hipótese é silenciosa e total.** Todo símbolo não listado é tratado como real, mesmo que isso seja falso no seu problema.
2. **`Abs` vira `Sqrt[·^2]`.** Em `Abs[f[w]]` o resultado é `Sqrt[f[w]^2]`, que só vale para `f[w]` real. Esse é exatamente o tipo de passo que `PowerExpand` faria sem pedir licença (ver `PowerExpand.md`).
3. **`Arg`/`Sign` exigem casos**: sem hipóteses ficam intactos; com listas de variáveis complexas também. Não espere forma piecewise automática.
4. **Restringir `TargetFunctions` pode congelar a saída** (exemplo `{Abs}`). Cheque sempre `ComplexExpand[e] === e` em pipelines automáticas.
5. **Funções opacas travam a expansão** (`f[x]`, `g[I y]`): não há identidade para elas. Solução: definir regras próprias antes.
6. **Tan gera arco-duplo**, alterando o espectro harmônico; se você compara coeficientes de Fourier, prefira `ComplexExpand` sobre `Exp[I n t]` diretamente.
7. **Zero argumentos gera `General::argct`** (tag genérica, não `ComplexExpand::argx`) — capture essa tag especificamente em wrappers.

## Funções relacionadas (verificadas com `ValueQ` / contexto)

Executado em `wls_work/vq4.wls`:

| Teste real | Resultado |
|---|---|
| `ValueQ[ComplexExpand]` | `False` (built-in) |
| `ValueQ[PowerExpand]`, `ValueQ[FunctionExpand]`, `ValueQ[TrigExpand]`, `ValueQ[TrigToExp]`, `ValueQ[ExpToTrig]`, `ValueQ[Refine]`, `ValueQ[FullSimplify]` | todos `False` |
| `Context[ComplexExpand]` | `` System` `` |
| `Context[ComplexExpandAll]` | `` Global` `` (**não existe**) |
| `MemberQ[Names["System`Trig*"], "TrigExpand"]` | `True` (`Names` devolve **strings**) |
| `(a = 1; ValueQ[a])` | `True`; `ValueQ[FooBar999]` → `False` |

Conclusão recorrente da série: `ValueQ[nome]` é `False` para built-ins porque eles não têm `DownValues`/`OwnValues`. Use `Context[nome] === "System`"` para existência e `ValueQ[chamada]` só para definições de usuário.

Vizinhos verificados e úteis:

- `Re`, `Im`, `Abs`, `Arg`, `Conjugate`, `Sign` — as funções-alvo (`ValueQ[Re]` → `False`, todas built-ins).
- `Simplify[Conjugate[x + I y]]` → `Conjugate[x] - I*Conjugate[y]` (mantém conjugados; sem hipótese de realidade).
- `Refine[Sqrt[x^2], x > 0]` → `x`; `FullSimplify[Sqrt[x^2], x > 0]` → `x`.
- `PowerExpand` — remove `(xy)^n`, `Log[xy]`, `Sqrt[x^2]` sem exigir realidade (armadilha documentada em `PowerExpand.md`).
- `TrigToExp` + `ComplexExpand` — pipeline para exponenciais complexas.

Arquivos relacionados: `PowerExpand.md`, `TrigToExp.md`, `ExpToTrig.md`, `FunctionExpand.md`, `TrigExpand.md`.