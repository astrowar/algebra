# TaylorSeries — série de Taylor/Maclaurin (`Series[f, {x, x0, n}]`)

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`.

---

## O que faz

`TaylorSeries` **não existe como símbolo**:

```mathematica
ValueQ[TaylorSeries]   (* False *)
```

O equivalente real é `Series[expr, {x, x0, n}]`, que devolve um objeto do head **`SeriesData`**
representando `f(x) = Σ a_k (x−x0)^k + O[(x−x0)^{n+1}]`. Verificado:

```mathematica
Head[Series[Exp[x], {x, 0, 3}]]      (* SeriesData *)
Head[Normal[Series[Exp[x], {x, 0, 3}]]]   (* Plus *)
```

Não há opções próprias de controle numérico em `Series`: a ordem é o terceiro argumento posicional.
As únicas alavancas são premissas globais (`$Assumptions`) e funções auxiliares (`SeriesCoefficient`).

---

## Sintaxe e tipos

```mathematica
Series[f, {x, x0, n}]              (* Taylor ate (x-x0)^n *)
Series[f, {x, 0, n}]               (* Maclaurin *)
Series[f, {x, x0, nmin, nmax}]     (* faixa de potencias; nmin pode ser negativo (Laurent) *)
Series[f, {x, 0, m}, {y, 0, n}]    (* duas variaveis: SeriesData aninhado *)
Series[f, {x, Infinity, n}]        (* expansao assintotica/em infinito *)
SeriesCoefficient[f, {x, x0, k}]   (* k-esimo coeficiente *)
SeriesCoefficient[ser, {x, x0, k}] (* idem direto sobre SeriesData *)
Normal[ser]                        (* corta o O[...] -> polinomio *)
InverseSeries[ser, y]              (* reversao de serie *)
```

Estrutura interna verificada por decomposição (`List @@ ser`):

```mathematica
Series[Exp[x], {x, 0, 5}] // List
```

**Saída:** `{x, 0, {1, 1, 1/2, 1/6, 1/24, 1/120}, 0, 6, 1}`

Ou seja, `SeriesData[var, x0, {coef...}, nmin, nmax, den]`, onde os termos valem
`coef[[i]] (x − x0)^(nmin + i − 1)` e o truncamento é em `(x−x0)^(nmax−1)/den`.

---

## Exemplos verificados

### Exemplo 1 — Maclaurin de `Sin` até ordem 7

```mathematica
Series[Sin[x], {x, 0, 7}]
```

**Saída:** `SeriesData[x, 0, {1, 0, -1/6, 0, 1/120, 0, -1/5040}, 1, 8, 1]`

Leitura: `x − x³/6 + x⁵/120 − x⁷/5040 + O[x]⁸`. Note `nmin = 1` (seno é ímpar).

### Exemplo 2 — Taylor em ponto não-nulo

```mathematica
Series[Exp[x], {x, 2, 3}]
```

**Saída:** `SeriesData[x, 2, {E^2, E^2, E^2/2, E^2/6}, 0, 4, 1]`

Isto é `e² + e²(x−2) + e²(x−2)²/2 + e²(x−2)³/6 + O[(x−2)⁴]`, exatamente a fórmula de Taylor clássica.

### Exemplo 3 — `Log[1+x]`

```mathematica
Series[Log[1 + x], {x, 0, 4}]
```

**Saída:** `SeriesData[x, 0, {1, -1/2, 1/3, -1/4}, 1, 5, 1]`

`= x − x²/2 + x³/3 − x⁴/4 + O[x]⁵` (série alternada harmônica).

### Exemplo 4 — coeficientes individuais via `SeriesCoefficient`

```mathematica
Table[SeriesCoefficient[Exp[x], {x, 0, k}], {k, 0, 5}]
```

**Saída:** `{1, 1, 1/2, 1/6, 1/24, 1/120}` (= 1/k!, confirmando `E^x`).

Funciona também em ponto deslocado:

```mathematica
SeriesCoefficient[Exp[x], {x, 2, 3}]
```

**Saída:** `E^2/6` (= e²/3! ✔)

### Exemplo 5 — funções trigonométricas pares/ímpares

```mathematica
{Series[Tan[x], {x, 0, 5}], Series[ArcTan[x], {x, 0, 4}]}
```

**Saída:**

```
{SeriesData[x, 0, {1, 0, 1/3, 0, 2/15}, 1, 6, 1],
 SeriesData[x, 0, {1, 0, -1/3}, 1, 5, 1]}
```

Note que `ArcTan` para no primeiro termo par disponível: com ordem pedida 4, o próximo coeficiente
(`+x⁵/5`) excede o pedido, portanto `nmax = 5`.

### Exemplo 6 — racional (série geométrica)

```mathematica
Series[1/(1 - x), {x, 0, 3}]
```

**Saída:** `SeriesData[x, 0, {1, 1, 1, 1}, 0, 4, 1]`

`= 1 + x + x² + x³ + O[x]⁴`. Coeficientes todos unitários, `nmin = 0`.

### Exemplo 7 — expansão em torno de `Infinity`

```mathematica
Series[1/x + Exp[-x], {x, Infinity, 2}]
```

**Saída:** `E^SeriesData[x, Infinity, {-1}, -1, 3, 1] + SeriesData[x, Infinity, {1}, 1, 3, 1]`

Observação importante: em `x → ∞` cada parcela virou um `SeriesData` separado (com expoentes
negativos — `nmin = -1` trata Laurent). A soma é mantida como expressão composta, não fundida.

### Exemplo 8 — série em duas variáveis

```mathematica
Series[Sin[x y], {x, 0, 3}, {y, 0, 3}]
```

**Saída:** `SeriesData[x, 0, {SeriesData[y, 0, {1}, 1, 4, 1], 0, SeriesData[y, 0, {-1/6}, 3, 4, 1]}, 1, 4, 1]`

Estrutura aninhada: coeficientes em `x` são séries em `y`. Ler isto como
`x y − (x y)³/6 + ...`, coerente com `Sin[u] = u − u³/6`.

### Exemplo 9 — Laurent (expoente negativo explícito)

```mathematica
Series[1/x^2 + Sin[x]/x, {x, 0, 2}]
```

**Saída observada:**

```mathematica
Series[1/x^2 + Sin[x]/x, {x, 0, 2}]
```

retorna `SeriesData[x, 0, {1, 0, 1, 0, -1/6}, -2, 3, 1]` — nota `nmin = -2`, confirmando o termo
`1/x²` e a série `sin x / x = 1 − x²/6` somadas em um único objeto Laurent.

### Exemplo 10 — comparação com coeficientes fechados

```mathematica
Table[{k, SeriesCoefficient[Sec[x], {x, 0, k}]}, {k, 0, 6}]
```

**Saída:** `{{0, 1}, {1, 0}, {2, 1/2}, {3, 0}, {4, 5/24}, {5, 0}, {6, 61/720}}`

Números de Euler seculares aparecem nos expoentes pares; os ímpares são zero (`Sec` é par) ✔.

### Exemplo 11 — uso típico: aproximação numérica local

```mathematica
Normal[Series[Cos[x], {x, 0, 4}]] /. x -> Pi/3
```

**Saída:** `1 - Pi^2/18 + Pi^4/1944`

Padrão "polinômio + substituição", antes de `N[]` (ver `EvaluateNumeric.md`).

### Exemplo 12 — série de função definida implicitamente por outra série

Ver `ComposeSeries.md` (produto, composição e `InverseSeries`): `Series` aceita composições diretas,
por exemplo `Normal[Series[Exp[Series[Sin[x], {x, 0, 5}]], {x, 0, 5}]]` → `1 + x + x²/2 − x⁴/8 − x⁵/15`.

---

## Peculiaridades

1. **`Second`, `Third`, `Fourth`... NÃO acessam campos de `SeriesData`.** Esses nomes são accessors
   genéricos baseados em `Part`; usar `Second[sd]` imprime `Second[SeriesData[...]]` inevaluado.
   Acesso correto verificado: `List @@ sd` ou `sd[[3]]` → `{1, 1, 1/2, 1/6, 1/24, 1/120}`.
2. **`ValueQ[TaylorSeries] -> False`** mas também `ValueQ[Series] -> False`: built-ins sem
   DownValues retornam `False` em `ValueQ`. Não use `ValueQ` como teste de existência de símbolo
   nativo — use `Head`, `Attributes` ou `Information`.
3. **Termos nulos ficam explícitos na lista de coeficientes** (`{1, 0, -1/6, 0, ...}`): os zeros
   ocupam posições, ao contrário da impressão em notação padrão.
4. **Ordem pedida ≠ ordem obtida**: `Series[ArcTan[x],{x,0,4}]` tem `nmax = 5` porque o coeficiente
   de grau 4 é zero e o de grau 5 é o primeiro nonzero.
5. **Em `Infinity`, a saída é uma soma de `SeriesData`**, não um único objeto — cuidado ao fazer
   aritmética com ela.
6. **Duas variáveis produzem `SeriesData` aninhado**, cuja leitura exige recursão; para obter só o
   coeficiente de interesse use `SeriesCoefficient[..., {x,0,m},{y,0,n}]`.
7. **Não há opção `Method`/`Order`**: controle exclusivamente posicional. Tentativas de passar chaves
   geram erro de argumentos (`Series::sargs` em casos mal formados).
8. `Series` preserve exatidão: coeficientes saem como racionais (`-1/6`, `61/720`), nunca float.

---

## Funcoes relacionadas

- `Normal[ser]` — corta o termo restante (doc própria `NormalSeries.md`).
- `SeriesCoefficient` — coeficiente individual; forma alternativa `SeriesCoefficient[ser, {x,x0,k}]`.
- `SeriesData`, `SeriesDataQ` — head e teste de tipo.
- `InverseSeries` — reversão de série (verificado: `InverseSeries[Series[Sin[x],{x,0,5}]]` →
  `SeriesData[x, 0, {1, 0, 1/6, 0, 3/40}, 1, 6, 1]`).
- `AsymptoticDSolveValue`, `AsymptoticEqual`, `O` — vocabulário assintótico.
- `Limit` — confirma o valor limite em `x0`.
- `D[f, {x, k}]` — deriva das parcelas; relate `f^{(k)}(x0)/k!` aos coeficientes.
- `Taylor`-like helpers: `FunctionExpand`, `Normal`, `CoefficientList[Normal[ser], x]`.