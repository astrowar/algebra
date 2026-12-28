
# Matriz de suporte por algoritmo

> **GERADA** — não editar à mão. Gerada por `support_matrix_text()` em `tests/node_identity_intrafamiliar_test.cpp` a partir do harness de probes de T-05 (`support_probes()`, 27 famílias) e conferida por `tools/check_support_matrix.py` (ctest `support_matrix_generated`): regenera e faz diff contra este arquivo, falhando em drift. Regeneração offline: `python3 tools/check_support_matrix.py --exe <symmath_contract_core> --matrix docs/architecture/algorithm_support_matrix.md --record`.

Cada célula é um resultado MEDIDO sobre o representante da família: `PASS`/`FAIL` para construction (nó não-nulo), validation (`node_invariants_hold`), equality (reflexiva), clone_hash (cópia + `expression_hash`), printing (`format` não-vazio), serialization (round-trip `deserialize(serialize(.))`), substitution_identity (`substitute` por símbolo ausente é identidade), simplify/expand/evaluate (`simplify`/`expand`/`n_evaluate` devolvem nó não-nulo); `Implemented`/`Unsupported` para differentiate (nulo = ausência honesta, sem trap); e o status de `integrate` para integrate. `PASS` aqui significa apenas que o probe respondeu — a semântica (Preserved/Genérico/NotApplicable) da tabela manual anterior fica como resíduo não gerado (ver rodapé).

| Família | construction | validation | equality | clone_hash | printing | serialization | substitution_identity | simplify | expand | evaluate | differentiate | integrate |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| numeric.rational | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| atomic.symbol | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| atomic.constant | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| algebraic.add | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| algebraic.pow | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| functional.fn | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| structural.list | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| evaluation.hold | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| evaluation.inactive | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| functional.lambda | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| structural.piecewise | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| logic.conditional | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| numeric.extended | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| numeric.complex | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | unevaluated |
| calculus.limit | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| calculus.integral | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| calculus.sum | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| calculus.derivative | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| linear_algebra.matrix | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| numeric.approximate | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| algebraic.mul | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Implemented | closed |
| algebraic.rootof | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| functional.apply | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| calculus.product | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| calculus.series | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| logic.boolean | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |
| logic.relation | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | PASS | Unsupported | unevaluated |

## Residual (não gerado)

Identidades SEM representante em `support_probes()` — nenhuma célula acima as afirma (27 com representante + 6 residuais = 33 descritores): `numeric.special_function`, `linear_algebra.tensor`, `quantum.commutator`, `quantum.anticommutator`, `quantum.adjoint`, `quantum.tensor_product`. (a probe `logic.conditional` cobre apenas LogicalOp via `cond_and`; `numeric.special_function`, `linear_algebra.tensor` e `quantum.*` são reservados, não construtíveis). As alegações semânticas (Preserved/Genérico/NotApplicable) da tabela manual anterior para essas e para as 27 famílias continuam verificadas apenas pontualmente por `matriz_de_suporte_pontos_chave` e pelo restante desta suíte. Estender `support_probes()` com um representante novo regera a matriz inteira — é o caminho, não editar a tabela.
