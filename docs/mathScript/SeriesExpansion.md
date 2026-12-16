# SeriesExpansion — expansão em série (forma geral de `Series`)

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais produzidas por scripts `.wls` com `-file`.

---

## O que faz

`SeriesExpansion` **não existe como símbolo**:

```mathematica
ValueQ[SeriesExpansion]   (* False *)
```

O nome genérico "expansão em série" corresponde a uma **família** de operações no kernel 12.3:

| Concepto | Ferramenta real verificada |
|---|---|
| Taylor/Maclaurin em ponto finito | `Series[f, {x, x0, n}]` |
| Laurent (expoentes negativos) | `Series[f, {x, x0, -m, n}]` |
| Expansão em `x → ∞` | `Series[f, {x, Infinity, n}]` |
| Série multivariada | `Series[f, {x,0,m}, {y,0,n}]` |
| Reversão de série | `InverseSeries[ser, y]` |
| Coeficiente individual | `SeriesCoefficient[f, {x, x0, k}]` |
| Cortar o termo restante | `Normal[ser]` |
| Composição/produto de séries | aritmética de `SeriesData` (ver `ComposeSeries.md`) |
| Solução assintótica de EDO | `AsymptoticDSolveValue` |

Todas devolvem/consomem objetos do head `SeriesData`, cuja estrutura foi inspecionada aqui:

```mathematica
List @@ Series[Exp[x], {x, 0, 5}]
```

**Saída:** `{x, 0, {1, 1, 1/2, 1/6, 1/24, 1/120}, 0, 6, 1}`

(`{var, x0, coeficientes, nmin, nmax, den}`.)

Não há `Options[Series]` com chaves de controle numérico — a ordem é posicional e as premissas vêm
de `$Assumptions`.

---

## Sintaxe e tipos

```mathematica
Series[f, {x, x0, n}]           (* finita em torno de x0 *)
Series[f, {x, x0, nmin, nmax}]  (* faixa; nmin<0 => Laurent *)
Series[f, {x, Infinity, n}]     (* assintotica *)
Series[f, {x, 0, m}, {y, 0, n}] (* bivariada *)
Series[f, {x, 0, n}] /. x -> a  (*avalicao puntual do polinomio depois de Normal *)
SeriesCoefficient[f, {x, x0, k}]
SeriesCoefficient[f, {x, x0, m}, {y, 0, n}]  (* bivariado *)
InverseSeries[ser, var]
```

---

## Exemplos verificados

### Exemplo 1 — racional padrão (série geométrica)

```mathematica
Series[Log[1 + x], {x, 0, 4}]
```

**Saída:** `SeriesData[x, 0, {1, -1/2, 1/3, -1/4}, 1, 5, 1]`

### Exemplo 2 — exponencial deslocada

```mathematica
Series[Exp[x], {x, 2, 3}]
```

**Saída:** `SeriesData[x, 2, {E^2, E^2, E^2/2, E^2/6}, 0, 4, 1]`

### Exemplo 3 — trigonométrica ímpar

```mathematica
Series[Sin[x], {x, 0, 7}]
```

**Saída:** `SeriesData[x, 0, {1, 0, -1/6, 0, 1/120, 0, -1/5040}, 1, 8, 1]`

### Exemplo 4 — inversa trigonométrica

```mathematica
Series[ArcTan[x], {x, 0, 4}]
```

**Saída:** `SeriesData[x, 0, {1, 0, -1/3}, 1, 5, 1]`

`= x − x³/3`; o grau 4 tem coeficiente zero, portanto `nmax = 5`.

### Exemplo 5 — secante: coeficientes não triviais

```mathematica
Table[{k, SeriesCoefficient[Sec[x], {x, 0, k}]}, {k, 0, 6}]
```

**Saída:** `{{0, 1}, {1, 0}, {2, 1/2}, {3, 0}, {4, 5/24}, {5, 0}, {6, 61/720}}`

Números de Euler (`1, 1/2, 5/24, 61/720`) nos expoentes pares.

### Exemplo 6 — função composta (exp de cosseno)

```mathematica
Normal[Series[Exp[Series[Cos[x], {x, 0, 3}]], {x, 0, 3}]]
```

**Saída:** `E - (E*x^2)/2`

`= e^{cos x}` truncado: `e(1 − x²/2 + ...)`. Verifica que `Series` aceita `SeriesData` dentro de
funções elementares sem conversão manual.

### Exemplo 7 — composição profunda em duas etapas

```mathematica
inner = Normal[Series[Exp[x] - 1, {x, 0, 4}]];
outer = Normal[Series[Log[1 + u], {u, 0, 4}]];
Series[outer /. u -> inner, {x, 0, 4}]
```

**Saída:** `SeriesData[x, 0, {1}, 1, 5, 1]`

Resultado esperado: `log(1 + (e^x − 1)) = x` ✔ (só o termo linear sobrevive). Confirmação direta:

```mathematica
Normal[Series[Log[1 + (Exp[x] - 1)], {x, 0, 4}]]
```

**Saída:** `x`

### Exemplo 8 — reversão de série (Laurent/racional)

```mathematica
InverseSeries[Series[x/(1 - x), {x, 0, 4}], y]
```

**Saída:** `SeriesData[y, 0, {1, -1, 1, -1}, 1, 5, 1]`

Ou seja `y = x/(1−x)` ⇒ `x = y − y² + y³ − y⁴` ✔ (série geométrica invertida).
Outro caso: `InverseSeries[Series[Sin[x], {x, 0, 5}]]` → `SeriesData[x, 0, {1, 0, 1/6, 0, 3/40}, 1, 6, 1]`
(série arcseno até ordem 5) ✔.

### Exemplo 9 — expansão em `Infinity`

```mathematica
Series[1/x + Exp[-x], {x, Infinity, 2}]
```

**Saída:** `E^SeriesData[x, Infinity, {-1}, -1, 3, 1] + SeriesData[x, Infinity, {1}, 1, 3, 1]`

Cada parcela vira um `SeriesData` próprio; o primeiro tem `nmin = -1` (termo `1/x`), evidenciando
que a máquina trabalha em potências de `x` inclusive negativas quando o ponto é o infinito.

### Exemplo 10 — bivariada

```mathematica
Series[Sin[x y], {x, 0, 3}, {y, 0, 3}]
```

**Saída:** `SeriesData[x, 0, {SeriesData[y, 0, {1}, 1, 4, 1], 0, SeriesData[y, 0, {-1/6}, 3, 4, 1]}, 1, 4, 1]`

Coeficientes aninhados: em `x¹` fica a série unitária em `y`, em `x³` fica `−y³/6` — coerente com
`Sin[u] ≈ u − u³/6` e `u = x y`.

### Exemplo 11 — impressão com termo restante visível

```mathematica
Series[Tan[x], {x, 0, 6}]
```

**Saída (formatação de tela observada):**

```
     3      5
    x    2 x        7
x + -- + ---- + O[x]
    3     15
```

Isto é `x + x³/3 + 2x⁵/15 + O[x]⁷`: o `O[x]^7` é o termo restante explícito (detalhes em
`HasResidualTerm.md`).

### Exemplo 12 — Bessel/special functions como integrandos de série

```mathematica
Series[BesselJ[0, x], {x, 0, 6}]
```

**Saída:** `SeriesData[x, 0, {1, 0, -1/4, 0, 1/64, 0, -1/2304}, 0, 7, 1]`

Ou seja `1 − x²/4 + x⁴/64 − x⁶/2304 + O[x]⁷`: coeficientes racionais em potências pares, com os
ímpares explícitos como zero.
Uso típico: integrar termo a termo com `Integrate`, comparando depois com `NIntegrate`
(ver `DefiniteIntegral.md` e `NIntegrate.md`).

---

## Peculiaridades

1. **Não existe um único verbo "series expansion"**: a família cobre Taylor, Laurent, infinito,
   multivariada e reversão. Escolha a forma correta antes de codar.
2. **A saída é sempre `SeriesData`, nunca um polinômio.** Para usar em cálculos algébricos conviva com
   `Normal[...]` ou `CoefficientList`.
3. **Composição funciona mas com pegadinhas de precedência**: `Log[1+u] /. u -> inner // Normal`
   aplica `Normal` ao lugar errado; observe que o resultado veio `SeriesData[x, 0, {1}, 1, 5, 1]`
   em vez do polinômio desejado. Envolva cada etapa com parênteses.
4. **Em `Infinity` a soma de `SeriesData` não se funde** — aritmética posterior exige tratamento caso a caso.
5. **Ordens pedidas são truncamentos, não garantias de termos**: coeficientes zeros podem fazer
   `nmax` exceder `n+1` (Exemplo 4).
6. **Precisão exata preservada**: todos os coeficientes são racionais/exatos; decimalize só no final
   (`N[..., 20]`, ver `EvaluateNumeric.md`).
7. `ValueQ[SeriesExpansion] -> False`; também `ValueQ[Series] -> False` (built-in sem DownValues),
   portanto não confie em `ValueQ` para detectar funções nativas.

---

## Funcoes relacionadas

- `Series`, `SeriesData`, `SeriesDataQ`, `SeriesCoefficient`.
- `Normal` (doc `NormalSeries.md`) — remover `O[...]`.
- `InverseSeries` — reversão.
- `AsymptoticDSolveValue`, `AsymptoticSolve` (12.x) — séries assintóticas de soluções.
- `Series[MellinTransform...]`-style combos: `MellinTransform`, `LaplaceTransform` usam expansions
  assintóticas internamente (ver `Transform.md`).
- `FunctionExpand`, `Normal`, `CoefficientList`, `Collect`.
- `Limit` — valida o comportamento em `x0` ou `Infinity`.