# DefiniteIntegral — integral definida exata `Integrate[f, {x, a, b}]`

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Todas as saídas abaixo foram produzidas por scripts `.wls` executados com `-file`.

---

## O que faz

`DefiniteIntegral` **não existe como símbolo**:

```mathematica
ValueQ[DefiniteIntegral]   (* False *)
```

O nome descreve a forma definida de `Integrate`:

```mathematica
Integrate[f, {x, a, b}]
```

que calcula `∫ₐᵇ f(x) dx` em **forma fechada** (exata), incluindo limites infinitos
(`Infinity`, `-Infinity`, `ComplexInfinity`) e singularidades tratáveis por valor principal.
Quando não existe forma fechada elementar, o kernel devolve a chamada **inalterada**; quando o
integral **diverge**, emite `Integrate::idiv` e devolve a expressão inevaluada.

Opções disponíveis (verificadas):

```mathematica
Options[Integrate]
```

**Saída:** `{Assumptions -> True, GenerateConditions -> Automatic, GeneratedParameters -> None, PrincipalValue -> False}`

A alternativa numérica é `NIntegrate` (10 chaves de opção; ver `NIntegrate.md`).

---

## Sintaxe e tipos

```mathematica
Integrate[f, {x, a, b}]                        (* finita *)
Integrate[f, {x, -Infinity, Infinity}]         (* imprópria bilateral *)
Integrate[f, {x, a, Infinity}]                 (* semi-infinita *)
Integrate[f, {x, a, b}, PrincipalValue -> True](* polo interior *)
Integrate[f, {x, a, b}, Assumptions -> cond]
Integrate[f, {x, a, b}, {y, c, d}]             (* iterada; ver IntegrateIterated.md *)
Integrate[f, {x, y} \[Element] reg]            (* região; ver IntegrateOverRegion.md *)
N[Integrate[f, {x, a, b}], digits]             (* decimalização do resultado exato *)
```

`a`, `b` podem ser símbolos, expressões, `Infinity`; se paramétricos, use `GenerateConditions -> True`
ou `Assumptions` para obter validade explícita.

---

## Exemplos verificados

### Exemplo 1 — elementar trigonométrica

```mathematica
Integrate[Cos[x], {x, 0, Pi/2}]
```

**Saída:** `1`

### Exemplo 2 — racional imprópria convergente

```mathematica
Integrate[1/x^2, {x, 1, Infinity}]
```

**Saída:** `1`

Converge pois o expoente `2 > 1`. Trocar por `1/x` produz divergência (Exemplo 3).

### Exemplo 3 — divergência detectável

```mathematica
Check[Integrate[1/x, {x, 0, 1}], $Failed]
```

**Saída (mensagem):**

```
Integrate::idiv: Integral of 1/x does not converge on {0, 1}.
```

**Retorno:** `Integrate[1/x, {x, 0, 1}]` (inevaluada) — capturada como `$Failed` no exemplo acima.
Ou seja: a divergência **não** vira `Infinity`; ela aparece como mensagem + retorno simbólico.

### Exemplo 4 — Gaussiana (imprópria bilateral clássica)

```mathematica
Integrate[Exp[-x^2], {x, -Infinity, Infinity}]
```

**Saída:** `Sqrt[Pi]`

Base das integrais multi-dimensionais fatoradas (`π` no plano — ver `IntegrateIterated.md`).

### Exemplo 5 — log ímprio convergente na origem

```mathematica
Integrate[Log[x], {x, 0, 1}, GenerateConditions -> False]
```

**Saída:** `-1`

Singularidade integrável em `x = 0`; a opção apenas suprime a cláusula condicional.

### Exemplo 6 — Teorema Fundamental do Cálculo verificado

```mathematica
D[Integrate[f[t], {t, 0, x}], x]
```

**Saída:** `f[x]`

Testa simultaneamente integração com limite symbolico e derivação: o par `D∘Integrate` devolve o
integrando, confirmando a semântica da forma definida.

### Exemplo 7 — resultado polinomial avaliado com precisão arbitraria

```mathematica
N[Integrate[x^3 - 2 x, {x, -1, 2}], 20]
```

**Saída:** `0.75`20.`

Checagem manual: `[x⁴/4 − x²]` entre −1 e 2 = `(4 − 4) − (1/4 − 1) = 3/4` ✔. O sufixo `` `20. ``
indica precisão declarada de 20 dígitos.

### Exemplo 8 — integrando com `Abs` (peça a peça)

```mathematica
Integrate[Abs[x], {x, -1, 1}]
```

**Saída:** `1`

`= 2 ∫₀¹ x dx`. Sem premissas o kernel resolve mesmo assim porque os limites são numéricos.

### Exemplo 9 — integral de Dirichlet

```mathematica
Integrate[Sin[x]/x, {x, 0, Infinity}, GenerateConditions -> None]
```

**Saída:** `Pi/2`

Caso em que a forma fechada existe mas a condição de convergência exigiria discussao; `None` evita
o `ConditionalExpression`.

### Exemplo 10 — valor principal em função periódica

```mathematica
Integrate[Tan[x], {x, 0, Pi}, PrincipalValue -> True]
```

**Saída:** `0`

Sem `PrincipalValue` o integral permanece inevaluado (polo em `π/2`).

### Exemplo 11 — gaussiana truncada (sem forma elementar)

Comparações úteis em script:

```mathematica
Integrate[Exp[-x^2], {x, 0, 1}]
NIntegrate[Exp[-x^2], {x, 0, 1}]
```

**Saídas observadas:** `(Sqrt[Pi]*Erf[1])/2` e `0.7468241328124279`.

Note que existe forma fechada, mas via função especial (`Erf`) — não há primitiva elementar.
Decimalizando o exato, `N[(Sqrt[Pi] Erf[1])/2]` → `0.746824132812427`, concordando com o numérico.
Padrão recomendado: tentar `Integrate`; se vier inevaluado ou com especiais ilegíveis, cair para
`NIntegrate`.

### Exemplo 12 — comparação exata × numérica em integral conhecida

```mathematica
{Integrate[Sech[x], {x, 0, Infinity}], NIntegrate[Sech[x], {x, 0, Infinity}]}
```

**Saída:** `{Pi/2, 1.5707963269014915}`

Confirma consistência entre os dois motores — teste de sanidade habitual nestes docs.

---

## Opções relevantes para integrais definidas

| Chave | Default | Efeito observado neste doc |
|---|---|---|
| `Assumptions` | `True` | habilita formas fechadas paramétricas (Ex. `p > -1 && p < 0`) |
| `GenerateConditions` | `Automatic` | `True` → `ConditionalExpression`; `False`/`None` → valor puro |
| `GeneratedParameters` | `None` | constante de integração em integrais indefinidas associadas |
| `PrincipalValue` | `False` | salva integrais com polo interior simétrico (Ex. 10) |

Não existem `Method`, `PrecisionGoal`, `WorkingPrecision`, `MaxRecursion` ou `PerformanceGoal`
em `Integrate` — qualquer tentativa gera `Integrate::optx` e retorno inevaluado.

---

## Peculiaridades

1. **Divergência ≠ `Infinity`.** `Integrate::idiv` + expressão inevaluada. Para obter decisão
   lógica use `Reduce`/`Limit` ou cheque `Head[res] === Integrate`.
2. **Falta de forma fechada ⇒ silêncio.** Quando o kernel não acha primitiva elementar ele devolve a
   chamada inalterada, *sem* mensagem. Detecte com `MatchQ[res, Integrate[___]]`.
3. **Limites symbolicos pedem premissas.** `Integrate[Exp[a x], {x,0,Infinity}]` só fecha com
   `Assumptions -> a < 0` (ou devolve `ConditionalExpression`).
4. **Valor principal muda o significado**, não a aproximação: `PrincipalValue -> True` transforma um
   integral divergente em algo finite (0 nos exemplos simétricos).
5. **`N[...]` preserva a exatidão até o momento da decimalização**: `N[Integrate[...], 20]` dá 20
   dígitos confiáveis, ao contrário de `NIntegrate` que já estima erro internamente.
6. **Ordem dos pares importa** quando há dependência entre limites (detalhes em `IntegrateIterated.md`).
7. **Singularidades de `Abs`, `Sign`, `Boole`** são resolvidas em pedaços automaticamente se os
   limites forem numéricos; com limites symbolicos costumam exigir `Assumptions`.

---

## Funções relacionadas

- `Integrate` — mesma chamada, base desta referência.
- `NIntegrate` — versão numérica adaptativa (ver `NIntegrate.md`).
- `Erf`, `Erfi`, `ExpIntegralEi`, `Si`, `Ci` — funções especiais que aparecem nos resultados.
- `D` + TFC — relação fundamental (Exemplo 6).
- `Limit[F[x] , x -> b] - Limit[F[x], x -> a]` — via primitiva `F = Integrate[f, x]`.
- `Sum[..., {i, ...}]`, `Product` — análogos discretos.
- `Series` — expansão assintótica perto de limites (ver `TaylorSeries.md`).
- `IntegrateOverRegion`, `IntegrateIterated` — generalizações dimensionais.