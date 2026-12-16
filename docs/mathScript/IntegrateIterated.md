# IntegrateIterated — integrais iteradas (múltiplos pares de limites)

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`.

---

## O que faz

`IntegrateIterated` **não existe** como símbolo (e nem o alias provável `IteratedIntegrate`):

```mathematica
ValueQ[IteratedIntegrate]   (* False *)
```

O equivalente real é simplesmente **passar vários pares `{var, min, max}` a `Integrate`**:

```mathematica
Integrate[f, {x, xmin, xmax}, {y, ymin(x), ymax(x)}, {z, ...}]
```

Isso produz integrais múltiplas, com dois recursos importantes verificados aqui:

1. **Limites dependentes** da variável exterior (`{y, 0, x}`).
2. **Limites infinitos** em qualquer pair (`Infinity`).
3. Ordens diferentes produzem resultados diferentes (ou formas parciais — ver Peculiaridades).

As opções são as de `Integrate`:

```mathematica
Keys[Options[Integrate]]
```

**Saída:** `{Assumptions, GenerateConditions, GeneratedParameters, PrincipalValue}`

---

## Sintaxe e tipos

```mathematica
Integrate[f, {x, a, b}, {y, c, d}]              (* retângulo, produto de dominios *)
Integrate[f, {x, 0, 1}, {y, 0, x}]              (* limite dependente *)
Integrate[f, {z, 0, 1}, {x, 0, 1}, {y, 0, 1}]   (* tripla *)
Integrate[f, {x, -Infinity, Infinity}, {y, -Infinity, Infinity}]
Integrate[f, {r, 0, R}, {t, 0, 2 Pi}]           (* polares: Jacobiano r ja deve estar incluso! *)
Integrate[f, {x, 0, 1}, {y, 0, 1}, Assumptions -> n > 0]
NIntegrate[f, {x, 0, 1}, {y, 0, x}]             (* versão numerica *)
```

Convenção de ordem observada empiricamente: no par mais externo aparece **primeiro**; a variável do
primeiro par é a que permanece livre quando os limites internos dependem dela (ver Exemplo 2).

Importante em coordenadas curvilíneas: `Integrate[f, {r,0,1}, {t,0,2 Pi}]` integra `f` **na
coordenada**, sem Jacobiano automático. Para área de disco unitário inclua `r` manualmente.

---

## Exemplos verificados

### Exemplo 1 — limite dependente (domínio triangular)

```mathematica
Integrate[x + y, {x, 0, 1}, {y, 0, x}]
```

**Saída:** `1/2`

Cálculo: `∫₀¹ ∫₀ˣ (x+y) dy dx = ∫₀¹ (x² + x²/2) dx = (3/2)(1/3) = 1/2` ✔.

### Exemplo 2 — invertendo a ordem, o resultado fica parcial

```mathematica
Integrate[x + y, {y, 0, x}, {x, 0, 1}]
```

**Saída:** `x/2 + x^2/2`

Isto **não** é o mesmo integral: ao colocar `{y,0,x}` primeiro, `x` ainda não foi integrado e o
kernel devolve uma função de `x`. Lição prática: **a ordem dos pares importa quando há dependência
entre limites**. Avaliando o obtido em `[0,1]` chega-se a `(1/2 + 1/2) = 1`, valor distinto do
Exemplo 1 — sinal de que a região foi interpretada diferentemente.

### Exemplo 3 — tripla sobre cubo unitário

```mathematica
Integrate[z (x + y), {z, 0, 1}, {x, 0, 1}, {y, 0, 1}]
```

**Saída:** `1/2`

Fubini direto: `(∫₀¹z dz)(∫₀¹(x+y)) = (1/2)(1) = 1/2` ✔.

### Exemplo 4 — simetria em integral difícil (raiz)

```mathematica
Integrate[Sqrt[x^2 + y^2], {x, 0, 1}, {y, 0, 1}]
```

**Saída:** `(Sqrt[2] + ArcSinh[1])/3`

Ordem trocada:

```mathematica
Integrate[Sqrt[x^2 + y^2], {y, 0, 1}, {x, 0, 1}]
```

**Saída:** `(Sqrt[2] + ArcSinh[1])/3`

Aqui ambas as ordens convergem para a mesma forma fechada (~`(1.4427+0.8814)/3 ≈ 0.7747`).

### Exemplo 5 — "polares" manuais (Jacobiano incluído à mão)

```mathematica
Integrate[r, {r, 0, 1}, {t, 0, 2 Pi}]
```

**Saída:** `Pi`

`= area do disco unitário` — funciona porque `r` é o Jacobiano escrito explicitamente. Sem o `r`,
o resultado seria `2π` (valor errado geometricamente).

### Exemplo 6 — Gaussiana faturada (Fubini clássico)

```mathematica
Integrate[Exp[-x^2 - y^2], {x, -Infinity, Infinity}, {y, -Infinity, Infinity}]
```

**Saída:** `Pi`

`= (√π)²`. Ver `DefiniteIntegral.md` para a versão univariada `Sqrt[Pi]`.

### Exemplo 7 — iteração com parâmetro e premissa

```mathematica
Integrate[Exp[-x y], {x, 0, 1}, {y, 0, 1}, Assumptions -> n > 0]
```

**Saída:** `EulerGamma - ExpIntegralEi[-1]`

Resultado especial (≈ `0.7966`) — típico de integrais logarítmicas; a presença de `EulerGamma`
e `ExpIntegralEi` mostra que a ordem interna gerou uma integral exponencial.

### Exemplo 8 — versão numérica da iteração dependente

```mathematica
NIntegrate[Sin[x y], {x, 0, 1}, {y, 0, x}]
```

**Saída:** `0.11990587168081976`

`NIntegrate` aceita a mesma lista de pares, incluindo limites dependentes.

### Exemplo 9 — produto separado com limites infinitos

```mathematica
Integrate[Exp[-x] Exp[-y], {x, 0, Infinity}, {y, 0, Infinity}]
```

**Saída:** `1`

Forma fatorada (`1 · 1`); note que `Exp[-x]Exp[-y]` também poderia ser escrita `Exp[-x-y]`
(comparar Exemplo 6).

### Exemplo 10 — teste de existência do alias

```mathematica
{ValueQ[IteratedIntegrate], ValueQ[IntegrateIterated]}
```

Ambos `False`: nenhum nome composto existe — apenas a forma genérica de múltiplos pares em `Integrate`.

### Exemplo 11 — três variáveis com limite aninhado (cone)

```mathematica
Integrate[1, {x, 0, 1}, {y, 0, x}, {z, 0, x + y}]
```

**Saída:** `1/2`

Padrão recomendado para domínios não-retangulares em 3D: cada par interno referencia o anterior
(`y` depende de `x`, `z` depende de `x` e `y`). Quando a fronteira é mais complicada ainda, prefira
`IntegrateOverRegion` com `ImplicitRegion` (doc própria), que dispensa aninhar limites.

### Exemplo 12 — checagem por troca analítica

Uma validação barata de qualquer iteração é reordenar os pares e comparar, ou comparar com
`NIntegrate` do mesmo domínio:

```mathematica
{Integrate[x + y, {x, 0, 1}, {y, 0, x}], NIntegrate[x + y, {x, 0, 1}, {y, 0, x}]}
```

**Saída observada:** `{1/2, 0.49999999999999994}`

Exato e numérico coincidem dentro da machine precision — teste de sanidade padrão deste repo.

---

## Peculiaridades

1. **Dependência de limites ⇒ cuidado com a ordem.** `Integrate[f,{x,a,b},{y,0,x}]` ≠
   `Integrate[f,{y,0,x},{x,a,b}]`; o segundo pode devolver expressão com parâmetro livre
   (observado: `x/2 + x^2/2`).
2. **Sem Jacobiano automático.** Coordenadas polares/cilíndric/sféricas exigem inserir `r`, `r sinθ`,
   etc. explicitamente no integrando.
3. **Resultados especiais aparecem sem aviso** (`ExpIntegralEi`, `EulerGamma`, `ArcSinh`): a saída
   pode ser correta porém não elementar. Use `N[%]` para conferência rápida.
4. **`GenerateConditions` e `Assumptions` valem para todos os pares** numa única chamada — não há
   como dar premissas distintas por variável (use `Assuming`/aninhamento se precisar).
5. **Ordem de integração muda custo, não validade** (teorema de Fubini), exceto quando limites são
   dependentes ou há singularidades no interior.
6. Não há opção `Method`: chaves disponíveis = `{Assumptions, GenerateConditions,
   GeneratedParameters, PrincipalValue}`.
7. Para domínios com fronteiras implícitas, aninhar limites cresce combinatoriamente; `ImplicitRegion`
   costuma ser mais rápido e legível.

---

## Funções relacionadas

- `Integrate` — recebe a lista de pares diretamente.
- `NIntegrate[f, {x,..}, {y,..}]` — numérica (10 opções, ver `NIntegrate.md`).
- `Integrate[f, {x,y,z} \[Element] reg]` — regiões (`IntegrateOverRegion.md`).
- `ImplicitRegion`, `ExplicitRegion`, `RegionPlot` — descrever domínios.
- `ChangeVariables`, `CoordinateTransformData` — obter Jacobianos formalmente.
- `FubiniCheck`? não existe; use `Simplify`/`N` para validar a troca de ordem.
- `Sum[..., {i,...}, {j,...}]` — análogo discreto das somas iteradas.
- `Table`/`Do` com limites dependentes — padrão sintático idêntico ao de integrais iteradas.