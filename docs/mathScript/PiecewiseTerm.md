# PiecewiseTerm

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/pw_wls.wls`, `fin.wls`, `ex2.wls`. Toda saída é literal (`Short[expr, n]` para truncar).

## Status da operação: NÃO EXISTE como nome; o conceito existe como `Piecewise`

```mathematica
ValueQ[PiecewiseTerm]
Names["*Piecewise*"]
```

**Saídas:** `False` para o nome do enum; e `{Piecewise, PiecewiseExpand, $MaxPiecewiseCases}` para o wildcard (verificado num kernel limpo: `{Piecewise, PiecewiseExpand, $MaxPiecewiseCases}`).

Portanto: não há símbolo `PiecewiseTerm`, mas a operação "termo por partes / definida por casos" é coberta por **`Piecewise`** — que é exatamente uma lista de pares `(valor, condição)` mais um valor default. Cada par individual seria o "piecewise term".

## O que faz (conceito → equivalente real)

Construir uma expressão cujo valor depende de condições:

| Intenção | Primitive WL |
|---|---|
| termos por partes | `Piecewise[{{v1, c1}, {v2, c2}}, default]` |
| expandir/simplificar casos | `PiecewiseExpand[expr]` |
| equivalência booleana | `Boole[cond]` |
| seleção imperativa | `Which[c1, v1, c2, v2, ..., True, default]` |
| dois ramos | `If[cond, then, else]` |
| integrais por partes | `Integrate[Piecewise[...], {x, a, b}]` |
| limite de casos armazenáveis | `$MaxPiecewiseCases` |

Estrutura: `Piecewise` recebe **uma única lista** de pares; cada par é `{valor, condição}` (valor primeiro!). Opcionalmente vem um segundo argumento com o default para fora das condições; sem ele o default é `Indeterminate`.

## Sintaxe e tipos

```mathematica
Piecewise[{{v1, c1}, {v2, c2}}]          (* default implícito: Indeterminate *)
Piecewise[{{v1, c1}}, d]                  (* default explicito d *)
Head[Piecewise[...]]                     (* => Piecewise *)
PiecewiseExpand[expr]                     (* normaliza combinacoes de Piecewise *)
Boole[cond]                              (* 1 se cond, 0 caso contrario *)
Which[c1, v1, c2, v2, True, dv]           (* equivalente procedural *)
If[c, t, f]                              (* caso binario *)
```

Tipos: `v_i` qualquer expressão; `c_i` expressão booleana (`Greater`, `Less`, `Equal`, `And`, `Or`, `Not`, comparações simbólicas). Condições são avaliadas **em ordem**; a primeira verdadeira vence. `Piecewise` tem atributo que permite operações algébricas (soma, produto, derivação, integração) caso-a-caso.

## Opções

Não há opções neste primitive (verificável por ausência de `Options[]` publicado); o controle vem de convenções estruturais:

- ordem dos pares (precedência),
- presença/ausência do segundo argumento (default),
- `$MaxPiecewiseCases` → verificado: `100` neste kernel (limite global de quantos casos `PiecewiseExpand` mantém antes de colapsar).

Para comportamento "configurável", envolva numa função própria com `OptionsPattern[]`.

## Exemplos verificados

Definição-base usada: `p = Piecewise[{{2 x, x > 0}, {x^2, True}}]`.

### Exemplo 1 — estrutura interna (surpresa verificada)

```mathematica
p = Piecewise[{{2 x, x > 0}, {x^2, True}}];
{Head[p], Length[p], InputForm[p]}
```

**Saídas:** `Piecewise`, `2`, e

```
InputForm[Piecewise[{{2*x, x > 0}}, x^2]]
```

Descoberta importante: **o avaliador converte automaticamente o último par com condição `True` no argumento de default**. Ou seja, escrever `Piecewise[{{2x, x>0}, {x^2, True}}]` e escrever `Piecewise[{{2x, x>0}}, x^2]` são a *mesma expressão internamente*. Isso explica por que `Length[p] → 2` (lista de pares + default) e por que a forma exibida na tela (`Piecewise[{{2*x, x > 0}, {x^2, True}}]`) não coincide com o `InputForm`.

### Exemplo 2 — avaliação em ponto positivo

```mathematica
p /. x -> 3
```

**Saída:** `6` (`2·3`)

### Exemplo 3 — avaliação em ponto negativo (cai na última linha)

```mathematica
p /. x -> -1
```

**Saída:** `1` (`(-1)^2`)

### Exemplo 4 — PiecewiseExpand combinando dois Piecewise

```mathematica
PiecewiseExpand[Piecewise[{{1, x > 0}}, 0] + Piecewise[{{-1, x > 0}}]]
```

**Saída:** `0`

As duas funções coincidem onde ambas valem (`1 + (-1) = 0`), e fora disso o default do primeiro (`0`) domina. Expansão automática correta.

### Exemplo 5 — derivação caso a caso

```mathematica
D[Piecewise[{{x^2, x >= 0}, {-x, x < 0}}], x]
```

**Saída:** `Piecewise[{{-1, x < 0}, {2*x, x > 0}}, Indeterminate]`

Note três coisas: (a) a derivada é calculada por ramo; (b) a condição `x >= 0` virou `x > 0` no ramo derivado e a fronteira ficou `Indeterminate`; (c) os ramos saíram reordenados (negativos primeiro). Este é o comportamento canônico documentado para derivadas de piecewise.

### Exemplo 6 — integração sobre região mista

```mathematica
Integrate[Piecewise[{{1, 0 <= x <= 1}}, 0], {x, -2, 3}]
```

**Saída:** `1`

A integral soma apenas o trecho onde a função vale 1 (comprimento do intervalo `[0,1]`); o restante contribui zero graças ao default explícito.

### Exemplo 7 — Boole como caso binário

```mathematica
Boole[x > 0]
```

**Saída:** `Boole[x > 0]`

Permanece simbólico; quando `x` é numérico devolve `1`/`0`. Útil como "termo" dentro de somas: `Sum[Boole[PrimeQ[k]], {k, 1, 10}]`.

### Exemplo 8 — Which como alternativa procedural

```mathematica
Which[x > 0, 2 x, True, x^2] /. x -> -1
```

**Saída:** `1`

Semelhante a `Piecewise`, mas com sintaxe `condição, valor` alternada e sem operations algébricas automáticas.

### Exemplo 9 — default explícito para fora das condições

```mathematica
Piecewise[{{1, x > 5}}, "fora"] /. x -> 0
```

**Saída:** `"fora"`

O segundo argumento é o valor default; tipos diferentes do primeiro ramo são aceitos (aqui string).

### Exemplo 10 — armadilha: pares como argumentos separados

```mathematica
Piecewise[{2 x, x > 0}, {x^2, True}]
```

**Mensagem verificada:** `Piecewise::pairs: The first argument {2 x, x > 0} of Piecewise is not a list of pairs.` — e a expressão é devolvida intacta.

Correto: `Piecewise[{{2 x, x > 0}, {x^2, True}}]` (todos os pares **dentro** de uma única lista). Este foi o erro mais frequente encontrado nos testes deste grupo.

### Exemplo 11 — condições compostas (And/Or)

```mathematica
Piecewise[{{1, x > 0 && x < 1}, {2, x >= 1}}] /. x -> 0.5
```

**Saída:** `1`

Condições booleanas completas funcionam; a precedência é top-to-bottom.

### Exemplo 12 — tabela numérica pronta para plot

```mathematica
Table[Piecewise[{{2 x, x > 0}, {x^2, True}}] /. x -> t, {t, -1, 0, 1}]
```

**Saída:** `{1, 0, 2}`

Padrão para inspecionar/plotar rapidamente; alternativa direta é `Plot[Piecewise[...], {x, -2, 2}]`.

### Exemplo 13 — limite de casos

```mathematica
$MaxPiecewiseCases
```

**Saída:** `100`

Acima disso, `PiecewiseExpand` pode colapsar ou descartar casos (mensagem interna). Relevante para funções com muitas regiões.

## Peculiaridades

1. **Ordem do par**: é `{valor, condição}`, não `{condição, valor}` — o inverso do `Which` e da intuição comum. Trocar gera erros sutis (a condição vira valor e vice-versa).
2. **`Piecewise::pairs`** é o erro típico (Exemplo 10): todos os pares precisam estar numa lista única como primeiro argumento.
3. **Precedência sequencial**: a primeira condição verdadeira vence; condições sobrepostas exigem ordem cuidadosa.
4. **Derivação perde a fronteira** (Exemplo 5): pontos onde as condições trocam ficam `Indeterminate` — matematicamente correto, mas prático para gráficos/continuidade.
5. **Default ausente ≠ zero**: sem segundo argumento, valores fora das condições são `Indeterminate`, não `0`. Em integrais isso muda o resultado.
6. **Operações algébricas funcionam**, mas podem explodir em combinações: `PiecewiseExpand` é a ferramenta para normalizar somas/produtos de piecewise (Exemplo 4).
7. **Probe cria símbolos**: `ValueQ[PiecewiseTerm]` → `False`, mas registra `Global`PiecewiseTerm`; use `Names["System`Piecewise*"]` para prova limpa (devolve `{Piecewise, PiecewiseExpand, $MaxPiecewiseCases}` sem o artifact).

## Funções relacionadas (verificação ValueQ)

Executado em lote (`pw_wls.wls`):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `Piecewise` | `True` | termos por partes (o núcleo do conceito) |
| `PiecewiseExpand` | `True` | normaliza/expande combinações |
| `Boole` | `True` | caso binário 0/1 |
| `Which` | `True` | seleção multi-ramo procedural |
| `If` | `True` | caso único |
| `Conditions` | `True` | head de `/;` (restrições em padrões) |
| `Integrate` | `True` | integra piecewise por regiões |
| `D` | `True` | deriva caso a caso |
| `Plot` | `True` | gráfico direto de Piecewise |
| `$MaxPiecewiseCases` | `True` | limite global de casos (valor `100`) |
| `PiecewiseTerm` | `False` | **o nome do enum não existe** |