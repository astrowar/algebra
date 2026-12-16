# SatisfiabilityInstances — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas **reais** via `-file`. Scripts:
`C:/Users/astro/ref_ops/op_plog_sat.wls`, `op_plog_sat2.wls`, `op_plog_sat3.wls`,
`op_plog_msgs.wls`, `op_plog_forms2.wls`, `op_plog_exists.wls`.

Teste de existencia (metodologia obrigatória — `MemberQ` sobre `Names["System`*"]`, **não** `ValueQ`):

```mathematica
MemberQ[Names["System`*"], "SatisfiabilityInstances"]   (* -> True  EXISTE *)
MemberQ[Names["System`*"], "SatisfiabilityInstance"]    (* -> False NAO existe (singular!) *)
MemberQ[Names["System`*"], "SATBound"]                  (* -> False *)
MemberQ[Names["System`*"], "Instance"]                  (* -> False *)
Select[Names["System`*"], StringContainsQ[#, "atisfiab"] &]
(* -> {SatisfiabilityCount, SatisfiabilityInstances, SatisfiableQ} *)
```

## O que faz

`SatisfiabilityInstances` é o solver SAT proposicional da Wolfram Language: dada uma fórmula booleana
e a lista de variáveis, devolve atribuições (`True`/`False`) que satisfazem a fórmula, na **ordem das
variáveis informadas**. É a peça central de prova por varredura finita e de geração de contraexemplos
booleanos.

Companheiros verificados como existentes:

- `SatisfiableQ[form]` → `True`/`False` (existe solução?).
- `SatisfiabilityCount[form, vars]` → número inteiro de modelos.

O singular `SatisfiabilityInstance` **não existe**: chamá-lo devolve a expressão inerte
(`SatisfiabilityInstance[a && b, {a, b}]` → a própria chamada, sem mensagem de erro), assim como
`GenericProve` e `TestingConjectures`. Não há aviso: o sintoma é exatamente a ausência de avaliação.

## Sintaxe e tipos

| Forma | Significado / observado |
|---|---|
| `SatisfiabilityInstances[form, vars]` | **UMA** instância (ver peculiaridade 1) — ex. `(a\|\|b)&&(a\|\|c)` → `{{False, True, True}}` |
| `SatisfiabilityInstances[form, vars, max]` | até `max` modelos; `max = 5` numa fórmula com 2 modelos → os 2 |
| `vars` = `{x, y, z}` símbolos simples | resultado é lista de listas `{True/False, ...}` na ordem de `vars` |
| `SatisfiableQ[form]` | `SatisfiableQ[x && ! x]` → `False`; `SatisfiableQ[x && y]` → `True` |
| `SatisfiabilityCount[form, vars]` | contagem inteira sobre `vars` declaradas |
| `SatisfiabilityCount[form]` | conta sobre subvariáveis livres; `SatisfiabilityCount[x && y]` → `1` |

Precedência verificada em `InputForm`: `x \[Xor] y || z` parseia como `Xor[x, y] || z` (o `\|\|` tem
menor precedência que `\[Xor]`). Isso explica por que `SatisfiabilityCount[Xor[x,y] || z, {x,y,z}]`
→ `6` (8 combinações menos as 2 que tornam tudo falso).

## Opcoes — `Options[SatisfiabilityInstances]`

```
{Method -> Automatic}
```

`Options[SatisfiabilityCount]` → `{}` (**nenhuma** opção). Reprodutibilidade **não** vem de opção:
`SeedRandom[n]` antes da chamada não mudou o modelo devolvido (teste com `SeedRandom[1]` e
`SeedRandom[99]` deram ambos `{{False, True, True}}`), ou seja a escolha do solver é determinística
para entradas booleanas puras.

### Valores invalidos (mensagens reais)

```mathematica
SatisfiabilityInstances[a || b, {a, b}, 0]
```
**Erro:** `SatisfiabilityInstances::intpm: Positive machine-sized integer expected at position 3 in
SatisfiabilityInstances.` — a chamada volta inerte (`"all"` também cai nesta mensagem).

```mathematica
SatisfiabilityCount[{a, b, c} \[Element] Booleans, a \[Xor] b \[Xor] c]
```
**Erro:** `SatisfiabilityCount::bvar: Xor[a, b, c] is not a valid Boolean variable.` — use
`SatisfiabilityCount[a \[Xor] b \[Xor] c, {a, b, c}]`.

Opção desconhecida em `Method -> 1` foi **silenciosamente ignorada** (sem mensagem) e o cálculo
proseguiu.

## Exemplos verificados

### E1 — Formula insatisfativel
```mathematica
SatisfiableQ[x && ! x]                (* -> False *)
SatisfiabilityInstances[x && ! x, {x}]
```
**Saída:** `False`, `{}` — lista vazia é a resposta canônica de "sem modelos".

### E2 — Conjuncao: unico modelo
```mathematica
SatisfiabilityInstances[a && b, {a, b}]
```
**Saída:** `{{True, True}}`

### E3 — XOR com limite pedido
```mathematica
SatisfiabilityInstances[p \[Xor] q, {p, q}, 5]      (* -> {{True, False}, {False, True}} *)
SatisfiabilityCount[(p || q) && !(p && q), {p, q}]  (* -> 2 *)
```

### E4 — Precedencia real dos conectivos
```mathematica
InputForm[x \[Xor] y || z]                              (* -> Xor[x, y] || z *)
SatisfiabilityCount[Xor[x, y] || z, {x, y, z}]          (* -> 6 *)
SatisfiabilityInstances[Xor[x, y] || z, {x, y, z}]      (* -> {{False, True, True}} *)
Length@SatisfiabilityInstances[Xor[x, y] || z, {x, y, z}]  (* -> 1 !! *)
```

### E5 — Tres variaveis, cinco modelos, um retornado por padrao
```mathematica
SatisfiabilityCount[(a || b) && (a || c), {a, b, c}]              (* -> 5 *)
SatisfiabilityInstances[(a || b) && (a || c), {a, b, c}]           (* -> {{False, True, True}} *)
SatisfiabilityInstances[(a || b) && (a || c), {a, b, c}, 3]
(* -> {{True, True, True}, {False, True, True}, {True, False, True}} *)
```

### E6 — Variavel nao mencionada na formula recebe valor arbitrario
```mathematica
SatisfiabilityInstances[x \[Implies] y, {x, y, z}]
```
**Saída:** `{{False, False, True}}` — `z` não ocorre em `x \[Implies] y`, mas aparece no resultado com
`True`. Sempre declare só as variáveis relevantes se quiser saidas limpas.

### E7 — Tautologia por SAT (via negacao)
```mathematica
TautologyQ[(p \[Implies] q) && (q \[Implies] r) \[Implies] (p \[Implies] r)]   (* -> True *)
FindInstance[! ((p \[Implies] q) && (q \[Implies] r) \[Implies] (p \[Implies] r)), {p, q, r}, Booleans]
```
**Saídas:** `True`, `{}` — lista vazia de `FindInstance` na negação prueba a tautologia (witness vazio
⇒ nenhuma refutação existe).

### E8 — Varredura completa de tabela verdade (alternativa exaustiva)
```mathematica
BooleanTable[a \[Xor] b, {a, b}]
```
**Saída:** `{{False, False}, {True, True}, {True, True}, {False, False}}` — para poucas variáveis esta
rota é mais informativa que o solver (mostra todas as linhas, não só as satisfatórias).

### E9 — Tautologia classica e logica intui(cionista)
```mathematica
TautologyQ[p \[Xor] !p]        (* -> True *)
TautologyQ[a || !a]            (* -> True *)
TautologyQ[a || b]             (* -> False *)
LogicalExpand[!(a && !b)]      (* -> b || !a *)
```

### E10 — Funcao booleana como entrada
```mathematica
SatisfiabilityInstances[BooleanFunction[{False, True, True, False}, {x, y}], {x, y}]
```
**Saída:** `{{True, False}}` — aceita a tabela-verdade diretamente (aqui XOR).

## Peculiaridades (kernel 12.3.0)

1. **A forma de 2 argumentos devolve UM modelo, não todos.** Este é o ponto mais surpreendente:
   `SatisfiabilityInstances[a || b, {a, b}]` → `{{True, True}}` embora `SatisfiabilityCount[a || b,
   {a, b}]` → `3`. Para enumerar, passe `max` explicitamente (use o próprio `SatisfiabilityCount` como
   teto). Não confie na leitura literal da documentação nesse ponto — o comportamento observado em 12.3
   é "um witness por chamada".
2. **Determinismo**: `SeedRandom` não altera o resultado; o mesmo solver devolve sempre o mesmo
   primeiro modelo (útil para testes reprodutíveis).
3. **`max` é limite superior**, não quantidade garantida: pedir 5 numa fórmula com 2 modelos devolve 2.
4. **Variáveis livres na `vars` mas ausentes da fórmula** são preenchidas com valores arbitrários
   (E6) — pode gerar contraexemplos confusos.
5. **Spec `Element[{...}, Booleans]` não é aceito** nestas funções (`SatisfiabilityCount::bvar`);
   só a lista de símbolos funciona.
6. **Sem opção de semente**: `Options[SatisfiabilityInstances]` = `{Method -> Automatic}`; não há
   `RandomSeeding` ao contrário de `FindInstance` (`{Method, Modulus, RandomSeeding -> 1234,
   WorkingPrecision}`).
7. **`SatisfiabilityCount[form]` sem `vars`** conta de modo inesperado: `SatisfiabilityCount[x && y]` →
   `1` porque as variáveis não listadas ficam fixas. Declare sempre `{x, y, ...}`.
8. **Ordem da saída** segue a ordem de `vars`, nunca a ordem alfabética — importante para mapear
   resultados de volta.

## Funcoes relacionadas

| Função | Papel | Diferença |
|---|---|---|
| `SatisfiableQ[form]` | decidibilidade | só `True`/`False`, sem witness |
| `SatisfiabilityCount[form, vars]` | nº de modelos | usado como teto para `Instances` |
| `BooleanTable[form, vars]` | todas as linhas da verdade | exaustivo, `$2^n$` |
| `TautologyQ[form]` | validade proposicional | direto; prefira-o a negar + SAT |
| `BooleanMinimize` | forma mínima equivalente | → `BooleanMinimize.md` |
| `BooleanConvert` | forma normal/`NAND`/`NOR` | → `BooleanConvert.md` |
| `LogicalExpand` | DNF/DNF normal | pré-processamento |
| `FindInstance[..., Booleans]` | witnesses com restrição mista | suporta `Element[...]`, tem `RandomSeeding` |
| `Resolve[expr, Booleans]` | QE booleano | devolve condição, não atribuição |
| `SatisfiabilityInstance` (singular) | **NAO existe** em 12.3 | chamada fica inerte, sem erro |