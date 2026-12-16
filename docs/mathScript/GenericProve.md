# GenericProve — NAO existe em 12.3 (referencia verificada + equivalente demonstrado)

Ambiente: Windows, `wolframscript.exe` 12.3.0 (`$Version` → `12.3.0 for Microsoft Windows (64-bit)`).
Scripts de verificação: `C:/Users/astro/ref_ops/op_plog_exists.wls`, `op_plog_generic.wls`,
`op_plog_generic2.wls`, `op_plog_helpers.wls`, `op_plog_helpers2.wls`, `op_plog_msgs.wls`.

## O que faz (resposta direta)

**`GenericProve` não é uma função da Wolfram Language.** Não há operação com esse nome no kernel 12.3.
A verificação foi feita pela metodologia obrigatória (`MemberQ` sobre a lista de nomes do sistema, **não**
`ValueQ`, que sempre devolve `False` para símbolos indefinidos e portanto não distingue "não existe" de
"inerte"):

```mathematica
MemberQ[Names["System`*"], "GenericProve"]                  (* -> False *)
Select[Names["System`*"], StringContainsQ[#, "rove"] &]
(* -> {ImprovementImportance, Underoverscript, UnderoverscriptBox, UnderoverscriptBoxOptions} *)
Attributes[GenericProve]      (* -> {}   : simbolo nao registrado *)
OwnValues[GenericProve]       (* -> {} *)
Messages[GenericProve]        (* -> {}   : nenhuma mensagem ::genericprove / ::argt etc. *)
ValueQ[GenericProve]          (* -> False (nao discriminativo -- nunca usar como teste) *)
```

O sintoma prático é **ausência de erro**: `GenericProve[ForAll[x, x > 0, Sqrt[x^2] == x]]` devolve a
própria chamada inerte (`GenericProve[ForAll[x, x > 0, Sqrt[x^2] == x]]`), sem `Unknown symbol`, sem
mensagem de pacote. Em pipelines isso passa despercebido: o valor fica com cabeça desconhecida e
propaga silenciosamente.

O papel conceptual de "prove genericamente" (provar uma propriedade para *todos* os valores, ou refutá-la
com um contraexemplo explícito) é coberto por três funções reais e verificadas:

| objetivo | funcao real | saída observada |
|---|---|---|
| provar universalmente sobre os reais | `Resolve[prop, Reals]` (QE/Tarski) | `True` |
| obter a condição sob a qual vale | `Reduce[ForAll[...], param, Reals]` | `a >= 0` |
| gerar contraexemplo concreto | `FindInstance[Not[prop], vars, dom]` | `{{x -> -1}}` |
| decidir lógica proposicional | `TautologyQ[form]` | `True` |
| varrer espaço booleano finito | `BooleanTable[form, vars]` | lista de linhas |

## Sintaxe e tipos (do equivalente)

Assinaturas reais usadas nas demonstrações abaixo:

| Forma | Tipos observados |
|---|---|
| `Resolve[expr, Reals]` | `expr` com `ForAll`/`Exists`; devolve `True`, `False` ou condição |
| `Resolve[expr, Booleans]` | fórmulas proposicionais quânticas; devolve `True`/`False` |
| `Reduce[expr, vars, dom]` | `vars` símbolo/lista/`{}`; `dom ∈ {Reals, Integers, Rationals, Complexes, Booleans, Primes}` |
| `FindInstance[cons, vars, dom, n]` | devolve lista de regras ou `{}`; `n` omitido = 1 instância |
| `TautologyQ[form]` | fórmula com variáveis booleanas; `True`/`False` |
| `BooleanTable[form, {v1,...}]` | matriz `$2^n x n$` de `True`/`False` |

Para encapsular num "GenericProve" caseiro (verificado neste kernel):

```mathematica
proofQ[prop_] := Resolve[prop, Reals];
witness[prop_, vars_] := First@FindInstance[Not[prop], vars, Reals];
proveOrRefute[prop_, vars_, dom_: Reals] :=
  Which[Resolve[prop, dom] === True, {True, "provado"},
   FindInstance[Not[prop], vars, dom] =!= {}, {False, FindInstance[Not[prop], vars, dom]},
   True, {"inconclusivo", Reduce[prop, vars, dom]}];
```

Execução real: `proofQ[ForAll[x, Element[x, Reals] && x^2 - 2 x + 1 >= 0]]` → `True`;
`witness[Sqrt[x^2] == x, x]` → `{x -> -1}`.

## Opcoes

Não há opções a documentar, pois a operação não existe. As opções dos substitutos são:

```mathematica
Options[Resolve]            (* -> {Backsubstitution -> False, Cubics -> False, Method -> Automatic, Quartics -> False, WorkingPrecision -> Infinity} *)
Options[Reduce]             (* -> {Backsubstitution -> False, Cubics -> False, GeneratedParameters -> C, Method -> Automatic, Modulus -> 0, Quartics -> False, WorkingPrecision -> Infinity} *)
Options[FindInstance]       (* -> {Method -> Automatic, Modulus -> 0, RandomSeeding -> 1234, WorkingPrecision -> Infinity} *)
Options[TautologyQ]         (* -> {Method -> Automatic} *)
```

Comportamento de opções inválidas verificado nos substitutos: opção desconhecida em `Resolve` produz
`Resolve::optx: Unknown option Foo in Resolve[x > 0, Reals, Foo -> 1].` e devolve a chamada inerte;
valor inválido em `Cubics` produz `Resolve::opttfa: Value of option Cubics -> Yes should be True, False,
or Automatic.`; `Method` inválido é ignorado em silêncio. Detalhes em `Resolve.md`.

## Exemplos verificados (o equivalente funcionando)

### E1 — Conjetura vera: QE devolve True
```mathematica
Resolve[ForAll[x, x^2 - 2 x + 1 >= 0], Reals]
```
**Saída:** `True` — prova formal de `(x-1)^2 >= 0` para todo real (não amostragem).

### E2 — Negar antes de eliminar: condicao de validade
```mathematica
Resolve[Not[ForAll[y, y > 0, y x <= y]], Reals]
Reduce[Not[ForAll[y, y > 0, y x <= y]], x, Reals]
```
**Saídas:** `1 - x < 0`, `x > 1`. Padrão: negue primeiro; deixar o quantificador vivo costuma devolver a
fórmula irreduta.

### E3 — Witness explicito do contraexemplo
```mathematica
FindInstance[Exists[y, y > 0 && y x > y], x, Reals]     (* -> {{x -> 2}} *)
FindInstance[Sqrt[x^2] != x, x, Reals]                  (* -> {{x -> -1}} *)
Resolve[ForAll[x, x > 0, Sqrt[x^2] == -x]]              (* -> False *)
```

### E4 — Lógica proposicional: TautologyQ e QE booleano
```mathematica
TautologyQ[(p \[Implies] q) && (q \[Implies] r) \[Implies] (p \[Implies] r)]   (* -> True *)
FindInstance[! ((p \[Implies] q) && (q \[Implies] r) \[Implies] (p \[Implies] r)), {p, q, r}, Booleans]
Resolve[ForAll[p, p \[Implies] !p, !p], Booleans]                              (* -> True *)
Resolve[ForAll[{p, q}, Element[{p, q}, Booleans] && (p \[Implies] q), q], Booleans]  (* -> False *)
```
Saídas: `True`, `{}` (nenhuma refutação ⇒ tautologia), `True`, `False`. O último é correto: `p = False`,
`q = False` satisfaz a hipótese e refute a tese.

### E5 — Quantificadores aninhados sobre inteiros
```mathematica
Resolve[ForAll[{m, n}, m > n && Element[{m, n}, Integers], Exists[k, k \[Element] Integers && m == n + k]], Integers]
Resolve[ForAll[a, ForAll[x, x^2 + a x + 1 >= 0]]]
```
**Saídas:** `True` (para todo inteiro `m > n` existe `k = m - n` inteiro com `m = n + k`; a QE confirmou
a fórmula como escrita), `False` (refutado internamente: `a = 3`, `x = -2`).

### E6 — Condicao fronteira de familia parametrica
```mathematica
Resolve[ForAll[x, Element[x, Reals], x^4 + a x^2 + 1 >= 0], Reals]     (* -> a >= -2 *)
Resolve[ForAll[x, x > 0, x + 1/x >= 2], Reals]                         (* -> True *)
Resolve[ForAll[x, x \[Element] Reals && x != 0, x^2 + 1/x^2 >= 2]]     (* -> True (apos Simplify) *)
FindInstance[x^2 + 1/x^2 < 2 && x != 0, x, Reals]                      (* -> {} *)
```
Este bloco é o núcleo do "generic prove": QE dá a fronteira exata, `FindInstance` confirma a
insatisfatibilidade da negação devolvendo `{}`.

### E7 — O inerte na pratica
```mathematica
GenericProve[ForAll[x, x > 0, Sqrt[x^2] == x]]
```
**Saída observada:** `GenericProve[ForAll[x, x > 0, Sqrt[x^2] == x]]` — inerte, sem erro. Guard:
```mathematica
MatchQ[res, _GenericProve]    (* use isto para detectar a operacao ausente em pipelines *)
```

### E8 — Busca por substitutos plausiveis no proprio kernel
```mathematica
Select[Names["System`*"], StringContainsQ[#, "rove"] &]     (* nenhum "GenericProve"-like *)
Select[Names["System`*"], StringContainsQ[#, "onjectur"] &] (* -> {FindGeometricConjectures} *)
Select[Names["System`*"], StringContainsQ[#, "uantifi"] &]  (* -> {} *)
```
Isto é evidence de que não existe alias/documentado com outro nome para a mesma operação em 12.3.

## Peculiaridades (kernel 12.3.0)

1. **Silêncio total.** Símbolos inexistentes na WL não geram erro nem warning em chamadas: o resultado é
   apenas a expressão inerte. Nunca confie no valor; cheque `Head[res]` ou `MatchQ[res, res_?AtomQ]`.
2. **`ValueQ` não serve como teste de existencia.** `ValueQ[GenericProve]` e `ValueQ[QualquerCoisaInerte]`
   ambos dão `False`; use `MemberQ[Names["System`*"], "Nome"]` (que nesta versão devolve nomes **sem**
   prefixo de contexto: `MemberQ[Names["System`*"], "Resolve"]` → `True`, enquanto
   `MemberQ[Names["System`*"], "System`Resolve"]` → `False`).
3. **Nomes parecidos podem existir**: `StringContainsQ` por substring revelou `Underoverscript*` para
   `"rove"` — busca exata por igualdade é obrigatória.
4. **QE é completo só em `Reals`.** Em `Integers`/`Rationals` pode devolver a fórmula inalterada
   (`Resolve[ForAll[x, x^2 + a x + 1 >= 0], Integers]` → inerte).
5. **Ordem de operação importa**: elimine/negue com `Resolve`/`Reduce` antes de pedir witnesses;
   `FindInstance` sobre fórmula ainda quantificada exige variável explícita, senão
   `FindInstance::vlist: The variable list {} should be non-empty.`
6. **`PrimeQ` não é decidido**: combinações com primalidade exigem fatoração explícita (ver
   `TestingConjectures.md`).
7. **Sem pacotes carregados**: nenhum provedor externo (`ResourceFunction`) foi consultado; tudo aqui é
   núcleo do kernel 12.3.

## Funcoes relacionadas

| Nome | Estado em 12.3 | Uso recomendado |
|---|---|---|
| `GenericProve` | **NAO EXISTE** | substituir por `Resolve[prop, Reals]` |
| `Resolve` | existe | QE/decisão; → `Resolve.md` |
| `Reduce` | existe | decisão completa + forma; → `Reduce.md` |
| `FindInstance` | existe | contraexemplos/witnesses; → `FindInstance.md` |
| `TautologyQ` | existe | validade proposicional instantânea |
| `BooleanTable` | existe | varredura exaustiva finita |
| `SatisfiableQ` / `SatisfiabilityCount` / `SatisfiabilityInstances` | existem | SAT booleano → `SatisfiabilityInstances.md` |
| `FindGeometricConjectures` | existe (único "onjectur") | conjecturas geométricas; voltou inerte em tentativas simples |
| `ForAny`, `ThereIs`, `Quantower`, `QuantifierElimination` | **NAO EXISTEM** | só `ForAll`, `Exists`, `NotExists` |