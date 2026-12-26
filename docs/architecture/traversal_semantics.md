# Traversal — possuir, inspecionar e transformar filhos

Três perguntas distintas (Fase 7):

- **Possuir filhos** — `HasChildren` (NodeProperties) / `args()` não vazio.
- **Inspecionar filhos** — leitura recursiva para análise (ex.: free
  symbols, hash, igualdade). Deve respeitar ligantes: `Sum/Product`,
  `Integral`, `Series`, `Lambda`.
- **Transformar filhos** — reescrever descendentes. `Hold` preserva
  argumentos (substituição não desce na forma segura); `Inactive` nunca é
  ativado implicitamente; binders filtram substituições da origem ligada
  e aplicam todas às partes livres (limites, ponto de expansão).

Infraestrutura compartilhada onde a semântica coincide:
`internal/ast_args` (leitura), `internal/walk` (rewrite por níveis),
`internal/free_symbols` (ligantes). Algoritmos com política própria
(simplify/expand/differentiate) mantêm despacho próprio — não há
"traversal universal" que ignore Hold/Inactive/Lambda.

## Variáveis ligadas

Ver `bound_variables.md`. `substitute` é capture-avoiding (renomeação alfa
quando um `to` contém livremente um parâmetro ligado).
