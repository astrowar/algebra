# DerivativeOperator

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/dv.wls`, `dvop.wls`, `isd.wls`, `ex2.wls`. Toda saída é literal (`Short[expr, n]` para truncar).

## Status da operação: NÃO EXISTE

```mathematica
ValueQ[DerivativeOperator]
Names["*erativeOperator*"]
```

**Saída:** `False`, `{}`

Não há símbolo `DerivativeOperator` em nenhum contexto. O wildcard `*erativ*` num kernel limpo devolve apenas os nomes reais da família de derivação: `Derivative`, `DerivativeFilter`, `DerivativePDETerm`, `FinancialDerivative`, `IsDerivative`, `PIDDerivativeFilter` (ver doc `IsDerivative.md`). Ou seja: o conceito existe e é bem coberto, mas sob outros nomes.

## O que faz (conceito → equivalente real)

"Derivative operator" = a derivada tratada como **operador de função alta** (não como comando), isto é, algo que pode ser guardado numa variável, aplicado a várias funções, composto e iterado. Em WL há dois níveis:

1. **`D[expr, vars]`** — operador de derivação *procedural*: calcula a derivada analiticamente e devolve expressão avaliada.
2. **`Derivative[n1, n2, ...][f]`** — operador de derivação *funcional*: devolve uma função (ou head) sem avaliar. É a forma "operator-like" genuína: `Derivative[1][Sin]` → `Cos[#1] &`.

| Intenção | Primitive WL |
|---|---|
| derivar em relação a variável | `D[f[x], x]` |
| ordem n | `D[f[x], {x, n}]` |
| parcial múltipla | `D[f[x,y], {x,2}, {y,1}]` |
| operador reutilizável | `dop = Derivative[1]` |
| operador como função de função | `Derivative[1][Sin]` → `Cos[#1] &` |
| derivada implícita / total | `Dt[expr]` |
| mostrar sem calcular | `Inactive[D][expr, x]` |

## Sintaxe e tipos

```mathematica
D[expr, x]                     (* derivada primeira *)
D[expr, {x, n}]                (* ordem n *)
D[f[x, y], {x, 2}, {y, 1}]     (* parciais mistas *)
Derivative[n][f]               (* operador: funcao cujos n-esimas derivadas sao f *)
Derivative[n1, n2][f][x, y]    (* aplicada *)
Derivative[1][Sin]             (* => Cos[#1] & : pure function *)
Dt[expr]                       (* derivada total/implicita *)
```

Tipos: `n` deve ser `_Integer` positivo dentro de `Derivative[...]`; `expr` qualquer expressão; o resultado de `D` é uma expressão simbólica (nunca uma `Function`, salvo quando o argumento é ele próprio uma função). Importante: nas variáveis de `D`, use **argumentos de função** (`f[x]`), não símbolos átomos soltos — verificar Exemplo/Peculiaridades.

## Opções

`DerivativeOperator` não existe. O primitive real expõe opções:

```mathematica
Options[D]
```

**Saída:** `{NonConstants -> {}}`

- **`NonConstants -> {v1, v2, ...}`**: declara quais símbolos são constantes para fins de `D` (evita que `D[k x, x]` trate `k` como dependente). Tipo esperado: lista de símbolos.
- `Attributes[Derivative]` → `{NHoldAll}`: impede que `Derivative[n][f]` avalie prematuramente — é o atributo que permite usá-lo como operador adiado.

## Exemplos verificados

### Exemplo 1 — derivada básica

```mathematica
D[Sin[x^2], x]
```

**Saída:** `2*x*Cos[x^2]`

### Exemplo 2 — estrutura interna do resultado (o "operador" fica visível)

```mathematica
e1 = D[f[x], x];
{Head[e1], InputForm[e1]}
```

**Saída:** `Derivative[1][f]` e `InputForm[Derivative[1][f][x]]`

Ou seja: `D` devolve `Derivative[1][f][x]`, cuja raiz é literalmente um objeto-operador com a ordem embutida.

### Exemplo 3 — operador aplicado diretamente

```mathematica
dop = Derivative[1];
dop[f][x]
```

**Saída:** `Derivative[1][f][x]`

O operador foi guardado numa variável e aplicado: comportamento típico de um operator form.

### Exemplo 4 — segunda ordem via operador

```mathematica
Derivative[2][f][x]
```

**Saída:** `Derivative[2][f][x]` (permanece simbólico enquanto `f` é indeterminada)

### Exemplo 5 — Nest de operadores (iteração)

```mathematica
Nest[Derivative[1], Sin[x], 2]
```

**Saída:** `Derivative[2][Sin[x]]`

Peculiaridade: como `Sin[x]` é uma *expressão* (não uma `Function`), o operador se acumula em vez de produzir `Cos`/`-Sin`. A ordem cresce no head.

### Exemplo 6 — Composition de operadores

```mathematica
Composition[Derivative[1], Derivative[1]][Sin[x]]
```

**Saída:** `Derivative[2][Sin[x]]`

Dois operadores compostados equivalem a ordem 2 — composição funcional e acumulação de ordens coincidem aqui.

### Exemplo 7 — operador sobre lista de funções

```mathematica
Map[Derivative[1], {Sin[x], x^3, Exp[x]}]
```

**Saída:** `{Derivative[1][Sin[x]], Derivative[1][x^3], Derivative[1][E^x]}`

Como os argumentos são expressões, o operador permanece formal. Compare com o próximo exemplo, onde os argumentos são *funções*.

### Exemplo 8 — operador como função de função (forma mais "operator")

```mathematica
Map[Derivative[1], {Sin, Cos, Exp}]
```

**Saída:** `{Cos[#1] &, -Sin[#1] &, E^#1 &}`

Aqui `Derivative[1]` age como verdadeiro operador funcional: devolve **pure functions** prontas para aplicar. Este é o análogo mais fiel de "derivative operator".

### Exemplo 9 — parciais multivariável

```mathematica
Derivative[0, 1][f][x, y]
D[f[x, y], {x, 2}, {y, 1}]
```

**Saídas:** `Derivative[0, 1][f][x, y]` e `Derivative[2, 1][f][x, y]`

As ordens viram uma lista de inteiros — base da decomposição documentada em `DerivativeOrders.md`.

### Exemplo 10 — regra da cadeia computada por D

```mathematica
D[f[g[x]], x]
```

**Saída:** `Derivative[1][f][g[x]]*Derivative[1][g][x]`

`D` reconhece composição e aplica a regra da cadeia simbolicamente, usando o operador `Derivative` na saída.

### Exemplo 11 — operador adiado (não calcula)

```mathematica
Inactive[D][Sin[x], x]
Activate[Inactive[D][Sin[x], x]]
```

**Saídas:** `Inactive[D][Sin[x], x]` e `Cos[x]`

Para exibir "d/dx de ..." sem avaliação, envolva em `Inactive` (ver `OperatorForm.md` / `InactiveTerm.md`).

### Exemplo 12 — derivada total / implícita

```mathematica
Dt[Sin[x]]
```

**Saída:** `Cos[x]*Dt[x]`

`Dt` trata `x` como dependente, produzindo a notação com `Dt[x]` — distinto de `D`, que assume independência das variáveis listadas.

### Exemplo 13 — forma tradicional (display)

```mathematica
ToString[TraditionalForm[D[f[x], x, {x, 2}]]] // StringTake[#, 60] &
```

**Saída (truncada):** `\!\(\*FormBox[RowBox[{SuperscriptBox["f", TagBox[RowBox[{"(", ...`

Confirma que a saída é um `FormBox` com `SuperscriptBox` — a representação visual de derivada de ordem superior.

## Peculiaridades

1. **Símbolos átomos falham**: `D[a, b]` com ambos símbolos isolados não é derivada meaningful; a WL exige forma funcional (`f[x]`) ou usa `NonConstants`. Testes históricos neste ambiente registraram `General::ivar` quando se tenta especificar variáveis como `{{a,1},{b,2}}`.
2. **Expressão vs função**: `Derivative[1][Sin[x]]` ≠ `Derivative[1][Sin]`. O primeiro é um objeto simbólico; o segundo é uma `Function` (`Cos[#1] &`). Para pipelines operator-form, passe **funções**.
3. **Ordens não são sempre avaliadas**: `Nest[Derivative[1], Sin[x], 2]` produz `Derivative[2][Sin[x]]` (não `-Sin[x]`); use `D[Sin[x], {x, 2}]` para o valor explícito.
4. **`NHoldAll` em `Derivative`**: evita avaliação antecipada do operador; é o motivo de poder escreverse `Derivative[1][f]` sem erro mesmo com `f` indefinida.
5. **Opção única**: `D` só tem `NonConstants`. Não há opção de "modo operator" — a escolha é entre `D` (calcula) e `Derivative`/`Inactive[D]` (adiada).
6. **Probe cria símbolos**: escrever `ValueQ[DerivativeOperator]` registra `Global`DerivativeOperator`; checar ausência por `DownValues`/`Names["System`*"]`.

## Funções relacionadas (verificação ValueQ)

Executado em lote (`dv.wls`):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `D` | `True` | derivação calculada, opções `NonConstants` |
| `Derivative` | `True` | operador de ordem n, `NHoldAll` |
| `Dt` | `True` | derivada total/implícita |
| `Inactive` | `True` | adia a avaliação (`Inactive[D][...]`) |
| `Activate` | `True` | ativa depois |
| `MatchQ` | `True` | teste estrutural de derivada |
| `Head` | `True` | extrai `Derivative[n..][f]` |
| `Nest` | `True` | itera operadores |
| `Function` | `True` | recebe as pure functions resultantes |
| `DerivativeFilter` | `True` | filtro digital (imagens/sinais), nome parecido mas outra coisa |
| `DerivativeOperator` | `False` | **o nome do enum não existe** |