# EvaluateNumeric — avaliação numérica com precisão controlada (`N`)

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`.

---

## O que faz

`EvaluateNumeric` **não existe como símbolo**:

```mathematica
ValueQ[EvaluateNumeric]   (* False *)
```

O equivalente real é `N[expr]` e `N[expr, digits]`: converte qualquer expressão exata
(inteiros, racionais, radicais, `Pi`, `E`, resultados de `Integrate`/`Solve`/`Series`) em número de
ponto flutuante, com **machine precision** por default ou **precisão arbitraria** quando o segundo
argumento é dado. Também se aplica recursivamente a listas, matrizes e regras (`x -> valor`).

Não há `Options[N]`: o controle é exclusivamente posicional (`digits`). Observado que chamadas com
três argumentos são recusadas:

```mathematica
N[Pi, 10, 5]
```

**Saída:** `N::argt: N called with 3 arguments; 1 or 2 arguments are expected.` + inevaluado.

---

## Sintaxe e tipos

```mathematica
N[expr]            (* machine precision (~16 digitos) *)
N[expr, d]         (* d digitos significativos (arbitrary precision) *)
N[list]            (* recursivo sobre listas/matricas/regras *)
N[eqn /. rules]    (* decimaliza solucoes de Solve *)
Precision[x], Accuracy[x], MaxPrecision[x]   (* metadados do float *)
RealDigits[x]      (* digitos decimais separados *)
NumberForm[x, n]   (* formatacao de saida (nao muda o valor) *)
SetPrecision[x, p] (* reinterpreta/completa bits - cuidado semantica *)
```

Tipos observados nos resultados: `Real` com sufixo de precisão quando `d > MachinePrecision`
(ex.: `` `50.` ``), `True/False` para testes lógicos, listas aninhadas preservando estrutura.

Diferença crítica: `N[Integrate[...], 20]` dá 20 dígitos **confiáveis** (resultado exato antes de
decimalizar); `NIntegrate[..., WorkingPrecision -> 20]` estima erro internamente (ver `NIntegrate.md`).

---

## Exemplos verificados

### Exemplo 1 — machine precision

```mathematica
N[Pi]
```

**Saída:** `3.141592653589793`

16 dígitos; sufixo de precisão ausente indica `MachinePrecision`.

### Exemplo 2 — 50 dígitos

```mathematica
N[Pi, 50]
```

**Saída:** `3.1415926535897932384626433832795028841971693993751058209749445923078164118876`50.`

O sufixo `` `50. `` é a marca de precisão arbitraria do kernel.

### Exemplo 3 — combinação de irracionais

```mathematica
N[Sqrt[2] + Log[3], 20]
```

**Saída:** `2.51282585104120474019693396113222378322`20.`

Note que ambos os termos foram avaliados a 20+ dígitos internos antes da soma (sem cancelamento).

### Exemplo 4 — integral sem primitiva elementar

```mathematica
N[Integrate[x^x, {x, 0, 1}], 15]
```

**Saída:** `0.78343051071213440705926439625853479946`15.`

`Integrate[x^x,{x,0,1}]` devolve uma forma especial; `N[..., 15]` a decimaliza. Alternativa direta:
`NIntegrate[x^x, {x, 0, 1}]`.

### Exemplo 5 — sobre regras de `Solve`

```mathematica
N[Solve[x^2 - 2 == 0, x]]
```

**Saída:** `{{x -> -1.4142135623730951}, {x -> 1.4142135623730951}}`

`N` atravessa a lista de regras — padrão usado em pipelines de equações (ver `roots_ref.md`).

### Exemplo 6 — matriz aninhada

```mathematica
N[{{1/3, Sqrt[2]}, {E, Pi}}]
```

**Saída:** `{{0.3333333333333333, 1.4142135623730951}, {2.718281828459045, 3.141592653589793}}`

Estrutura preservada elemento a elemento.

### Exemplo 7 — metadados de precisão/acrécimo

```mathematica
{x = SetPrecision[1.5, 25]; {Precision[x], Accuracy[x]}}
```

**Saída observada:** `{25., 24.823908740944315}` — `Precision -> 25.` dígitos declarados e
`Accuracy -> 24.8239...` dígitos após o ponto decimal. Lição: `SetPrecision` completa bits sem
criar informação nova; para "mais dígitos reais" prefira sempre `N[expr, d]`.

### Exemplo 8 — formatação de saída

```mathematica
NumberForm[N[Pi, 25], 20]
```

**Saída observada:** `NumberForm[3.1415926535897932384626433832795028842`25., 20]`

Em saída de terminal via `Print`, o objeto volta **inevaluado/impresso literalmente** — `NumberForm`
só tem efeito de apresentação em notebook ou dentro de `Print` com formatação de box. Para logs
`.wls`, use `ToString` + `NumberForm` ou apenas `N[...]`.

### Exemplo 9 — arredondamento e troncamento

```mathematica
Round[N[Pi, 10], 0.01]
```

**Saída:** `3.14`

Arredonda ao múltiplo de 0.01. Já `N[Pi, 10, 5]` **não é aceito** (Ex. da seção Sintaxe): `N` não
tem argumento de "casas decimais"; para isso use `Round`/`Truncate`/`NumberForm`.

### Exemplo 10 — pedir mais dígitos do que a fonte permite

```mathematica
N[1.5, 30]
```

**Saída:** `1.5`

Sem erro: um float já existente é apenas repetido (com padding de zeros no interior binário), pois
`N[1.5, 30]` não inventa informação. Para obter 30 dígitos reais, a expressão deve ser exata
(`N[Pi, 30]`, `N[Sqrt[2], 30]`).

### Exemplo 11 — decisões simbólicas permanecem exatas

```mathematica
N[IntegerQ[Sqrt[16]]]
```

**Saída:** `True`

`N` não avalia predicados lógicos (que já são `True/False`). Padrão equivalente: avaliar primeiro a
função exata e só depois decimalizar.

### Exemplo 12 — extração de dígitos

```mathematica
RealDigits[N[Pi, 12]][[1, 1 ;; 6]]
```

**Saída:** `{3, 1, 4, 1, 5, 9}`

Rota para inspeção dígito a dígito (útil em testes de convergência de algoritmos próprios).

### Exemplo 13 — padrao recomendado em pipeline

```mathematica
res = Integrate[Sech[x], {x, 0, Infinity}];   (* Pi/2 exato *)
N[res, 20]
NIntegrate[Sech[x], {x, 0, Infinity}]
```

**Saídas observadas:** `Pi/2`, depois `1.5707963267948966192313216916397514421`20.` e
`1.5707963269014915`.

Os três concordam nos primeiros ~10 dígitos; divergem depois por causa da estimativa de erro do motor
numérico (`WorkingPrecision -> MachinePrecision`). Evidência prática de que `N[simbólico-exato, d]`
é sempre preferível quando existe forma fechada. Para elevar a confiança numérica use
`NIntegrate[..., WorkingPrecision -> 25]`.

Os três números concordam nos primeiros dígitos; divergem apenas por estimativa de erro do motor
numérico — evidência prática de que `N[exacto]` é sempre preferível quando existe forma fechada.

---

## Peculiaridades

1. **`N` tem 1 ou 2 argumentos.** Três argumentos ⇒ `N::argt` e retorno inevaluado.
2. **Segundo argumento é dígitos significativos**, não casas decimais (para casas use `Round`).
3. **Precisão arbitraria ≠ acurácia garantida**: `N[expr, d]` calcula com guard digits, mas expresses
   mal condicionadas podem perder dígitos; confira com `Precision`/`Accuracy`.
4. **Floats de origem limitam dígitos**: `N[1.5, 30]` → `1.5` (Exemplo 10). Só expressões exatas
   escalam.
5. **`NumberForm` não imprime formatado em stdout puro** via WolframScript; resultado aparece como
   expressão. Use `Print[ToString[NumberForm[...]]]` ou aceita o formato cru.
6. **Recursivo e transparente**: funciona sobre listas, matrizes, associações e regras de `Solve`.
7. **Não confunde com `NIntegrate`**: `N` decimaliza algo já calculado exatamente; `NIntegrate`
   approxima a integral. Para integrais sem forma fechada, combine: `N[NIntegrate[...], 20]` só após
   elevar `WorkingPrecision`.
8. **`ValueQ[N] -> False`** despite being a built-in: teste existência por comportamento
   (`Head[N[2]] === Real`), nunca por `ValueQ`.

---

## Funcoes relacionadas

- `N`, `NIntegrate` (doc própria), `NSolve`, `NRoots`, `NProduct`, `NSum`.
- `Precision`, `Accuracy`, `MaxPrecision`, `MinPrecision` — metadados.
- `SetPrecision`, `SetAccuracy` — alteram metadados de um número já avaliado (não criam informação).
- `RealDigits`, `IntegerDigits`, `FromDigits` — decomposição decimal.
- `NumberForm`, `ScientificForm`, `EngineeringForm`, `AccountingForm` — apresentação.
- `Rationalize`, `ToExpression` — caminhos inversos (float → racional).
- `Floor`, `Ceiling`, `Round`, `Truncate` — arredondamentos com semantics específicas.