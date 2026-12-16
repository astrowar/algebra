# OperatorForm

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/of_wls.wls`, `it_wls.wls`, `ex3.wls`. Toda saída é literal (`Short[expr, n]` para truncar).

## Status da operação: NÃO EXISTE

```mathematica
ValueQ[OperatorForm]
Names["*OperatorForm*"]
Names["*erativeOperator*"]
```

**Saída:** `False`, `{}`, `{}`

Não existe símbolo `OperatorForm` em nenhum contexto. A WL cobre o conceito por três mecanismos combinados — `Inactive` + objetos de exibição (`DisplayForm`, `TagBox`, `RowBox`, `TemplateBox`, `Interpretation`) + parsing de símbolos Unicode (`ToExpression["\[Integral] …"]`).

Nota conceitual importante: a WL *tem* um recurso chamado "operator forms" na interface (por exemplo `Derivative[1]` aplicado como operador prefixo, ou `D[#, x] &`), mas não expõe uma função pública chamada `OperatorForm`. O que se pode reproduzir é exatamente o mecanismo interno: operadores exibidos sem avaliação.

## O que faz (conceito → equivalente real)

Construir/apresentar uma construção como **operador** (símbolo operator-like com sintaxe própria — soma, integral, derivada) sem que ela avalie:

| Intenção | Primitive WL |
|---|---|
| operador inativo (não avalia) | `Inactive[Plus][a, b]` |
| forma-bruta usada na tela | `ToString[expr, StandardForm]` → `DisplayForm[RowBox[...]]` |
| operador personalizado visual | `DisplayForm[TemplateBox[{a,b}, "Plus"]]` |
| display tradicional (LaTeX-ish) | `TraditionalForm[...]` |
| operador "clicável"/documentado | `Interpretation[forma, displayform]` |
| parse de notação matemática Unicode | `ToExpression["\[Integral] f[x] \[DifferentialD]x"]` |
| segurar avaliação simples | `HoldForm[a + b]`, `Defer[...]` |

## Sintaxe e tipos

```mathematica
Inactive[op][args...]            (* head vira Inactive[op]; nao avalia *)
Activate[expr]                   (* re-ativa as partes inativas *)
Head[Inactive[Plus][a, b]]       (* => Inactive[Plus] *)
ToString[expr, StandardForm]     (* => String ou DisplayForm/RowBox conforme o form *)
DisplayForm[TemplateBox[args, name]]
RowBox[{...}] / TagBox[expr, tag, opts] / SuperscriptBox[base, exp]
Interpretation[display, tooltip]
ToExpression[string]              (* parseia notacao unicode; heads reais *)
HoldForm[expr] / Defer[expr]      (* variantes de supressao de avaliacao *)
```

Tipos: `op` é um símbolo (embutido como `Plus`, `Integrate`, `D`, ou arbitrário como `MyOp`); `args` são expressões quaisquer. `Inactive[op][args]` tem head `Inactive[op]`, logo `Head` != `op` — comparação exige cuidado. `DisplayForm[...]` produz objeto de exibição (não evaluable, apenas mostrável).

## Opções

Não há opções em `OperatorForm` (não existe). Nos equivalentes:

- `TagBox[expr, tag, BaseStyle -> ..., SyntaxForm -> ...]` — aceita opções de estilo; foi assim que a WL serializou o operador `+` (ver Exemplo 3).
- `Attributes[Inactive]` → `{HoldFirst, Protected, ReadProtected}`; `Attributes[HoldForm]` → `{HoldAll, Protected}`. São esses atributos que garantem a não-avaliação.
- `Options[Activate]` → vazio/relevante apenas via regras de ativação passadas posicionalmente: `Activate[expr, regra]`.

## Exemplos verificados

### Exemplo 1 — operador inativo de soma

```mathematica
Inactive[Plus][a, b]
```

**Saída:** `Inactive[Plus][a, b]`

Permanece como está: `a + b` nunca é computado.

### Exemplo 2 — head resultante

```mathematica
Head[Inactive[Plus][a, b]]
```

**Saída:** `Inactive[Plus]`

Este é o identificador confiável para detectar "termo operador inativo".

### Exemplo 3 — como a tela representa o operador (mecanismo interno)

```mathematica
ToString[Inactive[Plus][a, b], StandardForm]
```

**Saída:** `DisplayForm[RowBox[{a, TagBox[+, InactiveToken, BaseStyle -> Inactive, SyntaxForm -> +], b}]]`

Leitura: o operador é um `TagBox` com token `InactiveToken`, `SyntaxForm -> +` e estilo `BaseStyle -> Inactive`. Este é literalmente o "operator form" da interface: um box etiquetado que renderiza o símbolo infix.

### Exemplo 4 — ativar depois

```mathematica
Activate[Inactive[Plus][a, b]]
```

**Saída:** `a + b`

Padrão completo: construir operador inativo → exibir → ativar quando o cálculo deve acontecer.

### Exemplo 5 — TemplateBox / DisplayForm manual

```mathematica
DisplayForm[TemplateBox[{a, b}, "Plus"]]
```

**Saída:** `DisplayForm[TemplateBox[{a, b}, Plus]]`

Construção manual de um operador visual: argumentos + nome do template. Sem `SyntaxForm` ele não se comporta como infix, apenas aparece.

### Exemplo 6 — forma tradicional de integral inativa

```mathematica
ToString[TraditionalForm[Inactive[Integrate][Cos[x], x]]] // StringTake[#, 80] &
```

**Saída (truncada):** `\!\(\*FormBox[RowBox[List["cos", "(", "x", ")"]], "x"], "InactiveI`

Confirma a cadeia `FormBox → RowBox → TemplateBox[..., "InactiveI…"]` (o nome completo do template é cortado pelo `StringTake`).

### Exemplo 7 — Interpretation (operador com tooltip/forma alternativa)

```mathematica
Interpretation[Inactive[D][f[x], x], TraditionalForm[Derivative[1][f][x]]]
```

**Saída:** `Interpretation[Inactive[D][f[x], x], TraditionalForm[Derivative[1][f][x]]]`

Uso típico em documentação: o expression vale symbolicamente, o segundo argumento controla a renderização.

### Exemplo 8 — parse de notação Unicode matemática

```mathematica
ToExpression["\[Integral] f[x] \[DifferentialD]x"]
```

**Saída:** `Integrate[f[x], x]`

Ou seja: a notação visual de integral é convertida no head real `Integrate` — caminho inverso ao do Exemplo 3.

### Exemplo 9 — HoldForm como comparante

```mathematica
HoldForm[a + b]
```

**Saída:** `HoldForm[a + b]`

Diferença prática: `HoldForm` segura a expressão inteira; `Inactive` holding opera **por operador**, permitindo ativar só partes (Exemplo 10).

### Exemplo 10 — operador arbitrário (custom symbol)

```mathematica
Inactive[MyOp][1, 2]
```

**Saída:** `Inactive[MyOp][1, 2]`

Funciona com qualquer símbolo, definido ou não — a forma fica exibível sem significado semântico.

### Exemplo 11 — mapear operadores sobre uma lista de heads

```mathematica
Map[Inactive[#] &, {Plus, Times}]
```

**Saída:** `{Inactive[Plus], Inactive[Times]}`

Gera os próprios *heads* inativos, úteis para montar pipelines de exibição parametrizados.

### Exemplo 12 — comparação direta com alternativas de hold

```mathematica
{HoldForm[1 + 1], Inactive[Plus][1, 1]}
```

**Saída:** `{HoldForm[1 + 1], Inactive[Plus][1, 1]}`

Ambas exibem `1 + 1` sem calcular, mas têm heads diferentes (`HoldForm` vs `Inactive[Plus]`)  — daí a escolha de qual usar depende de você precisar ativar depois (`Inactive` permite) ou não (`HoldForm` não).

## Peculiaridades

1. **`ReleaseHold` não desfaz `Inactive`**: verificado `ReleaseHold[Inactive[Plus][1, 1]] → Inactive[Plus][1, 1]`. Para voltar ao valor usa-se `Activate`.
2. **Regras de `Activate` só aceitam símbolos/padrões de símbolo**: `Activate[Inactive[f][x], Inactive[f] -> Function[y, y^2]]` dispara `Activate::sympatt` ("Symbol or symbol pattern expected at position 2") e devolve a expressão intacta. Já `Activate[Inactive[g][x], g -> (# + 1 &)]` foi aceito sem erro mas o resultado exibido foi `g[x]` — ou seja, comportamento inesperado/instável neste kernel; prefira ativar por partes com `Activate[expr]` simples ou substituir manualmente com `/.`.
3. **`Head` engana**: quem testasse `Head[Inactive[Plus][a,b]] === Plus` obteria `False`; compare com `Inactive[Plus]`.
4. **`SyntaxForm` é o que dá appearance infix**: sem ele o operador renderiza como prefixo/função (Exemplo 5 vs Exemplo 3).
5. **Unicode depende de digitação correta**: `ToExpression["\[Integral] f[x] \[DifferentialD]x"]` funciona; tentativas com razão fracional tipo `∂/∂x` digitado como texto já falharam em testes anteriores deste ambiente (`ToExpression::sntx`) — use sempre o nome completo (`\[PartialD]`) ou `Inactive[D][...]`.
6. **Objetos de display não são expressions evaluáveis**: `DisplayForm[...]` serve para saída; aplicá-lo a mais código costuma não fazer nada.
7. **Probe cria símbolos**: `ValueQ[OperatorForm]` → `False` mas registra `Global`OperatorForm`.

## Funções relacionadas (verificação ValueQ)

Executado em lote (`of_wls.wls`, `it_wls.wls`):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `Inactive` | `True` | operador inativo (core do operator form) |
| `Activate` | `True` | reativa partes inativas |
| `HoldForm` | `True` | hold total, sem ativação parcial |
| `Hold` | `True` | contém avaliação |
| `DisplayForm` | `True` | caixa exibível |
| `TemplateBox` | `True` | template de exibição nomeado |
| `RowBox` | `True` | linha de boxes |
| `TagBox` | `True` | token com `SyntaxForm`/`BaseStyle` |
| `Interpretation` | `True` | forma + tooltip |
| `TraditionalForm` | `True` | notação tradicional |
| `ToExpression` | `True` | parse de notação Unicode |
| `Defer` | `True` | mantém forma, permite reavaliar depois |
| `OperatorForm` | `False` | **o nome do enum não existe** |