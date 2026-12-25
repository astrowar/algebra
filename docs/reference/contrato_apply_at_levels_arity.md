> **Status (revisão 2026-12-25, HEAD `32b52bad`):** contrato vigente; `apply_at_levels` segue em `src/engine/patterns.cpp:618` sem conferência de aridade (decisão A mantida).

# Contrato — aridade de lambda em `apply_at_levels` (ROAD-003, docs-first)

> Slice docs-first recomendado pela triagem do roadmap v0.4 (§2.3) e pela fila ROAD-003 de
> docs/TODO.md. **Zero mudança de código/superfície**: este documento fixa o comportamento REAL
> do motor como contrato, para que nenhuma frente futura redescubra o wart ou "corrija" por
> cosmética. Enforcement de aridade permanece DECISÃO humana pendente.

## Comportamento medido (contrato vigente)

`apply_at_levels(termo, expr, LevelSpec)` troca o CABEÇALHO dos nós qualifying preservando os
operandos do nó original (`head_swap`, src/engine/patterns.cpp): quando o termo carrega
identidade (`custom_function`), o resultado é `custom_function(head, node.args())`; quando não
carrega (lambda, composição), o resultado é `apply_function(termo, node.args())` — os operands
viram args de Apply SEM conferência de aridade contra os parâmetros do termo.

Consequência declarada (o "wart de superfície" do tour): aplicar um lambda/termo de 1 parâmetro
a um nó com N operands produz um Apply超arity — ex. reproduzido pelo probe 4 da missão do
roadmap: `apply(lambda(q,q²), 2, x)` deixa os operands como args de um Apply de um só
parâmetro. **O chamador garante a aridade**; o motor não valida nem rejeita.

## Pins que fixam o contrato (não afrouxar sem decisão)

- tests/engine_rewriting_test.cpp `test_niveis_dourados` — "troca o cabeçalho dos nós
  qualifying preservando operandos"; lambda sem identidade cai em `apply_function` (não força
  nome inventado).
- tests/engine_rewriting_test.cpp `test_ancestral_block_contrato` (lote df6ae23) — em cadeias,
  o primeiro nó qualifying trocado ENCERRA a ramificação (early-return pós-substituição em
  src/internal/walk.cpp `rebuild_levels`); contraste com Wolfram `Apply[f, sin(cos(x)), {2}]`
  documentado NO comentário do teste, não é esperado deste produto.
- Cabeçalho público include/symmath/engine/patterns.hpp já declara o early-return/colapso
  first-hit honestamente no comentário de `apply_at_levels`.

## Opções futuras (decisão pendente — NÃO tomada por implementador)

- **(A) Manter** o comportamento atual com este doc como referência (custo 0 B). Recomendação
  registrada na missão exec3 rodada 3: opção A fechada por este arquivo; reabrir só com card.
- **(B) Enforcement de aridade** (reject/Apply-truncado): est. +100–200 B (roadmap §2.3) e
  REPIN dos dois pins acima (eles fixam o fluxo atual) ⇒ exige decisão de design registrada
  antes, nunca aditiva-silenciosa.

## Procedência

Fatos medidos/triados pela missão `plano-tour-v0.4` (docs/roadmap_v0.4.txt §2.3, linha
"apply_at_levels produz argumentos extras"); âncoras file:line reveridas na HEAD da missão
exec3 rodada 3 (docs de referência nunca são期望 sem verificação na árvore).