# BooleanConvert — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas **reais** via `-file`. Scripts:
`C:/Users/astro/ref_ops/op_plog_bm.wls`, `op_plog_forms.wls`, `op_plog_msgs.wls`,
`op_plog_msgs2.wls`, `op_plog_msgs3.wls`, `op_plog_verify2.wls`, `op_plog_final.wls`.

Teste de existencia (`MemberQ[Names["System`*"], ...]`, nunca `ValueQ`):

```mathematica
MemberQ[Names["System`*"], "BooleanConvert"]   (* -> True *)
Options[BooleanConvert]                        (* -> {Method -> Automatic} *)
```

## O que faz

`BooleanConvert[expr, form]` reescreve um sistema booleano numa **forma normal ou numa base de portas
específica**, preservando exatamente a função (é um conversor, não um minimizador). É a ferramenta para
produzir circuitos só com `Nand`, só com `Nor`, DNF/CNF canônicos etc.

Diferença conceitual em relação a `BooleanMinimize`: aqui o objetivo é a *forma*, não o tamanho.
Em fórmulas pequenas as duas funções coincidem nos resultados observados
(`a && b || c` → `(a && b) || c` em `"DNF"` nas duas), mas `BooleanConvert` não executa busca de mínimo.

Atenção crucial de sintaxe verificada: **`->` é `Rule`**, não conectivo lógico
(`Head[x -> y]` → `Rule`). Implicação booleana é `\[Implies]`. `BooleanConvert[x -> y]` devolve
`x -> y` inerte.

## Sintaxe e tipos

| Forma | Significado / observado |
|---|---|
| `BooleanConvert[expr]` | converte sem forma pedida; `x \[Implies] y` → `!x \|\| y` |
| `BooleanConvert[expr, "DNF"/"CNF"]` | formas normais: `p \[Xor] q, "CNF"` → `( !p \|\| !q) && (p \|\| q)` |
| `BooleanConvert[expr, "NAND"]` | só portas NAND: `Nand[Nand[p, !q], Nand[!p, q]]` |
| `BooleanConvert[expr, "NOR"]` | só portas NOR: `Nor[Nor[!p, !q], Nor[p, q]]` |
| `BooleanConvert[expr, "SOP"/"POS"]` | sinônimos aceitos (SOP≡DNF, POS≡CNF) |
| `BooleanConvert[expr, "And"/"Or"]` | bases alternativas aceitas (ver tabela abaixo) |
| `BooleanConvert[{vars} \[Element] Booleans, expr, form]` | **NAO suportado** em 12.3 (E7) |

Conectivos aceitos na entrada: `&&`, `||`, `!`, `\[Implies]`, `\[Xor]`, `\[Equivalent]`, `\[Nand]`,
`\[Nor]`. Verificados:

```mathematica
InputForm[x -> y]        (* -> Rule[x, y]   !! nao e conectivo *)
BooleanConvert[x -> y]   (* -> x -> y (inerte) *)
```

## Opcoes — `Options[BooleanConvert]`

```
{Method -> Automatic}
```

Única opção. Comportamento verificado:

- **Opção desconhecida é recusada com mensagem e retorna a chamada inerte:**
  ```mathematica
  BooleanConvert[a && b, "DNF", Foo -> 1]
  ```
  **Erro:** `BooleanConvert::optx: Unknown option Foo in BooleanConvert[a && b, DNF, Foo -> 1].`
- **Valor inválido de `Method` é ignorado silenciosamente:** `BooleanConvert[a && b, Method -> 7]` →
  `a && b`, sem qualquer aviso. Não há validação de método nesta função (diferente de
  `Resolve::opttfa` para `Cubics`).

### Formas invalidas (mensagem real)
```mathematica
BooleanConvert[x && y, "AndOr"]
```
**Erro:** `BooleanConvert::bform: AndOr is not a valid Boolean expression form specification.`
Idem para `"ZZZ"`, `"Not"`, `"Implication"`, `"Xor"`, `"Minterms"`, `"TruthTable"`. A chamada volta
inalterada — sempre teste `MatchQ[res, BooleanConvert[_..]]`.

## Exemplos verificados

### E1 — Implicacao em DNF implicito
```mathematica
BooleanConvert[x \[Implies] y]
```
**Saída:** `!x || y`

### E2 — XOR em CNF
```mathematica
BooleanConvert[p \[Xor] q, "CNF"]
```
**Saída:** `( !p || !q) && (p || q)`

### E3 — XOR apenas com NAND / apenas com NOR
```mathematica
BooleanConvert[p \[Xor] q, "NAND"]     (* -> Nand[Nand[p, !q], Nand[!p, q]] *)
BooleanConvert[p \[Xor] q, "NOR"]      (* -> Nor[Nor[!p, !q], Nor[p, q]] *)
BooleanConvert[p \[Implies] q, "NAND"] (* -> Nand[p, !q]  -- saida ja minima *)
BooleanConvert[p \[Implies] q, "NOR"]  (* -> !Nor[!p, q] *)
```

### E4 — Equivalencia (XNOR) em NAND
```mathematica
BooleanConvert[p \[Equivalent] q, "NAND"]
```
**Saída:** `Nand[Nand[p, q], Nand[!p, !q]]`

### E5 — Conjuncao/disjuncao mista em todas as formas
Para `a && b || c`:

| forma | saída observada |
|---|---|
| `"DNF"` | `(a && b) \|\| c` |
| `"CNF"` | `(a \|\| c) && (b \|\| c)` |
| `"NAND"` | `Nand[Nand[a, b], !c]` |
| `"NOR"` | `Nor[Nor[a, c], Nor[b, c]]` |
| `"And"` | `!(!a && !c) && !(!b && !c)` |
| `"Or"` | `!(!a \|\| !b) \|\| c` |

Note a distribuição correta de `||` sobre a conversão para `"NOR"` (distributividade aplicada a
`(a && b) || c` → `(a || c) && (b || c)` antes de dobrar em NOR).

### E6 — Negacao de implicacao
```mathematica
BooleanConvert[!(p \[Implies] q), "NAND"]     (* -> !Nand[p, !q] *)
BooleanConvert[p \[Xor] q, "DNF"]             (* -> (p && !q) || (!p && q) *)
BooleanConvert[!(p \[Xor] q), "CNF"]          (* -> (!p || q) && (p || !q) *)
```

### E7 — Limitacao: spec de dominio nao aceita
```mathematica
BooleanConvert[Element[{p, q}, Booleans], p \[Implies] q, "CNF"]
```
**Erro:** `BooleanConvert::bform: Implies[p, q] is not a valid Boolean expression form specification.`
— com `Element[...]` no primeiro argumento o interpretador muda de sobrecarga e trata a fórmula como
especificação de forma. Use variáveis booleanas simples e expresse restrições à parte.

### E8 — Pre-processamento logico antes da conversao
```mathematica
LogicalExpand[!(a && !b)]                                  (* -> b || !a *)
BooleanConvert[LogicalExpand[(p \[Implies] q) && (q \[Implies] r)], "CNF"]
TautologyQ[(p \[Implies] q) && (q \[Implies] r) \[Implies] (p \[Implies] r)]   (* -> True *)
```
Padrão recomendado: `LogicalExpand` (ou `Resolve`/`BooleanTable`) para decidir validade e
`BooleanConvert[..., "NAND"]` para sintetizar o circuito.

### E9 — Preservacao semantica (checagem obrigatoria)
Não use `EquivalentQ[e1, e2, Booleans]` neste kernel (voltou inerte). Verifique a conversão com
varredura:
```mathematica
AllTrue[BooleanTable[BooleanConvert[p \[Xor] q, "NAND"] == (p \[Xor] q), {p, q}], TrueQ]
BooleanTable[a == b, {a, b}]
```
A segunda linha devolve `{True, False, False, True}` (XNOR), mostrando como expressar equivalência
por tabela-verdade.

## Peculiaridades (kernel 12.3.0)

1. **Converte, não minimiza.** Saídas podem conter literais redundantes quando a forma pedida as exige.
2. **Lista de formas maior que a documentada**: além de `"DNF"`,`"CNF"`,`"NAND"`,`"NOR"` funcionam
   `"SOP"`, `"POS"`, `"And"`, `"Or"`. `"AndOr"` clássico gera `BooleanConvert::bform`.
3. **`->` não é implicação.** `Rule` passa direto; use sempre `\[Implies]`. É um erro silencioso perigoso.
4. **Opção desconhecida ⇒ `::optx` + chamada inerte**; `Method` inválido ⇒ ignorado em silêncio.
5. **Spec `Element[{...}, Booleans]` quebra a sobrecarga** (E7) e produz mensagem confusa sobre "form
   specification".
6. **Sem garantia de unicidade**: conversões equivalentes podem diferir em portadoras (`!x || y` vs
   variantes); compare semanticamente, não textualmente.
7. **Entradas não booleanas voltam intactas** sem aviso — valide com `MatchQ` antes de confiar.
8. **`Options[BooleanConvert]` tem só uma chave**, ao contrário de `BooleanMinimize`
   (`MaxIterations`, `Method`) e `FindInstance` (4 chaves).

## Funcoes relacionadas

| Função | Papel | Diferença |
|---|---|---|
| `BooleanMinimize[expr, form]` | minimiza | tamanho primeiro; opções `MaxIterations`/`Method` → `BooleanMinimize.md` |
| `LogicalExpand[expr]` | DNF/DNF normal expandido | pré-passo; devolve `True` em tautologias |
| `BooleanFunction[{f...}, {vars}]` | tabela-verdade ↔ função | interchangeável com ambos |
| `BooleanTable[form, vars]` | varredura/validação | checagem semântica das conversões |
| `TautologyQ[form]` | validade proposicional | decisão direta |
| `BooleanMaxterms` / `BooleanMinterms` | índices dos maxtermos/mintermos | exigem spec própria (`::bspec` observado) |
| `SatisfiabilityInstances` / `SatisfiableQ` | SAT | witnesses e decidibilidade → `SatisfiabilityInstances.md` |
| `Resolve[expr, Booleans]` | QE booleano | devolve condição; funciona onde `Reduce[..., Booleans]` falha |
| `FullSimplify` / `ExpandAll` | simplificação geral | fora da lógica booleana pura; não produzem forma NAND/NOR |