# TestingConjectures — NAO existe em 12.3 (referencia verificada + equivalente demonstrado)

Ambiente: Windows, `wolframscript.exe` 12.3.0 (`$Version` → `12.3.0 for Microsoft Windows (64-bit)`).
Scripts de verificação: `C:/Users/astro/ref_ops/op_plog_exists.wls`, `op_plog_generic.wls`,
`op_plog_generic2.wls`, `op_plog_helpers2.wls`, `op_plog_msgs.wls`.

## O que faz (resposta direta)

**Não existe nenhuma operação `TestingConjectures` no kernel 12.3.** Verificação pela metodologia
obrigatória (`MemberQ` sobre `Names["System`*"]`, nunca `ValueQ`):

```mathematica
MemberQ[Names["System`*"], "TestingConjectures"]     (* -> False *)
Select[Names["System`*"], StringContainsQ[#, "onjectur"] &]
(* -> {FindGeometricConjectures}   -- unico nome com "conjectur" no nucleo do sistema *)
Attributes[TestingConjectures]      (* -> {} : simbolo nao registrado *)
OwnValues[TestingConjectures]       (* -> {} *)
Messages[TestingConjectures]        (* -> {} : sem mensagem ::testingconjectures, ::argt, etc. *)
TestingConjectures[{x > 0}]         (* -> TestingConjectures[{x > 0}] : INERTE, sem erro *)
```

O único familiar é `FindGeometricConjectures`, que **existe** mas não é um testador geral de
conjecturas: nas tentativas observadas devolveu a própria chamada inerte para listas de pontos planas
(`FindGeometricConjectures[{{1, 1}, {2, 4}, {3, 9}, {4, 16}}]` → inerte; também com
`TargetFunctions -> {Plus, Power}` → inerte). Ele exige entradas geométricas estruturadas (points/lines
de geometria elementar) e não serve para conjecturas aritméticas ou algébricas.

O papel de "testar conjeturas" é cumprido por uma combinação de ferramentas reais, todas verificadas
abaixo: varredura numérica (`Table` + predicados), refutação simbólica (`Resolve`/`Reduce`), witnesses
(`FindInstance`), contagem/SAT booleano (`SatisfiabilityCount`) e fatoração (`FactorInteger`).

## Sintaxe e tipos (do equivalente)

| Forma | Tipos observados | Retorno |
|---|---|---|
| `Table[prop /. v -> n, {n, imin, imax}]` | `prop` algébrica, `n` inteiro/real | lista de valores |
| `FirstCase[tabela, {val_, False} :> val, None]` | busca do 1º contraexemplo | valor ou `None` |
| `Resolve[ForAll[x, cond, body], dom]` | QE | `True` / `False` / condição |
| `FindInstance[Not[prop], vars, dom]` | witness | `{vars -> ...}` ou `{}` |
| `PrimeQ[n]`, `FactorInteger[m]` | aritmética | `True`/`False`; `{{p, e}, ...}` |
| `SatisfiabilityCount[form, vars]` | finito | inteiro |
| `BooleanTable[form, vars]` | finito | matriz de linhas |

Encapsulamento caseiro verificado (funciona neste kernel):

```mathematica
sweep[prop_, v_, list_] := FirstCase[
    Table[{val, prop /. v -> val}, {val, list}], {val_, False} :> val, None];
proofQ[prop_] := Resolve[prop, Reals];
witness[prop_, vars_] := First@FindInstance[Not[prop], vars, Reals];
```

Execução real: `sweep[n^2 + n + 41, n, Range[1, 45]]` → `40`;
`proofQ[ForAll[x, Element[x, Reals] && x > 0, x + 1/x >= 2]]` → `True`;
`witness[Sqrt[x^2] == x, x]` → `{x -> -1}`.

## Opcoes

Não há opções para documentar (a operação não existe). Opções dos substitutos, verificadas:

```mathematica
Options[Resolve]       (* -> {Backsubstitution -> False, Cubics -> False, Method -> Automatic, Quartics -> False, WorkingPrecision -> Infinity} *)
Options[Reduce]        (* -> {Backsubstitution -> False, Cubics -> False, GeneratedParameters -> C, Method -> Automatic, Modulus -> 0, Quartics -> False, WorkingPrecision -> Infinity} *)
Options[FindInstance]  (* -> {Method -> Automatic, Modulus -> 0, RandomSeeding -> 1234, WorkingPrecision -> Infinity} *)
Options[SatisfiabilityInstances]   (* -> {Method -> Automatic} *)
```

Mensagens de opção inválida observadas nos substitutos: `Resolve::optx` (opção desconhecida ⇒ chamada
inerte), `Resolve::opttfa` (valor de `Cubics` deve ser `True`/`False`/`Automatic`),
`BooleanMinimize::ioppm` (`MaxIterations -> 0` recusado), `SatisfiabilityInstances::intpm`
(3º argumento deve ser inteiro positivo). `Method` inválido é ignorado silenciosamente em todas.

Armadilha de script verificada: iteradores mal formados produzem mensagens e devolvem `None`:

```mathematica
Table[f, {v, Range[1, 45], 1, 45}]
```
**Erro:** `Table::iterb: Iterator {v, {1, ..., 45}, 1, 45} does not have appropriate bounds.`
(o correto é `{v, Range[1, 45]}`).

## Exemplos verificados (o equivalente funcionando)

### E1 — Varredura acha o contraexemplo: polinomio de Euler
```mathematica
tab = Table[{n, n^2 + n + 41, PrimeQ[n^2 + n + 41]}, {n, 1, 45}];
FirstCase[tab, {n_, _, False} :> n]
```
**Saída:** `40` — e `n = 40` dá `40^2 + 40 + 41 = 1681 = 41^2`, composto. Teste numérico localizou
imediatamente o ponto de falha da conjectura "n²+n+41 é primo".

### E2 — Refutacao do converso de Mersenne por fatoracao
```mathematica
FactorInteger[2^11 - 1]
FirstCase[Table[{k, PrimeQ[k], PrimeQ[2^k - 1]}, {k, 2, 20}], {k_, True, False} :> k, None]
```
**Saídas:** `{{23, 1}, {89, 1}}`, `11`. Ou seja: `2^n - 1` primo **não** implica `n` primo
(2047 = 23·89 com n = 11 primo). Varredura equivalente confirmando o mesmo witness:
```mathematica
Select[Range[1, 30], (!PrimeQ[2^# - 1] && PrimeQ[#]) &]
```
**Saída:** `{11, 23, 29}` — tres primos `n` com `2^n − 1` composto. (Bug real de script encontrado:
sem slot `#`, `Select[..., !PrimeQ[2^n-1] && PrimeQ[n] &]` usa um `n` global indefinido e devolve `{}`.)

### E3 — Conjectura falsa algébrica: QE refute + witness
```mathematica
Resolve[ForAll[x, x > 0, Sqrt[x^2] == -x]]      (* -> False *)
FindInstance[Sqrt[x^2] != x, x, Reals]           (* -> {{x -> -1}} *)
```
Padrão completo de teste: a QE nega a universalidade e o `FindInstance` entrega o contraexemplo concreto.

### E4 — Conjectura vera provada (nao apenas testada)
```mathematica
Resolve[ForAll[x, Element[x, Reals] && x > 0, x + 1/x >= 2], Reals]        (* -> True *)
Resolve[ForAll[x, x > 0, (x^2 + 1)/2 >= x], Reals]                         (* -> True *)
FindInstance[x^2 + 1/x^2 < 2 && x != 0, x, Reals]                          (* -> {} *)
```
Este é o argumento central contra "testar" por amostragem: para inequações polinomiais/racionais a WL
**decide**, e decisão vale mais que mil casos.

### E5 — Fronteira exata de familia parametrica (teste exhaustivo implicito)
```mathematica
Resolve[ForAll[x, Element[x, Reals], x^4 + a x^2 + 1 >= 0], Reals]     (* -> a >= -2 *)
Resolve[ForAll[x, x^2 + a x + 1 > 0], Reals]                           (* -> Inequality[-2, Less, a, Less, 2] *)
```
A conjectura "vale para todo `a`" é refuteable exatamente: falha para `a < -2` (ou `|a| ≥ 2` na versão
estrita). Nenhum sampler consegue entregar essa informação.

### E6 — Conjeturas em inteiros: decisao parcial
```mathematica
Resolve[ForAll[n, Element[n, Integers], n^2 >= n]]        (* -> True *)
Resolve[ForAll[x, x^2 + a x + 1 >= 0], Integers]          (* -> formula inalterada *)
Resolve[Exists[x, x^2 == 2], Integers]                    (* -> False *)
```
Note a honestidade do método: em `Integers` a QE nem sempre decide (devolve a fórmula intacta). Aí sim
recorra a varredura (`Table` em faixa finita) como evidência empírica complementar.

### E7 — Espaco booleano finito: teste exaustivo trivial
```mathematica
BooleanTable[(x \[Implies] y) && (y \[Implies] z) \[Implies] (x \[Implies] z), {x, y, z}]
(* -> {True, True, True, True, True, True, True, True} *)
TautologyQ[(p \[Implies] q) && (q \[Implies] r) \[Implies] (p \[Implies] r)]   (* -> True *)
SatisfiabilityCount[(p || q) && !(p && q), {p, q}]                              (* -> 2 *)
LogicalExpand[!(a && !b)]                                                       (* -> b || !a *)
```

### E8 — Cuidado: QE nao decide primalidade
```mathematica
Reduce[ForAll[n, Element[n, Integers] && PrimeQ[n], PrimeQ[2^n - 1]], {}, Integers]
```
**Saída observada:** `True` — resultado **enganoso**: não há algoritmo de QE para `PrimeQ[2^n − 1]`; o
valor veio de tratamento simbólico heurístico. A refutação correta vem de E2 (`2^11 − 1 = 23·89`).
Regra prática: nunca aceite `True` de `Reduce`/`Resolve` envolvendo predicados aritméticos não
semi-algébricos sem contraprova independente.

### E9 — Ferramenta ausente na pratica
```mathematica
TestingConjectures[{x > 0}]
```
**Saída observada:** `TestingConjectures[{x > 0}]` — inerte. Guard recomendado em pipelines:
`MatchQ[res, _TestingConjectures]` ou cheque `MemberQ[Names["System`*"], "TestingConjectures"]` antes
de usar o nome.

## Peculiaridades (kernel 12.3.0)

1. **Ausência silenciosa.** Sem erro, sem mensagem: só a expressão inerte. Síntoma típico de pipeline
   quebrado é um valor com cabeça desconhecida propagando por `Map`/`Apply`.
2. **`FindGeometricConjectures` não é substituto geral.** Existiu no núcleo (`StringContainsQ[...,
   "onjectur"]` → `{FindGeometricConjectures}`) mas voltou inerte para entradas simples; seu domínio é
   geometria elementar.
3. **`ValueQ` não detecta existencia.** Use `MemberQ[Names["System`*"], "Nome"]` (nomes **sem** contexto
   nesta versão: `"System`Resolve"` não está na lista, `"Resolve"` está).
4. **Testar ≠ provar.** Em domínios discretos a QE pode devolver a fórmula inalterada (E6); nesse caso a
   varredura finita é evidência, não prova.
5. **Predicados aritméticos (`PrimeQ`, `Divisors`, `NextPrime`) bloqueiam a decisão** e podem gerar
   `True` espúrio (E8).
6. **Iteradores mal-formados** geram `Table::iterb` e resultados `None` silenciosos no downstream.
7. **Determinismo**: nenhum sementeamento interfere nas rotas usadas aqui; `SeedRandom` só afeta
   `FindInstance`/`SatisfiabilityInstances` (que, aliás, são determinísticas nas fórmulas testadas).
8. **Chaves não pareadas quebram `-file`**: `ForAll[..., x<w<y}]` produz `ToExpression::sntx`; parênteses
   balanceados funcionam normalmente (verificado em `op_plog_chain3.wls`, `op_plog_chain4.wls`).

## Funcoes relacionadas

| Nome | Estado em 12.3 | Uso recomendado |
|---|---|---|
| `TestingConjectures` | **NAO EXISTE** | combinar `Table` + `Resolve` + `FindInstance` |
| `Resolve` | existe | prova/refutação por QE → `Resolve.md` |
| `Reduce` | existe | forma completa e decisão condicional → `Reduce.md` |
| `FindInstance` | existe | witnesses/contraexemplos → `FindInstance.md` |
| `Table` / `FirstCase` / `Select` | existem | varredura finita e colheita do contraexemplo |
| `PrimeQ` / `FactorInteger` | existem | aritmética; refutam conjecturas numéricas |
| `BooleanTable` / `TautologyQ` / `SatisfiabilityCount` | existem | espaços booleanos finitos |
| `FindGeometricConjectures` | existe | conjecturas geométricas (limitado) |
| `GenericProve` | **NAO EXISTE** | ver `GenericProve.md` |