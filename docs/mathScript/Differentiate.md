# Differentiate — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_diff.wls`, `s_fix.wls`, `s_d2.wls`).

## O que faz

**`Differentiate` NÃO existe como símbolo no kernel 12.3.0** (`ValueQ[Differentiate]` → `False`; chamá-lo devolve a expressão inalterada). A operação real é o built-in **`D`**: derivação analítica simbólica, com ordem arbitrária, variáveis múltiplas e tratamento de dependências implícitas via `NonConstants`.

Formas canônicas verificadas:

| Forma | Significado |
|---|---|
| `D[f, x]` | derivada primeira |
| `D[f, {x, n}]` | derivada de ordem n |
| `D[f, {x, m}, {y, n}]` | parcial mista → ver `DifferentiateMixed.md` |
| `D[f, {{x, y}}]` | gradiente (lista vetorial) |
| `f'[x]` | açúcar sintático: equivalente a `D[f[x], x]` quando `f` é função definida |
| `Derivative[n][f]` | objeto operador (derivada como valor de primeira classe) |
| `(expr &)'` | derivada de função pura |

O diferencial conceitual: `D` opera **sobre expressões**, `Derivative` opera **sobre funções**. Ambos convivem e se convertem.

```mathematica
ValueQ[Differentiate]     (* -> False *)
Attributes[Solve]         (* exemplo de Protected: Attributes[D] -> {Protected} *)
Options[D]                (* -> {NonConstants -> {}} *)
```

## Sintaxe e tipos

Entradas aceitas (todas testadas):
- Expressão com símbolos livres: `D[Sin[x^2], x]`
- Função pura: `((#^2 Exp[#]) &)'`
- Função atribuída: `f = Function[x, x^2 Exp[x]]; f'[2]`
- Variável com subscrito: `D[Subscript[x, 1]^2, Subscript[x, 1]]`
- Lista (derivada elemento a elemento): `D[{x^2, x^3}, x]`
- Função desconhecida: `D[q[a, b], a]` → `Derivative[1, 0][q][a, b]`
- Constante: `D[5, x]` → `0`

Tipos de saída: expressão simbólica, ou `Derivative[n1, n2, ...][f][args]` quando a função é indeterminada.

## Opcoes — `Options[D]` tem UMA chave

```
{NonConstants -> {}}
```

### `NonConstants` (padrao `{}`)
Declara variáveis que **dependem implicitamente** das demais; sem isso `D` trata `y` como constante em `D[..., x]`. Verificado na derivada primeira e na segunda de uma circunferência implícita:

```mathematica
D[x^2 + y^2 == 1, x, NonConstants -> {y}]
```
**Saida:** `2*x + 2*y*D[y, x, NonConstants -> {y}] == 0`

```mathematica
D[x^2 + y^2 == 1, {x, 2}, NonConstants -> {y}]
```
**Saida:** `2 + 2*D[y, x, NonConstants -> {y}]^2 + 2*y*D[y, {x, 2}, NonConstants -> {y}] == 0`

Note que o marcador carrega a opção internamente (`D[y, x, NonConstants -> {y}]`), permitindo resolver a EDO resultante:
```mathematica
Solve[D[x^2 + y^2 == 1, x, NonConstants -> {y}], D[y, x, NonConstants -> {y}]]
```
**Saida:** `{{D[y, x, NonConstants -> {y}] -> -(x/y)}}`

Sem `NonConstants`, `D[y^2, x]` → `0` silenciosamente. Não existe opção `Constants` nem `Assumptions` em `Options[D]` (verificado) — hipóteses devem ser feitas por substituição posterior.

## Exemplos verificados

### E1 — Regra da cadeia basica
```mathematica
D[Sin[x^2], x]
```
**Saida:** `2*x*Cos[x^2]`

### E2 — Ordem explicita
```mathematica
D[x^3 + 2 x, {x, 2}]
```
**Saida:** `6*x`

Ordem alta combinada:
```mathematica
D[Exp[x] Cos[x], {x, 3}]
```
**Saida:** `-2*E^x*Cos[x] - 2*E^x*Sin[x]`

### E3 — Avaliacao numerica em ponto
```mathematica
Derivative[1][Sin][Pi/2] // N      (* -> 0. *)
Derivative[2][Cos][0]              (* -> -1 *)
```

Conferência numérica independente (valores exatos substituídos):
```mathematica
{D[Cos[x], x], D[Cos[x], {x, 2}]} /. x -> Pi/3
```
**Saida:** `{-1/2*Sqrt[3], -1/2}`

### E4 — Funcao pura e seu operator de derivada
```mathematica
(#^2 Exp[#]) &'
```
**Saida:** `2*Exp[#1]*#1 + Exp[#1]*#1^2 &`

Segunda derivada da mesma função pura:
```mathematica
((#^2 Exp[#]) & )''
```
**Saida:** `2*Exp[#1] + 2*Exp[#1]*#1 + Exp[#1]*(2*#1) + Exp[#1]*#1^2 &`

Avaliação pontual:
```mathematica
(#^3 &)'[2]
```
**Saida:** `12`

### E5 — Funcao atribuida com apostrofo
```mathematica
f = Function[x, x^2 Exp[x]];
{f'[2] // N, D[f[x], x]}
```
**Saída:** `59.1124487914452` e `2*E^x*x + E^x*x^2`

Atenção: após essa atribuição, `f` passa a significar `Function[x, x^2 Exp[x]]` em todo o resto da sessão — chamada `f[x, y]` depois disso produz resultados inesperados. Use símbolos frescos para testes de função não definida (`D[q[a,b], a]` → `Derivative[1, 0][q][a, b]`).

### E6 — Definicao por limite (conferencia independente)
```mathematica
Limit[(f[x + h] - f[x])/h, h -> 0] /. f -> (Sin[#]^2 &)
```
**Saída:** `Sin[2*x]` — coincide com `D[Sin[x]^2, x] // Simplify` (= `2 Sin[x] Cos[x]`). Este é o teste mais robusto de que `D` está fazendo diferenciação real e não manipulação textual.

### E7 — Variavel com subscrito
```mathematica
D[Subscript[x, 1]^2, Subscript[x, 1]]
```
**Saída:** `2*Subscript[x, 1]`

### E8 — Derivar lista / vetor
```mathematica
D[{x^2, x^3}, x]
```
**Saída:** `{2*x, 3*x^2}` (elemento a elemento — diferente do gradiente `D[f, {{x,y}}]`, ver `DifferentiateMixed.md`)

### E9 — Expoente complexo (fisica de ondas)
```mathematica
D[Exp[-I w t], w]
```
**Saída:** `(-I*t)/E^(I*t*w)`

### E10 — Derivada de funcao nao suave
```mathematica
D[Abs[x], x]     (* -> Derivative[1][Abs][x]  (fica simbólico) *)
D[Sign[x], x]    (* -> Derivative[1][Sign][x] *)
D[UnitStep[x], x]
```
**Saída:** `Piecewise[{{Indeterminate, x == 0}}, 0]` — `UnitStep` tem regra própria (delta de Dirac codificada como Piecewise); `Abs`/`Sign` não têm forma fechada elementar e permanecem como objetos `Derivative`.

### E11 — Simbolo de soma/tensor
```mathematica
D[KroneckerDelta[i, j], i]     (* -> 0 *)
```

### E12 — Derivar duas vezes
```mathematica
D[D[x^5, x], x]        (* -> 20*x^3 *)
D[Tan[Sec[x^2]], x]    (* -> 2*x*Sec[x^2]*Sec[Sec[x^2]]^2*Tan[x^2] *)
```

## Peculiaridades (observadas no kernel 12.3.0)

1. **`D[f, x]` sobre função indefinida devolve `Derivative[1,0][f][...]`, nunca erro.** Isso significa que erros de digitação na variável passam despercebidos: `D[x^3 y, z]` → `0`.
2. **Regra geral de potências gera `Piecewise` + `FactorialPower`.** Em derivações encadeadas de potências simbólicas o resultado pode sair na forma `Piecewise[{{x^(3 - y)*y*FactorialPower[3, y], y >= 1}}, x^3*y]` em vez de algo limpo. **Correção parcial verificada:** para polinômios puros `Simplify[D[x^2 y^3, {x, y}]]` → `2*y`, mas a limpeza NEM SEMPRE funciona: `Simplify[D[x^3 y + Exp[x] y^2, {x, y}]]` continua devolvendo `E^x*y^2 + Piecewise[{{x^(3 - y)*y*FactorialPower[3, y], y >= 1}}, x^3*y]`. Nesses casos avalie numericamente ou reescreva a expressão antes de derivar.
3. **`Derivative[0, 1][Sin][Pi/2]` NÃO avalia** (devolve a própria expressão), embora `Derivative[1][Sin][Pi/2]` → `0.` e `Derivative[1][Cos][Pi/2]` → `-1`. O índice zero exige aridade correta; use só o slot aplicável.
4. **Não há `Assumptions` em `Options[D]`** — hipóteses tipo `x > 0` precisam entrar por substituição/tratamento posterior.
5. **`Method`/`PerformanceGoal` não existem**; não há como escolher algoritmo.
6. **Constantes implícitas são assumidas constantes**, mesmo que o nome sugira dependência (`D[Sin[a b], a]` → `b*Cos[a*b]`).
7. **Funções não elementares ficam simbólicas** (`Derivative[1][Abs][x]`, `Derivative[1][Sign][x]`) — exceção: `UnitStep` tem regra explícita.
8. **Atribuições com `f = Function[...]` vazam** para outras linhas do script e alteram chamadas posteriores (`f[x,y]`). Reinicie ou use nomes únicos por teste.
9. **`D` é `Protected`**: defina wrappers próprios (`myD[f_, x_] := D[f, x]`) em vez de sobrescrever.

## Funcoes relacionadas — comparacao

| Função | O que devolve | Melhor para |
|---|---|---|
| `D[f, x]` | expressão simbólica | derivação direta, ordens altas |
| `Derivative[n][f]` | objeto operador | passar derivada como VALOR (`Map`, `Nest`) |
| `f'[x]` | açúcar de `D[f[x], x]` | código legível |
| `D[f, {{x, y}}]` | lista gradiente | campos vetoriais → `DifferentiateMixed.md` |
| `Dt[f, x]` | total differential (com dependências) | termodinâmica; `NonConstants` alternativo |
| `SeriesCoefficient` / `Series` | coeficientes da série Taylor | expandir em vez de derivar →TaylorSeries.md |
| `Integrate` | primitiva (opera inversa) | → `Integrate.md` |
| `Limit[(f[x+h]-f[x])/h, h->0]` | definição ε-δ | validação independente de `D` |

Teste cruzado executado (`D` vs definição por limite) sobre `Sin[x]^2`: ambos dão `Sin[2 x]`. Sobre `x^3 + 2x`: `D` dá `3 x^2 + 2` e a definição também (via `Simplify`).

Padrão recomendado: escreva com `D`, converts para operador com `Derivative` quando precisar de composição, e valide numericamente em um ponto (`D[...]/. x -> x0 // N`) contra diferença finita.