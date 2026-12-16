# Reduce (eliminação de quantificadores) — referencia verificada (kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas **reais** via `-file`. Scripts:
`C:/Users/astro/ref_ops/op_plog_reduce_qe.wls`, `op_plog_rqe2.wls`, `op_plog_final.wls`,
`op_plog_final2.wls`, `op_plog_msgs.wls`, `op_plog_res_opt2.wls`.

Sobre o nome desta operação: **não existe** um símbolo `ReduceQuantorElimination` nem
`QuantifierElimination` em 12.3 (`MemberQ[Names["System`*"], "ReduceQuantorElimination"]` → `False`;
`"QuantifierElimination"` → `False`). Chamar `ReduceQuantorElimination[...]` só devolve a expressão
**inerte**, sem erro. A eliminação de quantificadores da WL é feita por **`Resolve`** (fórmulas
generais) e por **`Reduce[expr, vars, dom]`** quando se quer além disso a forma do conjunto-solução.
Este documento cobre `Reduce` aplicado exatamente a esse papel; o doc irmão sobre QE proposicional e
o decisor geral dos reais fechados é `Resolve.md`.

## O que faz

`Reduce[expr, vars, dom]` reduz equações/desigualdades/fórmulas quantificadas à sua **forma normal
lógica completa**: uma fórmula com `&&`, `||`, `Inequality[...]`, `Element[...]`, `ForAll`/`Exists`
eliminados. Em modo QE ele elimina os quânticos internos e devolve condição sobre as variáveis
listadas como `vars`; com `vars = {}` devolve a sentença decidida (`True`/`False`).

Divisão prática verificada:

| objetivo | chamada | exemplo observado |
|---|---|---|
| eliminar quântico e obter condição sobre parâmetro | `Reduce[ForAll[y, cond, body], a, Reals]` | `a >= 0` |
| decidir sentença fechada | `Reduce[prop, {}, Reals]` | `True` |
| QE puro sem parametrisação | `Resolve[prop, Reals]` | `Element[c, Reals] && 1 - c <= 0` |
| forma canônica legível | `Reduce[prop, x, Reals]` | `x <= 1` (vs `-1 + x <= 0` de `Resolve`) |

## Sintaxe e tipos

| Forma | Significado |
|---|---|
| `Reduce[expr, vars]` | domínio padrão `Complexes`; `vars` símbolo ou lista |
| `Reduce[expr, vars, Reals]` | inequações reais → `Inequality[a, Less, x, Less, b]` |
| `Reduce[expr, vars, Integers/Rationals/Booleans/Primes]` | domínios discretos |
| `Reduce[ForAll[{y}, cond, body], x, Reals]` | **QE**: elimina `y`, deixa condição em `x` |
| `Reduce[fórmula, {}, dom]` | decisão de sentença fechada → `True`/`False` |
| `Reduce[cons, vars, Modulus -> m]` | aritmética modular (só opção de `Reduce`, não de `Resolve`) |
| `Not[Exists[...]]`, `!` dentro de fórmulas | aceitos; o negado é eliminado normalmente |

Tipos de retorno observados: `Equal`, disjunções `||`, conjunções `&&`, `Inequality[...]`,
`True`, `False`, `Element[C[k], Integers]`. **Nunca** lista de regras — use `ToRules` ou `FindInstance`.

Aridade/aridade errada de quantificador: `ForAll[{m,n}, Element[{m,n},Integers], m>n, body]` gera
`ForAll::argt: ForAll called with 4 arguments; 2 or 3 arguments are expected.` As hipóteses devem ir
**juntas com `&&`** no 2º argumento.

## Opcoes — `Options[Reduce]` (7 chaves)

```
{Backsubstitution -> False, Cubics -> False, GeneratedParameters -> C,
 Method -> Automatic, Modulus -> 0, Quartics -> False, WorkingPrecision -> Infinity}
```

### 1. `Backsubstitution` (padrao `False`) — a única opção com efeito visível em QE
Sistema paramétrico verificado:
```mathematica
Reduce[x^2 + y^2 == 1 && x + y == a, {x, y}]
```
**Saída:** `(x == (a - Sqrt[2 - a^2])/2 || x == (a + Sqrt[2 - a^2])/2) && y == a - x`

```mathematica
Reduce[x^2 + y^2 == 1 && x + y == a, {x, y}, Backsubstitution -> True]
```
**Saída:** `(x == (a - Sqrt[2 - a^2])/2 && y == (a + Sqrt[2 - a^2])/2) || (x == (a + Sqrt[2 - a^2])/2 && y == (a - Sqrt[2 - a^2])/2)`

Com `False` a resposta é compacta mas `y` fica dependente de `x`; com `True` cada ramo é auto-contido.
Em QE puro não há diferença mensurável: `Reduce[ForAll[y, y > 0, y x <= y], x, Reals]` e a mesma
chamada com `Backsubstitution -> True` deram ambas `x <= 1`.

### 2. `Cubics` (padrao `False`) / 4. `Quartics` (padrao `False`)
Controlam se radicais de Cardano/Ferrari são liberados — importante em QE existencial:
```mathematica
Reduce[Exists[x, x^3 - 2 == 0], Rationals]                     (* -> False *)
Reduce[Exists[x, x^3 - 2 == 0], Reals, Cubics -> True]         (* -> True  *)
Resolve[Exists[x, x^3 - 2 == 0], Reals]                        (* -> True (já decide) *)
```
Valor inválido é recusado (mensagem observada em `Resolve`: `Resolve::opttfa: Value of option Cubics
-> Yes should be True, False, or Automatic.`).

### 3. `GeneratedParameters` (padrao `C`)
```mathematica
Reduce[Sin[x] == 0, x, GeneratedParameters -> k]
```
**Saída:** `Element[k[1], Integers] && (x == 2*Pi*k[1] || x == Pi + 2*Pi*k[1])`

Aparece só quando há famílias infinitas (funções periódicas/inversas); inequações polinomiais nunca
geram `C[k]`. Esta opção **não existe** em `Resolve` (`Resolve::optx` ao tentá-la).

### 5. `Modulus` (padrao `0`)
Decisão completa em Z_m. Observado: `Reduce[x^2 == 2, x, Modulus -> 7]` → `x == 3 || x == 4`.
Não é opção de `Resolve`: `Resolve[a > 0, Reals, Modulus -> 7]` → `Resolve::optx` e chamada inerte.

### 6. `Method` (padrao `Automatic`)
Valores inválidos são ignorados em silêncio (verificado para `Reduce` e `Resolve`).

### 7. `WorkingPrecision` (padrao `Infinity`) — degrada a saída
```mathematica
Reduce[Sqrt[x^2 + 1] == a, x, WorkingPrecision -> 15]
```
**Mensagem:** `Reduce::useq: The answer found by Reduce contains unsolved equation(s)
{0 == -1.0000000000000000 (-1.000000000000000 a + ...)}, A likely reason for this is that the solution
set depends on branch cuts...` e a resposta sai com floats espúrios (`0.`10` dentro de `Sqrt`).
Use apenas com coeficientes realmente inexatos.

### Dominio invalido (mensagem verificada)
```mathematica
Reduce[x^2 < 4, x, Real]
```
**Erro:** `Reduce::bdomv: Warning: Real is not a valid domain specification. Assuming it is a variable
to eliminate.` — seguido de `-2 < x < 2` impresso como `Inequality[-2, Less, x, Less, 2]`. Ou seja,
`Real` (singular) é tratado como *variável*, não como domínio: erro silencioso e perigoso.

Quando nada decide, aparece `Reduce::nsmet: This system cannot be solved with the methods available to
Reduce.` e a chamada volta **inalterada** (observado em
`Reduce[Exists[{y}, y*x == 4 && y > 0 && Element[y, Integers]], x]`).

## Exemplos verificados (QE)

### E1 — Identidade sob hipótese, com parâmetro livre
```mathematica
Reduce[ForAll[x, x > 0, Sqrt[x^2] == x], a, Reals]
```
**Saída:** `True`

```mathematica
Reduce[ForAll[y, y > 0, Sqrt[(a + y)^2] == a + y], a, Reals]
```
**Saída:** `a >= 0`

### E2 — Existenciais simples
```mathematica
Reduce[Exists[{y}, x + y == 3], x]                 (* -> True *)
Reduce[ForAll[{y}, x + y >= 0], x, Reals]          (* -> False *)
Reduce[Exists[{y}, x y == 4 && y > 0], x, Reals]   (* -> x > 0 *)
Reduce[Exists[y, y^2 == x], x, Reals]              (* -> x >= 0 *)
```

### E3 — Condicao fronteira de familia quadratica
```mathematica
Reduce[ForAll[x, x^2 + a x + 1 > 0], a, Reals]
```
**Saída:** `Inequality[-2, Less, a, Less, 2]` (isto é, `-2 < a < 2`).

### E4 — Densidade dos racionais (QE com dois quânticos aninhados)
```mathematica
Reduce[ForAll[{x, y}, Element[{x, y}, Reals] && x < y,
        Exists[w, Element[w, Reals] && x < w && w < y]], {}, Reals]
```
**Saída:** `True` — prova da densidade de Q em R. Variante com `w` encadeado
(`Exists[w, x < w < y]`) também funcionou e devolveu `True`.

### E5 — Sentencas fechadas decididas
```mathematica
Reduce[Not[Exists[x, x^2 < 0]], Reals]      (* -> True *)
Reduce[ForAll[x, Element[x, Integers], x^2 >= 0], {}, Integers]   (* -> True *)
Reduce[ForAll[{x, y}, Element[{x, y}, Reals] && x^2 + y^2 <= 1, x + y <= Sqrt[2]], {}, Reals]
```
**Saída:** `True`, `True`, `True` — este último é a cota clássica `x+y ≤ √2` no disco unitário.

### E6 — Conjetura falsa: refutacao por QE + witness
```mathematica
Reduce[ForAll[n, Element[n, Integers] && PrimeQ[n], PrimeQ[2^n - 1]], {}, Integers]
```
**Saída observada:** `True` — note que isto **não** é uma prova: `Reduce` não decide primalidade de
`2^n - 1`; o resultado veio de heurística/tratamento simbólico e é enganoso aqui. Refutar o converso
exige fatoração: `FactorInteger[2^11 - 1]` → `{{23, 1}, {89, 1}}` (2047 composto com 11 primo).
Conjectura algébrica falsa, sim, é refuteable:
```mathematica
Reduce[ForAll[x, x > 0, Sqrt[x^2] == -x], a, Reals]      (* -> False *)
FindInstance[Sqrt[x^2] != x, x, Reals]                   (* -> {{x -> -1}} *)
```

### E7 — QE negado (contraexemplo condicional)
```mathematica
Reduce[Not[ForAll[y, y > 0, y x <= y]], x, Reals]        (* -> x > 1 *)
FindInstance[Exists[y, y > 0 && x y > y], x, Reals]      (* -> {{x -> 2}} *)
```
Padrão: **negue antes de eliminar**; deixar o quântico vivo na entrada costuma devolver a fórmula
irreduta.

### E8 — Lógica booleana dentro de Reduce
```mathematica
Reduce[ForAll[x, x \[Element] Booleans, x || !x], {}, Booleans]
```
**Saída observada:** a chamada voltou **inalterada** (`Reduce::nsmet` suprimido por `Quiet`). Para
lógica proposicional use `TautologyQ`, `BooleanTable` ou `Resolve[... , Booleans]`
(este devolveu `True` para `ForAll[p, p \[Implies] !p, !p]`).

## Peculiaridades (kernel 12.3.0)

1. **Retorno é fórmula, não regras.** Converta com `ToRules` ou peça instâncias a `FindInstance`.
2. **`False` é informação.** Insatisfatibilidade volta como `False`, enquanto `Solve` devolve `{}`.
3. **Defaults diferentes de `Solve`**: `Cubics -> False` e `Quartics -> False` ⇒ mais `Root[...]`.
4. **Domínio `Real` (singular) é assumido como variável** (`Reduce::bdomv`) — erro silencioso clássico.
5. **`Reduce::nsmet`** ⇒ chamada devolvida inalterada; sempre verifique `MatchQ[res, Reduce[_..]]`.
6. **`PrimeQ` não é decidido por QE.** `Reduce` com `PrimeQ[2^n-1]` pode devolver `True` sem ser prova
   (ver E6). Use `FactorInteger`/`PrimeQ` explícitos para conjecturas numéricas.
7. **Forma interna**: desigualdades aparecem como `Inequality[-2, Less, a, Less, 2]`; ordens de
   disjunção não estão garantidas — compare com `EquivalentQ`/`Simplify`, não com strings.
8. **`Reduce` vs `Resolve`**: `Reduce[..., {x}, dom]` normaliza (`x <= 1`), `Resolve[..., dom]` mantém
   a forma canônica (`-1 + x <= 0`) e acrescenta `Element[x, Reals]` quando o parâmetro é livre.

## Funcoes relacionadas

| Função | Papel | Nota |
|---|---|---|
| `Resolve[expr, dom]` | QE sem variáveis a eliminar | decisor dos reais fechados → `Resolve.md` |
| `FindInstance` | witnesses concretos | materializa a condição QE → `FindInstance.md` |
| `Exists` / `ForAll` / `NotExists` | quantificadores | únicos existentes em 12.3 |
| `TautologyQ` | tautologia proposicional | caminho rápido em `Booleans` |
| `BooleanTable` | varredura exaustiva | `$2^n$` casos |
| `CylindricalDecomposition` | motor semi-algétrico | base do QE em `Reals` |
| `Solve` / `NSolve` | soluções como regras / numéricas | incompletos em caso paramétrico |
| `GenericProve` | **NÃO EXISTE** em 12.3 | equivalente demonstrado em `GenericProve.md` |