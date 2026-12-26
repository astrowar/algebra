# Matriz de suporte por algoritmo

Estados: **Implemented** (regra própria), **Preserved** (retorna/recorre sem
alterar a semântica do nó), **NotApplicable**, **Unsupported** (sem regra
nesta entrega — comportamento explícito, não presumido).

Medida na auditoria `docs/nodes_passo2.md` (Fases 6/9) e corrigida pela
Auditoria Intrafamiliar (`docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md`):
`HoldAll`/`Inactive` são `Preserved` (não desce) em `simplify`/`transform`/
`substitute`/`piecewise_expand`/trig; `HoldFirst`/`HoldRest` descem só nas
posições avaliadas em `simplify`/`transform` (`walk`/`candidate_impl`); `Apply`/`Piecewise`/`RootOf` são
recusados nomeadamente fora das faces que os tratam. "Genérico" = o
algoritmo percorre filhos sem regra específica para o nó.

| Nó | Simplify | Expand | Differentiate | Integrate | Substitute | Evaluate | Serialize |
|---|---|---|---|---|---|---|---|
| numeric.rational / symbol / constant | Implemented | Preserved | Implemented | Implemented | Implemented | Implemented | Implemented |
| numeric.complex / approximate / extended | Implemented | Preserved | Implemented | Implemented | Implemented | Implemented | Implemented |
| algebraic.add / mul / pow | Implemented | Implemented | Implemented | Implemented | Implemented | Implemented | Implemented |
| algebraic.rootof | Genérico (átomo opaco) | Preserved | NotApplicable (valor, sem derivada própria) | NotApplicable | Preserved (opaco) | Genérico | Implemented |
| functional.fn | Implemented | Genérico | Implemented | Implemented | Implemented | Implemented | Implemented |
| functional.apply | Genérico | Preserved | NotApplicable (só beta via `term_apply`) | NotApplicable | Implemented | Genérico | Implemented |
| functional.lambda | Genérico (corpo) | Preserved | Preserved | Preserved | Implemented (capture-avoiding) | NotApplicable (definição) | Implemented |
| evaluation.hold | Preserved (All) / desce posições avaliadas (First/Rest) | Preserved | Preserved | Preserved | Preserved (não desce) | Preserved | Implemented |
| evaluation.inactive | Preserved | Preserved | Preserved | Preserved | Preserved | NotApplicable (inerte) | Implemented |
| structural.list | Genérico | Genérico | Genérico | Genérico | Implemented | Genérico | Implemented |
| structural.piecewise | Genérico | `piecewise_expand` (ramos) | NotApplicable (sem derivada por ramos ainda) | NotApplicable (sem divisão de intervalo ainda) | Implemented | Genérico | Implemented |
| calculus.derivative | Genérico | Preserved | Implemented | Preserved | Implemented | Genérico | Implemented |
| calculus.integral | Genérico | Preserved | Implemented (FTC arity 2; Leibniz arity 4) | Preserved (é o nó) | Implemented (binder) | Genérico | Implemented |
| calculus.limit | Genérico | Preserved | Preserved | Preserved | Implemented (binder) | Genérico | Implemented |
| calculus.sum / product | Genérico | Preserved | Preserved | Preserved | Implemented (binder) | `evaluate_sum`/`evaluate_product` | Implemented |
| calculus.series | Genérico | Preserved | Preserved | Preserved | Implemented (binder) | Genérico | Implemented |
| linear_algebra.matrix | Genérico | Genérico | Genérico | NotApplicable | Implemented | Genérico | Implemented |
| logic.boolean / relation / logical_op | Genérico | NotApplicable | NotApplicable | NotApplicable | Implemented | Genérico | Implemented |
| numeric.special_function / linear_algebra.tensor / quantum.* | — reservados: não construtíveis | | | | | | — |

## Proteções automatizadas

- `describe()` + `all_node_descriptors()`: nenhuma identidade válida sem
  descritor/nome/propriedades válidas (teste `core_node_descriptor`).
- `new_node()`: identidade inválida/reservada recusada.
- `node_invariants_hold`: aridade/forma por identidade.
- `expression_hash` consistente com `expr_equal` (teste `core_node_audit`).
- Compilação com `-Wall -Wextra -Wpedantic -Wswitch-enum` (CMake global).
  `-Werror=switch` **não** foi habilitado globalmente nesta entrega: há
  switches legítimos com `default` em código pré-existente; habilitar
  seria uma migração separada, não uma auditoria de nós.

## CI

Gate: build limpa `host-dev` + `ctest -j10` (45 alvos). Sanitizers:
configuração `asan` (ver `docs/nodes_passo2.md` §6.4) executada na
entrega 4 como verificação pontual.
