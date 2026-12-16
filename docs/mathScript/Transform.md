# Transform — transformadas integrais (`LaplaceTransform`, `FourierTransform`, `MellinTransform`, `ZTransform`)

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`.

---

## O que faz

`Transform` **não existe como símbolo**:

```mathematica
ValueQ[Transform]   (* False *)
```

O nome genérico corresponde à **família de transformadas** do kernel, cada uma com sua inversa:

| Transformada | Verbo real | Inversa real |
|---|---|---|
| Laplace (bilateral/unilateral em `t≥0`) | `LaplaceTransform[f, t, s]` | `InverseLaplaceTransform[F, s, t]` |
| Fourier | `FourierTransform[f, t, w]` | `InverseFourierTransform[F, w, t]` |
| Mellin | `MellinTransform[f, t, s]` | `InverseMellinTransform[F, s, t]` |
| Z (discreta) | `ZTransform[f, k, z]` | `InverseZTransform[F, z, k]` |
| Hankel / others | `HankelTransform`, `MellinConvolve` | variantes |

Opções observadas por execução direta:

```mathematica
Options[LaplaceTransform]
```

**Saída:** `{AccuracyGoal -> Automatic, Analytic -> True, Assumptions :> $Assumptions, GenerateConditions -> False, Method -> Automatic, PerformanceGoal :> $PerformanceGoal, PrecisionGoal -> Automatic, PrincipalValue -> False, WorkingPrecision -> Automatic}`

```mathematica
Options[MellinTransform]
```

**Saída:** `{Assumptions :> $Assumptions, GenerateConditions -> False, Method -> Automatic}`

```mathematica
Keys[Options[FourierTransform]]
```

**Saída:** `{Assumptions, FourierParameters, GenerateConditions}`

Note o default `GenerateConditions -> False`: sem ele, as regiões de convergência **não** são
devolvidas; com `True`, aparecem como `ConditionalExpression[...]`.

---

## Sintaxe e tipos

```mathematica
LaplaceTransform[f[t], t, s]
LaplaceTransform[f[t], t, s, Assumptions -> a > 0]
LaplaceTransform[f[t], t, s, GenerateConditions -> True]
InverseLaplaceTransform[F[s], s, t]
FourierTransform[f[t], t, w]
FourierTransform[f[t], t, w, FourierParameters -> {a, b}]
InverseFourierTransform[F[w], w, t]
MellinTransform[f[t], t, s]
InverseMellinTransform[F[s], s, t]
ZTransform[f[k], k, z]
InverseZTransform[F[z], z, k]
```

Convenções verificadas: `LaplaceTransform` assume suporte em `t ≥ 0` (por isso `UnitStep[t]` pode ser
omitido); `FourierTransform` usa a convenção padrão `{0, 1}` (kernel `1/Sqrt[2π]`, sinal `−I w t`)
e aceita reparametrização via `FourierParameters -> {a, b}`.

---

## Exemplos verificados

### Exemplo 1 — Laplace de exponencial

```mathematica
LaplaceTransform[Exp[-a t], t, s, Assumptions -> a > 0]
```

**Saída:** `(a + s)^(-1)`

Sem premissa, o kernel exige condições ou devolve `ConditionalExpression`.

### Exemplo 2 — Laplace de potência

```mathematica
LaplaceTransform[t^3, t, s, Assumptions -> s > 0]
```

**Saída:** `6/s^4`

`= Γ(4)/s⁴ = 3!/s⁴` ✔ (caso particular de `LaplaceTransform[t^n, t, s] = n!/s^{n+1}`).

### Exemplo 3 — Laplace de seno (forma paramétrica)

```mathematica
LaplaceTransform[Sin[a t], t, s]
```

**Saída:** `a/(a^2 + s^2)`

Coerente com a tabela clássica; observe que nenhum aviso foi emitido embora `Re[s] > |Im[a]|` seja necessário.

### Exemplo 4 — cosseno com `UnitStep` explícito

```mathematica
LaplaceTransform[UnitStep[t] Cos[t], t, s]
```

**Saída:** `s/(1 + s^2)`

### Exemplo 5 — inversa de Laplace

```mathematica
InverseLaplaceTransform[1/(s^2 + 4), s, t]
```

**Saída:** `Cos[t]*Sin[t]`

Identidade trigonométrica: `cos t · sen t = sen(2t)/2`, exatamente a forma usual da tabela
(`L^{-1}{2/(s²+4)} = sin 2t`). Confirmado pelo próprio kernel — peculiaridade digna de nota.

### Exemplo 6 — propriedade da integral (teorema de atraso/integração)

```mathematica
LaplaceTransform[Integrate[f[u], {u, 0, t}], t, s]
```

**Saída:** `LaplaceTransform[f[t], t, s]/s`

Demonstração simbólica da regra `L{∫₀ᵗ f} = F(s)/s`.

### Exemplo 7 — produto no domínio temporal (convolução implícita)

```mathematica
LaplaceTransform[t^2 t^2, t, s]
```

**Saída:** `24/s^5`

`= L{t⁴} = 4!/s⁵ = 24/s⁵` ✔.

### Exemplo 8 — Fourier da gaussiana

```mathematica
FourierTransform[Exp[-t^2], t, w]
```

**Saída:** `1/(Sqrt[2]*E^(w^2/4))`

`= e^{−w²/4}/√2`, auto-recíproca (a menos da escala) ✔.

### Exemplo 9 — Fourier do pulso retangular (função sinc)

```mathematica
FourierTransform[UnitStep[t] UnitStep[1 - t], t, w]
```

**Saída:** `(I - I*Cos[w] + Sin[w])/(Sqrt[2*Pi]*w)`

Que se reescreve como `(1 − e^{−i w})/√(2π w)` — o padrão sinc complexo típico ✔.

### Exemplo 10 — mudando a convenção de Fourier

```mathematica
FourierTransform[Exp[-t^2], t, w, FourierParameters -> {1, -1}]
```

**Saída:** `Sqrt[Pi]/E^(w^2/4)`

Comparar com o Exemplo 8: mesma função, normalização diferente (`√π e^{−w²/4}` sem o `1/√2`).
`FourierParameters -> {a, b}` controla `Sqrt[Abs[b]/(2π)]` e o expoente `I b w t`.

### Exemplo 11 — inversa de Fourier

```mathematica
InverseFourierTransform[1/(Sqrt[2] E^(w^2/4)), w, t]
```

**Saída:** `E^(-t^2)`

Fecha o ciclo dos exemplos 8/10 — teste consistente de normalization.

### Exemplo 12 — Mellin da exponencial (funG gama)

```mathematica
MellinTransform[Exp[-t], t, s]
```

**Saída:** `Gamma[s]`

Definição operacional: `∫₀^∞ t^{s−1} e^{−t} dt = Γ(s)` ✔.

### Exemplo 13 — Mellin de Bessel J

```mathematica
MellinTransform[BesselJ[0, t], t, s]
```

**Saída:** `(2^(-1 + s)*Gamma[s/2])/Gamma[1 - s/2]`

Forma fechada clássica; note que o resultado é uma razão de gammas, não um elemento simples.

### Exemplo 14 — Mellin divergente permanece inevaluado

```mathematica
MellinTransform[Cosh[t], t, s]
```

**Saída:** `MellinTransform[Cosh[t], t, s]` *(retorna inalterada, sem mensagem)*

Motivo: `cosh t = (e^t + e^{−t})/2` tem contribuições que convergem em faixas disjointas de `Re[s]`;
sem premissas o kernel não decide. É o caso limite típico: **silêncio**, não erro.

### Exemplo 15 — Z-transform discreta

```mathematica
ZTransform[(1/2)^k, k, z]
```

**Saída:** `(2*z)/(-1 + 2*z)`

`= z/(z − 1/2)` ✔ (padrão geométrico discreto; ROC `|z| > 1/2`).

### Exemplo 16 — inversa Z

```mathematica
InverseZTransform[1/(z - 1/2), z, k]
```

**Saída:** `2^(1 - k)*UnitStep[-1 + k]`

Ou seja `2^{1−k}` para `k ≥ 1`, com o passo unitário explicitando a causalidade ✔.

### Exemplo 17 — `GenerateConditions -> None` suprime validades

```mathematica
LaplaceTransform[Exp[a t], t, s, GenerateConditions -> None]
```

**Saída:** `(-a + s)^(-1)`

Comparação real executada no mesmo script:

```mathematica
LaplaceTransform[Exp[a t], t, s]                             (* default *)
LaplaceTransform[Exp[a t], t, s, GenerateConditions -> True]
```

**Saídas observadas:** `(-a + s)^(-1)` e `ConditionalExpression[(-a + s)^(-1), Re[a] < Re[s]]`.
Portanto o default já devolve a forma simples, e é `GenerateConditions -> True` que acrescenta a
região de convergência (`Re[a] < Re[s]`). Esse par de chamadas é a forma recomendada de auditar o
efeito da opção neste kernel.

---

## Opções — resumo verificado

| Chave | Onde aparece | Default | Observação prática |
|---|---|---|---|
| `Assumptions` | Laplace, Mellin, Fourier | `:> $Assumptions` | essencial paraROC/regiões de convergência |
| `GenerateConditions` | todos | `False` | `True` → `ConditionalExpression` |
| `Analytic` | Laplace | `True` | permite continuar analiticamente o resultado |
| `PrincipalValue` | Laplace | `False` | análogo ao de `Integrate` |
| `Method` | Laplace, Mellin | `Automatic` | seleção interna do algoritmo |
| `AccuracyGoal`, `PrecisionGoal`, `WorkingPrecision` | Laplace | `Automatic`/`MachinePrecision` | usados quando há etapa numérica |
| `PerformanceGoal` | Laplace | `:> $PerformanceGoal` | ligado ao global de desempenho |
| `FourierParameters` | Fourier | `{0, 1}` | convenções `{a,b}` |

Note que **`MellinTransform` tem só 3 chaves** e **`FourierTransform` só 3 também**; a Laplace é a mais
richa (9 chaves). Isso reflete quanto trabalho interno cada uma faz.

---

## Peculiaridades

1. **Silêncio em casos não convergentes.** `MellinTransform[Cosh[t], t, s]` volta inalterada sem aviso
   — trate com `MatchQ[res, MellinTransform[___]]` antes de usar o valor.
2. **`Assumptions` é decisiva**: sem ela `LaplaceTransform[Exp[-a t], ...]` depende de conditions e
   pode devolver formas condicionais.
3. **`InverseLaplaceTransform` devolve formas trigonométricas equivalentes** (`Cos[t]*Sin[t]` em vez
   de `Sin[2t]/2`); compare numericamente antes de concluir que está errado.
4. **Convenção de Fourier**: o default inclui `1/Sqrt[2π]`; muitos textos usam `1` ou `1/(2π)`. Use
   `FourierParameters` para alinhar.
5. **Unilateralidade de Laplace/Z**: `UnitStep` pode ser omitido (Exemplo 3 vs 4) ou incluso
   (Exemplo 16, onde a inversa o imprime explicitamente).
6. **Não existe `Transform` genérico nem despacho automático por tipo**: escolha o verbo correto.
7. Todas essas transformadas compartilham a semântica de `Integrate` — inclusive `PrincipalValue`
   e `GenerateConditions` — mas **não** aceitam as opções de `NIntegrate`
   (`MaxRecursion`, `Exclusions`, etc.), que só existem no motor numérico.

---

## Funcoes relacionadas

- `LaplaceTransform`, `InverseLaplaceTransform`.
- `FourierTransform`, `InverseFourierTransform`, `FourierSequenceTransform`, `FourierCoefficient`.
- `MellinTransform`, `InverseMellinTransform`, `MellinConvolve`.
- `ZTransform`, `InverseZTransform`.
- `HankelTransform`, `MellinConvolve` — verificados como existentes (`ValueQ -> True`).
- `DSolve` — usa Laplace internamente para EDOs lineares com constantes.
- `Series` — expansão assintótica associada (ver `SeriesExpansion.md`).
- `Integrate` — base comum: todas as transformadas são integrais paramétricas.