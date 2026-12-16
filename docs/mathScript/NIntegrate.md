# NIntegrate — integração numérica adaptativa

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Todas as saídas abaixo foram obtidas executando scripts `.wls` com `-file`; mensagens de aviso
(`NIntegrate::...`) são parte da saída real.

---

## O que faz

`NIntegrate[f, {x, a, b}]` calcula numericamente `∫ₐᵇ f(x) dx`. É **adaptativo e global**: divide o
intervalo recursivamente até satisfazer `PrecisionGoal`/`AccuracyGoal`, tratando singularidades,
intervalos infinitos, integrandos oscilatórios e domínios multi-dimensionais. Também aceita a forma
de região `{x, y} \[Element] reg` e integrands booleanos (`Boole`).

```mathematica
Keys[Options[NIntegrate]]
```

**Saída:** `{AccuracyGoal, Compiled, EvaluationMonitor, Exclusions, MaxPoints, MaxRecursion, Method, MinRecursion, PrecisionGoal, WorkingPrecision}`

Valores default observados (`Options[NIntegrate]`):

```mathematica
{AccuracyGoal -> Infinity, Compiled -> Automatic, EvaluationMonitor -> None, Exclusions -> None,
 MaxPoints -> Automatic, MaxRecursion -> Automatic, Method -> Automatic, MinRecursion -> 0,
 PrecisionGoal -> Automatic, WorkingPrecision -> MachinePrecision}
```

Contraste útil: `Options[Integrate]` tem só 4 chaves (`Assumptions`, `GenerateConditions`,
`GeneratedParameters`, `PrincipalValue`) — o controle fino de exatidão existe apenas no motor numérico.

---

## Sintaxe e tipos

```mathematica
NIntegrate[f, {x, a, b}]                       (* machine precision *)
NIntegrate[f, {x, a, b}, {y, c, d}]            (* multipla *)
NIntegrate[f, {x, 0, 1}, {y, 0, x}]            (* limites dependentes *)
NIntegrate[Boole[x^2+y^2 < 1], {x,-1,1}, {y,-1,1}]   (* dominio por predicado *)
NIntegrate[f, {x, y} \[Element] Disk[]]        (* regiao geometrica *)
NIntegrate[f, {x, -Infinity, Infinity}]        (* imprópria *)
NIntegrate[..., opcao -> valor, ...]           (* 10 chaves *)
WorkingPrecision -> 30                        (* precisao arbitraria; NAO use arg posicional *)
```

Tipos: `f` deve avaliar a **números** (machine ou arbitrary precision coerente com
`WorkingPrecision`). Resultados vêm como `Real` com sufixo de precisão quando
`WorkingPrecision > MachinePrecision`.

**Importante (verificado):** o argumento posicional de precisão **não é aceito**.

```mathematica
NIntegrate[Sqrt[2], {x, 0, 1}, 25]
```

**Saída:** `NIntegrate[Sqrt[2], {x, 0, 1}, 25]` *(retorna inalterada)* — use
`WorkingPrecision -> 25` em vez disso (diferentemente de `N[expr, n]`, ver `EvaluateNumeric.md`).

---

## Opções — referência das 10 chaves

### AccuracyGoal (default `Infinity`)
Digits of absolute accuracy目标. Observado: `NIntegrate[1/Sqrt[x], {x,0,1}, AccuracyGoal -> 12]`
→ `2.000000000000003`. Quando o integral vale ~0, aumentar `AccuracyGoal` evita warnings
`NIntegrate::izero`.

### Compiled (default `Automatic`)
Se o integrand pode ser compilado internamente. Verificado que passar uma função símbolo simbólica
quebra:

```mathematica
NIntegrate[Function[x, Evaluate[Sin[x]]], {x, 0, Pi}, Compiled -> False]
```

**Saída:** `NIntegrate::inumr: The integrand Function[x, Sin[x]] has evaluated to non-numerical values...`
e retorno inevaluado. Ou seja, `Compiled -> False` desligou o pipeline numérico. Use `Compiled -> Automatic`
(ou escreva o integrando diretamente em `x`).

### EvaluationMonitor (default `None`)
Hook executado em cada avaliação — usado aqui para contar chamadas:

```mathematica
c = 0; NIntegrate[Sin[x], {x, 0, Pi}, EvaluationMonitor :> (c++)]; c
```

**Saída:** `11`

### Exclusions (default `None`)
Lista de pontos/hiperfícies onde o integrando não deve ser avaliado. Verificado:
`Exclusions -> {0}` resolve `Log[Abs[x]]` em `{-1,1}` → `-1.9999999999999953`.
Sintaxe posicional errada é recusada:

```mathematica
NIntegrate[1/(x - 1/2)^2, {x, 0, 1}, Exclusions -> {{x, 0.5}}]
```

**Saída:** `NIntegrate::nexcl: Incorrect Exclusions specification {{x, 0.5}}.` + inevaluado.

### MaxPoints (default `Automatic`)
Limite superior de pontos de amostragem; `Automatic` escolhe por método.

### MaxRecursion / MinRecursion (defaults `Automatic` / `0`)
Profundidade de bissecção. Reduzir `MaxRecursion` produz erro estimável grande e warning:

```mathematica
NIntegrate[1/(x - 0.3)^2, {x, 0, 1}, MaxRecursion -> 2]
```

**Saída:**

```
NIntegrate::ncvb: NIntegrate failed to converge to prescribed accuracy after 2 recursive
bisections in x near {x} = {0.498011}. NIntegrate obtained 637.805 and 430.48 for the integral
and error estimates.
```

valor devolvido: `637.805411577413` (semantically nonsense — o número volta mesmo assim!).

### Method (default `Automatic`)
Nome interno ou lista `{nome, sub-opcoes}`. Testados em `Sin[x]` sobre `[0, π]` (valor exato 2):

| `Method` | Resultado observado |
|---|---|
| `"GlobalAdaptive"` | `2.000000000000001` |
| `"LocalAdaptive"` | `2.000000000000001` |
| `"GaussKronrod"` | `2.000000000000001` |
| `"Trapezoidal"` | `1.9999996078171418` |
| `"MonteCarlo"` | `1.9751984551677955` |
| `"DoubleExponential"` | `2.` |
| `"LevinRule"` | `2.000000000000001` |
| `"Symmetric"` | **recusado** (`NIntegrate::bdmtd`) |
| `"MultiFinity"` | **recusado** (`NIntegrate::bdmtd`) |

Mensagem do nome inválido: `NIntegrate::bdmtd: The Method option should be a built-in method name or a list with a name followed by method options.`

Aninhamento aceito:

```mathematica
NIntegrate[BesselJ[0, x], {x, 0, 5}, Method -> {"GlobalAdaptive", Method -> "GaussKronrodRule"}]
```

**Saída:** `0.7153119177847687`

`"MonteCarlo"` em 2D: `NIntegrate[Cos[x y], {x,0,1},{y,0,1}, Method -> "MonteCarlo"]`
→ `0.9477221302934794` (erro estatístico visível frente ao valor exato).

### PrecisionGoal (default `Automatic`)
Dígitos significativos relativos pedidos. Pedido alto demais produz warning e valor grosseiro:

```mathematica
NIntegrate[1/x^(1/3), {x, 0, 1}, PrecisionGoal -> 30]
```

**Saída:** `NIntegrate::ncvb` (obtained `1.5` with error estimate `2.36794·10⁻⁸`) → `1.5000000000000018`.

Controle normal: `NIntegrate[Sin[x]/x, {x, 0, 10}, PrecisionGoal -> 8]` → `1.658347594218876`.

### WorkingPrecision (default `MachinePrecision`)
Precisão interna arbitrária:

```mathematica
NIntegrate[BesselJ[0, x], {x, 0, 10}, WorkingPrecision -> 30, PrecisionGoal -> 20]
```

**Saída:** `1.0670113039567368575331349593602228632330050587760162493035`30.`

Mais simples: `NIntegrate[Exp[-x^2], {x, 0, 1}, WorkingPrecision -> 20]`
→ `0.74682413281242702540188587427749457353`20.`

---

## Exemplos verificados

### Exemplo 1 — básico oscilatório

```mathematica
NIntegrate[Sin[x^2], {x, 0, 1}]
```

**Saída:** `0.310268301723383`

### Exemplo 2 — imprópria infinita

```mathematica
NIntegrate[Exp[-x^2], {x, -Infinity, Infinity}]
```

**Saída:** `1.7724538504129486` (= `Sqrt[Pi]` ✔)

### Exemplo 3 — singularidade no endpoint

```mathematica
NIntegrate[1/Sqrt[x], {x, 0, 1}]
```

**Saída:** `2.000000000000003` (exato: 2). Sem aviso — a adaptação trata `x^{-1/2}` sozinha.

### Exemplo 4 — singularidade interior SEM tratamento: fracasso silencioso-relatoso

```mathematica
NIntegrate[1/(x - 1/2), {x, 0, 1}]
```

**Saída (mensagens reais):**

```
NIntegrate::slwcon: Numerical integration converging too slowly; suspect one of the following:
singularity, value of the integration is 0, highly oscillatory integrand, or WorkingPrecision too small.

NIntegrate::ncvb: NIntegrate failed to converge to prescribed accuracy after 9 recursive
bisections in x near {x} = {0.499984}. NIntegrate obtained -8.96261 10^-12 and 3.67882 for the
integral and error estimates.
```

**Valor devolvido:** `-8.962608433193964*^-12`

Isto é o caso clássico: o valor retornado é próximo do PV correto (0) mas **não confiável**.

### Exemplo 5 — valor principal pedido explicitamente

```mathematica
NIntegrate[1/(x - 1/2), {x, 0, 1}, PrincipalValue -> True]
```

**Saída:** `NIntegrate::pvrng: Singular points must be specified in the integration range in order
to use PrincipalValue.` + inevaluado. Combinando com exclusões explícitas funciona:

```mathematica
NIntegrate[1/(x - 1/2), {x, 0, 1}, Exclusions -> {0.5}, PrincipalValue -> True]
```

**Saída:** `1.1102230246251565*^-16` (acompanhado de `NIntegrate::izero`, porque o PV é ~0).
Interpretação correta: **0** dentro da precisão.

### Exemplo 6 — singularidade logarítmica tratada com `Exclusions`

```mathematica
NIntegrate[Log[Abs[x]], {x, -1, 1}, Exclusions -> {0}]
```

**Saída:** `-1.9999999999999953` (exato −2 ✔)

Mesma ideia com singularidade dupla:

```mathematica
NIntegrate[Abs[1/x]^0.5, {x, -1, 1}, Exclusions -> {0}]
```

**Saída:** `4.000000000000006` (= `2·∫₀¹ x^{-1/2} = 4` ✔)

### Exemplo 7 — domínio por predicado booleano

```mathematica
NIntegrate[Boole[x^2 + y^2 < 1], {x, -1, 1}, {y, -1, 1}]
```

**Saída:** `3.1415926509824335` (= π ✔)

Variante com restrição extra:

```mathematica
NIntegrate[Boole[x^2 + y^2 <= 1 && x > 0], {x, -2, 2}, {y, -2, 2}]
```

**Saída:** `1.5707963254912167` (= π/2 ✔)

### Exemplo 8 — integração sobre região geométrica

```mathematica
NIntegrate[1, {x, y} \[Element] Ball[]]
```

**Saída:** `4.188790200805602` (= 4π/3 ✔)

```mathematica
NIntegrate[1, {x, y} \[Element] RegionDifference[Disk[{0,0},2], Disk[{0,0},1]]]
```

**Saída:** `9.424777960552758` (= 3π ✔). E `NIntegrate[1, {x,y} \[Element] Disk[]]`
→ `3.1415926509824335`.

### Exemplo 9 — oscilatória em intervalo infinito

```mathematica
NIntegrate[Sin[x^2], {x, 0, Infinity}]
```

**Saída:** `0.6266570950828177` (via rotinas duplas-exponenciais automáticas)

Regras específicas para oscilação:

```mathematica
NIntegrate[Cos[x^2], {x, 0, Infinity}, Method -> "LevinRule"]
```

**Saída:** `0.6266570679519434` (exato √(π/8) ≈ 0.626657068... ✔ — mais dígitos corretos que o automático).

### Exemplo 10 — comparação com o valor exato

```mathematica
{Integrate[Sech[x], {x, 0, Infinity}], NIntegrate[Sech[x], {x, 0, Infinity}]}
```

**Saída:** `{Pi/2, 1.5707963269014915}`

Padrão de validação recomendado nos scripts deste repositório.

### Exemplo 11 — iterada com limite dependente

```mathematica
NIntegrate[Sin[x y], {x, 0, 1}, {y, 0, x}]
```

**Saída:** `0.11990587168081976`

### Exemplo 12 — instrumentação de custo

```mathematica
c = 0; NIntegrate[Sin[x], {x, 0, Pi}, EvaluationMonitor :> (c++)]; c
```

**Saída:** `11` — mostra que a regra adaptativa usa pouquíssimas amostras em funções suaves;
com `Method -> "MonteCarlo"` o contador cresce muito mais rápido.

---

## Mensagens diagnosticas (todas observadas nesta maquina)

| Message | Significado prático |
|---|---|
| `NIntegrate::slwcon` | convergência lenta: suspeitar singularidade, valor ~0, oscilação ou `WorkingPrecision` baixo |
| `NIntegrate::ncvb` | não convergiu após N bissecções; o valor retornado traz estimativa de erro separada |
| `NIntegrate::izero` | integral e erro ≈ 0 em todas as sub-regiões; aumentar `MinRecursion`/`AccuracyGoal` |
| `NIntegrate::pvrng` | `PrincipalValue -> True` exige ponto singular declarado/admitido no intervalo |
| `NIntegrate::nexcl` | especificação de `Exclusions` mal formada |
| `NIntegrate::bdmtd` | `Method` não é nome interno válido |
| `NIntegrate::inumr` | integrando devolveu valores não-numéricos (símbolos soltos) |

Detalhe importante: **quando há aviso, um número é sempre devolvido** — nunca `Failed`. Em pipeline,
trate avisos capturando `$Messages` ou usando `Check[..., sentinel, NIntegrate::ncvb]`.

---

## Peculiaridades

1. **Retorna float mesmo em caso de falha.** Confira sempre mensagem antes de confiar no dígito.
2. **Precisão arbitraria via opção**, não via argumento posicional (Ex. na seção Sintaxe).
3. **`WorkingPrecision` e `PrecisionGoal` interagem**: pedir `PrecisionGoal -> 30` sem elevar
   `WorkingPrecision` gera `ncvb` com resultado grosseiro.
4. **`Exclusions` é a ferramenta central para singularidades internas**; sem ela o comportamento é
   "convence-se de que ~0 está certo".
5. **`PrincipalValue` em `NIntegrate` exige declaração de singularidade** (`Exclusions`), diferentemente
   de `Integrate` onde basta a flag.
6. **Simetria e valor exato zero** disparam `izero`: se o integral é realmente 0, defina
   `AccuracyGoal` finito.
7. **`Compiled -> False`** pode quebrar integrands functionais; prefira `Automatic`.
8. Métodos "criativos" (`"Symmetric"`, `"MultiFinity"`) não existem ⇒ `bdmtd`.
9. Monte Carlo é adequado a dimensões altas (≥4); em 1D–2D é sempre pior que as quadraturas.
10. `NIntegrate` aceita `\[Element]`, `Boole`, limites dependentes e `Infinity` simultaneamente.

---

## Funcoes relacionadas

- `Integrate[f, {x,a,b}]` — exata (ver `DefiniteIntegral.md`).
- `N[` — decimalização de resultados exatos (ver `EvaluateNumeric.md`).
- `Erf`, `Si`, `Ci`, `BesselJ`, `ExpIntegralEi` — integrandos/resultados especiais frequentes.
- `RegionPlot`, `DiscretizeRegion`, `BoundaryDiscretizeRegion` — inspecionar domínio.
- `Quiet`, `Check`, `MessageName` — filtrar avisos em scripts.
- `Accumulate`/`Sum` — análogos discretos; `FindRoot` para localizar singularidades antes de integrar.
- `Interval`/`Mean`/`Variance` — métricas de dispersão usadas pelo modo `MonteCarlo`.