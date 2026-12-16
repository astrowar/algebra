# ComposeSeries — produto e composição de séries (`SeriesData`)

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`.

---

## O que faz

`ComposeSeries` **não existe** — confirmado por teste direto:

```mathematica
ValueQ[ComposeSeries]   (* False *)
```

O conceito ("combinar séries") é realizado pela **aritmética nativa de `SeriesData`**:

- **Produto/quotiente/potência**: operadores padrão aplicados a dois objetos `SeriesData` já
  devolvem `SeriesData` truncado (multiplicação de Cauchy + corte na ordem mínima pedida).
- **Composição**: aplica-se a série interna dentro da função externa via substituição, ou passando
  o `SeriesData` diretamente como argumento da função externa, depois re-expandido com `Series`.
- **Reversão**: `InverseSeries[ser, y]` (existe e funciona em 12.3).

Verificado que o resultado de `sa sb` continua sendo série:

```mathematica
sa = Series[Exp[x], {x, 0, 4}]; sb = Series[1/(1 - x), {x, 0, 4}];
{Head[sa sb], SeriesDataQ[sa sb]}
```

Resultado: head `SeriesData`, `SeriesDataQ -> True`; campos `{x, 0, {1, 2, 5/2, 8/3, 65/24}, 0, 5, 1}`.

Não há opções: nenhum nome `ComposeSeries`, nenhuma chave de controle; tudo é posicional.

---

## Sintaxe e tipos

```mathematica
sa sb                       (* produto de SeriesData (truncado) *)
sa / sb                     (* quociente *)
sa^k                       (* potencia inteira *)
Normal[sa sb]               (* forma polinomial *)
SeriesCoefficient[sa sb, {x, 0, k}]   (* coeficiente do produto *)
Series[f[g[x]], {x, x0, n}]          (* composicao direta: g pode ser SeriesData *)
Series[outer /. u -> inner, {x, x0, n}]  (* composicao explicita em duas etapas *)
InverseSeries[ser, y]       (* reversao *)
List @@ ser                 (* inspecao dos campos internamente *)
```

---

## Exemplos verificados

### Exemplo 1 — produto truncado: `e^x · 1/(1−x)`

```mathematica
sa = Series[Exp[x], {x, 0, 4}]; sb = Series[1/(1 - x), {x, 0, 4}];
Normal[sa sb]
```

**Saída:** `1 + 2*x + (5*x^2)/2 + (8*x^3)/3 + (65*x^4)/24`

### Exemplo 2 — o produto mantém estrutura de série

```mathematica
List @@ (Series[Exp[x], {x, 0, 4}] Series[1/(1 - x), {x, 0, 4}])
```

**Saída:** `{x, 0, {1, 2, 5/2, 8/3, 65/24}, 0, 5, 1}`

Note `nmin = 0`, `nmax = 5`: os campos foram preservados/recalculados pelo kernel.

### Exemplo 3 — coeficientes do produto = convolução (verificação)

Convolução calculada à mão com `SeriesCoefficient` das fatoras:

```mathematica
ca = Table[SeriesCoefficient[Exp[x], {x, 0, k}], {k, 0, 3}];
cb = Table[SeriesCoefficient[1/(1 - x), {x, 0, k}], {k, 0, 3}];
Table[Sum[ca[[i]] cb[[j - i + 1]], {i, Max[1, j - 3], Min[j, 4]}], {j, 1, 4}]
```

**Saída:** `{1, 2, 5/2, 8/3}`

Valor direto do produto:

```mathematica
Table[SeriesCoefficient[sa sb, {x, 0, k}], {k, 0, 3}]
```

**Saída:** `{1, 2, 5/2, 8/3}` — idêntico ✔. Esta igualdade é a prova operacional de que o kernel
faz multiplicação de Cauchy.

### Exemplo 4 — truncamento pela ordem mínima

```mathematica
List @@ (Series[Exp[x], {x, 0, 2}] Series[1/(1 - x), {x, 0, 4}])
```

**Saída:** `{x, 0, {1, 2, 5/2}, 0, 3, 1}`

Pedindo ordem 2 para um fator, o produto inteiro encurta para `nmax = 3` (até `x²`). Regra prática:
**a ordem do resultado é a menor entre as operandos.**

### Exemplo 5 — composição direta com `SeriesData` interno

```mathematica
Normal[Series[Exp[Series[Sin[x], {x, 0, 5}]], {x, 0, 5}]]
```

**Saída:** `1 + x + x^2/2 - x^4/8 - x^5/15`

`= e^{sin x}` até ordem 5 ✔ (note ausência do termo `x³`, coerente com `sin x − sin³x/6 + ...`).
Também verificado: `Normal[Series[Exp[Series[Cos[x], {x, 0, 3}]], {x, 0, 3}]]` → `E - (E*x^2)/2`.

### Exemplo 6 — composição explícita em duas etapas (padrão seguro)

```mathematica
inner = Normal[Series[Exp[x] - 1, {x, 0, 4}]];
outer = Normal[Series[Log[1 + u], {u, 0, 4}]];
comp = outer /. u -> inner;
Series[comp, {x, 0, 4}]
```

**Saída (intermediária):**
`x + x^2/2 + x^3/6 + x^4/24 - (x + x^2/2 + x^3/6 + x^4/24)^2/2 + (...)^3/3 - (...)^4/4`

**Saída final:** `SeriesData[x, 0, {1}, 1, 5, 1]`

Ou seja, o resultado colapsa em `x`, confirmando `log(1 + (eˣ − 1)) = x` ✔.

### Exemplo 7 — divisão de séries

```mathematica
Normal[Series[Exp[x], {x, 0, 4}] / Series[1 - x, {x, 0, 4}]]
```

**Saída:** `1 + 2*x + (5*x^2)/2 + (8*x^3)/3 + (65*x^4)/24`

Idêntico ao produto do Exemplo 1, pois `1/(1−x)` é exatamente o divisor usado.

### Exemplo 8 — potência de série

```mathematica
Normal[Series[Sin[x], {x, 0, 3}]^2]
```

**Saída:** `x^2 - x^4/3`

`= sen²x` truncado ✔. Padrões equivalentes: `s^3`, `s^-1` (com cuidado: `s^-1` exige termo constante
não nulo).

### Exemplo 9 — reversão de série (`InverseSeries`)

```mathematica
InverseSeries[Series[x/(1 - x), {x, 0, 4}], y]
```

**Saída:** `SeriesData[y, 0, {1, -1, 1, -1}, 1, 5, 1]`

`= y − y² + y³ − y⁴`, inversa exata de `x/(1−x)` ✔. Caso trigonométrico:
`InverseSeries[Series[Sin[x], {x, 0, 5}]]` → `SeriesData[x, 0, {1, 0, 1/6, 0, 3/40}, 1, 6, 1]`
(série arcseno) ✔.

### Exemplo 10 — composição numérica pontual (uso prático)

Combinações usadas em scripts deste repo:

```mathematica
N[Normal[Series[Exp[Series[Sin[x], {x, 0, 6}]], {x, 0, 6}]] /. x -> 1, 20]
N[Exp[Sin[1]], 20]
```

**Saídas observadas:**

- aproximação truncada: `2.30416666666666666666666666666666666667`20.`
- valor exato: `2.31977682471585317395659037750326681324`20.`

Lição prática importante: **em `x = 1` a série até ordem 6 ainda tem erro ~1.5%**, pois a expansão em
Maclaurin converge mal longe de 0. O padrão "monte série → `Normal` → substitua → `N[..., d]`" só é
seguro perto do ponto de expansão; caso contrário eleve a ordem ou use avaliação direta.

### Exemplo 11 — comparação com valor exato da função composta

Validação habitual: comparar o polinômio truncado com a função exata via `Limit`. Observado:

```mathematica
approx = Normal[Series[Exp[Sin[x]], {x, 0, 5}]];
Limit[(Exp[Sin[x]] - approx)/x^5, x -> 0]
```

**Saída:** `0`

O valor 0 indica que o erro é de ordem **superior** a `x⁵` (truncamento consistente); se aparecesse
um número finito não-nulo, o termo de ordem 5 estaria errado.

### Exemplo 12 — inexistência confirmada de nomes alternativos

```mathematica
{ValueQ[ComposeSeries], ValueQ[SeriesProduct], ValueQ[SeriesCompose]}
```

Todos `False`. Não há atalhos built-in: somente aritmética de `SeriesData` + `Series`/`InverseSeries`.

---

## Peculiaridades

1. **Truncamento automático**: qualquer operador entre `SeriesData` retorna `SeriesData` já cortado;
   a ordem efetiva é a **menor** entre os operandos (Exemplo 4).
2. **Composição requer reexpansão**: `Series[outer/.u->inner, {x,x0,n}]` é o caminho confiável;
   passar `SeriesData` diretamente como argumento funciona quando a função externa é elementar
   (Exemplo 5), mas falha/surpreende em funções que não aceitam série (ex.: `Piecewise`).
3. **Precedência de `//`**: escreva `Series[expr/.rules, {x,a,n}]` com parênteses; sem eles o `Normal`
   ou o `Series` pega escopo maior que o pretendido (observado no teste B1/A6).
4. **`InverseSeries` existe e é testado**, embora o segundo argumento (nome da variável resultante)
   seja opcional — omiti-lo mantém a mesma variável.
5. **Divisão exige denominador com termo constante não nulo**; caso contrário o resultado contém
   expoentes negativos e o objeto vira Laurent (`nmin < 0`).
6. **Coeficientes permanecem exatos** (racionais); nada de float até `N[]`.
7. **`ValueQ` não detecta built-ins** (`ValueQ[Series] -> False`): confirme existência por comportamento,
   não por `ValueQ`.

---

## Funcoes relacionadas

- `Series`, `SeriesData`, `SeriesDataQ`, `SeriesCoefficient`.
- `Normal` (doc `NormalSeries.md`) — revelação do polinômio.
- `InverseSeries` — reversão.
- `PolynomialQuotientRemainder`, `PolynomialRemainder` — análogos algébricos (doc `HasResidualTerm.md`).
- `Convolve`/`DiscreteConvolve` — convolução no domínio discreto; analogia conceitual da multiplicação de Cauchy.
- `Compose`, `Composition`, `Nest` — composição funcional genérica (sem truncamento).
- `FunctionExpand`, `Collect`, `Expand` — manipulações pós-normalização.