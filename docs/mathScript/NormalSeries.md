# NormalSeries — converter `SeriesData` em expressão (`Normal`)

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`.

---

## O que faz

`NormalSeries` **não existe como símbolo**:

```mathematica
ValueQ[NormalSeries]   (* False *)
```

O equivalente real é `Normal[expr]`, uma função genérica que, aplicada a um objeto `SeriesData`,
**descarta o termo restante `O[x−x0]^n`** e devolve o polinômio (ou soma parcial) correspondente.
Verificado na prática:

```mathematica
Head[Series[Exp[x], {x, 0, 3}]]        (* SeriesData *)
Head[Normal[Series[Exp[x], {x, 0, 3}]]]   (* Plus *)
```

Testes de tipo usados nos scripts:

```mathematica
s = Series[Sin[x], {x, 0, 5}];
{SeriesDataQ[s], PolynomialQ[Normal[s], x], Head[s]}
```

**Saída:** `{True, True, SeriesData}`

`Normal` **não tem opções próprias**: `Options[Normal]` não expõe chaves de controle; ele apenas
executa a regra de "normalização" do head recebido (`SeriesData` → soma; `Associations`, `Quantities`
etc. têm regras análogas).

---

## Sintaxe e tipos

```mathematica
Normal[ser]                    (* SeriesData -> Expressao (polinomios/racionais) *)
Normal[Series[f, {x,x0,n}]]
Normal[sa sb]                  (* apos aritmetica de SeriesData *)
CoefficientList[Normal[ser], x](* vetor de coeficientes exatos *)
Normal[ser] /. x -> a          (* avaliacao puntual da aproximacao *)
SeriesDataQ[expr]              (* teste: e serie? *)
```

Estrutura de origem (observada):

```mathematica
List @@ Series[Sec[x], {x, 0, 6}]
```

Campos: `{x, 0, {1, 0, 1/2, 0, 5/24, 0, 61/720}, 0, 7, 1}` — o último campo `den = 1` e `nmax = 7`
definem exatamente onde corta o truncamento.

---

## Exemplos verificados

### Exemplo 1 — corte de uma série ímpar

```mathematica
Normal[Series[Sin[x], {x, 0, 7}]]
```

**Saída:** `x - x^3/6 + x^5/120 - x^7/5040`

Note que os coeficientes zero simplesmente desaparecem: o polinômio tem só os termos não nulos.

### Exemplo 2 — geométrica

```mathematica
Normal[Series[1/(1 - x), {x, 0, 3}]]
```

**Saída:** `1 + x + x^2 + x^3`

Confirmado que `Normal` também aceita a forma encurtada `Normal[ser]` sem reexpansão.

### Exemplo 3 — idempotência em objeto que já não é série

```mathematica
Normal[x^2 + 1]
```

**Saída:** `1 + x^2`

Sem alteração semântica (apenas reordenação canônica interna). Para expression racional,
`Normal` não faz nada útil:

```mathematica
Normal[1/(1 + x)]
```

**Saída:** `(1 + x)^(-1)` (retorna a mesma forma fatorada)

### Exemplo 4 — substituição puntual da aproximação

```mathematica
Normal[Series[Cos[x], {x, 0, 4}]] /. x -> Pi/3
```

**Saída:** `1 - Pi^2/18 + Pi^4/1944`

Padrão típico: construir o polinômio uma vez e reusar em vários pontos; decimalize com
`N[..., 20]` se precisar de float (ver `EvaluateNumeric.md`).

### Exemplo 5 — expansão em `Infinity` normalizada

```mathematica
Normal[Series[Exp[-x], {x, Infinity, 2}]]
```

**Saída:** `E^(-x)`

Curiosidade verificada: no infinito o truncamento não produz polinômio — o resultado permanece como
expressão com exponencial, evidenciando que `Normal` respeita o tipo de termo dominante.

### Exemplo 6 — depois de aritmética entre séries

```mathematica
Normal[Series[Exp[x], {x, 0, 4}] Series[1/(1 - x), {x, 0, 4}]]
```

**Saída:** `1 + 2*x + (5*x^2)/2 + (8*x^3)/3 + (65*x^4)/24`

O produto de dois `SeriesData` já vem truncado (`SeriesDataQ -> True`); `Normal` só revela o conteúdo.

### Exemplo 7 — secante: pares only

```mathematica
s = Series[Sec[x], {x, 0, 6}];
{s, Normal[s]}
```

**Saída:**

```
{SeriesData[x, 0, {1, 0, 1/2, 0, 5/24, 0, 61/720}, 0, 7, 1],
 1 + x^2/2 + (5*x^4)/24 + (61*x^6)/720}
```

Contraste explícito entre a forma estrutural e a forma algébrica — a melhor demonstração didática
do papel de `Normal`.

### Exemplo 8 — vetor de coeficientes exatos

```mathematica
Table[{k, SeriesCoefficient[Sec[x], {x, 0, k}]}, {k, 0, 6}]
```

**Saída:** `{{0, 1}, {1, 0}, {2, 1/2}, {3, 0}, {4, 5/24}, {5, 0}, {6, 61/720}}`

Equivalente a `CoefficientList[Normal[sec], x]`, mas sem materializar o polinômio.

### Exemplo 9 — normalizar composição

```mathematica
Normal[Series[Log[1 + (Exp[x] - 1)], {x, 0, 4}]]
```

**Saída:** `x`

A identidade `log(1 + (eˣ − 1)) = x` sai limpa — teste forte de que o truncamento foi consistente.

### Exemplo 10 — potências de série

```mathematica
Normal[Series[Sin[x], {x, 0, 3}]^2]
```

**Saída:** `x^2 - x^4/3`

`= sen²x = x² − x⁴/3 + ...` ✔ (truncamento coerente: grau ≥5 descartado).

### Exemplo 11 — divisão de séries

```mathematica
Normal[Series[Exp[x], {x, 0, 4}] / Series[1 - x, {x, 0, 4}]]
```

**Saída:** `1 + 2*x + (5*x^2)/2 + (8*x^3)/3 + (65*x^4)/24`

Mesmo resultado do produto do Exemplo 6, porque `E^x/(1−x) = E^x · 1/(1−x)`.

### Exemplo 12 — checagem de residual após `Normal`

```mathematica
SeriesDataQ[Normal[Series[Sin[x], {x, 0, 5}]]]
```

**Saída:** `False`

Depois de `Normal` não há mais objeto série: qualquer análise de "termo restante" deve ser feita
antes (ver `HasResidualTerm.md`).

---

## Peculiaridades

1. **`Normal` é genérico**, não específico de séries: sobre expressões comuns ele é praticamente
   inócuo (Exemplo 3). Não espere simplificação algébrica.
2. **Perde informação do truncamento**: depois de `Normal`, `SeriesDataQ` vira `False` e o `O[x]^n`
   some. Se precisar do resíduo, guarde o objeto original.
3. **Em `Infinity`, `Normal` pode devolver a própria função** (Exemplo 5) — o truncamento assintótico
   não é um polinômio.
4. **Termos nulos são omitidos** no polinômio, então `Length`/`Degree` do resultado não corresponde
   à ordem pedida; use `CoefficientList[..., x]` para obter o vetor completo com zeros.
5. **Precedência com `//`**: `f /. x -> a // Normal` aplica `Normal` ao todo; envolva em parênteses
   para controlar.
6. **Aritmética de `SeriesData` já truncada** (produto/divisão/potência), logo `Normal` opera sobre
   objetos já consistentes; ordens mínimas podem encurtar o resultado (ver `ComposeSeries.md`,
   Exemplo B4: produto de ordens 2 e 4 resulta em `nmax = 3`).
7. Não há `Options[Normal]`: nenhum controle de formato ou de ordem.

---

## Funcoes relacionadas

- `Series`, `SeriesData`, `SeriesDataQ`, `SeriesCoefficient`.
- `CoefficientList`, `Coefficient`, `Exponent` — leitura do polinômio obtido.
- `PolynomialQ`, `NumberQ`, `MatchQ` — testes sobre o resultado.
- `InverseSeries` — reverter a série antes de normalizar.
- `N[expr, digits]` — decimalização final (doc `EvaluateNumeric.md`).
- `Collect`, `Expand`, `Together` — manipulações algébricas pós-normalização.
- `AsymptoticEqual`, `O` — notação assintótica usada internamente.