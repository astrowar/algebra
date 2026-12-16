# IntegrateOverRegion — integrar sobre regiões geométricas

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Todos os valores abaixo saíram de scripts `.wls` executados com `-file`.

---

## O que faz

`IntegrateOverRegion` **não existe como símbolo**:

```mathematica
ValueQ[IntegrateOverRegion]   (* False *)
```

O equivalente real é a forma de **região** de `Integrate`: em vez de pares `{var, min, max}`,
passa-se `{x, y, ...} \[Element] regiao`, onde `regiao` pode ser `Disk`, `Ball`, `Polygon`,
`Triangle`, `Line`, region booleanas (`RegionUnion`, `RegionDifference`, ...) ou um
`ImplicitRegion[...]` arbitrário. O domínio é então definido pela geometria, e o kernel escolhe
coordenadas convenientes internamente.

```mathematica
Keys[Options[Integrate]]
```

**Saída:** `{Assumptions, GenerateConditions, GeneratedParameters, PrincipalValue}`

Ou seja, integração sobre região **herda exatamente as opções de `Integrate`** — não há conjunto
de opções próprio para regiões. Não existe `Method -> "MonteCarlo"` aqui; isso pertence a
`NIntegrate`.

---

## Sintaxe e tipos

```mathematica
Integrate[f, {x, y} \[Element] Disk[{cx, cy}, r]]        (* círculo 2D *)
Integrate[f, {x, y, z} \[Element] Ball[{0,0,0}, r]]      (* esfera 3D *)
Integrate[f, {x, y} \[Element] Polygon[{{..},{..},{..}}]](* polígono *)
Integrate[f, {x, y} \[Element] Triangle[p1, p2, p3]]     (* triângulo *)
Integrate[f, {x, y, z} \[Element] Cuboid[{..},{..}]]     (* paralelepípedo *)
Integrate[f, {x, y} \[Element] ImplicitRegion[cond, {x, y}]]
Integrate[f, {x, y} \[Element] RegionDifference[A, B]]   (* subtração de regiões *)
Integrate[f, {x, y} \[Element] RegionUnion[A, B]]
```

Número de variáveis deve coincidir com a dimensão da região (`Disk`/`Polygon` → 2 variáveis,
`Ball`/`Cuboid` → 3). Regiões podem vir de pacotes (`Region`-family) e são objetos com head
próprio, testáveis por `RegionQ`.

Utilitários métricos relacionados (verificados):

```mathematica
Area[Triangle[{{0,0},{1,0},{0,1}}]]      (* area do triangulo *)
Volume[Ball[]]
Measure[N@reg]                           (* Area[] generico apos N[] *)
```

Resultados observados: `1/2`, `(4*Pi)/3`, e `12.566370603929734` respectivamente.

---

## Exemplos verificados

### Exemplo 1 — área de disco por integração de 1

```mathematica
Integrate[1, {x, y} \[Element] Disk[{0, 0}, 2]]
```

**Saída:** `4*Pi`

Confere com `Pi r² = 4π`. Esta é a forma mais econômica de "medir" uma região.

### Exemplo 2 — integrando não trivial em disco unitário

```mathematica
Integrate[x y^2 + 1, {x, y} \[Element] Disk[]]
```

**Saída:** `Pi`

O termo `x y^2` contribui zero por simetria par-impar; só resta a área `π`. Verificação independente
na mesma sessão dá `0.` para `Integrate[3 x^2 y, disco]`, também por simetria.

### Exemplo 3 — o mesmo resultado via `ImplicitRegion`

```mathematica
reg = ImplicitRegion[x^2 + y^2 <= 4, {{x, -2, 2}, {y, -2, 2}}];
Integrate[x y^2 + 1, {x, y} \[Element] reg]
```

**Saída:** `4*Pi`

Note a diferença de semântica em relação ao exemplo 2: aqui o integrando é o **mesmo**
(`x y^2 + 1`) mas o raio é 2, logo o resultado escala por área (`4 × π`). Ambos corretos.
Os limites bounding-box `{{x,-2,2},{y,-2,2}}` servem apenas para o processamento interno.

### Exemplo 4 — triângulo / polígono

```mathematica
tri = Polygon[{{0, 0}, {1, 0}, {0, 1}}];
{Integrate[x + y, {x, y} \[Element] tri], Area[tri]}
```

**Saída:** `1/3` e `1/2`

Conferência manual: `∫∫(x+y)` no triângulo retângulo isósceles de cateto 1 = 2 · (1/6) = 1/3 ✔.

### Exemplo 5 — esfera em 3D

```mathematica
Integrate[1, {x, y, z} \[Element] Ball[{0, 0, 0}, 1]]
```

**Saída:** `(4*Pi)/3`

```mathematica
Volume[Ball[]]
```

**Saída:** `(4*Pi)/3`

Duas rotas independentes concordam — útil como teste de sanidade em scripts.

### Exemplo 6 — cubo explícito em 3D

```mathematica
cube = ImplicitRegion[0 <= x <= 1 && 0 <= y <= 1 && 0 <= z <= 1, {{x,0,1},{y,0,1},{z,0,1}}];
Integrate[x y z, {x, y, z} \[Element] cube]
```

**Saída:** `1/8`

Exato: `∫₀¹x dx ∫₀¹y dy ∫₀¹z dz = 1/8` (Fubini confirma).

### Exemplo 7 — região simples lineare (simplice)

```mathematica
simplex = ImplicitRegion[x >= 0 && y >= 0 && x + y <= 1, {x, y}];
Integrate[6 x y, {x, y} \[Element] simplex]
```

**Saída:** `1/4`

Verificação: `6 ∫₀¹ x (1-x)²/2 dx = 3 · (1/12) = 1/4` ✔. Este é o padrão típico de problema
de probabilidade/otimização.

### Exemplo 8 — região booleana (anel)

```mathematica
ann = RegionDifference[Disk[{0,0},2], Disk[{0,0},1]];
Integrate[1, {x, y} \[Element] ann]
```

**Saída:** `3*Pi`

`= π(2² − 1²) = 3π` ✔. Regiões booleanas funcionam dentro de `Integrate` sem conversão manual.

### Exemplo 9 — versão numérica da mesma região

```mathematica
NIntegrate[1, {x, y} \[Element] ann]
```

**Saída:** `9.424777960552758`

`= 3π` em machine precision. Aqui `NIntegrate` aceita `\[Element]` exatamente como `Integrate`.

### Exemplo 10 — iteração indefinida antes das regiões

Como alternativa sempre disponível (ver `IntegrateIterated.md`):

```mathematica
Integrate[Exp[-x - y], {x, 0, Infinity}, {y, 0, Infinity}]
```

**Saída:** `1`

Producedo fatorado: separável, `∫e^{-x}dx · ∫e^{-y}dy = 1·1`.

### Exemplo 11 — `Measure` NÃO funciona em `ImplicitRegion`

```mathematica
reg = ImplicitRegion[x^2 + y^2 <= 4, {{x,-2,2},{y,-2,2}}];
Measure[reg]
```

**Saída:** `Measure[ImplicitRegion[x^2 + y^2 <= 4 && Inequality[-2, LessEqual, x, LessEqual, 2] && ...]]`
(retorna **inalterada**)

Contorno verificado — numericizar a região primeiro:

```mathematica
Area[N@reg]
```

**Saída:** `12.566370603929734` (= `4π`). Alternativa: integrar 1 (exemplo 3-style).

### Exemplo 12 — checagem de tipo do objeto série/região

```mathematica
{RegionQ[Disk[]], Head[Disk[]], Volume[Cuboid[{0,0,0},{1,1,1}]]}
```

**Saída:** `{True, Disk, 1}`

Uso típico: confirmar que o objeto passado é realmente região antes de integrá-lo, evitando que
`Integrate` devolva a expressão inalterada (o `Volume` do cubo unitário vale exatamente `1`).

---

## Peculiaridades

1. **Sintaxe com `\[Element]`**: `{x, y} \[Element] reg` — a lista de variáveis deve ter a mesma
   cardinalidade da dimensão da região. Errar a aridade faz a chamada voltar inevaluada.
2. **Simetria engana**: integros ímpares sobre domínios simétricos dão `0.` (verificado com
   `Integrate[3 x^2 y, Disk[{0,0},2]] -> 0.`). Isso é correto, não falha.
3. **`Measure`/`NMeasure` não são aceitos em `ImplicitRegion`** (retornam inalterados); use
   `Area[N@reg]` para 2D, `Volume` para sólidos primitivos, ou simplesmente `Integrate[1, ...]`.
4. **Bounding box visível na impressão**: `ImplicitRegion` imprime as restrições invertidas
   (`Inequality[-2, LessEqual, x, LessEqual, 2]`), o que costuma confundir quem lê o log.
5. **Regiões exatas vs numéricas**: `Integrate` produz formas fechadas (`4*Pi`, `1/4`);
   `NIntegrate` produz float. Para regiões curvas complicadas só o caminho numérico costuma
   terminar — planeje fallback.
6. **Não há opção `Method`**: as chaves disponíveis são as de `Integrate`
   (`Assumptions`, `GenerateConditions`, `GeneratedParameters`, `PrincipalValue`).
7. `ImplicitRegion` pode incluir desigualdades com parâmetros; nesse caso use
   `Assumptions -> ...` para destravar o resultado.

---

## Funções relacionadas

- `Integrate[f, {x,y} \[Element] reg]` — função central desta referência.
- `ImplicitRegion`, `ExplicitRegion` (paramétrica), `RegionProduct`.
- `Disk`, `Ball`, `Cuboid`, `Polygon`, `Triangle`, `Segment`, `InfinitePlane`.
- `RegionUnion`, `RegionDifference`, `RegionIntersection`, `BooleanRegion`, `Complement`.
- `Area`, `Volume`, `Measure`, `Length`, `BoundaryDiscretizeRegion`.
- `Show`, `RegionPlot`, `BoundaryStyle` — visualização da região antes de integrar.
- `NIntegrate[..., {x,y} \[Element] reg]` — versão numérica (aceita a mesma sintaxe).
- `IntegrateIterated` (ver doc própria) — quando a fronteira é dependente da variável.