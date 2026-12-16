# ReduceEquations — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_reduce*.wls`).

## O que faz

**`ReduceEquations` NÃO existe no kernel 12.3.0** (`ValueQ[ReduceEquations]` → `False`; chamá-lo devolve a expressão inalterada). A operação real é **`Reduce`**, que transforma um sistema de equações/desigualdades em sua **forma normal lógica completa**: uma fórmula construída com `&&`, `||`, `Element[...]`, `Inequality[...]`, `Exists`/`ForAll`, quantificadoramente exata. É a ferramenta "decisiva" da Wolfram Language para conjuntos-solução.

Diferença conceitual crucial frente a `Solve`:

| | `Solve[x^2 == 2, x, Integers]` | `Reduce[x^2 == 2, x, Integers]` |
|---|---|---|
| retorno | `{}` (nenhuma solução *como regra*) | `False` (**prova** de insatisfatibilidade) |

```mathematica
ValueQ[ReduceEquations]     (* -> False *)
Options[Reduce]             (* -> ver abaixo *)
```

## Sintaxe e tipos

| Forma | Significado |
|---|---|
| `Reduce[eqn, vars]` | domínio padrão `Complexes` |
| `Reduce[eqn, vars, Reals]` | restrição ao domínio real (desigualdades viram `Inequality`) |
| `Reduce[eqn, vars, Integers]` / `Rationals` / `Booleans` / `Primes` | dominios discreta |
| `Reduce[{e1, e2}, {x, y}]` | sistema |
| `Reduce[cons, vars, dom, Modulus -> m]` | aritmética modular |
| `Reduce[Exists[{y}, ...], x]` | eliminacão de quantificadores (quantifier elimination) |

Tipos de retorno observados: `Equal`, disjunção `||`, conjunção `&&`, `Inequality[a, Less, x, Less, b]`, `False`, `True`, `Element[C[k], Integers]`. **Nunca** é uma lista de regras — use `ToRules`/`FindInstance` para converter.

## Opcoes — `Options[Reduce]` (7 chaves, defaults DIFERENTES de Solve)

```
{Backsubstitution -> False, Cubics -> False, GeneratedParameters -> C,
 Method -> Automatic, Modulus -> 0, Quartics -> False, WorkingPrecision -> Infinity}
```

Note: aqui `Cubics -> False` e `Quartics -> False` são o **padrão** (em `Solve` o padrão é `Automatic`). Ou seja, `Reduce` prefere `Root[...]` por padrão.

### 1. `Backsubstitution` (padrao `False`)
Controla se valores intermediários são substituídos nas demais variáveis. Verificado com sistema paramétrico:

```mathematica
Reduce[x^2 + y^2 == 1 && x + y == a, {x, y}]
```
**Saída:** `(x == (a - Sqrt[2 - a^2])/2 || x == (a + Sqrt[2 - a^2])/2) && y == a - x`

```mathematica
Reduce[x^2 + y^2 == 1 && x + y == a, {x, y}, Backsubstitution -> True]
```
**Saída:** `(x == (a - Sqrt[2 - a^2])/2 && y == (a + Sqrt[2 - a^2])/2) || (x == (a + Sqrt[2 - a^2])/2 && y == (a - Sqrt[2 - a^2])/2)`

Com `False` a resposta é mais compacta (mas `y` fica expressa em `x`); com `True` as combinações se expandem em ramos explícitos e auto-contidos — útil quando cada solução precisa ser usada isoladamente. Em sistemas lineares simples não há diferença visível: `Reduce[{x+y+z==6, x-y==1, z==2}, {x,y,z}]` → `x == 5/2 && y == 3/2 && z == 2` nos dois casos.

### 2. `Cubics` (padrao `False`)
```mathematica
Reduce[x^3 + 2 x^2 + 3 x + 4 == 0, x]   (* padrao: Root *)
```
**Saída:** `x == Root[4 + 3*#1 + 2*#1^2 + #1^3 & , 1, 0] || x == Root[4 + 3*#1 + 2*#1^2 + #1^3 & , 2, 0] || x == Root[4 + 3*#1 + 2*#1^2 + #1^3 & , 3, 0]`

```mathematica
Reduce[x^3 + 2 x^2 + 3 x + 4 == 0, x, Cubics -> True] // Short
```
**Saída:** `Short[x == (-2 - 5^(2/3)/(-7 + 3*Sqrt[6])^(1/3) + (5*(-7 + 3*Sqrt[6]))^(1/3))/3 || ... ]` — Cardano explícito.

Para cúbicas fatoráveis os dois dão radixal direto: `Reduce[x^3 - 2 x + 1 == 0, x]` → `x == 1 || x == (-1 - Sqrt[5])/2 || x == (-1 + Sqrt[5])/2`.

### 3. `GeneratedParameters` (padrao `C`)
Nome das constantes da família infinita:

```mathematica
Reduce[Sin[x] == 0, x]
```
**Saída:** `Element[C[1], Integers] && (x == 2*Pi*C[1] || x == Pi + 2*Pi*C[1])`

```mathematica
Reduce[Tan[x] == 1, x, GeneratedParameters -> k]
```
**Saída:** `Element[k[1], Integers] && x == Pi/4 + Pi*k[1]`

### 4. `Method` (padrao `Automatic`)
Curiosidade verificada: **valores inválidos NÃO são recusados**. `Reduce[x^2 == 1, x, Method -> "Nope"]` → `x == -1 || x == 1` (a opção é simplesmente ignorada silenciosamente, sem mensagem).

### 5. `Modulus` (padrao `0`)
Aritmética modular com decisão completa:

```mathematica
Reduce[x^2 == 2, x, Modulus -> 7]
```
**Saída:** `x == 3 || x == 4` (pois 3²=2 e 4²=2 módulo 7 — raízes de 2 em F₇)

```mathematica
Reduce[x^2 - 4 == 0, x, Modulus -> 7]      (* -> x == 2 || x == 5 *)
```

### 6. `Quartics` (padrao `False`)
Mesma ideia para grau 4; quando o polinômio é redutível o resultado sai em radixal mesmo com `Quartics -> False`:

```mathematica
Reduce[x^4 - 5 x^2 + 4 == 0, x, Quartics -> True]
```
**Saída:** `x == -2 || x == -1 || x == 1 || x == 2`

### 7. `WorkingPrecision` (padrao `Infinity`)
**Peculiaridade séria verificada:** forçar precisão numérica degrada a resposta para números em ponto flutuante com coeficientes espúrios:

```mathematica
Quiet@Reduce[Sqrt[x^2 + 1] == a, x, WorkingPrecision -> 15]
```
**Saída (truncada):** `(0 == -1.`16.0795*(-1.`15.778*a + 1.`15.778*Sqrt[0``16.2556 + 1.`16.2556*a^2]) && x == -Sqrt[-1.`16.2556 + 1.`16.2556*a^2]) || ...`

Use apenas quando o coeficiente REALMENTE for inexacto; do contrário mantenha o padrão simbólico.

## Exemplos verificados

### E1 — Quadratica
```mathematica
Reduce[x^2 - 5 x + 6 == 0, x]
```
**Saida:** `x == 2 || x == 3`

### E2 — Dominios: Reais vs Integers
```mathematica
Reduce[x^2 - 2 == 0, x, Reals]      ->  x == -Sqrt[2] || x == Sqrt[2]
Reduce[x^2 - 2 == 0, x, Integers]   ->  False
Reduce[x^2 - 3 y^2 == 7, {x, y}, Integers]  ->  False
```

### E3 — Desigualdades no dominio real
```mathematica
Reduce[x^2 < 4 && x > 0, x, Reals]
```
**Saida:** `Inequality[0, Less, x, Less, 2]`

```mathematica
Reduce[2 x - 3 > 0 && x < 5, x, Reals]      (* -> Inequality[3/2, Less, x, Less, 5] *)
```
Isto é algo que `Solve` não produz nesse formato.

### E4 — Sistema linear
```mathematica
Reduce[{x + y == 3, x - y == 1}, {x, y}]
```
**Saida:** `x == 2 && y == 1`

### E5 — Transcendental (familia infinita)
```mathematica
Reduce[Sin[x] == 0, x]
```
**Saida:** `Element[C[1], Integers] && (x == 2*Pi*C[1] || x == Pi + 2*Pi*C[1])`

### E6 — Parametrica: caso completo por partes
```mathematica
Reduce[a x == b, x]
```
**Saída:** `(b == 0 && a == 0) || (a != 0 && x == b/a)`

Versão quadrática completa (a mais impressionante desta função):
```mathematica
Reduce[a x^2 + b x + c == 0, x]
```
**Saída:** `(a != 0 && (x == (-b - Sqrt[b^2 - 4*a*c])/(2*a) || x == (-b + Sqrt[b^2 - 4*a*c])/(2*a))) || (a == 0 && b != 0 && x == -(c/b)) || (c == 0 && b == 0 && a == 0)`

Compare com `Solve[a x^2 + b x + c == 0, x]`, que ignora o caso `a == 0`. Este é o argumento central para usar `Reduce`.

### E7 — Quantificadores / existencia
```mathematica
Reduce[Exists[{y}, x + y == 3], x]        (* -> True: sempre ha tal y *)
Reduce[ForAll[{y}, x + y >= 0], x, Reals] (* -> False *)
Reduce[Exists[{y}, x y == 4 && y > 0], x, Reals]  (* -> x > 0 *)
```
Atenção: misturar quantificadores com domínio inteiro pode estourar em `Reduce::nsmet` ("cannot be solved with the methods available to Reduce") e devolver a chamada **inalterada** — observado em `Reduce[Exists[{y}, y x == 4 && y > 0 && Element[y, Integers]], x]`.

### E8 — Modular
```mathematica
Reduce[x^2 == 2, x, Modulus -> 7]      (* -> x == 3 || x == 4 *)
```

## Peculiaridades (observadas no kernel 12.3.0)

1. **Retorno é fórmula, não regras.** Não há `/.` possível direto; converta com `ToRules[Reduce[...]]` ou peça instâncias via `FindInstance`.
2. **`False` é informação, não falha.** Insatisfatibilidade em domínio discreto volta como `False` (verificado), enquanto `Solve` devolve `{}` — semântica distinta e útil em prova automática.
3. **Defaults diferentes de `Solve`**: `Cubics -> False`, `Quartics -> False` ⇒ mais `Root[...]` do que em `Solve`.
4. **`Method` inválido é ignorado em silêncio** (sem warning, sem erro).
5. **`WorkingPrecision` polui a saída** com floats e zeros-artificiais (`0``16.2556` dentro de `Sqrt`).
6. **`Reduce::nsmet`** ⇒ chamada devolvida inalterada (caso de quantificadores + `Integers`).
7. **Constantas geradas só aparecem com funções periódicas/inversas**; equações algébricas puras nunca trazem `C[k]`.
8. **Ordem dos literais** na disjunção não está garantida; não compare strings de saída, compare com `EquivalentQ`/`===` após `Simplify`.

## Funcoes relacionadas — comparacao

| Função | Retorno | Dominios | Completa | Nota |
|---|---|---|---|---|
| `Reduce` | fórmula lógica | Complexes/Reals/Integers/Rationals/Booleans | **Sim** | decisao total |
| `Solve` | listas de regras | idem (+`Modulus`) | Não | substuições prontas → `Solve.md` |
| `FindInstance` | até n soluções concretas | idem | Não (amostra) | → `FindInstance.md` |
| `Exists`/`ForAll` inside `Reduce` | fórmula com quantificadores eliminados | Real arithmetic | Sim | eliminação de quantificadores |
| `Resolve` | reduz fórmulas sem variáveis livres | — | Sim | variante proposicional |
| `Roots`/`RootReduce` | igualdades algébricas | polinomial | Sim | → `RootOf.md` |
| `NSolve` | listas numéricas | numérico | Numericamente | sem condições lógicas |
| `CylindricalDecomposition` | decomposição semi-algébrica | Reals | Sim | base interna do `Reduce` em `Reals` |

Padrão recomendado neste kernel: `Reduce` para decidir/caracterizar; depois `FindInstance[..., n]` para materializar exemplos concretos da characterized-set.