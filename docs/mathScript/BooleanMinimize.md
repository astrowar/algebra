# BooleanMinimize — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas **reais** via `-file`. Scripts:
`C:/Users/astro/ref_ops/op_plog_bm.wls`, `op_plog_bm3.wls`, `op_plog_forms.wls`,
`op_plog_forms2.wls`, `op_plog_msgs2.wls`, `op_plog_final.wls`.

Teste de existencia (`MemberQ[Names["System`*"], ...]`, nunca `ValueQ`):

```mathematica
MemberQ[Names["System`*"], "BooleanMinimize"]   (* -> True *)
Options[BooleanMinimize]                        (* -> {MaxIterations -> Infinity, Method -> Automatic} *)
```

## O que faz

`BooleanMinimize` minimiza uma expressão booleana: devolve uma fórmula logicamente equivalente com o
número mínimo de literais/portas, na forma pedida (DNF/CNF/SOP/POS). Usa internamente heurísticas tipo
Quine–McCluskey / Espresso; com `MaxIterations -> Infinity` (padrão) busca a forma mínima completa.

Aceita expressões construídas com `&&`, `||`, `!`, `\[Implies]`, `\[Xor]`, `\[Equivalent]` e também
tabelas-verdade via `BooleanFunction[{f0, f1, ...}, {x, y, ...}]`.

Observação semântica importante: quando a função já é mínima (XOR canônico), a saída é igual à entrada —
não há erro nem aviso.

## Sintaxe e tipos

| Forma | Significado / observado |
|---|---|
| `BooleanMinimize[expr]` | minimiza na forma padrão (DNF-like); `a && (a \|\| b)` → `a` |
| `BooleanMinimize[expr, form]` | `form ∈ {"DNF","CNF","SOP","POS","NAND","NOR","And","Or"}` aceitos |
| `BooleanMinimize[BooleanFunction[{f...}, {vars}]]` | minimiza a partir da tabela-verdade |
| `BooleanMinimize[expr, opts...]` | opções no lugar do `form` |
| `BooleanMinimize[Element[{a,b}, Booleans], expr]` | **NAO suportado** em 12.3 (ver E7) |

Formas aceitas/aceitadas — varredura real sobre `a && b || c`:

| `form` | resultado |
|---|---|
| `"DNF"` | `(a && b) \|\| c` |
| `"CNF"` | `(a \|\| c) && (b \|\| c)` |
| `"SOP"` | `(a && b) \|\| c` (sinônimo de DNF) |
| `"POS"` | `(a \|\| c) && (b \|\| c)` (sinônimo de CNF) |
| `"NAND"` | `Nand[Nand[a, b], !c]` |
| `"NOR"` | `Nor[Nor[a, c], Nor[b, c]]` |
| `"And"` | `!(!a && !c) && !(!b && !c)` |
| `"Or"` | `!(!a \|\| !b) \|\| c` |
| `"AndOr"`, `"Not"`, `"Implication"`, `"Xor"`, `"Minterms"`, `"TruthTable"`, `"SOPForm"`, `"ZZZ"` | **recusados** (mensagem abaixo) ou inertes |

## Opcoes — `Options[BooleanMinimize]`

```
{MaxIterations -> Infinity, Method -> Automatic}
```

### 1. `MaxIterations` (padrao `Infinity`)
Controla o orçamento do algoritmo de minimização. Valor não positivo é recusado com mensagem explícita:

```mathematica
BooleanMinimize[a && b, MaxIterations -> 0]
```
**Erro:** `BooleanMinimize::ioppm: Value of option MaxIterations -> 0 should be a positive machine-sized
integer.` — chamada devolvida inerte. Com `MaxIterations -> 1` em `(a && b && c) || !a` observou-se
`!a || (b && c)`, que já coincide com o mínimo; em fórmulas pequenas não há como observar truncamento.

### 2. `Method` (padrao `Automatic`)
- `Method -> "Brown"` foi aceito e devolveu o mínimo: `BooleanMinimize[(a && b) || (!a && c) || (b && !c), "DNF", Method -> "Brown"]` → `(!a && c) || b`.
- `Method -> "Espresso2"` (nome inventado) foi **silenciosamente ignorado**:
  `BooleanMinimize[a && b, Method -> "Espresso2"]` → `a && b`, sem mensagem. Não há validação de método.

### Outros invalidos verificados
```mathematica
BooleanMinimize[x && y, "AndOr"]
```
**Erro:** `BooleanMinimize::bform: AndOr is not a valid Boolean expression form specification.`
(idem para `"SOPForm"`, `"ZZZ"`, `"Not"`, `"Implication"`, `"Xor"`, `"Minterms"`, `"TruthTable"`).
A chamada volta inalterada. Já um argumento não booleano passa direto sem reclamação:
`BooleanMinimize[x + y]` → `x + y`.

## Exemplos verificados

### E1 — Absorcao
```mathematica
BooleanMinimize[a && (a || b)]
```
**Saída:** `a`

### E2 — Dupla negacao / De Morgan
```mathematica
BooleanMinimize[! (! p && ! q)]
```
**Saída:** `p || q`

### E3 — Minimizacao DNF explicita
```mathematica
BooleanMinimize[(x && y) || (x && !y) || (!x && y), "DNF"]
```
**Saída:** `x || y`

### E4 — Tabela-verdade como entrada
```mathematica
BooleanMinimize[BooleanFunction[{False, True, True, False}, {x, y}], "CNF"]
```
**Saída:** `(x && !y) || (!x && y)` na forma DNF (entrada) e `( !x || !y) && (x || y)` em CNF —
a função é XOR, cuja forma mínima tem 2 produtos / 2 somas.

### E5 — Minimo com tres variaveis e metodo nomeado
```mathematica
BooleanMinimize[(a && b) || (!a && c) || (b && !c), "DNF", Method -> "Brown"]
```
**Saída:** `( !a && c) || b` — redução de 3 produtos para 2.

### E6 — Formas equivalentes pedidas pelo usuario
```mathematica
BooleanMinimize[x \[Xor] y, "CNF"]        (* -> ( !x || !y) && (x || y) *)
BooleanMinimize[x \[Xor] y, "SOP"]        (* -> (x && !y) || (!x && y) *)
BooleanMinimize[x \[Implies] y, "POS"]    (* -> !x || y *)
```

### E7 — Limitacao real: spec de dominio nao e aceita
```mathematica
BooleanMinimize[Element[{a, b}, Booleans], (a && b) || c]
```
**Saída observada:** a própria chamada, inerte (sem mensagem sob `Quiet`). Em 12.3 o segundo slot só
aceita `form`/opções e o primeiro apenas expressão booleana simples — restrições de domínio devem ser
expressas com variáveis booleanas livres (`SatisfiabilityInstances[..., Booleans]`).

### E8 — Funcao ja minima (nao ha erro, so identidade)
```mathematica
BooleanMinimize[a && b]     (* -> a && b *)
BooleanMinimize[x && y]     (* -> x && y, mesmo com "DNF"/"CNF" *)
```

### E9 — Implicacao como entrada: silogismo hipotetico
```mathematica
BooleanMinimize[(p \[Implies] q) && (q \[Implies] r) \[Implies] (p \[Implies] r)]
LogicalExpand[(p \[Implies] y) && (y \[Implies] z) \[Implies] (x \[Implies] z)]
BooleanTable[(x \[Implies] y) && (y \[Implies] z) \[Implies] (x \[Implies] z), {x, y, z}]
```
**Saídas:** `True`, `True`, `{True, True, True, True, True, True, True, True}` — a minimização Colapsou
a tautologia em `True` (não devolve fórmula!). Confirme com `BooleanTable` antes de tratar o resultado
como expressão.

Para checar equivalência **não** use `EquivalentQ[e1, e2, Booleans]`: observou-se chamada inerte. O
caminho verificado é `AllTrue[BooleanTable[e1 == e2, {vars}], TrueQ]`; ex. `BooleanTable[a == b, {a, b}]`
→ `{True, False, False, True}`.

## Peculiaridades (kernel 12.3.0)

1. **`SOP`≡`DNF` e `POS`≡`CNF`** nos resultados observados: são sinônimos, não formas distintas.
2. **Lista de formas Aceitadas maior que a documentada** — `"NAND"`, `"NOR"`, `"And"`, `"Or"` funcionam;
   `"AndOr"` (citado em alguns manuais antigos) gera `BooleanMinimize::bform`.
3. **Método inválido é ignorado em silêncio**; só `MaxIterations` valida o próprio valor.
4. **Não há opção de semente/aleatoriedade visível**: `MaxIterations -> Infinity` garante o mínimo
   completo em entradas pequenas.
5. **Entrada não booleana passa incólume** (`BooleanMinimize[x + y]` → `x + y`): cheque
   `MatchQ[res, BooleanMinimize[_..]]` antes de confiar no resultado.
6. **Spec `Element[{...}, Booleans]` inerta a chamada** (E7) — diferente de `Resolve`, que aceita esse
   formato como condição quântica.
7. **Minimização não é única**: formas equivalentes podem ter o mesmo custo; compare com
   `AllTrue[BooleanTable[e1 == e2, {vars}], TrueQ]` em vez de strings (`EquivalentQ[e1, e2, Booleans]`
   voltou inerte neste kernel).
8. **`\[Implies]` na entrada é tratado normalmente**, mas `->` é `Rule` (`Head[x -> y]` → `Rule`) e
   portanto *não* é conectivo — use sempre `\[Implies]`.

## Funcoes relacionadas

| Função | Papel | Diferença |
|---|---|---|
| `BooleanConvert[expr, form]` | converte para forma normal/NAND/NOR **sem** minimizar | preserve-equivalence first, size second → `BooleanConvert.md` |
| `LogicalExpand[expr]` | DNF/DNF normal expandido | pré-passo clássico; devolve `True` em tautologias |
| `BooleanFunction[{f...}, {vars}]` | especifica função por tabela | entrada aceita por ambos |
| `BooleanTable[form, vars]` | verifica equivalência/validade | exaustivo |
| `TautologyQ[form]` | validade | decisão direta |
| `SatisfiableQ` / `SatisfiabilityCount` / `SatisfiabilityInstances` | SAT | witnesses e contagem → `SatisfiabilityInstances.md` |
| `BooleanMaxterms` / `BooleanMinterms` | listas de índices | exigem spec específica (`BooleanMaxterms[Xor[x,y],{x,y}]` → `::bspec`) |
| `FullSimplify` | simplificação geral | não garante forma booleana mínima |
| `EquivalentQ[e1, e2, Booleans]` | comparação booleana | **inerte em 12.3**; use `BooleanTable[e1 == e2, vars]` |
| `Reduce[..., Booleans]` | QE booleano | devolve condição; em 12.3 falhou com quantificador (`Reduce::nsmet`) |