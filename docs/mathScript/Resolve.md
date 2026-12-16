# Resolve — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0 (`$Version` → `12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)`).
Todas as saídas abaixo foram **observadas executando código real** via `-file`. Scripts usados:
`C:/Users/astro/ref_ops/op_plog_resolve.wls`, `op_plog_r3.wls`, `op_plog_res_opt.wls`,
`op_plog_res_opt2.wls`, `op_plog_res_opt3.wls`, `op_plog_msgs.wls`, `op_plog_msgs3.wls`.

Teste de existencia (metodologia obrigatória — `MemberQ` sobre `Names`, **não** `ValueQ`):

```mathematica
MemberQ[Names["System`*"], "Resolve"]        (* -> True *)
```

## O que faz

`Resolve` é o **procedimento de eliminação de quantificadores** (quantifier elimination) da Wolfram
Language: recebe uma fórmula com `ForAll`/`Exists`, conectivos (`&&`, `||`, `!`, `\[Implies]`,
`\[Xor]`, `\[Equivalent]`) e devolve uma fórmula **sem quantificadores**, decidida. Tipos de saída
observados: `True`, `False`, ou uma **condição sobre as variáveis livres** (parâmetros), eventualmente
com um fator `Element[x, Reals]`.

Em `Reals` é o.decisor completo da teoria dos corpos fechados reais (Tarski/Collins); em
`Integers`/`Rationals` resolve apenas os casos onde outro método decide (ver *Peculiaridades*).

Diferença importante frente a `Reduce`: `Resolve` devolve a fórmula normal **sem** tentar parametarizar
variáveis livres; `Reduce[expr, vars, dom]` elimina também as `vars` listadas e produz forma de
conjunto-solução (desigualdades `Inequality[...]`). Ver `Reduce.md`.

Nota de sintaxe verificada: só existem `ForAll` e `Exists` em 12.3
(`MemberQ[Names["System`*"], "ForAny"]` → `False`; `"ThereIs"` → `False`; `"Quantower"` → `False`;
`"QuantifierElimination"` → `False`). Chamá-los deixa a expressão **inerte**, sem erro de nome.

## Sintaxe e tipos

| Forma | Significado / resultado observado |
|---|---|
| `Resolve[expr]` | domínio implícito; ex. `Resolve[ForAll[y, y x <= y]]` → `Element[x, Reals] && -1 + x == 0` |
| `Resolve[expr, Reals]` | QE sobre reais fechados; devolve condição limpa (`-1 + x <= 0`) |
| `Resolve[expr, Integers]` / `Rationals` | decisão parcial (ver peculiaridade 2) |
| `ForAll[x, cond, body]` | 3 argumentos — forma canônica (`cond` = hipótese) |
| `ForAll[{x, y}, cond1 && cond2, body]` | múltiplas variáveis; restrições devem estar **juntas com `&&`** |
| `Exists[{y}, cond, body]` | existencial; `body` pode ser omitido → `Resolve[Exists[{y}, x + y == 3], x]` → `True` |
| `Element[x, Reals]` dentro do corpo | equivalente ao 2º argumento posicional quando o quântico cobre só `x` |
| quantificadores aninhados | aceitos: `ForAll[a, ForAll[x, ...]]` → decidido |

Tipos de entrada observados como válidos: equações polinomiais, desigualdades (`<`, `<=`, `>`),
`Sqrt[...]`, `Conjugate[...]`, membership `Element[...]`, fórmulas booleanas puras (`p \[Implies] q`).

Erros de aridade verificados (o 3º slot de `ForAll` **não** é domínio):

```mathematica
ForAll[{m, n}, Element[{m, n}, Integers], m > n, Exists[k, m == n + k]]
```
**Erro:** `ForAll::argt: ForAll called with 4 arguments; 2 or 3 arguments are expected.` — a chamada
volta inerte. Escreva `Element[...] && cond` dentro do corpo.

## Opcoes — `Options[Resolve]` (5 chaves)

```
{Backsubstitution -> False, Cubics -> False, Method -> Automatic, Quartics -> False, WorkingPrecision -> Infinity}
```

Não existe `Modulus`, nem `GeneratedParameters`, nem `QuantifierElimination` em 12.3 (diferente de
`Reduce`, que tem 7 chaves — ver `Reduce.md`).

### 1. `Backsubstitution` (padrao `False`)
Aceita, mas **nenhuma diferença observável** nas fórmulas testadas:
`Resolve[a x^2 + b x + c == 0, Reals, Backsubstitution -> True]` e `-> False` deram o mesmo
`c + b*x + a*x^2 == 0` (sem quânticos ⇒ nada a substituir). Em `Reduce` ela muda o resultado de
verdade (ver `Reduce.md`). Use-a aqui por simetria de assinatura, não por efeito.

### 2. `Cubics` / 3. `Quartics` (padrão `False`)
Valores válidos: `True`, `False`, `Automatic`. Valor inválido é recusado com mensagem explícita:

```mathematica
Resolve[x > 0, Integers, Cubics -> "Yes"]
```
**Erro:** `Resolve::opttfa: Value of option Cubics -> Yes should be True, False, or Automatic.`
— a chamada volta inalterada. Em QE sobre inequações polinomiais o efeito é invisível nos testes
(`Resolve[x^3 + 2 x^2 + 3 x + 4 == 0, Reals, Cubics -> True]` → a mesma expressão reordenada).

### 4. `Method` (padrao `Automatic`)
**Valores inválidos são ignorados silenciosamente** (sem aviso):
`Resolve[ForAll[x, x > 0, Sqrt[x^2] == x], Reals, Method -> "Nope"]` → `True`;
`Resolve[x > 0, Reals, Method -> 3]` → `x > 0`. Métodos aceitos em exemplos funcionaram
(`Method -> "Reduction"` → `True`).

### 5. `WorkingPrecision` (padrão `Infinity`)
Ao contrário de `Reduce`, **não polui** a saída simbólica:
`Resolve[Sqrt[x^2 + 1] == a, Reals, WorkingPrecision -> 10]` → `Sqrt[x^2 + 1] == a` (inalterada).
Não há ganho visível; mantenha o padrão.

### Opção desconhecida
```mathematica
Resolve[x > 0, Reals, Foo -> 1]
```
**Erro:** `Resolve::optx: Unknown option Foo in Resolve[x > 0, Reals, Foo -> 1].` e a chamada devolve
a própria expressão inerte. Mesmo comportamento para `GeneratedParameters -> k` e `Modulus -> 7`
(opções de `Reduce` transplantadas). Aridade errada dá `Resolve::argb: Resolve called with 0
arguments; between 1 and 3 arguments are expected.`

## Exemplos verificados

### E1 — Identidade verdadeira sob hipótese
```mathematica
Resolve[ForAll[x, x > 0, Sqrt[x^2] == x]]
```
**Saída:** `True`

### E2 — Versão falsa com parâmetro livre (QE devolve a condição)
```mathematica
Resolve[ForAll[y, y > 0, Sqrt[(a + y)^2] == a + y], Reals]
```
**Saída:** `a >= 0`

Sem restrição sobre `y` a identidade é falsa em todo lugar:
`Resolve[ForAll[y, Sqrt[(a+y)^2] == a+y]]` → `False`.

### E3 — A hipótese muda a resposta (armadilha clássica)
```mathematica
Resolve[ForAll[y, y x <= y]]              (* sem hipótese *)
Resolve[ForAll[y, y > 0, y x <= y]]       (* com hipótese *)
Reduce[ForAll[y, y > 0, y x <= y], x, Reals]
```
**Saídas:** `Element[x, Reals] && -1 + x == 0` ; `Element[x, Reals] && -1 + x <= 0` ; `x <= 1`.
Com `y` passando por todos os reais (inclusive negativos) a única possibilidade é `x == 1`;
com `y > 0` a condição correta é `x <= 1`. Note que `Resolve` devolve `-1 + x <= 0` (forma
normal interna), enquanto `Reduce` com variável eliminada devolve `x <= 1`.

### E4 — Desigualdade com divisão
```mathematica
Resolve[ForAll[y, 0 < y < 1, c/y > 1]]
```
**Saída:** `Element[c, Reals] && 1 - c <= 0` (isto é, `c >= 1`).

### E5 — AM-GM provado por QE
```mathematica
Resolve[ForAll[{x, y}, x > 0 && y > 0, (x + y)/2 >= Sqrt[x*y]]]
```
**Saída:** `True` — prova de verdade, não amostragem.

### E6 — Condição ótima sobre parâmetro (uso típico em prova automática)
```mathematica
Resolve[ForAll[x, Element[x, Reals], x^4 + a x^2 + 1 >= 0], Reals]
```
**Saída:** `a >= -2` — exatamente a fronteira entre validade e falsidade da família quadrática.
Versão estrita: `Resolve[ForAll[x, x^2 + a x + 1 > 0], Reals]` → `Inequality[-2, Less, a, Less, 2]`.

### E7 — Domínio inteiro e aninhamento
```mathematica
Resolve[ForAll[x, Element[x, Integers], x^2 >= 0]]                       (* -> True *)
Resolve[ForAll[a, ForAll[x, x^2 + a x + 1 >= 0]]]                        (* -> False *)
Resolve[ForAll[n, Element[n, Integers], n^2 >= n]]                       (* -> True *)
Resolve[ForAll[{m, n}, m > n && Element[{m, n}, Integers], Exists[k, k \[Element] Integers && m == n + k]], Integers]
```
**Saídas nesta ordem:** `True`, `False` (contraexemplo interno: `a = 3`, `x = -2` dá `-1`),
`True`, `True`.

### E8 — Lógica proposicional pura
```mathematica
Resolve[ForAll[{p, q}, p \[Implies] q, q \[Implies] p]]                  (* -> False *)
Resolve[ForAll[p, p \[Implies] !p, !p], Booleans]                        (* -> True *)
TautologyQ[(p \[Implies] q) && (q \[Implies] r) \[Implies] (p \[Implies] r)]   (* -> True *)
```
O primeiro é `False` porque `p = False`, `q = True` refuta; `TautologyQ` é o atalho direto para
fórmulas proposicionais (verificado em `op_plog_generic.wls`).

### E9 — Existenciais e dominios
```mathematica
Resolve[Exists[x, Sqrt[x^2] != x]]          (* -> True  (x = -1 funciona) *)
Resolve[Exists[x, x^2 == 2], Integers]      (* -> False *)
Resolve[Exists[x, x^2 == 2], Rationals]     (* -> False *)
Resolve[Exists[x, x^2 == 2], Reals]         (* -> True  *)
Resolve[ForAll[x, Element[x, Complexes], x == Conjugate[x]]]   (* -> False *)
```

### E10 — Contraexemplo automatico (demo obrigatoria)
QE diz "falso"; o witness vem de `FindInstance`:
```mathematica
Resolve[ForAll[x, x > 0, Sqrt[x^2] == -x]]      (* -> False *)
FindInstance[Sqrt[x^2] != x, x, Reals]           (* -> {{x -> -1}} *)
witness[prop_, vars_] := First@FindInstance[Not[prop], vars, Reals];
FindInstance[Sqrt[x^2] != x, {}]                 (* tentativa deliberadamente errada *)
```
A última chamada produz `FindInstance::vlist: The variable list {} should be non-empty.` — sempre declare
a lista de variáveis do witness. Padrão correto:
`witness[Sqrt[x^2] == x, x]` → `{x -> -1}`; `FindInstance[Exists[y, y > 0 && y x > y], x, Reals]` →
`{{x -> 2}}`.

## Peculiaridades (observadas no kernel 12.3.0)

1. **Sem quantificadores não há nada a fazer.** `Resolve[x^3 + 2 x^2 + 3 x + 4 == 0, Reals]` →
   `4 + 3*x + 2*x^2 + x^3 == 0` (só reordena). `Resolve[a > 0 && x > 0, Integers]` → inalterada.
   `Resolve` não é simplificador: use `Simplify`/`FullSimplify`/`Reduce` para isso.
2. **`Integers`/`Rationals` decidem parcialmente.** `Resolve[ForAll[x, x^2 + a x + 1 >= 0], Integers]`
   devolve a fórmula inalterada; já `Exists[x, x^2 == 2]` é decidido `False`. Não há garantia de
   decisão nesses domínios.
3. **Forma de saída é canônica-interna**: `-1 + x <= 0`, `1 - c <= 0`, `Inequality[-2, Less, a, Less, 2]`.
   Para leitura humana, encaminhe para `Reduce[..., vars, dom]` ou `Simplify`.
4. **Domínio é argumento posicional**, nunca dentro do quantificador: `ForAll[x, x \[Element] Reals, ...]`
   com mais um argumento gera `ForAll::argt`. Use `ForAll[x, Element[x, Reals] && cond, body]`.
5. **`Method` inválido é ignorado em silêncio**; opção desconhecida gera `Resolve::optx` e devolve a
   chamada inerte — teste sempre `MatchQ[result, Resolve[_..]]` para detectar falha silenciosa.
6. **Disjunções com `Sqrt` ficam irredutíveis**: `Resolve[ForAll[x, Sqrt[x^2] == x || x >= 0]]` →
   `ForAll[{x}, Sqrt[x^2] == x || x >= 0]`. Elimine/normalize antes.
7. **`Resolve[x > 0, Reals]` → `x > 0`**: fórmulas quantifier-free simplesmente voltam (útil como
   normalizador barato, inútil como prova).
8. **Metodologia de script**: parênteses normais funcionam em `-file`; o que quebra o parser é chave
   nao pareada — `ForAll[..., x<w<y}]` produz
   `ToExpression::sntx: Invalid syntax ...`. Comparacoes encadeadas (`x < w < y`) funcionam
   normalmente quando as chaves estão corretas.

## Funcoes relacionadas

| Função | Papel | Diferença crucial |
|---|---|---|
| `Reduce[expr, vars, dom]` | decisão completa + forma de solução | elimina variáveis listadas; 7 opções (inclui `Modulus`, `GeneratedParameters`) → `Reduce.md` |
| `FindInstance[cons, vars, dom, n]` | witnesses concretos | gera contraexemplos; nunca prova → `FindInstance.md` |
| `TautologyQ[form]` | tautologia proposicional | instantâneo, sem QE; prefira-o a `Resolve` em lógica pura |
| `BooleanTable[form, vars]` | varre todas as linhas | `$2^n$` linhas; para lógica finita |
| `LogicalExpand[form]` | expande em DNF/DNF normal | prepara fórmulas antes da QE |
| `CylindricalDecomposition` | base interna do QE em `Reals` | devolve decomposição semi-algébrica |
| `SatisfiableQ` / `SatisfiabilityCount` | decidibilidade booleana | domínio `Booleans` rápido → `SatisfiabilityInstances.md` |
| `Refine` / `Assuming` | simplify sob hipóteses | não decide validade universal |
| `FindGeometricConjectures` | conjecturas geométricas | único nome com "onjectur" presente em 12.3 |

Padrão idiomático verificado neste kernel: **prove** com `Resolve[prop, Reals]`; se devolver `False`,
**materialize o contraexemplo** com `FindInstance[Not[prop], vars, Reals]`. Ver também `GenericProve.md`
(o nome `GenericProve` NÃO existe em 12.3) e `TestingConjectures.md`.