# PowerExpand — identidade de potências/logaritmos SEM verificação de domínio

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/pe.wls`, `wls_work/pe2.wls`, `wls_work/final.wls`, `wls_work/chk.wls`, `wls_work/vq4.wls`. Todas as saídas são de execução real.

---

## O que faz

`PowerExpand[expr]` aplica identidades de potências e logaritmos **ignorando restrições de ramo/domínio**:

- `(x y)^n → x^n y^n`
- `(x^n)^m → x^(n m)`
- `Log[x y] → Log[x] + Log[y]`
- `Log[x/y] → Log[x] - Log[y]`
- `Log[x^n] → n Log[x]`
- `Sqrt[x^2] → x`  ← **o caso perigoso**

Matematicamente todas essas igualdades valem apenas sob condições (`x,y > 0`, `n` inteiro, etc.). `PowerExpand` é um operador deliberadamente "otimista": ele transforma para que você possa manipular algebraicamente, e a responsabilidade de verificar o domínio é sua.

## ⚠ A armadilha principal: `Sqrt[x^2] → x` sem assumptions

Executado literalmente em `wls_work/pe.wls` / `pe2.wls`:

```mathematica
PowerExpand[Sqrt[x^2]]
(* -> *) x
```

Isso está errado para `x < 0`: `Sqrt[x^2] = |x|`. Demonstração numérica com substituição posterior:

```mathematica
{PowerExpand[Sqrt[a^2]] /. a -> -3, Sqrt[(-3)^2]}
(* -> *) {-3, 3}      (* contradição direta! *)
```

O mesmo acontece com logaritmos e potências fracionárias:

```mathematica
{PowerExpand[Log[a b]] /. {a -> -1, b -> -1}, Log[(-1) (-1)]}
(* -> *) {(2*I)*Pi, 0}          (* Log[-1]+Log[-1] = 2 I Pi, mas Log[1] = 0 *)

{PowerExpand[(x y)^(1/2)] /. {x -> -1, y -> -1}, N[((-1) (-1))^(1/2)]}
(* -> *) {-1, 1.}               (* raiz de produto vs produto de raízes *)
```

Três contraexemplos concretos, todos executados. Consequência prática: **jamais** use `PowerExpand` como passo final; se o resultado alimenta cálculo numérico ou verificação de igualdade, valide antes.

### Como obter o resultado correto (três caminhos verificados)

```mathematica
PowerExpand[Sqrt[x^2], Assumptions -> Element[x, Reals]]   (* -> *) Abs[x]
PowerExpand[Sqrt[x^2], Assumptions -> x > 0]               (* -> *) x
Refine[Sqrt[x^2], x > 0]                                  (* -> *) x
FullSimplify[Sqrt[x^2], x > 0]                            (* -> *) x
Simplify[Sqrt[x^2], Assumptions -> x > 0]                 (* -> *) x
PowerExpand[Sqrt[a^2 b^2], Assumptions -> a > 0 && b > 0] (* -> *) a*b
```

Ou seja: passando `Assumptions -> Element[x, Reals]` o próprio `PowerExpand` devolve `Abs[x]` — a forma matematicamente correta para reais. Esse é o uso recomendado da opção.

Também verificado: hipóteses globais funcionam quando a opção fica no padrão `Automatic`:

```mathematica
$Assumptions = a > 0;
PowerExpand[Sqrt[a^2]]     (* -> *) a
$Assumptions = Automatic;
```

E o caso-limite extremo, com hipótese falsa, produz uma forma de corte de ramo explicitamente branqueada:

```mathematica
PowerExpand[Sqrt[x^2], Assumptions -> False]
(* mensagem: $Assumptions::fas: Warning: one or more assumptions evaluated to False. *)
(* -> *) E^(I Pi Floor[1/2 - Arg[x]/Pi]) x
```

(`Floor`/`Arg` explícitos: é assim que o kernel codifica `|x|` em termos de argumento complex.)

## Sintaxe e tipos

| Forma | Tipo | Retorno |
|---|---|---|
| `PowerExpand[expr]` | expressão | identidades aplicadas sem domínio |
| `PowerExpand[expr, Assumptions -> assump]` | booleano | expansão consciente do domínio (`Abs` aparece quando cabível) |
| `PowerExpand[]` | — | `PowerExpand::argt: PowerExpand called with 0 arguments; 1 or 2 arguments are expected.` + devolve `PowerExpand[]` |

## Opções — `Options[]` + invalidos

```mathematica
Options[PowerExpand]      (* -> *) {Assumptions -> Automatic}
Options[FunctionExpand]   (* -> *) {Assumptions -> $Assumptions}
Options[ComplexExpand]    (* -> *) {TargetFunctions -> {Re, Im, Abs, Arg, Conjugate, Sign}}
Options[TrigExpand]       (* -> *) {}
```

Nota sobre o padrão: `Automatic` em `PowerExpand` significa "use `$Assumptions` se definida"; em `FunctionExpand` o padrão é literalmente `$Assumptions`. Comportamento observado é o mesmo nas duas (hipótese global é respeitada).

Invalidos verificados:

| Chamada | Mensagem real | Resultado |
|---|---|---|
| `PowerExpand[]` | `PowerExpand::argt: PowerExpand called with 0 arguments; 1 or 2 arguments are expected.` | `PowerExpand[]` |
| `PowerExpand[Sin[x], Foo -> 1]` | `PowerExpand::optx: Unknown option Foo in PowerExpand[Sin[x], Foo -> 1].` | expressão intacta |
| `PowerExpand[Sqrt[x^2], Assumptions -> False]` | `$Assumptions::fas: Warning: one or more assumptions evaluated to False.` | forma com `Arg`/`Floor` (expansão aplicada!) |
| `PowerExpand[e, Method -> 1]` | tratado como 2º arg posicional ⇒ erro de aridade/análise | expr intacta |

Comparação de tags nesta série: `::optx` (`TrigExpand`, `FunctionExpand`, `PowerExpand`) vs `::argx` (`TrigToExp`, `ExpToTrig`, `TrigFactor`) vs `General::argct` (`ComplexExpand`) vs `::argb` (`Map`, `Apply`). Wrappers robustos devem capturar todas.

## Exemplos verificados

### 1 — Produto elevado a expoente inteiro

```mathematica
{PowerExpand[(x y)^3], PowerExpand[(x y)^n], PowerExpand[(x y)^(-1)]}
```

**Saídas:** `x^3*y^3`, `x^n*y^n`, `1/(x*y)`

O terceiro caso mostra queexpoente negativo também é distribuído (sem gerar `Times[x^-1, y^-1]`, mas mantendo a fração).

### 2 — Logaritmo de produto e quociente

```mathematica
{PowerExpand[Log[x y]], PowerExpand[Log[a/b]]}
```

**Saídas:** `Log[x] + Log[y]`, `Log[a] - Log[b]`

Ambos inválidos para negativos/genéricos complexos (ver armadilha acima).

### 3 — Logaritmo de potência

```mathematica
PowerExpand[Log[x^n]]
```

**Saída:** `n*Log[x]`

Válido só para `x > 0` ou `n ∈ Integers`.

### 4 — Aninhamento de potências

```mathematica
PowerExpand[((x y)^2)^3]
```

**Saída:** `x^6*y^6`

Aqui o resultado é seguro porque os expoentes são inteiros — caso ideal para `PowerExpand`.

### 5 — Base literalmente negativa (não expandida!)

```mathematica
{PowerExpand[((-2) y)^3], PowerExpand[Log[(-2)^3]]}
```

**Saídas:** `-8*y^3` e `I*Pi + 3*Log[2]`

Observações: números literais são avaliados antes (`(-2)^3 → -8`), então o `Log` recebe `-8` e devolve a forma canônica com `I Pi` (ramo principal). Isto é: `PowerExpand` não "conserta" constantes já avaliadas.

### 6 — Expoente irracional

```mathematica
PowerExpand[(2 x)^Sqrt[2]]
```

**Saída:** `2^Sqrt[2]*x^Sqrt[2]`

Distribuído sem checagem; para `x < 0` isto sai do ramo principal. Comparação: `PowerExpand[(a b)^(1/3), Assumptions -> a > 0 && b > 0]` → `(a*b)^(1/3)` — com hipóteses positivas o kernel **não** distribui expoente fracionário de base composta nesse teste, diferentemente do caso `(x y)^n`.

### 7 — Dentro de soma/integral

```mathematica
{PowerExpand[Sum[(i x)^2, {i, 1, 3}]], PowerExpand[Integrate[(x y)^2, x]]}
```

**Saídas:** `14*x^2` e `(x^3*y^2)/3`

Uso legítimo: distribuir `y^2` antes de integrar/sumar. Aqui o risco é baixo porque os expoentes são inteiros.

### 8 — Idempotência e casos-fixos

```mathematica
{PowerExpand[x^3 y^3], Simplify[PowerExpand[(x y)^n] === x^n y^n], PowerExpand[Abs[x^2]]}
```

**Saídas:** `x^3*y^3` (já expandido), `True`, `Abs[x]^2`

Note o último: `Abs[x^2]` → `Abs[x]^2`, distribuição segura (nem `PowerExpand` toca `Abs`).

### 9 — Diferença crucial entre as duas formas de chamada

```mathematica
{PowerExpand[Sqrt[x^2]], PowerExpand[Sqrt[x^2], Assumptions -> Element[x, Reals]]}
```

**Saídas:** `x` e `Abs[x]`

Este par é o resumo operacional da função: **com** hipótese de realidade você obtém `Abs[x]`; **sem** ela você obtém `x` (errado para `x<0`).

### 10 — Uso em contexto de equação

```mathematica
Solve[(x y)^2 == 4, x]
```

**Saída:** `{{x -> -2/y}, {x -> 2/y}}`

Para chegar a isso via `PowerExpand` seria `(x^2 y^2 == 4)` — caminho mais arriscado; prefira `Solve` direto. Registrado aqui para mostrar que `PowerExpand` raramente é necessário em álgebra elementar.

## Peculiaridades

1. **É o operador menos seguro da série.** Cada identidade aplicada é uma desequalização de domínio. Trate `PowerExpand` como ferramenta de *inspeção*, nunca de *cálculo final*.
2. **`Assumptions` muda o resultado de forma radical** (`x` vs `Abs[x]`). Use sempre `Assumptions -> Element[var, Reals]` quando trabalhar sobre ℝ.
3. **Hipótese `False` não aborta**: gera `$Assumptions::fas` e ainda produz a forma com `Arg`/`Floor`.
4. **Constantes já avaliadas escapam** (`((-2) y)^3 → -8 y^3`): quem decide é a avaliação padrão, não `PowerExpand`.
5. **Não distribui sobre `Abs`** nem remove `Conjugate`.
6. **Expoente fracionário com hipótese positiva pode não distribuir** (teste `(a b)^(1/3)`), ao contrário de expoente simbólico genérico `n` — comportamento assimétrico documentado nos exemplos 1 e 6.
7. **Alternativa segura**: `Simplify`/`FullSimplify` com `Assumptions`, ou `Refine`. Ambos preservam correção; `PowerExpand` não.

## Funções relacionadas (verificadas com `ValueQ` / contexto)

Executado em `wls_work/vq4.wls`:

| Teste real | Resultado |
|---|---|
| `ValueQ[PowerExpand]` | `False` (built-in sem definições de usuário) |
| `ValueQ[ComplexExpand]`, `ValueQ[FunctionExpand]`, `ValueQ[Refine]`, `ValueQ[FullSimplify]`, `ValueQ[Simplify]`, `ValueQ[Assumptions]` | todos `False` |
| `Context[PowerExpand]` | `` System` `` |
| `Context[PowerExpandRules]` | `` Global` `` (**não existe**) |
| `(a = 1; ValueQ[a])` | `True`; `ValueQ[FooBar999]` → `False` |

Padrão da série: built-ins dão `ValueQ[...] == False`; existência real verifica-se por `Context[nome] === "System`"` ou `MemberQ[Names["System`P*"], "PowerExpand"]` (comparando **strings**, pois `Names` devolve strings).

Vizinhos verificados e úteis:

- `ComplexExpand[Abs[x + I y]]` → `Sqrt[x^2 + y^2]` — versão *correta* (assume realidade declarada) do análogo com módulos.
- `Refine[Sqrt[x^2], x > 0]` → `x`; `FullSimplify[Sqrt[x^2], x > 0]` → `x`; `Assuming[x > 0, Sqrt[x^2]]` → `Sqrt[x^2]` (ignora!).
- `FunctionExpand[Gamma[1/2]]` → `Sqrt[Pi]`; `FunctionExpand[Zeta[-1]]` → `-1/12`.
- `Log[E^x]`, `Simplify[Log[E^x]]` — caminhos controlados para logs de exponenciais.
- `TrigToExp`/`ExpToTrig` antes de `PowerExpand` quando há `E^(I x)` envolvido (potência de exponencial é o caso onde `PowerExpand` realmente ajuda).

Arquivos relacionados: `ComplexExpand.md`, `FunctionExpand.md`, `TrigToExp.md`, `ExpToTrig.md`, `TrigExpand.md`.