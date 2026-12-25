# Auditoria de estrutura do código-fonte — funções grandes (≥25 linhas)

> **Censo de 2026-12-23 (snapshot):** a fila derivada (R1–R9) está em
> `docs/refactor_large_functions_status.md` — R1–R4, R6, R7 feitos;
> R5, R8, R9 pendentes em HEAD `32b52bad`.

Medido por extrator heurístico (contagem de chaves, strings/comentários
neutralizados) sobre `src/`, `include/`, `ui/src/`, `ui/adapter/` e
`ui/include/` — 80.643 linhas. Excluídos: builds, `tests/`, e o snapshot
vendorizado congelado de `esp32/src/lib/` (decisão D registrada em
`docs/gaps.md`). Limitações do método: assinaturas multi-linha e macros
podem gerar falsos positivos (ex.: `src/core/integer.cpp:124` aparece como
função `if` de 441 linhas — na verdade é o interior dos operadores de
atribuição de `Limbs`); nomes de função repetidos em cabeçalho+implementação
são o mesmo símbolo. Tamanho é **sinal de triagem, não veredicto**: toda
função citada abaixo foi inspecionada manualmente.

## Números

| Métrica | Valor |
|---|---|
| Funções detectadas | 3.398 |
| Mediana / p90 de linhas | 11 / 34 |
| ≥ 25 linhas | 592 (17%) |
| ≥ 50 linhas | 163 |
| ≥ 100 linhas | 51 |
| ≥ 200 linhas | 10 (1 com artefato de extrator) |

## Top 40

| Linhas | Local | Função |
|---|---|---|
| 1144 | `ui/adapter/adapter_expr_ops.cpp:282` | `eval_expression_op` |
| 441 | `src/core/integer.cpp:124` | `if` |
| 427 | `src/solver/ode_classify.cpp:351` | `classify_ode_equation` |
| 388 | `src/calculus/integrate.cpp:3427` | `integrate_definite` |
| 320 | `src/inequalities/inequality_solve.cpp:366` | `inequality_solve_impl` |
| 317 | `ui/adapter/adapter_main.c:185` | `main` |
| 311 | `ui/src/session_cmds.c:470` | `run_session_cmd` |
| 290 | `ui/src/session_expand.c:229` | `expand_walk` |
| 273 | `ui/adapter/adapter_ops.cpp:1677` | `op_solve` |
| 219 | `ui/src/session.c:860` | `try_assign` |
| 190 | `src/solver/recurrence.cpp:119` | `solve_linear_recurrence` |
| 184 | `ui/src/plot.c:208` | `sm_plot_render` |
| 183 | `src/core/format.cpp:102` | `dump_complex_node` |
| 182 | `ui/adapter/adapter_dsolve.cpp:553` | `deq_equation_route` |
| 178 | `ui/adapter/adapter_convert.cpp:585` | `convert` |
| 176 | `src/calculus/sum_product.cpp:1167` | `evaluate_product` |
| 176 | `src/inequalities/inequality_solve.cpp:148` | `collect_critical_boundaries` |
| 171 | `ui/tools/corpus_runner.c:159` | `main` |
| 169 | `ui/adapter/adapter_ops.cpp:900` | `op_numeric` |
| 169 | `ui/adapter/adapter_ops.cpp:2266` | `dispatch` |
| 163 | `ui/src/session_cmds.c:134` | `run_assume` |
| 161 | `ui/adapter/adapter_convert.cpp:423` | `convert_fn` |
| 158 | `ui/adapter/adapter_ops.cpp:238` | `op_diff` |
| 150 | `src/algebra/rational_reduce.cpp:93` | `rational_reduce_impl` |
| 150 | `src/calculus/limit_detail.cpp:1856` | `infinite_limit` |
| 148 | `ui/src/render_pretty.c:821` | `emit_node` |
| 148 | `ui/src/render_pretty.c:1127` | `sm_render_pretty` |
| 147 | `src/calculus/rational_shape.cpp:143` | `analyze_rational` |
| 141 | `ui/adapter/adapter_dsolve.cpp:736` | `op_deq` |
| 136 | `src/solver/ode_families.cpp:490` | `solve_power_series` |
| 134 | `ui/src/render_pretty.c:336` | `parse_term_raw` |
| 131 | `src/algebra/expand.cpp:133` | `combine_powers` |
| 131 | `src/algebra/groebner.cpp:518` | `compute_basis` |
| 130 | `ui/adapter/adapter_ops.cpp:1546` | `op_reduce` |
| 129 | `ui/src/session.c:1410` | `run_core_span` |
| 123 | `ui/adapter/adapter_expr_ops.cpp:54` | `fold_numeric_subtrees` |
| 122 | `ui/adapter/adapter_ops.cpp:115` | `op_eval` |
| 121 | `ui/src/parser.c:501` | `parse_primary` |
| 120 | `src/algebra/groebner.cpp:1074` | `groebner_verify` |
| 116 | `src/inequalities/transformations.cpp:204` | `normalize_linear` |

## Arquivos com mais funções ≥25 linhas

| Funções ≥25 | Arquivo |
|---|---|
| 57 | `src/calculus/integrate.cpp` |
| 34 | `src/solver/solve.cpp` |
| 27 | `src/solver/ode_exact.cpp` |
| 23 | `ui/adapter/adapter_ops.cpp` |
| 22 | `src/calculus/integ_detail.cpp` |
| 20 | `src/calculus/limit_detail.cpp` |
| 18 | `ui/src/session.c` |
| 16 | `src/calculus/sum_product.cpp` |
| 14 | `src/solver/ode_special.cpp` |
| 14 | `src/calculus/series.cpp` |
| 12 | `ui/src/render_pretty.c` |
| 12 | `src/algebra/groebner.cpp` |
| 10 | `ui/src/parser.c` |
| 10 | `src/numeric/ode.cpp` |
| 9 | `src/numeric/integrate.cpp` |
| 8 | `ui/adapter/adapter_dsolve.cpp` |
| 8 | `src/solver/ode_families.cpp` |
| 8 | `src/numeric/transcendent.cpp` |
| 8 | `src/solver/trig_solve.cpp` |
| 8 | `src/algebra/arith_fold.cpp` |
| 8 | `src/solver/solve_detail.cpp` |
| 7 | `ui/adapter/adapter_convert.cpp` |
| 7 | `src/calculus/vector_ops.cpp` |
| 7 | `src/internal/poly_canon.cpp` |
| 6 | `src/solver/ode_classify.cpp` |
| 6 | `src/algebra/expand.cpp` |
| 6 | `src/numeric/num_detail.cpp` |
| 6 | `src/calculus/diff_detail.cpp` |
| 6 | `src/solver/cardano_detail.cpp` |
| 6 | `src/linalg/solve.cpp` |
| 5 | `ui/adapter/adapter_expr_ops.cpp` |
| 5 | `src/inequalities/inequality_solve.cpp` |
| 5 | `ui/src/session_cmds.c` |
| 5 | `src/inequalities/transformations.cpp` |
| 5 | `src/engine/composition.cpp` |
| 5 | `src/numeric/roots.cpp` |
| 5 | `src/engine/patterns.cpp` |
| 5 | `src/linalg/eigen.cpp` |
| 5 | `src/calculus/integ_radical.cpp` |
| 5 | `src/algebra/polynomial.cpp` |
| 4 | `ui/src/session_expand.c` |
| 4 | `src/core/format.cpp` |
| 4 | `ui/src/render_2d.c` |
| 4 | `src/inequalities/analysis.cpp` |
| 4 | `src/calculus/calc_detail.cpp` |
| 4 | `ui/adapter/adapter_patterns.cpp` |
| 4 | `src/algebra/expand_factor_detail.cpp` |
| 4 | `src/algebra/simplify.cpp` |
| 3 | `ui/src/plot.c` |
| 3 | `ui/tools/corpus_runner.c` |
| 3 | `src/algebra/rational_reduce.cpp` |
| 3 | `src/engine/status.cpp` |
| 3 | `src/solver/root_isolation.cpp` |
| 3 | `src/linalg/vector_geometry.cpp` |
| 3 | `src/calculus/series_extensions.cpp` |
| 3 | `src/calculus/differentiate.cpp` |
| 3 | `src/solver/algebraic.cpp` |
| 3 | `src/linalg/matrix.cpp` |
| 3 | `src/linalg/linear_programming.cpp` |
| 3 | `src/algebra/trigonometric.cpp` |
| 2 | `src/solver/recurrence.cpp` |
| 2 | `ui/src/render_result.c` |
| 2 | `src/internal/dense_rat_poly.cpp` |
| 2 | `src/internal/linear_form.cpp` |
| 2 | `src/calculus/limit.cpp` |
| 2 | `src/engine/rules.cpp` |
| 2 | `src/internal/text.cpp` |
| 2 | `src/algebra/parity.cpp` |
| 2 | `src/core/expression.cpp` |
| 2 | `src/numeric/ode_advanced.cpp` |
| 2 | `src/internal/special_values.cpp` |
| 2 | `src/solver/numeric.cpp` |
| 2 | `src/algebra/rational.cpp` |
| 2 | `src/algebra/simplify_detail.cpp` |
| 2 | `src/core/equivalence.cpp` |
| 2 | `src/internal/rat_detail.cpp` |
| 2 | `src/numeric/sum.cpp` |
| 2 | `src/algebra/structural.cpp` |
| 2 | `src/calculus/integ_trigpow.cpp` |
| 2 | `src/engine/term_apply.cpp` |
| 1 | `src/core/integer.cpp` |
| 1 | `ui/adapter/adapter_main.c` |
| 1 | `src/calculus/rational_shape.cpp` |
| 1 | `src/internal/complex_rules.cpp` |
| 1 | `src/internal/simplify_candidate.cpp` |
| 1 | `ui/src/util.c` |
| 1 | `ui/src/render_linear.c` |
| 1 | `ui/src/lineedit.c` |
| 1 | `src/internal/power_rules.cpp` |
| 1 | `src/internal/trace.cpp` |
| 1 | `src/internal/trace.hpp` |
| 1 | `src/internal/poly_divrem.hpp` |
| 1 | `src/calculus/continuity.cpp` |
| 1 | `src/internal/square_collapse.cpp` |
| 1 | `src/core/assumptions.cpp` |
| 1 | `src/core/numeric_core.cpp` |
| 1 | `src/engine/definitions.cpp` |
| 1 | `src/internal/ast_args.cpp` |
| 1 | `src/numeric/optimize.cpp` |
| 1 | `src/internal/conditional_rules.cpp` |
| 1 | `src/core/node_invariants.cpp` |
| 1 | `src/core/complexity.cpp` |
| 1 | `src/internal/exp_rules.cpp` |
| 1 | `src/internal/node_build.cpp` |
| 1 | `src/linalg/lp_detail.cpp` |
| 1 | `src/inequalities/inequality.cpp` |
| 1 | `src/internal/rat_z.cpp` |
| 1 | `src/internal/trig_identities.cpp` |
| 1 | `ui/adapter/adapter_ineq.cpp` |
| 1 | `src/internal/stack_budget.cpp` |
| 1 | `ui/adapter/adapter_groebner.cpp` |

## Achados

### P1 — Despachos por cadeia `if (name == …)` (maior risco de entendimento)

1. **`eval_expression_op` — `ui/adapter/adapter_expr_ops.cpp:282`, 1144 linhas,
   265 `if`s, 245 retornos, só 2 comentários.** É uma cadeia de ~40 blocos
   `if (name == "diff")`, `if (name == "intg")`, … cada um com conversão de
   argumentos, recusas nomeadas e chamada à lib. Não é um algoritmo difícil:
   é uma **tabela de operações disfarçada de função**. Refatoração natural:
   um handler por operação (`op_diff_expr`, `op_intg_expr`, …) registrado
   numa tabela nome→handler, mantendo a ordem e as recusas byte-a-byte.
   Benefício: adicionar/alterar uma operação deixa de tocar 1100 linhas.
2. **`run_session_cmd` — `ui/src/session_cmds.c:470`, 311 linhas** e
   **`op_solve` — `ui/adapter/adapter_ops.cpp:1677`, 273 linhas** seguem o
   mesmo padrão (cadeia de comandos / de famílias de solve). Mesmo remédio,
   menor escala.
3. **`main` — `ui/adapter/adapter_main.c:185`, 317 linhas** mistura parsing
   de argumentos, seleção de modo e loop de sessão. Extrair `run_cli_mode`
   e `run_repl_mode` antes de qualquer outro trabalho na UI.

### P1 — Algoritmo inteiro dentro de uma função

4. **`classify_ode_equation` — `src/solver/ode_classify.cpp:351`, 427 linhas,
   profundidade 7.** Faz três trabalhos distintos: (a) achatar a árvore em
   termos, (b) classificar cada termo (derivada/monomial/coeficiente),
   (c) decidir a classe final com cascata de casos. Os helpers de (b) já
   existem; falta extrair o passo (c) como tabela de decisão sobre os
   `OdeClassifyTerm` coletados. Hoje, entender a classificação exige ler
   427 linhas de laço + decisão entrelaçados.
5. **`integrate_definite` — `src/calculus/integrate.cpp:3427`, 388 linhas.**
   Cascata ordenada de gates (quartic, Beta, γ, simetria, semi-retas,
   polos, primitiva) — a ORDEM é o contrato (documentada nos comentários,
   que aqui são bons). Os dois ramos de semi-reta (+∞/−∞) duplicam ~30
   linhas cada (primitiva → `improper_*_limit` → recusa). Extrair
   `half_line_via_primitive(upper|lower)` preservando a ordem dos gates.
   Não mexer na ordem sem re-medir os pins de `DEC-FUT-01`.
6. **`inequality_solve_impl` — `src/inequalities/inequality_solve.cpp:366`,
   320 linhas** e **`collect_critical_boundaries` (mesmo arquivo, 176
   linhas)** — pipeline em estágios (constantes → fronteiras → sinais →
   peças) numa função. Estágios já têm nomes nos comentários; virar
   funções com tipos de retorno explícitos.
7. **`expand_walk` — `ui/src/session_expand.c:229`, 290 linhas,
   profundidade 11.** Parser/scanner recursivo de bindings; o nível de
   aninhamento (11) é o pior da base. Extrair o scanner de token e o
   expansor de chamada; a recursão em si é necessária (bindings aninhados),
   mas não precisa conviver com a varredura caractere-a-caractere.

### P2 — Tabelas longas que deveriam ser dados

8. **`operation_name` — `src/engine/status.cpp:63`, 100 linhas**: `switch`
   de 95 casos devolvendo strings — tabela pura. Converter para array
   indexado pelo enum (com verificação de tamanho em tempo de compilação).
   Zero lógica, zero risco.
9. **`fn_double` — `src/numeric/num_detail.cpp:6`, 110 linhas**: `switch`
   sobre `FnKind` + série de Taylor de `Si` embutida. Extrair `si_taylor`
   e, se o catálogo crescer, mapear `FnKind → função double` numa tabela.
10. **`dispatch` — `ui/adapter/adapter_ops.cpp:2266`, 169 linhas, 45
    `case`s**: é um dispatcher legítimo; o custo é manter a lista em
    sincronia com os `op_*`. Aceitável como está, desde que novos ops
    entrem só pela tabela — vale documentar, não refatorar de imediato.

### P2 — Duplicação verificada (mesma matemática, dois donos)

| Duplicado | Sítios | Observação |
|---|---|---|
| `rational_square_root` | `src/calculus/integrate.cpp:589` (busca binária `exact_isqrt` própria) vs `src/solver/ode_special.cpp:161` (delega a `detail::exact_sqrt`) | Contratos divergem no zero. Unificar no dono único `detail::exact_sqrt` (precedente já adotado em `ode_special`). |
| `cauchy_bound` | `src/numeric/roots.cpp:166` (mapa esparso) vs `src/solver/root_isolation.cpp:177` (denso) | Mesmo teorema `1 + max\|a_i/a_n\|`; o histórico de bug do `rat_abs` (SHC-239) só está comentado num deles. Unificar o cálculo sobre um iterador de coeficientes. |
| Leitor de produto com ∞ | `src/inequalities/inequality_solve.cpp:308` vs `src/calculus/limit_detail.cpp:1358` | Bloco idêntico de ~15 linhas (`canon_flatten` + detecção de `PosInfinity`). |
| Coleta/ordenação de chaves de monômio | `src/algebra/polynomial.cpp:77`, `src/algebra/rational.cpp:67`, `src/algebra/simplify_detail.cpp:124` | Mesma sequência coleta→`small_sort`. |
| Flip de sinal de inversas trigonométricas | `src/internal/special_values.cpp:102` vs `src/algebra/arith_fold.cpp:217` | A tabela já é dona única (`notable_angles`); o flip de ramo foi duplicado no consumidor. |
| Coeficiente racional de termo `Mul` | `src/linalg/eigen.cpp:432` vs `src/solver/cardano_detail.cpp:66` | Bloco idêntico de flatten + acumulação de coeficiente. |
| `poly_value` (Horner) | `src/numeric/roots.cpp:197` vs `src/solver/solve_detail.cpp:792` (este delega a `densepoly::horner`) | Migrar o primeiro para o dono. |

Blocos de 8 linhas repetidos em arquivos diferentes: 34 ocorrências no
total; as acima são as com semântica compartilhada. Demais repetições
são boilerplate local (guardas de `is_null`, coleta de fatores) — não
vale abstrair sem um terceiro sítio.

### O que NÃO é problema (não refatorar)

- **`exact_sqrt` em `src/solver/solve_detail.cpp:889`** é forwarding de
  uma linha para `detail::exact_sqrt` — dono único preservado de
  propósito. Idem `exact_power` (wrapper de `arith_fold` sobre
  `num_detail`).
- **`src/calculus/integrate.cpp`** tem 57 funções ≥25 linhas porque a
  arquitetura é de linhas `row_*` (uma por família, confirmadas pelo
  oráculo). O risco aí não é tamanho de função, e sim a ORDEM de
  despacho em `integrate_node` — tocar isso exige a bateria de
  `integration_campaign`, não limpeza cosmética.
- **`groebner.cpp` (`compute_basis`, `groebner_verify`) e os operadores
  de `Limbs` em `integer.cpp`**: núcleo algorítmico / dispatch por regime
  de representação (inline vs heap). Longos, mas coesos; dividir só por
  estágio do algoritmo (ex.: seleção de pivô vs redução), nunca por
  contagem de linhas.
- **Helpers `fold_pow` locais** em `complex.cpp`/`structural.cpp`: têm
  assinaturas e regras diferentes dos de `arith_fold` — unificar seria
  fundir semânticas distintas.

### Lacuna transversal: comentários

Os arquivos C++ da lib comentam decisões (gates, precedentes, medição)
de forma exemplar. Os arquivos C da UI (`session_cmds.c`,
`render_pretty.c`, `session.c`, `plot.c`) têm funções de 100–300 linhas
com **zero comentários** no corpo. Se o entendimento do algoritmo é o
objetivo, a UI é onde o custo de leitura é maior por linha — um passe de
documentação de estágios (sem mudar código) rende mais que extrair
funções nessas, exceto `expand_walk`.

## Fila de refatoração (sem mudança de comportamento)

Ordem por risco/retorno; cada item com testes de caracterização verdes
antes e depois (`ctest` da raiz + `ui/build-adapter`), um item por commit:

| # | Ação | Risco | Ganho |
|---|---|---|---|
| R1 | `operation_name` → tabela indexada | Nenhum (puro lookup) | −100 linhas de switch |
| R2 | Unificar `rational_square_root` e `poly_value` no dono único | Baixo | Elimina divergência de contrato no zero |
| R3 | Extrair `si_taylor` de `fn_double` | Baixo | |
| R4 | Extrair `half_line_via_primitive` em `integrate_definite` (duplicação ±∞) | Médio — ordem de gates é contrato | −60 linhas duplicadas |
| R5 | Tabela de handlers para `eval_expression_op` | Médio — 40 blocos | Maior ganho de legibilidade da base |
| R6 | Extrair decisão de classe de `classify_ode_equation` | Médio | |
| R7 | Unificar `cauchy_bound` e leitor de ∞ | Baixo–médio | |
| R8 | Documentar estágios das funções grandes da UI C (sem tocar lógica) | Nenhum | |
| R9 | `expand_walk`: separar scanner de token de expansor | Médio | Profundidade 11 → ≤5 |

Relacionamento com a fila de bugs (`docs/gaps.md`): A2 deve ser feito
antes de R5/R6 só se tocar `simplify`/`equivalent` (não toca o adapter);
A3 depende da ordem de despacho de `integrate_node` (ver acima) e deve
vir depois de R4, para não empilhar duas mudanças de ordem no mesmo
arquivo. A4/A5 não dependem desta fila.
