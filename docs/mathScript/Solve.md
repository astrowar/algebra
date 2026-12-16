# Solve — referência reescrita e aprofundada (kernel Wolfram 12.3.0)

Ambiente: Windows, `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel
**12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)** (`$Version`). Todas as saídas vieram de scripts
`.wls` reais executados com `-file` (`solve_refs/b.wls`, `c.wls`, `d2.wls`, `f.wls`, `g.wls`, `j.wls`,
`k.wls`, `l.wls`, `m.wls`, `n.wls`, `o.wls`, `p.wls` e casos isolados em `solve_refs/ind/`). Onde o
kernel contraria a documentação publicada, o texto marca isso explicitamente.

---

## O que faz

`Solve[eqn, vars]` resolve equações algébricas ou transcendentes de forma **simbólica exata** e devolve
uma **lista de listas de regras**, pronta para `/.`:

```mathematica
Solve[x^2 - 5 x + 6 == 0, x]
```

**Saída:** `{{x -> 2}, {x -> 3}}`

Estrutura verificada por `Head`: `{List, List, Rule}` — sempre lista de sublistas de `Rule`, nunca fórmula
lógica (papel de `Reduce`).

O que `Solve` **não** garante:

- Não descreve o conjunto-solução: desigualdades que definem regiões retornam `{}` + `Solve::fulldim`.
- Assume parâmetros genéricos: `Solve[a x == b, x]` → `{{x -> b/a}}`, ignorando `a == 0`; só
  `MaxExtraConditions -> All` expõe a condição.
- Usa inversas (`ArcSin`, `ProductLog`) e pode perder soluções → `Solve::ifun`.
- Famílias infinitas saem como `ConditionalExpression[valor, Element[C[1], Integers]]`.
- Domínio padrão `Complexes`, restringido por **argumento posicional** (3º argumento); não existe opção
  `Domain`.

| Retorno observado | Significado |
|---|---|
| `{{x -> v}, …}` | soluções encontradas |
| `{}` | **não há solução** (ex.: `Solve[x^2 == 2, x, Integers]`) |
| chamada **inalterada** | recurso/opção não suportada (`Method` inválido, `Modulus` + transcendente) — não significa ausência de soluções |
| `{{}}` | equação identicamente verdadeira / nada a isolar (`Solve[0 == 0, x]`, `Solve[True, x]`) |

---

## Sintaxe e formas

### Formas básicas

`Solve[eq, x]`, `Solve[eq, {x}]`, `Solve[{eq1, eq2}, {x, y}]`, `Solve[eq, vars, dom]` e
`Solve[eq, vars, opts...]`. Variável pode ser símbolo (`x`), expressão funcional (`f[x]`) ou até
`HoldForm[x]` — todos verificados, com retorno no formato normal (`{{x -> -2}, {x -> 2}}` para
`Solve[f[x]^2 == 4, f[x]]`). Casos concretos estão nas seções seguintes e em "Exemplos verificados".

Equação única e lista de equações têm o mesmo formato de retorno; a lista apenas define sistema:

```mathematica
Solve[{x^2 == 4, x > 0}, x]                   (* -> {{x -> 2}}, com Solve::fulldim impresso *)
Solve[{x + y == 3}, {x, y}]                   (* -> {{y -> 3 - x}} + Solve::svars *)
Solve[{x + y == 3, x + y == 4}, {x, y}]       (* -> {} inconsistente, sem mensagem *)
Solve[{x^2 + y^2 == 1}, {x, y}]               (* -> {{y -> -Sqrt[1 - x^2]}, {y -> Sqrt[1 - x^2]}} SEM ::svars *)
```

### Inequações

Desigualdades cuja solução é uma **região** fazem `Solve` devolver `{}`:

```mathematica
Quiet[Solve[x^2 < 4, x, Reals]]
```

**Saída:** `{{}}` + `Solve::fulldim: The solution set contains a full-dimensional component; use Reduce for complete solution information.`
Compare: `Reduce[x^2 < 4, x, Reals]` → `Inequality[-2, Less, x, Less, 2]`. Funcionam apenas casos com pontos
isolados ou domínio discreto:

```mathematica
Solve[x^2 == 4 && x < 0, x, Reals]      (* -> {{x -> -2}} *)
Solve[Abs[x] == 3, x, Reals]            (* -> {{x -> -3}, {x -> 3}} *)
Solve[x > 3 && x < 6, x, Integers]      (* -> {{x -> 4}, {x -> 5}} *)
Solve[x != 1, x, Reals]                 (* -> {{}} + ::fulldim *)
Solve[Sin[x] > 1/2 && x < 1, x, Reals]  (* -> {{}} + ::fulldim *)
```

Regra prática: **`Solve` devolve pontos; descrições de região são papel de `Reduce`.**

### Domínios

Domínio é o 3º argumento posicional; **não existe opção `Domain`** (`Solve[x^2 == 2, x, Domain -> Reals]`
devolve a chamada inalterada, **sem mensagem**).

| Chamada | Saída |
|---|---|
| `Solve[x^2 == 2, x, Complexes / Reals / Algebraics]` | `{{x -> -Sqrt[2]}, {x -> Sqrt[2]}}` |
| `Solve[x^2 == 2, x, Rationals / Integers]`, `Solve[x == Sqrt[2], x, Rationals]`, `Solve[Sqrt[x] == -1, x, Reals]` | `{}` |
| `Solve[x == 3/2, x, Rationals]` | `{{x -> 3/2}}` |
| `Solve[x^2 + 1 == 0, x, Reals]` | `{}` (vs. `{{x -> -I}, {x -> I}}` em `Complexes`) |
| `Solve[x^2 - 9 == 0, x, Primes]`, `Solve[p^2 - p - 2 == 0 && Element[p, Primes], p]` | `{{x -> 3}}`, `{{p -> 2}}` |
| `Solve[x^3 == x, x, Primes]` | `{}` |
| `Quiet[Solve[PrimePi[x] == 5, x, Primes]]` | `{{x -> 11}}` |
| `Solve[p + q == 5 && p q == 6 && Element[{p,q}, Primes], {p,q}]` | `{{p -> 2, q -> 3}, {p -> 3, q -> 2}}` |

**`Booleans` não é aceito.** Texto literal do kernel:

```mathematica
Solve[a && !b, a, Booleans]
```

**Saída:** `Solve::bddom: Value Booleans of the domain argument should be Complexes, Reals, Algebraics, Rationals, Integers, Primes, or Automatic.` + chamada inalterada.
Alternativas: `Resolve[a && !b, Booleans]` → `a && !b`; `SatisfiabilityInstances[a && !b, {a, b}]` → `{{True, False}}`.
Fórmula não-quantificada gera `Solve::naqs: a && b == True is not a quantified system of equations and inequalities.`

**Domínio + opção na mesma chamada perde o domínio:**

```mathematica
Solve[x^2 == 2, x, Reals, Modulus -> 5]
```

**Saída:** `Solve::mdom: Warning: Ignoring domain specification Reals; option setting Modulus -> 5 implies domain integers modulo 5.` seguido de `{}`.
Opções após o domínio são lidas como variáveis: `Solve[x^2 == 4, x, Quartics -> False, Reals]` →
`Solve::ivar: Quartics -> False is not a valid variable.`

### Variáveis e erros de entrada

| Chamada | Resultado |
|---|---|
| `Quiet[Solve[x^2 == 4, x^2]]`, `Solve[x^2 == 4, {{x}}]`, `Solve[x^2 - 4, x]` (sem `Equal`) | inerte (`::ivar` no primeiro caso) |
| `Solve[True, x]` / `Solve[2 == 2, x]` | `{{}}` |
| `Solve[2 == 3, x]` | `{}` |
| `Solve[x^2 == 4, {x, x}]` | `{{x -> -2}, {x -> 2}}` |
| `Solve[a x == b]` (sem vars) | `{{b -> a*x}}` — escolheu **`b`** |
| `Solve[x + y == 1]` (sem vars) | `{{y -> 1 - x}}` |

Omitir `vars` pode escolher a variável errada: sempre declare-as.

## Opcoes — `Options[Solve]` são exatamente 10 chaves

```mathematica
Options[Solve]
```

**Saída:** `{Assumptions :> $Assumptions, Cubics -> Automatic, GeneratedParameters -> C, InverseFunctions -> Automatic, MaxExtraConditions -> 0, Method -> Automatic, Modulus -> 0, Quartics -> Automatic, VerifySolutions -> Automatic, WorkingPrecision -> Infinity}`

Padrões críticos: **`MaxExtraConditions -> 0`** e `Cubics`/`Quartics -> Automatic` (não `True`).

### 1. `Assumptions` (padrão `$Assumptions`)

```mathematica
Solve[a x + b == 0, x, Assumptions -> a ∈ Reals]
```

**Saída:** `{{x -> ConditionalExpression[-(b/a), a != 0]}}` — a hipótese gerou condição explícita mesmo
com `MaxExtraConditions -> 0`. Também: `Block[{$Assumptions = a > 0}, Solve[x/a == 1, x]]` → `{{x -> a}}`;
`Solve[Sqrt[x]^2 == 4, x, Assumptions -> x >= 0]` → `{{x -> 4}}`. Lixo **não é recusado**: `"x >= 0"`, `5`
e `{x >= 0}` produziram saída normal sem mensagem.

### 2. `Cubics` (padrão `Automatic`)

```mathematica
Solve[x^3 - 3 x + 1 == 0, x]
```

**Saída:** `{{x -> Root[1 - 3*#1 + #1^3 & , 1, 0]}, {x -> Root[1 - 3*#1 + #1^3 & , 2, 0]}, {x -> Root[1 - 3*#1 + #1^3 & , 3, 0]}}`

Com `Cubics -> True` a mesma equação sai por Cardano com radicais complexos (*casus irreducibilis*: três
raízes reais sem expressão real por radicais):
`{{x -> ((-1 + I*Sqrt[3])/2)^(-1/3) + ((-1 + I*Sqrt[3])/2)^(1/3)}, …}`. `Cubics -> False` dá os mesmos
`Root` de `Automatic`. Com raiz racional presente `False` não impede radicais (a fatoração vem antes):
`Solve[x^3 - 2 x + 1 == 0, x, Cubics -> False]` → `{{x -> 1}, {x -> (-1 - Sqrt[5])/2}, {x -> (-1 + Sqrt[5])/2}}`.
Contraste: em `x^3 + 2 x^2 + 3 x + 4 == 0`, `Solve` devolve `Root` no padrão enquanto `Roots` devolve Cardano.

Inválido: `Cubics -> 1` ou `"no"` → `Solve::opttfa: Value of option Cubics -> 1 should be True, False, or Automatic.` + inerte.

### 3. `Quartics` (padrão `Automatic`)

```mathematica
Length /@ {Solve[x^4 + 2 x^2 + 3 x + 4 == 0, x], Solve[x^4 + 2 x^2 + 3 x + 4 == 0, x, Quartics -> False]}
```

**Saída:** `{4, 4}` — muda a forma, não a contagem. Com `False`: `{{x -> Root[4 + 3*#1 + 2*#1^2 + #1^4 & , 1, 0]}, …, {… , 4, 0]}}`.
Fatorável permanece intacta: `Solve[(x^2 - 2)(x^2 - 3) == 0, x, Quartics -> False]` →
`{{x -> -Sqrt[2]}, {x -> Sqrt[2]}, {x -> -Sqrt[3]}, {x -> Sqrt[3]}}`.
Inválido: `Quartics -> "no"` → `Solve::opttfa: Value of option Quartics -> no should be True, False, or Automatic.`

### 4. `GeneratedParameters` (padrão `C`)

```mathematica
Solve[Sin[x] == 0, x]
```

**Saída:** `{{x -> ConditionalExpression[2*Pi*C[1], Element[C[1], Integers]]}, {x -> ConditionalExpression[Pi + 2*Pi*C[1], Element[C[1], Integers]]}}`

```mathematica
Solve[Sin[x] == 0 && Cos[x] > 0, x, GeneratedParameters -> K]     (* -> {{x -> ConditionalExpression[2*Pi*K[1], Element[K[1], Integers]]}} *)
Solve[Tan[x] == 1, x, GeneratedParameters -> None]                 (* -> {{x -> ConditionalExpression[Pi/4 + Pi*None[1], Element[None[1], Integers]]}} *)
```

`None` **não remove** a constante: vira head literal. O mesmo com inteiros (`5[1]`) e símbolos em conflito
(`GeneratedParameters -> x` → `ConditionalExpression[2*Pi*x[1], …]` com `x` sendo a variável). Não há recusa nem mensagem.

### 5. `InverseFunctions` (padrão `Automatic`)

```mathematica
Solve[Sin[x] == 1/2 && 0 < x < Pi/2, x, InverseFunctions -> False]      (* -> {{x -> Pi/6}} *)
Solve[Sin[x] == 1/2, x, InverseFunctions -> True]                        (* -> duas famílias com C[1]: Pi/6 e (5*Pi)/6 *)
```

Inversas aninhadas reclamam:

```mathematica
Solve[Sin[x] == Sin[y] && x + y == 1, {x, y}]
```

**Saída:** `{{x -> 1 - ArcSin[Sin[y]]}}` + `Solve::incnst: Inconsistent or redundant transcendental equation. After reduction, the bad equation is -1 + ArcSin[Sin[x]] + ArcSin[Sin[y]] == 0.` (duas vezes), `Solve::ifun` e `Solve::svars`.
Com `InverseFunctions -> False` esse sistema cai em `Solve::nsmet` e volta inalterado.
Inválido: `"yes"` → `Solve::opttfa: Value of option InverseFunctions -> yes should be True, False, or Automatic.`

### 6. `MaxExtraConditions` (padrão `0`) — a opção mais importante

```mathematica
Solve[x/a == 1, x]                                  (* -> {{x -> a}} *)
Solve[x/a == 1, x, MaxExtraConditions -> All]       (* -> {{x -> ConditionalExpression[a, a != 0]}} *)
Solve[a x^2 + b x + c == 0, x]                      (* -> Bhaskara genérica: (-b ± Sqrt[b^2-4ac])/(2a) *)
```

```mathematica
Solve[a x^2 + b x + c == 0, x, MaxExtraConditions -> 1]
```

**Saída:** `{{x -> (-b - Sqrt[b^2 - 4*a*c])/(2*a)}, {x -> (-b + Sqrt[b^2 - 4*a*c])/(2*a)}, {x -> ConditionalExpression[-(c/b), a == 0]}}`

```mathematica
Solve[a x^2 + b x + c == 0, x, MaxExtraConditions -> All]
```

**Saída:** `{{x -> ConditionalExpression[-(c/b), a == 0 && b != 0]}, {x -> ConditionalExpression[(-b - Sqrt[b^2 - 4*a*c])/(2*a), a != 0]}, {x -> ConditionalExpression[(-b + Sqrt[b^2 - 4*a*c])/(2*a), a != 0]}}`

Verificado também: `-> -1`, `-> Automatic`, `-> Infinity` são aceites **sem mensagem** e agem como `0`;
somente `All` expande. Strings falham: `Solve::mec: The value of option MaxExtraConditions -> all should be a non-negative integer, Infinity, All, or Automatic.`
(a mensagem admite `Infinity`, que na prática não muda nada). Custo colateral:
`Solve[Sqrt[a x] == Sqrt[a] Sqrt[x], x]` → `{}` com `Solve::useq` +
`Solve::fdimc: When parameter values satisfy the condition a == 0 || Sqrt[a] != 0 || Sqrt[a] != 0, the solution set contains a full-dimensional component; use Reduce for complete solution information.`;
e `Solve[Log[a x] == Log[a] + Log[x], x, MaxExtraConditions -> All]` → inerte + `Solve::nsmet`.

### 7. `Method` (padrão `Automatic`)

Dos nomes testados só `"Reduce"` é aceito: `Solve[x^2 - 4 == 0, x, Method -> "Reduce"]` → `{{x -> -2}, {x -> 2}}`.

```mathematica
Solve[x^2 - 4 == 0, x, Method -> "GroebnerBasis"]
```

**Saída:** `Solve::method: Method "GroebnerBasis" is not a valid method.` + inerte.
Igual para `"Resultant"`, `"CubicFormula"`, `"AlgebraicNumber"`, `"Groebner"` e o inteiro `7`
(`Solve::method: Method "7" is not a valid method.`).

### 8. `Modulus` (padrão `0`) — primo **ou** composto

```mathematica
Solve[x^2 - 4 == 0, x, Modulus -> 5]        (* -> {{x -> 2}, {x -> 3}} *)
Solve[x^2 - 1 == 0, x, Modulus -> 12]       (* -> {{x -> 1}, {x -> 5}, {x -> 7}, {x -> 11}} *)
```

Quatro raízes porque 12 não é primo: estamos em Z₁₂, não num corpo. Contagens medidas para `x^2 - 1 == 0`:

| `Modulus` | 2 | 3 | 4 | 5 | 9 | 12 | 15 |
|---|---|---|---|---|---|---|---|
| resultado | `{{x->1},{x->1}}` | `{{x->1},{x->2}}` | `{{x->1},{x->3}}` | `{{x->2},{x->3}}` | `{{x->1},{x->8}}` | 4 raízes | 4 raízes |

O caso `Modulus -> 2` revela **multiplicidade** (`x² − 1 = (x − 1)²` módulo 2). Irredutibilidade ⇒ `{}`:
`Solve[x^5 - x + 1 == 0, x, Modulus -> 7]` → `{}`; `Solve[x^3 + x + 1 == 0, x, Modulus -> 2]` → `{}`.
Sistemas funcionam, mas a ordem interna das regras muda:
`Solve[{2 x + y == 3, x - y == 1}, {x, y}, Modulus -> 5]` → `{{y -> 2, x -> 3}}`;
`Solve[{x + y == 0, x + y == 1}, {x, y}, Modulus -> 3]` → `{}`;
`Solve[x y == 1, {x, y}, Modulus -> 5]` → `{{x -> 1, y -> 1}, {x -> 2, y -> 3}, {x -> 3, y -> 2}, {x -> 4, y -> 4}}`.

Valores inválidos — todos recusados com `::rmod`, chamada inalterada: `1` →
`Solve::rmod: Modulus 1 must be a non-negative integer other than 1.`; `-5`, `3.5`, `"5"`, `{5}` → mesma
mensagem com o valor impresso. **`Modulus -> -5` NÃO é normalizado** para 5 nesta versão: é erro.
Transcendentes falham: `Solve[Sin[x] == 0, x, Modulus -> 5]` → `Solve::nsmet` + inerte.

### 9. `VerifySolutions` (padrão `Automatic`) — reverificação substitutiva

```mathematica
Solve[Sqrt[x + 3] == x - 3, x]                              (* -> {{x -> 6}} *)
Solve[Sqrt[x + 3] == x - 3, x, VerifySolutions -> False]    (* -> {{x -> 1}, {x -> 6}} *)
```

`x -> 1` é espúrio (√4 ≠ −2). Idem `Sqrt[x - 1] == x - 3`: padrão/`True` → `{{x -> 5}}`; `False` →
`{{x -> 2}, {x -> 5}}`. Com intervalo a diferença desaparece:
`Solve[Tan[x] == 1 && 0 < x < Pi, x, VerifySolutions -> True]` → `{{x -> Pi/4}}`.
Inválido: `"maybe"` → `Solve::opttfa: Value of option VerifySolutions -> maybe should be True, False, or Automatic.`

### 10. `WorkingPrecision` (padrão `Infinity`)

```mathematica
Solve[x^5 - x + 1 == 0, x, WorkingPrecision -> 30]
```

**Saída (parcial):** `{{x -> -1.1673039782614186842560458998548421807205603715254890391401`30.}, {x -> -0.1812324444698753839018002377811206399687164661846230474376`29.367753129139906 - 1.0839…*I}, …}` —
precisões **heterogêneas** dentro da mesma resposta (`30.`, `` `29.367…` ``, `` `30.144…` ``).
Em transcendentes: `Solve[Sin[x] == 1/2 && 0 < x < Pi, x, WorkingPrecision -> 20]` →
`{{x -> 0.52359877559829887307710723054658381404`19.69897000433602}, {x -> 2.61799387799149436538553615273291907016`19.69897000433602}}`.
Anomalias: `WorkingPrecision -> 5` funciona (~4.37 dígitos nos componentes complexos), mas
`WorkingPrecision -> 0` devolve **`{}`** sem aviso. Strings: `Solve::precbd: Requested precision hi is not a machine-sized real number between $MinPrecision and $MaxPrecision.`

## Casos especiais documentados

### Catálogo de mensagens observado (textos literais)

| Tag | Texto (verbatim) | Gatilho verificado |
|---|---|---|
| `::ifun` | `Inverse functions are being used by Solve, so some solutions may not be found; use Reduce for complete solution information.` | `Solve[x/Sqrt[x] == Sqrt[x]/x == 1, x]` → `{{x -> 1}}` |
| `::incnst` | `Inconsistent or redundant transcendental equation. After reduction, the bad equation is -1 + ArcSin[Sin[x]] + ArcSin[Sin[y]] == 0.` | `Solve[Sin[x] == Sin[y] && x + y == 1, {x, y}]` |
| `::useq` | `The answer found by Solve contains equational condition(s) {…}. A likely reason for this is that the solution set depends on branch cuts of Wolfram Language functions.` | `Solve[Sqrt[a x] == Sqrt[a] Sqrt[x], x]` |
| `::fdimc` | `When parameter values satisfy the condition <cond>, the solution set contains a full-dimensional component; use Reduce for complete solution information.` | `Solve[a x == b, x, MaxExtraConditions -> All]` |
| `::fulldim` | `The solution set contains a full-dimensional component; use Reduce for complete solution information.` | `Solve[x^2 < 4, x, Reals]` |
| `::nsmet` | `This system cannot be solved with the methods available to Solve.` | `Solve[Log[a x] == Log[a] + Log[x], x]`, `Modulus` + transcendente |
| `::svars` | `Equations may not give solutions for all "solve" variables.` | `Solve[{x + y == 3}, {x, y}]` |
| `::ivar` | `x^2 is not a valid variable.` | `Solve[x^2 == 4, x^2]` |
| `::rmod` | `Modulus 3.5 must be a non-negative integer other than 1.` | `Modulus` inválido |
| `::opttfa` | `Value of option Cubics -> 1 should be True, False, or Automatic.` | opções booleanas com número/string |
| `::mec` | `The value of option MaxExtraConditions -> all should be a non-negative integer, Infinity, All, or Automatic.` | string em MEC |
| `::method` | `Method "GroebnerBasis" is not a valid method.` | `Method` desconhecido |
| `::bddom` | `Value Booleans of the domain argument should be Complexes, Reals, Algebraics, Rationals, Integers, Primes, or Automatic.` | 3º argumento `Booleans` |
| `::naqs` | `a && b == True is not a quantified system of equations and inequalities.` | fórmula não-quantificada |
| `::mdom` | `Warning: Ignoring domain specification Reals; option setting Modulus -> 5 implies domain integers modulo 5.` | domínio + `Modulus` |
| `::precbd` | `Requested precision hi is not a machine-sized real number between $MinPrecision and $MaxPrecision.` | `WorkingPrecision` inválido |

**Sobre `::bsol` e `::alrat`:** tentadas ~40 famílias de entradas (radicais aninhados com parâmetros,
`Sqrt[x^2+a^2] == a+1`, `Gamma[x] == 1`, `Zeta[x] == 0`, sistemas transcendentes com desigualdades,
`Floor`, `Mod`) e **nenhuma produziu essas duas tags** neste kernel; ademais
`Messages[MessageName[Solve, tag]]` falha para built-ins em 12.3 via `-file`, impossibilitando enumerá-las
programaticamente. Registro honesto: as tags transcendentes observáveis são `::ifun`, `::incnst`, `::useq`,
`::fdimc`, `::fulldim`, `::nsmet`. Use `Off[General::stop]` para ver repetições (senão aparece
`General::stop: Further output of Solve::fulldim will be suppressed during this calculation.`).

### Paramétricos com condição de existência

| Entrada | Padrão (`MEC -> 0`) | `MaxExtraConditions -> All` |
|---|---|---|
| `Solve[x/a == 1, x]` | `{{x -> a}}` | `{{x -> ConditionalExpression[a, a != 0]}}` |
| `Solve[a x == b, x]` | `{{x -> b/a}}` (+`::fdimc` se `a==0&&b==0`) | `{{x -> ConditionalExpression[b/a, a != 0]}}` |
| `Solve[a x^2+b x+c == 0, x]` | Bhaskara genérica (2) | 3 soluções condicionadas |
| `Solve[{a x == b, x + y == 0}, {x,y}]` | — | `{{y -> ConditionalExpression[-x, a == 0 && b == 0]}, {x -> ConditionalExpression[b/a, a != 0], y -> ConditionalExpression[-(b/a), a != 0]}}` |
| `Solve[{a x + y == 1, x + a y == 1}, {x,y}]` | `{{x -> -(-1 - a)^(-1), y -> (1 + a)^(-1)}}` — **perde `a == ±1` silenciosamente** | acrescenta `{{y -> ConditionalExpression[1 - x, a == 1]}}` |

Condições de ramo vêm embrulhadas e às vezes inutilizáveis diretamente:

```mathematica
Solve[Sqrt[x^2 + a^2] == a + 1, x, MaxExtraConditions -> All]
```

**Saída:** `{{x -> ConditionalExpression[-Sqrt[1 + 2*a], 1 + a - Sqrt[(1 + a)^2] == 0]}, {x -> ConditionalExpression[Sqrt[1 + 2*a], 1 + a - Sqrt[(1 + a)^2] == 0]}}`
(+ `::useq` e `::fdimc`). A condição usa `Sqrt[(1+a)^2]`, não `Abs`: decisão exige `Refine`/`Reduce`.

### Transcendentes

| Entrada | Saída |
|---|---|
| `Solve[Sin[x] == 0, x]` | famílias `2*Pi*C[1]` e `Pi + 2*Pi*C[1]`, ambas `Element[…, Integers]` |
| `Solve[Tan[x] == Sin[x], x]` | mesmas duas famílias baseadas em `C[1]` |
| `Solve[Exp[x] == Exp[-x], x]` | `(2*I)*Pi*C[1]` e `I*Pi + (2*I)*Pi*C[1]` |
| `Solve[2^x == 8, x]` | `((2*I)*Pi*C[1])/Log[2] + Log[8]/Log[2]` — a raiz 3 está embutida, não isolada |
| `Solve[Cosh[x] == 1, x]` / `Solve[Mod[x,2] == 1, x, Integers]` | `(2*I)*Pi*C[1]` / `1 + 2*C[1]` |
| `Solve[Log[x] == 2, x]` | `{{x -> E^2}}` |
| `Solve[Exp[x] == x^2, x]` | `{{x -> -2*ProductLog[-1/2]}, {x -> -2*ProductLog[1/2]}}` (+`::ifun`) |
| `Solve[x^x == 2, x]`, `Solve[Log[x] == Sqrt[x], x]` | `{{x -> Log[2]/ProductLog[Log[2]]}}`, `{{x -> 4*ProductLog[-1/2]^2}}` |
| `Solve[BesselJ[0, x] == 0, x]`, `Solve[ArcSin[x] == ArcCos[x], x]` | `{{x -> -BesselJZero[0, 1]}}`, `{{x -> 1/Sqrt[2]}}` |
| `Solve[Gamma[x] == 1, x]` | `Root[{-1 + Gamma[#1] & , -3.143580888349980058694358781820227899566669604061557345779`30.}]` |
| `Solve[Zeta[x] == 0, x]` | `{{x -> -56}}` (zero trivial par, correto) |
| `Solve[Sin[x] == 1/2 && 0 < x < Pi, x]` | `{{x -> Pi/6}, {x -> (5*Pi)/6}}` — restrição mata a família |
| `Solve[Sin[x] == x/10, x]`, `Solve[Floor[x] == 3, x]`, `Solve[{Sin[x]==y, Cos[y]==x}, {x,y}]` | chamadas **inalterada** |

Em `rule[[1,2]]` está o `ConditionalExpression`; `First[%]` dá o valor e `Last[%]` a condição.

### Sistemas lineares e não lineares

Lineares: solução única → uma sublista; inconsistentes → `{}`; subdeterminados → variáveis livres + `::svars`.
Não lineares verificadas:

```mathematica
Solve[{x^2 + y^2 == 4, x + y == 0}, {x, y}]                    →  {{x -> -Sqrt[2], y -> Sqrt[2]}, {x -> Sqrt[2], y -> -Sqrt[2]}}
Solve[{x^2 + y^2 == 10, x y == 3}, {x, y}]                     →  4 soluções
Solve[{x1+x2+x3 == 3, x1 x2 x3 == 2, x1^2+x2^2+x3^2 == 5}, {x1,x2,x3}]  →  6 sublistas
```

Coeficientes aproximados contaminam a resposta inteira: `Solve[N[Pi] x == 1, x]` → `{{x -> 0.3183098861837907}}`;
`Solve[x^2 - 1.41 x + 0.49 == 0, x]` → `{{x -> 0.6211847269287992}, {x -> 0.7888152730712007}}`.
Exatos mistos permanecem exatos: `Solve[x/2 + 1/3 == 1, x]` → `{{x -> 4/3}}`.

Domínios discretos dão soluções finitas:

```mathematica
Solve[x^2 + y^2 == 25, {x, y}, Integers]
```

**Saída:** `{{x -> -5, y -> 0}, {x -> -4, y -> -3}, {x -> -4, y -> 3}, {x -> -3, y -> -4}, {x -> -3, y -> 4}, {x -> 0, y -> -5}, {x -> 0, y -> 5}, {x -> 3, y -> -4}, {x -> 3, y -> 4}, {x -> 4, y -> -3}, {x -> 4, y -> 3}, {x -> 5, y -> 0}}`

### Objetos `Root` quando o grau ≥ 5 (e quando não)

```mathematica
Solve[x^5 - 11 x + 6 == 0, x]
```

**Saída:** `{{x -> Root[6 - 11*#1 + #1^5 & , 1, 0]}, …, {x -> Root[6 - 11*#1 + #1^5 & , 5, 0]}}`

Ordenação dos índices medida (`Table[N[Root[#^5 - # - 1 &, k]], {k, 1, 5}]`): raiz real primeiro, depois
pares conjugados adjacentes (`{1.1673…, -0.7649… - 0.3525…I, -0.7649… + 0.3525…I, 0.1812… - 1.0840…I, 0.1812… + 1.0840…I}`).
Terceiro argumento é decorativo na prática: `N@Root[-1 - #1 + #1^5 & , 2]` e `N@Root[-1 - #1 + #1^5 & , 2, 0]`
dão ambos `-0.7648844336005847 - 0.3524715460317262*I`.

Coeficientes simbólicos ⇒ forma de **2 argumentos** (sem intervalo de isolamento):

```mathematica
Solve[x^5 + x + a == 0, x]
```

**Saída:** `{{x -> Root[a + #1 + #1^5 & , 1]}, …, {x -> Root[a + #1 + #1^5 & , 5]}}`

Grau alto não implica perda de radicais se houver estrutura:

```mathematica
Solve[x^5 - 32 == 0, x]          →  {{x -> 2}, {x -> -2*(-1)^(1/5)}, {x -> 2*(-1)^(2/5)}, {x -> -2*(-1)^(3/5)}, {x -> 2*(-1)^(4/5)}}
Solve[x^6 - 64 == 0, x]          →  6 valores por radicais de (-1)^(1/3) e (-1)^(2/3)
Solve[x^3 - 6 x^2 + 11 x - 6 == 0, x]  →  {{x -> 1}, {x -> 2}, {x -> 3}}
Solve[Product[x - k, {k, 1, 3}] == 0, x]  →  {{x -> 1}, {x -> 2}, {x -> 3}}
Solve[(x - 2)^5 == 0, x]         →  5 sublistas (multiplicidade preservada)
Solve[x^12 - 2 x + 1 == 0, x]    →  {{x -> 1}, 11 × Root[…, k, 0]}
```

### `Modulus`: composto vs. primo

- **Primo `p`:** corpo F_p; grau n ⇒ no máximo n raízes distintas, cada uma listada uma vez
  (`Modulus -> 5` em `x³ − 1` → `{{x->1},{x->2},{x->4}}`).
- **Composto `m`:** Z_m tem divisores de zero; raízes podem dobrar/quadruplicar (medido: 4 para `x²−1`
  em `m = 8, 12, 15, 16` — CRT implícito).
- **Multiplicidade** visível em `m = 2`. **`Modulus -> 0`** desliga; `1`, negativos, float, string e lista → `::rmod`.
- Combinar com domínio posional → `::mdom` e domínio ignorado.

### Desempenho (medições brutas, dependentes de máquina)

`AbsoluteTiming` em processos separados: `Solve[x^7 - 3 x + 1 == 0, x]` 0.0102 s, `NSolve` 0.0097 s,
`Reduce` 0.0078 s, `NRoots` 0.0003 s, `Roots` 0.0017 s. Em 4 equações quadráticas em 4 variáveis:
`Solve` 0.0766 s contra `NSolve` 0.0359 s (~2×). Problemas pequenos estão no ruído; a vantagem de
`NSolve` aparece em sistemas multi-variáveis.

## Solve vs Reduce vs NSolve vs FindRoot vs NRoots vs Roots

Mesmo input aplicado aos seis (`(inerte)` = chamada devolvida sem alteração; `(erro)` = mensagem).

| Aspecto | `Solve` | `Reduce` | `NSolve` | `FindRoot` | `NRoots` | `Roots` |
|---|---|---|---|---|---|---|
| Formato | `{{x->v},…}` regras | fórmula lógica \|\|/&& | `{{x->num},…}` | `{x->num}` (uma só) | `x==…\|\|…` | `x==…\|\|…` |
| Exactidão | simbólica exata | exata + condições | numérica | numérica local | numérica | exata (radicais/`Root`) |
| Completude | não (perde/rasca) | sim, decisão total | todas raízes polinomiais | não (1 raíz, chute) | todas (polinômio 1 var.) | sim (polinomial) |
| Condições em parâmetros | só com `MEC -> All` | sempre | nunca | n/a | nunca | com `Using ->` |
| Desigualdades | `{{}}` + `::fulldim` | resolve | `{{}}` | `(erro)` | `(inerte)` | `(inerte)` |
| `Integers/Rationals/Primes` | sim (3º arg) | sim | não | não | não | não |
| Transcendentes | família `C[1]` | família + domínios | família numérica | 1 solução | `(inerte)` | `(inerte)` |
| Multiplicidade | replicada | não | não | n/a | aparece | `Multiplicity -> n` |
| Precisão arbitrária | `WorkingPrecision` | `WorkingPrecision` | nativa | `WorkingPrecision` | nativa | n/a |
| `Modulus` | sim | sim | não | não | não | sim |
| Múltiplas variáveis | sim | sim | sim | sim (chutes em lista) | `(inerte)` | `(inerte)` |

Resultados literais por input (`S` = Solve, `R` = Reduce, `NS` = NSolve, `FR` = FindRoot, `NR` = NRoots, `Ro` = Roots):

| Input | Saídas observadas |
|---|---|
| `x^2 - 5 x + 6 == 0` | S `{{x -> 2}, {x -> 3}}`; R `x == 2 \|\| x == 3`; NS `{{x -> 2.}, {x -> 3.}}`; FR `{x,0}` → `{x -> 2.0000000000000004}`; NR `x == 2. \|\| x == 3.`; Ro `x == 2 \|\| x == 3` |
| `x^3 + 2 x^2 + 3 x + 4 == 0` | S 3 × `Root[4 + 3*#1 + 2*#1^2 + #1^3 & , k, 0]`; R disjunção dos mesmos `Root`; NS `-1.6506291914393882`, `-0.17468540428030588 ± 1.5468688872313963*I`; FR `{x,-3}` → `{x -> -1.6506291914393882}`; NR cadeia numérica; **Ro Cardano**: `x == (-2 - 5^(2/3)/(-7 + 3*Sqrt[6])^(1/3) + (5*(-7 + 3*Sqrt[6]))^(1/3))/3 \|\| …` |
| `x^5 - x - 1 == 0` | S/R/Ro cinco `Root[-1 - #1 + #1^5 & , k, 0]`; NS `{{x -> -0.7648844336005847 - 0.35247154603172626*I}, …, {x -> 1.1673039782614187}}`; NR mesma cadeia (último dígito difere de NS: artefato binário); FR exige chute, devolve uma raíz |
| `Sin[x] == 1/2` | S duas famílias `ConditionalExpression`; R `Element[C[1], Integers] && (x == Pi/6 + 2*Pi*C[1] \|\| x == (5*Pi)/6 + 2*Pi*C[1])`; NS `1.*(0.5235987755982989 + 6.283185307179586*C[1])` etc.; FR `{x,0.1}` → `{x -> 0.5235987755982989}`; NR, Ro `(inerte)` |
| `{x + y == 3, x - y == 1}` | S `{{x -> 2, y -> 1}}`; R `x == 2 && y == 1`; NS `{{x -> 2., y -> 1.}}`; FR `{x -> 2., y -> 1.}`; NR, Ro `(inerte)` |
| `x^2 < 4` | S `{{}}` + `::fulldim`; R `Inequality[-2, Less, x, Less, 2]`; NS `{{}}`; FR `FindRoot::nlnum: The function value {True} is not a list of numbers with dimensions {1} at {x} = {0.}.` + inerte; NR, Ro `(inerte)` |
| `a x == b` | S `{{x -> b/a}}`; R `(b == 0 && a == 0) \|\| (a != 0 && x == b/a)`; R (Integers) `Element[a, Integers] && Element[C[1], Integers] && b == a*C[1] && x == C[1]`; NS `{{x -> (1.*b)/a}}`; Ro `x == b/a`; NR `(inerte)` |

Contraste mais útil da tabela: para `x^3 + 2 x^2 + 3 x + 4 == 0`, `Solve` prefere `Root` no padrão
enquanto `Roots` insiste em radicais de Cardano; e para desigualdades apenas `Reduce` descreve a região.

## Exemplos verificados (executados no kernel 12.3.0)

Formato: código executado e saída literal do kernel.

### E1 — Quadrática
```mathematica
Solve[x^2 - 5 x + 6 == 0, x]                       (* -> {{x -> 2}, {x -> 3}} *)
Solve[{x + y == 3, x - y == 1}, {x, y}]            (* -> {{x -> 2, y -> 1}} *)
Solve[{x^2 + y^2 == 1, x - y == 0}, {x, y}]        (* -> {{x -> -(1/Sqrt[2]), y -> -(1/Sqrt[2])}, {x -> 1/Sqrt[2], y -> 1/Sqrt[2]}} *)
```

### E2 — Domínio elimina complexos
```mathematica
Solve[x^2 + 1 == 0, x, Reals]   (* -> {} ; sem domínio: {{x -> -I}, {x -> I}} *)
```

### E3 — Diofantino com família infinita
```mathematica
Solve[2 x + 3 y == 7, {x, y}, Integers]
```
**Saída:** `{{x -> ConditionalExpression[2 + 3*C[1], Element[C[1], Integers]], y -> ConditionalExpression[1 - 2*C[1], Element[C[1], Integers]]}}`

### E4 — Domínio `Primes`
```mathematica
Solve[p + q == 5 && p q == 6 && Element[{p, q}, Primes], {p, q}]   (* -> {{p -> 2, q -> 3}, {p -> 3, q -> 2}} *)
Quiet[Solve[PrimePi[x] == 5, x, Primes]]                           (* -> {{x -> 11}} *)
```

### E5 — Intervalo sobre `Integers` vs. região sobre `Reals`
```mathematica
Solve[x > 3 && x < 6, x, Integers]      (* -> {{x -> 4}, {x -> 5}} *)
Solve[x^2 < 4, x, Reals]                (* -> {{}} + Solve::fulldim ; correto: Reduce[..., x, Reals] -> Inequality[-2, Less, x, Less, 2] *)
```

### E6 — Igualdade + desigualdade filtra ponto
```mathematica
Solve[x^2 == 4 && x > 0, x, Reals]      (* -> {{x -> 2}} *)
```

### E7 — Condição de existência paramétrica
```mathematica
Solve[x/a == 1, x]                                   (* -> {{x -> a}} *)
Solve[x/a == 1, x, MaxExtraConditions -> All]         (* -> {{x -> ConditionalExpression[a, a != 0]}} *)
```

### E8 — Bhaskara genérica e completa
```mathematica
Solve[a x^2 + b x + c == 0, x]
```
**Saída:** `{{x -> (-b - Sqrt[b^2 - 4*a*c])/(2*a)}, {x -> (-b + Sqrt[b^2 - 4*a*c])/(2*a)}}`
Com `MaxExtraConditions -> All`, três sublistas condicionadas (`a == 0 && b != 0` além de `a != 0`).

### E9 — Família transcendental
```mathematica
Solve[Tan[x] == 1, x]                        (* -> {{x -> ConditionalExpression[Pi/4 + Pi*C[1], Element[C[1], Integers]]}} *)
Solve[Sin[x] == 1/2 && 0 < x < Pi, x]        (* -> {{x -> Pi/6}, {x -> (5*Pi)/6}} *)
```

### E10 — Raiz espúria filtrada por padrão
```mathematica
Solve[Sqrt[x + 3] == x - 3, x]                                  (* -> {{x -> 6}} *)
Solve[Sqrt[x + 3] == x - 3, x, VerifySolutions -> False]         (* -> {{x -> 1}, {x -> 6}} *)
```

### E11 — Quíntico irredutível ⇒ `Root`
```mathematica
Solve[x^5 - x - 1 == 0, x]      (* -> cinco objetos Root[-1 - #1 + #1^5 & , k, 0] *)
N[%]                            (* -> raiz real 1.1673039782614187 e dois pares conjugados *)
```

### E12 — Modular: composto, multiplicidade e irredutibilidade
```mathematica
Solve[x^2 - 1 == 0, x, Modulus -> 12]     (* -> {{x -> 1}, {x -> 5}, {x -> 7}, {x -> 11}} *)
Solve[x^2 - 1 == 0, x, Modulus -> 2]      (* -> {{x -> 1}, {x -> 1}} *)
Solve[x^5 - x + 1 == 0, x, Modulus -> 7]  (* -> {} *)
Solve[{2 x + y == 3, x - y == 1}, {x, y}, Modulus -> 5]   (* -> {{y -> 2, x -> 3}} *)
```

### E13 — Raiz múltipla preservada
```mathematica
Solve[(x - 1)^2 (x - 3) == 0, x]      (* -> {{x -> 1}, {x -> 1}, {x -> 3}} *)
```

### E14 — Grau 6 resolvido por radicais
```mathematica
Solve[x^6 - 64 == 0, x]
```
**Saída:** `{{x -> -2}, {x -> 2}, {x -> -2*(-1)^(1/3)}, {x -> 2*(-1)^(1/3)}, {x -> -2*(-1)^(2/3)}, {x -> 2*(-1)^(2/3)}}`

### E15 — Transcendental com `ProductLog`
```mathematica
Solve[Exp[x] == x^2, x]      (* -> {{x -> -2*ProductLog[-1/2]}, {x -> -2*ProductLog[1/2]}} (+ Solve::ifun) *)
```

### E16 — Variável funcional
```mathematica
Solve[f[x]^2 == 4, f[x]]      (* -> {{f[x] -> -2}, {f[x] -> 2}} *)
```

### E17 — Coeficiente aproximado contamina o resultado
```mathematica
Solve[N[Pi] x == 1, x]                    (* -> {{x -> 0.3183098861837907}} *)
Solve[x^2 - 1.41 x + 0.49 == 0, x]        (* -> {{x -> 0.6211847269287992}, {x -> 0.7888152730712007}} *)
Solve[x/2 + 1/3 == 1, x]                  (* -> {{x -> 4/3}} *)
```

### E18 — Sistema só em uma das variáveis
```mathematica
Solve[{x^2 + y^2 == 1}, {x, y}]      (* -> {{y -> -Sqrt[1 - x^2]}, {y -> Sqrt[1 - x^2]}} (sem ::svars) *)
```

## Peculiaridades e armadilhas

1. **`x /. {}` devolve `x` silenciosamente** — teste `Length[sol] == 0` antes de aplicar regras.
   Contrastes medidos: `Values[{}]` → `{}`, mas `{}[[1]]` → `{}` (sem erro) e `First[{}]` → inerte.
2. **`{}` tem dois significados**: `{}` = sem solução; chamada **inalterada** = "não sei". Confundi-los
   leva a conclusões erradas sobre existência (`Solve[Sin[x] == x/10, x]`, `Solve[Floor[x] == 3, x]`,
   `Solve[Sin[x] == 0, x, Modulus -> 5]` são inertes).
3. **Desigualdades regionais ⇒ `{{}}`** + `::fulldim`; regiões são papel de `Reduce`. Sob `Integers` funciona.
4. **`Modulus -> -5` é erro**, não normalização; compostos funcionam mas multiplicam raízes.
5. **Ordem das soluções não é confiável**: `Solve[(x - Sqrt[3]) (x - 1) (x + Pi) == 0, x]` →
   `{{x -> 1}, {x -> Sqrt[3]}, {x -> -Pi}}`; em sistemas modulares a ordem interna das regras muda
   (`{{y -> 2, x -> 3}}`). Ordene você mesmo (`SortBy[vals, N]`). Índices de `Root` seguem convenção própria.
6. **Raízes múltiplas aparecem duplicadas** (`(x-1)^2(x-3)` → 3 sublistas; `(x-2)^5` → 5; `Modulus -> 2` →
   `{{x->1},{x->1}}`).
7. **`MaxExtraConditions -> 0` é perigoso por padrão** (`{a x + y == 1, x + a y == 1}` esquece `a == ±1`), e
   `MEC -> -1/Automatic/Infinity` são aceites em silêncio agindo como `0`: só `All` faz algo.
8. **`GeneratedParameters -> None` não remove a constante**: produz `None[1]` (idem `5[1]`, `x[1]`).
9. **`ToRules` explode com `ConditionalExpression`**: `ToRules::elist: List encountered during logical expansion of {{x -> ConditionalExpression[…]}}` +
   inerte. Também `ToRules[{x -> 2}]` falha com a mesma tag — `ToRules` espera **uma** regra ou fórmula lógica.
   Pipeline seguro: `x /. sol` ou `Values @ sol`.
10. **`Domain -> Reals` não existe** e é ignorado em silêncio; domínio é posicional. **`Booleans`** dispara
    `::bddom` — use `Resolve`/`SatisfiabilityInstances`.
11. **Domínio + `Modulus` ⇒ `::mdom`** e o domínio é descartado; opções após o domínio viram variáveis (`::ivar`).
12. **`WorkingPrecision -> 0` devolve `{}`** sem aviso, e a precisão resultante é heterogênea entre componentes
    (complica comparações com `==`; use tolerância).
13. **`VerifySolutions -> False` introduz raízes espúrias deliberadamente** — única forma verificada de fazer
    `Solve` responder errado de propósito.
14. **Omitir `vars` pode escolher a variável errada**: `Solve[a x == b]` → `{{b -> a*x}}`.
15. **Identidades viram `{{}}`**: `Solve[0 == 0, x]`, `Solve[True, x]`, `Solve[Sin[x]^2 + Cos[x]^2 == 1, x]`;
    `Solve[D[g[x], x] == 0, g]` → `{}`.
16. **Mensagens repetitivas são suprimidas** por `General::stop`; use `Off[General::stop]`.
17. **Formato**: `MatchQ[Solve[x^2==4,x], _List]` → `True`, mas `MatchQ[First@Solve[x^2==4,x], _Rule]` → `False`
    (o primeiro nível é uma *lista* de regras).
18. **`Inactive[Solve][x^2 - 5 x + 6 == 0, x]`** fica inerte e `Activate` restaura `{{x -> 2}, {x -> 3}}`.

## Funcoes relacionadas

- **`Values`** — extrai valores mantendo estrutura: `Values @ Solve[x^2 - 5 x + 6 == 0, x]` → `{{2}, {3}}`
  (ao contrário de `x /. sol`, que achata para `{2, 3}`).
- **`SolveValues`** — **existe** em 12.3 (`MemberQ[Names["System`*"], "SolveValues"]` → `True`). Devolve lista
  simples: `SolveValues[x^2 - 5 x + 6 == 0, x]` → `{2, 3}`; sistemas → `{{-(1/Sqrt[2]), -(1/Sqrt[2])}, {1/Sqrt[2], 1/Sqrt[2]}}`;
  respeita domínio e inequações isoladas (`SolveValues[Sin[x] == 1/2 && 0 < x < Pi, x]` → `{Pi/6, (5*Pi)/6}`).
  Seu `Options[SolveValues]` é **idêntico** ao de `Solve` (as mesmas 10 chaves); emite `SolveValues::svars`. Ver `SolveValues.md`.
- **`ToRules`** — converte regra/fórmula em regras; falha (`ToRules::elist`) com listas de sublistas e `ConditionalExpression`.
- **`Reduce`** — sucessor natural com parâmetros, desigualdades e domínios discretos (`Reduce.md`).
- **`NSolve`/`NRoots`** — versões numéricas; `NRoots` só polinômio de uma variável (`NRoots.md`).
- **`Roots`** — exata, radicais em graus ≤ 4, com `Multiplicity`, `Using`, `EquatedTo` (`RootOf.md`).
- **`FindRoot`** — Newton local, uma solução por chute; recusa inequações (`FindRoot::nlnum`).
- **`FindInstance`** — instâncias concretas (`FindInstance.md`). **`Resolve`** — QE e domínios recusados por
  `Solve`, como `Booleans` (`Resolve.md`).
- **`Root`, `RootReduce`, `MinimalPolynomial`** — manipulação dos objetos devolvidos em graus altos (`RootOf.md`, `MinimalPolynomial.md`).
- **`DSolve`** — quando há derivadas; `Solve` trata equações algébricas, inclusive com variáveis `f[x]`.

### Regra prática final

Substituições prontas e problema algébrico → **`Solve`** (+ `Values`/`SolveValues`). Parâmetros,
desigualdades, domínios discretos ou garantia de completude → **`Reduce`**. Só importam números →
**`NSolve`** (sistemas) / **`NRoots`** (um polinômio) / **`FindRoot`** (raiz próxima). Expressão fechada
com radicais → **`Roots`** ou `Solve[..., Cubics -> True]`.
