# TODO — Gap analysis vs. SymbolicUtils.jl (rule rewriting core)

Análise em 2026-12: comparação do núcleo de reescrita do
[SymbolicUtils.jl](https://github.com/JuliaSymbolics/SymbolicUtils.jl)
(`rule.jl`, `rewriters.jl`, `hashconsing.jl`, `safe_ctors.jl`) com o
`rewrite/` + `matching/` deste projeto.

O que já existe e é **mais forte** que lá: contratos tipados
(`RewriteStop` honesto), budgets com "partial reduction" explícita,
`CycleDetected` em ReplaceRepeated, gates de higiene/ODR.

Gaps, em ordem de valor:

## 1. Hashconsing (node interning) — ✅ implementado (expr_cons)

- [x] `structural_hash` iterativo (stack-safe, como o destrutor de Expr),
      consistente com `NumValue::operator==` (kind-agnostic: `2 == 2/1 == 2.0`)
- [x] `ExprCons::intern` — mesma árvore estrutural → mesmo ponteiro;
      recusa honesta (nullptr) acima do budget de nós
- [x] Ligar a detecção de ciclo do `ReplaceRepeated` ao interning
      (`replace.cpp`: estado que intera para o ponteiro canônico de um estado
      committed é igual por construção — checks viram comparação de ponteiro;
      recusa de budget ou mismatch degrada para `structurally_equal`, nunca
      enfraquece o veredito. Regressão: RR-05)
- [ ] Ligar o tier estrutural do equality engine a `intern` (igualdade O(1))
- Testes: `tests/expression_expr_cons_tests.cpp` (seção CONS), RR-05 em
  `expression_rewrite_rules_tests.cpp`, e CX-12 em
  `expression_complex_tests.cpp` — desde os complexos (nível A, e54c001) a
  consistência hash↔`==` cobre `2 == 2+0i` interning junto (kind-agnostic
  estendido a ComplexValue)

## 2. DefSlot (`~!x`, curinga com default) — não implementado

Curinga com valor identidade para `+`(0), `*`(1), `^`(1):
`(~!x)*(~y)` casa com `a` sozinho com `x=1`. Desbloqueia regras
polinomiais elegantes. Requer extensão do `Pattern`/`match()`.

## 3. Combinadores de rewriter — não implementado

Rewriter como valor de primeira classe: `Chain`, `If`, `Prewalk`,
`Postwalk`, `Fixpoint`. API pequena sobre `apply_rules`/`replace_all`;
hoje existem só dois modos fixos (bottom-up e top-down único).

## 4. Segment / splice para aridade variável — não implementado

`Apply(name, args...)` é variável, mas padrões têm aridade fixa —
não há como casar `f(~x, ~rest)` com N argumentos. Requer decisão de
semântica de binding (lista vs. sequência).

## 5. Prioridade por profundidade de regra — não implementado

SymbolicUtils ordena por `rule_depth` (regra mais específica primeiro).
Aqui a ordem é manual na lista. Conveniência, não urgência.