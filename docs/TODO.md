# TODO universal do SymMath — fonte única

Política (registrada em docs/mission_rules.md): todo trabalho pendente é registrado AQUI.
Não criar novos marcadores `TODO(...)` inline no código — no máximo um ponteiro
`"ver docs/TODO.md T##"` onde o contexto local exigir. Itens concluídos são removidos
deste arquivo (o histórico vive no git log e nos relatórios de missão).

Status: `PENDENTE` = gap real não coberto; as entradas obsoletas já foram apagadas do código
(nota de triagem abaixo para consulta).

## Pendentes

| ID | Área | Item | Origem (arquivo) |
|----|------|------|------------------|
| T01 | algebra/structural | numerator/denominator exigem extração de fração de verdade (GAP formal registrado no relatório da missão de inter-módulos; part/length já são REAL) | src/algebra/structural.cpp |
| T02 | numeric × algebra | `evaluate_numeric` exige politicização numérica + avaliação com controle de precisão (hoje devolve a entrada honestamente; Approximation/n_value cobre o caminho numérico dedicado) | src/algebra/structural.cpp |
| T03 | algebra/trig | `power_expand(condicional)` deve exigir inferência `positive(x) && positive(y)` ou expoente inteiro antes de transformar potências (hoje devolve a entrada mesmo com allow_conditional) | src/algebra/trigonometric.cpp |
| T04 | core/head | cabeçalhos Symbolic devem emergir da RewriteTable (definições por símbolo), mantendo Structural e Symbolic distinguíveis no casamento de padrões | src/core/head.cpp |
| T05 | engine (API legada) | funções de topo que devolvem apenas Expression devem reportar NotSupported/ResourceLimit em vez de devolver silenciosamente a entrada (parcialmente atendido: resultados estruturados — IntegrationResult, RewriteOutcome, SolutionSet — já carregam FailureKind; falta a fronteira das APIs que retornam Expression puro) | src/core/failure.cpp |

## Triagem de marcadores antigos removidos (estavam implementados/superados)

- `composition.hpp`: map_terms (traversal REAL via rewrite_levels), fixed_point/nest_while
  (contrato de parada documentado no topo de composition.cpp com default_limits()),
  map_thread (all_lists/aligned_lengths tratam listas desiguais) — todos reais desde a Fase 2.
- `patterns.hpp`: replace_all tem traversal real por níveis (walk.cpp, Fase 2).
- `complexity.cpp`: best_candidate escolhe candidato por custo real em simplify.cpp (Fase 3).
- `engine/limits.cpp`: marcado no próprio código como "ATENDIDO na fase runtime".
- `index.cpp`: extração de partes REAL vive em algebra/structural.cpp (contrato em core/index.hpp).