# FunctionExpand — expansão de funções especiais em formas explícitas elementares

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/fe.wls`, `wls_work/fe2.wls`, `wls_work/misc2.wls`, `wls_work/final.wls`, `wls_work/vq4.wls`. Todas as saídas abaixo são de execução real.

---

## O que faz

`FunctionExpand[expr]` aplica identidades conhecidas para **funções especiais**, reduzindo ordens/graus/argumentos a formas mais elementares sempre que possível:

- ordens semientiras de Bessel → trigonométricas elementares;
- valores especiais de `Gamma`, `Zeta`, `Beta`;
- polinômios de Legendre/Gegbauer e harmônicos esféricos;
- alguns casos hipergeométricos fechados;
- fórmula de reflexão de `Gamma`.

Ele é o "simplificador de funções especiais" do núcleo. É **mais conservador** que `FullSimplify`: só reescreve quando existe uma identidade formal aplicável, sem busca por forma mais curta.

Importante: `FunctionExpand` **não** mexe em trigonométricas nem em exponenciais simples (verificado): `FunctionExpand[Sin[x]^2 + Cos[x]^2]` → `Cos[x]^2 + Sin[x]^2`; `FunctionExpand[Exp[I x]]` → `E^(I*x)`. Quem faz isso é `TrigReduce`/`TrigToExp`.

## Sintaxe e tipos

| Forma | Tipo | Retorno |
|---|---|---|
| `FunctionExpand[expr]` | expressão | expr expandida por identidades |
| `FunctionExpand[expr, Assumptions -> assump]` | hipótese booleana | idem com restrições de domínio |
| `FunctionExpand[{e1, e2, …}]` | lista | lista elementar (verificado: `{Sqrt[Pi], (Sqrt[2/Pi]*Sin[x])/Sqrt[x]}`) |
| `FunctionExpand[]` | zero args | `FunctionExpand::argt: FunctionExpand called with 0 arguments; 1 or 2 arguments are expected.` + devolve `FunctionExpand[]` |

## Opções — `Options[]` + invalidos

```mathematica
Options[FunctionExpand]   (* -> *)  {Assumptions -> $Assumptions}
Options[PowerExpand]      (* -> *)  {Assumptions -> Automatic}
Options[ComplexExpand]    (* -> *)  {TargetFunctions -> {Re, Im, Abs, Arg, Conjugate, Sign}}
Options[TrigExpand]       (* -> *)  {}
```

### `Assumptions` (única opção)

Padrão `$Assumptions`. Verificações reais:

```mathematica
FunctionExpand[BesselJ[n, x], Assumptions -> n > 0]     (* -> *) BesselJ[n, x]        (sem efeito)
FunctionExpand[Pochhammer[3, n], Assumptions -> IntegerQ[n]]
(* mensagem: FunctionExpand::fas: Warning: one or more assumptions evaluated to False. *)
(* resultado: Gamma[3 + n]/2  -- a identidade foi aplicada mesmo com uma hipotese falsa! *)
FunctionExpand[Gamma[1/2], Assumptions -> True]         (* -> *) Sqrt[Pi]
FunctionExpand[Gamma[n], Assumptions -> Element[n, Integers] && n > 0]  (* -> *) Gamma[n]
```

Lições práticas:

1. `Assumptions` aqui **não bloqueia** identidades: com hipótese avaliando `False` o kernel avisa (`::fas`) e ainda assim expande (`Pochhammer[3,n] → Gamma[3+n]/2`). Se quiser dependência real de domínio, use `Refine` ou `Piecewise` manualmente.
2. Para ordens simbólicas de Bessel não há expansão genérica: `BesselJ[n+1/2, x]` com `Assumptions -> n > 0` devolve `BesselJ[(1 + 2*n)/2, x]` — o kernel apenas normalizou o argumento `(1+2n)/2`. Ordens **numéricas** semientiras funcionam (exemplos 3–5 abaixo).

Invalidos verificados:

| Chamada | Mensagem real | Resultado |
|---|---|---|
| `FunctionExpand[]` | `FunctionExpand::argt: FunctionExpand called with 0 arguments; 1 or 2 arguments are expected.` | `FunctionExpand[]` |
| `FunctionExpand[Gamma[1/2], Foo -> 1]` | `FunctionExpand::optx: Unknown option Foo in FunctionExpand[Sqrt[Pi], Foo -> 1].` | expressão devolvida **intacta** (note que o `Gamma[1/2]` já havia sido avaliado a `Sqrt[Pi]` antes do erro de opção) |
| `FunctionExpand[e, Assumptions -> False]` | `FunctionExpand::fas` / `$Assumptions::fas` | expansão aplicada normalmente |

## Exemplos verificados

### 1 — Gama em meias-integeras

```mathematica
{FunctionExpand[Gamma[1/2]], FunctionExpand[Gamma[-(1/2)]], FunctionExpand[Gamma[7/2]]}
```

**Saídas:** `Sqrt[Pi]`, `-2*Sqrt[Pi]`, `(15*Sqrt[Pi])/8`

Consistência: `Gamma[7/2] = (5/2)(3/2)(1/2) Sqrt[Pi] = 15 Sqrt[Pi]/8`. ✔

Conversamente, argumentação simbólica **não** é expandida: `FunctionExpand[Gamma[n]]` → `Gamma[n]`; `FunctionExpand[Gamma[k + 1/2]]` → `Gamma[1/2 + k]`; `FunctionExpand[Gamma[n + 1]]` → `Gamma[1 + n]` (apenas reordenação).

### 2 — Fórmula de reflexão de Gama (identidade especial forte)

```mathematica
FunctionExpand[Gamma[n] Gamma[1 - n]]
```

**Saída:** `Pi*Csc[n*Pi]`

Verificada **sem** nenhuma hypothesis. Este é o caso mais impressionante da função: um produto transcendental colapsa em uma cosecante.

### 3 — Beta com argumentos racionais

```mathematica
{FunctionExpand[Beta[1/2, 1/3]], FunctionExpand[Beta[n, n]]}
```

**Saídas:** `(Sqrt[Pi]*Gamma[1/3])/Gamma[5/6]` e `(2^(1 - 2*n)*Sqrt[Pi]*Gamma[n])/Gamma[1/2 + n]`

Note que `Beta[1/2,1/3]` permanece parcialmente em termos de `Gamma` (não há valor fechado elementar), enquanto `Beta[n,n]` ganha a forma multiplicativa `2^(1-2n)`.

### 4 — Zeta em pontos especiais

```mathematica
{FunctionExpand[Zeta[0]], FunctionExpand[Zeta[-1]], FunctionExpand[Zeta[2]]}
```

**Saídas:** `-1/2`, `-1/12`, `Pi^2/6`

Valores clássicos (`ζ(0) = -1/2`, `ζ'`… aqui `ζ(-1) = -1/12`, `ζ(2) = π²/6`) obtidos diretamente — utilíssimo para checagens.

### 5 — Bessel de ordem semientira

```mathematica
{FunctionExpand[BesselJ[1/2, x]], FunctionExpand[BesselY[1/2, x]],
 FunctionExpand[BesselJ[3/2, x]], FunctionExpand[BesselY[-(1/2), x]],
 FunctionExpand[BesselI[1/2, x]]}
```

**Saídas:**

- `(Sqrt[2/Pi]*Sin[x])/Sqrt[x]`
- `-((Sqrt[2/Pi]*Cos[x])/Sqrt[x])`
- `(Sqrt[2/Pi]*(-Cos[x] + Sin[x]/x))/Sqrt[x]`
- `(Sqrt[2/Pi]*Sin[x])/Sqrt[x]`
- `(Sqrt[2/Pi]*Sinh[x])/Sqrt[x]`

Ordens fracionárias "puras" colapsam para formas trig/hiperbólicas elementares. Ordens `1/3` etc. produzem expressões em `AiryAi`/`AiryBi` (verificado: `FunctionExpand[BesselJ[1/3, x]]` → `-((3^(1/6)*(-(Sqrt[3]*AiryAi[-((3/2)^(2/3)*x^(2/3))]) + AiryBi[-((3/2)^(2/3)*x^(2/3))]))/(2^(2/3)*x^(1/3)))` — tecnicamente correto, mas na prática inutilizável).

### 6 — Legendre e funções associadas

```mathematica
{FunctionExpand[LegendreP[3, x]], FunctionExpand[LegendreP[2, 0, x]],
 FunctionExpand[LegendreP[-1, x]], FunctionExpand[LegendreQ[2, x]]}
```

**Saídas:**

- `(-3*x + 5*x^3)/2` (polinômio P₃)
- `(-1 + 3*x^2)/2` (P₂ normalizado, forma de harmônico angular)
- `1`
- `(-3*x)/2 + ((-1 + 3*x^2)*(-1/2*Log[1 - x] + Log[1 + x]/2))/2` (Q₂ com logs)

`AssociatedLegendreP[1, 1, Cos[t]]` → permanece inalterado (o núcleo não tem identidade para ele neste kernel).

### 7 — Esféricas e harmônicos

```mathematica
{FunctionExpand[SphericalBesselJ[0, x]], FunctionExpand[SphericalHarmonicY[1, 0, t, p]]}
```

**Saídas:** `Sin[x]/x` e `(Sqrt[3/Pi]*Cos[t])/2`

### 8 — Hipergeométrica que fecha

```mathematica
{FunctionExpand[Hypergeometric2F1[1, 1, 2, -x]], FunctionExpand[Hypergeometric1F1[a, b, z]]}
```

**Saídas:** `Log[1 + x]/x` e `Hypergeometric1F1[a, b, z]` (inalterada: parâmetros genéricos não fecham)

### 9 — HarmonicNumber e Pochhammer

```mathematica
{FunctionExpand[HarmonicNumber[n]], FunctionExpand[Pochhammer[3, n]]}
```

**Saídas (segundo com `Assumptions -> IntegerQ[n]`, gerando aviso):** `EulerGamma + PolyGamma[0, 1 + n]` e `Gamma[3 + n]/2`

A segunda mostra a troca `Pochhammer → Gamma`, útil para manipulação algébrica mas não "mais elementar".

### 10 — Funções que permanecem intactas

```mathematica
{FunctionExpand[Erf[x]], FunctionExpand[FresnelS[x]], FunctionExpand[StruveH[0, x]],
 FunctionExpand[PolyLog[2, x]], FunctionExpand[WeberE[0, x]]}
```

**Saídas:** `Erf[x]`, `FresnelS[x]`, `StruveH[0, x]`, `PolyLog[2, x]`, `-StruveH[0, x]`

Curiosidade verificada: `WeberE[0, x]` reescreve para `-StruveH[0, x]` (troca de família especial), enquanto `Erf`, `FresnelS`, `StruveH`, `PolyLog` ficam como estão.

### 11 — Lista e idempotência

```mathematica
{FunctionExpand[{Gamma[1/2], BesselJ[1/2, x]}], FunctionExpand[FunctionExpand[Gamma[1/2]]]}
```

**Saídas:** `{Sqrt[Pi], (Sqrt[2/Pi]*Sin[x])/Sqrt[x]}` e `Sqrt[Pi]`

A função distribui sobre listas e é idempotente na prática (segunda aplicação não muda nada).

## Peculiaridades

1. **Ordens simbólicas não expandem.** Só ordens numéricas (meias-integeras) colapsam. Planeje: se o grau vem de variável, faça substituição pontual (`/. n -> 1/2`) antes.
2. **Hipóteses falsas não impedem a expansão** (`::fas` + identidade aplicada). Isso pode gerar resultados matematicamente inválidos fora do domínio — documentado no exemplo 9.
3. **Identidades "perigosas"**: `Gamma[n] Gamma[1-n] → Pi Csc[n Pi]`vale para `n ∉ Integers`; com `n` inteiro o lado direito tem polos. O kernel avisa via `::fas` só quando você passa hipótese explicitamente.
4. **Resultados podem piorar a legibilidade** (`BesselJ[1/3,x]` → Airy). Use `Simplify` depois e compare `LeafCount`.
5. **Não toca trig/exponencial.** Para `Sin`, `Cos`, `E^(I x)` use a família trig (ver `TrigReduce.md`, `TrigToExp.md`).
6. **Erro de opção deixa expressão intacta**, mas note que subexpressões já avaliáveis (`Gamma[1/2]`) podem ter sido avaliadas antes — o retorno é a chamada completa, não o valor.

## Funções relacionadas (verificadas com `ValueQ` / contexto)

Executado em `wls_work/vq4.wls`:

| Teste real | Resultado |
|---|---|
| `ValueQ[FunctionExpand]` | `False` (built-in sem `DownValues`) |
| `ValueQ[Gamma]`, `ValueQ[Zeta]`, `ValueQ[BesselJ]`, `ValueQ[LegendreP]`, `ValueQ[Beta]`, `ValueQ[Hypergeometric2F1]`, `ValueQ[Pochhammer]`, `ValueQ[HarmonicNumber]`, `ValueQ[QPolyGamma]` | todos `False` |
| `Context[FunctionExpand]` | `` System` `` |
| `MemberQ[Names["System`Trig*"], "TrigExpand"]` | `True` (**strings!**) |
| `Context[Ei]` | `` Global` `` — `Ei[x]` ficou **sem implementação** neste kernel (`N[Ei[1.]]` → `Ei[1.]` inevaluado) |
| `Context[Heads]`, `Context[NameQ]`, `Context[NegativeQ]`, `Context[DeleteAt]`, `Context[InsertAt]` | existem em `System`` mas **não avaliam** (devolvem a chamada intacta) — observação real deste build |

Critério de existência recomendado: `Context[nome] === "System`"` **e** teste de avaliação (chamar com argumentos triviais e ver se retorna valor). `ValueQ` sozinho só detecta definições de usuário (`(a = 1; ValueQ[a])` → `True`).

Vizinhos verificados e úteis:

- `Simplify`/`FullSimplify` com `Assumptions` — frequentemente mais forte que `FunctionExpand`; ex.: `FullSimplify[Sqrt[x^2], x > 0]` → `x`.
- `Refine[Sqrt[x^2], x > 0]` → `x`; `Assuming[x > 0, Sqrt[x^2]]` → `Sqrt[x^2]` (ignora hipótese).
- `Series[BesselJ[n, x], {x, 0, 5}]` quando a identidade não existe.
- `N[Gamma[1/3]]`, `N[Zeta[-1]]` para valores numéricos de verificação.
- `TrigReduce`/`TrigToExp` para a parte trigonométrica (separação de responsabilidades).

Arquivos relacionados: `TrigExpand.md`, `TrigReduce.md`, `TrigToExp.md`, `ExpToTrig.md`, `ComplexExpand.md`, `PowerExpand.md`.