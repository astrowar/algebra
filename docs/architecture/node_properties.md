# NodeProperties — semântica e fronteiras

Flags intrínsecas e estáveis por identidade (`core/node/node_properties.{hpp,cpp}`),
chaveadas por `NodeIdentity`. Políticas de traversal/avaliação de cada
algoritmo **não** vivem aqui.

| Flag | Significado | Fronteira |
|---|---|---|
| `Commutative` | Ordem dos filhos não muda o valor | Só `algebraic.add`. `Mul` depende dos operandos (operadores não comutativos): ausência de flag, nunca presunção. |
| `Associative` | Reagrupamento preserva o valor | `Add`, `Mul` |
| `HasChildren` | Payload estrutural com filhos | Todas exceto folhas escalares (Rational, Approximate, Extended, Symbol, Constant, Boolean). `Complex` tem filhos. |
| `HasBoundVars` | Variável ligada no nó | `Lambda`, `Integral`, `Limit`, `Sum`, `Product`, `Series`, `RootOf` (dummy do polinômio; não `Derivative`: ordens são lista). |
| `HoldsArguments` | Semântica de preservação (Hold) | Só `Evaluation::Hold` |
| `Numeric` | Valor numérico | `Rational`, `Complex`, `Approximate` (não `Extended`) |
| `Evaluatable` | Passada de avaliação pode inspecionar o nó | Todas exceto `Lambda` (definição), `Hold` (segura argumentos), `Inactive` (inerte) e reservados |

`is_valid_properties(id, props)` verifica apenas invariantes **universais**
(numeric/holds/bound/children/comutatividade/associatividade/Evaluatable);
propriedades contextuais não são codificadas como exigência. Reservados e
inválidos exigem `None`. Suíte: `tests/core_node_descriptor_test.cpp`.
