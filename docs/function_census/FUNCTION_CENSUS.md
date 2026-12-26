# Censo de funcoes — SymMath

> Gerado automaticamente por `tools/function_census.py` (stdlib Python). **Nao editar a mao** — regenerar com:

```sh
python3 tools/function_census.py
```

## Escopo

- Raizes: `src, include` · arquivos: **255** · funcoes: **4608** (3309 definicoes, 1299 declaracoes sem corpo).
- Excluidos: `build*` (artefatos), `esp32/` (copia vendorizada da lib — duplicacao por copia, nao por logica), `ui/`, `tests/`, `tools/` (passar `--roots` para inclu-los).
- `public` = `include/symmath/**`; `internal` = `src/**`.

## Resumo

| Metrica | Valor |
|---|---:|
| Funcoes (declaracoes + definicoes) | 4608 |
| Definicoes | 3309 |
| Declaracoes sem corpo | 1299 |
| API publica (`SYMMATH_API`) | 1002 |
| Com doc `///`/`//!` ou `/** @details` | 3647 (79.1%) |
| So comentario `//` em prosa | 104 |
| Sem doc adjacente | 857 (18.6%) |
|  — das quais cobertas pela declaração em header | 535 |
|  — sem doc de fato (sem declaração documentada) | 322 |
| Linhas medianas de funcao | 5 |
| Maior funcao | 199 linhas |
| Lambdas (fora do censo de funcoes nomeadas) | 170 |

## Por modulo

| Modulo | Funcoes | Definicoes | `///` | Sem doc | Mediana | Max |
|---|---:|---:|---:|---:|---:|---:|
| `algebra` | 662 | 504 | 658 | 2 | 5 | 150 |
| `calculus` | 847 | 671 | 659 | 149 | 9 | 170 |
| `core` | 893 | 470 | 538 | 327 | 1 | 182 |
| `engine` | 292 | 191 | 189 | 94 | 3 | 127 |
| `inequalities` | 114 | 87 | 73 | 38 | 7 | 195 |
| `internal` | 525 | 339 | 514 | 9 | 3 | 105 |
| `linalg` | 300 | 248 | 240 | 60 | 8 | 109 |
| `numeric` | 383 | 324 | 289 | 86 | 8 | 106 |
| `solver` | 592 | 475 | 487 | 92 | 9 | 199 |

Documentacao automatica por modulo: [`algebra`](modules/algebra.md), [`calculus`](modules/calculus.md), [`core`](modules/core.md), [`engine`](modules/engine.md), [`inequalities`](modules/inequalities.md), [`internal`](modules/internal.md), [`linalg`](modules/linalg.md), [`numeric`](modules/numeric.md), [`solver`](modules/solver.md)

## Maiores funcoes

| Funcao | Local | Linhas | Ciclomatico aprox. |
|---|---|---:|---:|
| `symmath::decide_ode_class` | `src/solver/ode_classify.cpp:934` | 199 | 50 |
| `symmath::collect_critical_boundaries` | `src/inequalities/inequality_solve.cpp:204` | 195 | 57 |
| `symmath::inequality_solve_impl` | `src/inequalities/inequality_solve.cpp:613` | 192 | 52 |
| `symmath::solve_linear_recurrence` | `src/solver/recurrence.cpp:136` | 188 | 43 |
| `symmath::dump_complex_node` | `src/core/format.cpp:100` | 182 | 56 |
| `PoleWalkBudget::integrate_definite` | `src/calculus/integrate.cpp:4308` | 170 | 25 |
| `symmath::rational_reduce_impl` | `src/algebra/rational_reduce.cpp:115` | 150 | 32 |
| `symmath::limit_detail::infinite_limit` | `src/calculus/limit_detail.cpp:2404` | 150 | 30 |
| `symmath::analyze_rational` | `src/calculus/rational_shape.cpp:160` | 145 | 35 |
| `symmath::solve_power_series` | `src/solver/ode_families.cpp:557` | 136 | 27 |
| `symmath::piecewise_expand_node` | `src/algebra/expand.cpp:564` | 130 | 48 |
| `symmath::compute_basis` | `src/algebra/groebner.cpp:765` | 130 | 35 |
| `symmath::operation_is_stub` | `src/engine/status.cpp:167` | 127 | 96 |
| `symmath::collect_ode_terms` | `src/solver/ode_classify.cpp:675` | 124 | 27 |
| `symmath::groebner_verify` | `src/algebra/groebner.cpp:1480` | 120 | 29 |
| `symmath::normalize_linear` | `src/inequalities/transformations.cpp:256` | 118 | 37 |
| `symmath::special::airy_residual_proven` | `src/solver/ode_special.cpp:1248` | 114 | 36 |
| `symmath::classify_critical_point_impl` | `src/calculus/vector_ops.cpp:409` | 110 | 23 |
| `symmath::rational_tree_value` | `src/linalg/vector_geometry.cpp:23` | 109 | 46 |
| `convergence_analysis` | `src/calculus/sum_product.cpp:1636` | 106 | 53 |
| `symmath::numv_combine` | `src/numeric/transcendent.cpp:536` | 106 | 25 |
| `symmath::complex_candidate` | `src/internal/complex_rules.cpp:32` | 105 | 38 |
| `symmath::operation_name` | `src/engine/status.cpp:63` | 104 | 1 |
| `symmath::conditional_rule` | `src/internal/conditional_rules.cpp:148` | 104 | 56 |
| `symmath::candidate_impl` | `src/internal/simplify_candidate.cpp:30` | 101 | 43 |

## Candidatos a duplicacao

- Corpo identico normalizado: **0** grupos → [`duplicates.md`](duplicates.md) §1
- Mesmo esqueleto estrutural: **14** grupos → [`duplicates.md`](duplicates.md) §2
- Mesma assinatura em arquivos diferentes: **17** grupos → [`duplicates.md`](duplicates.md) §3

## Arquivos gerados

- `modules/<modulo>.md` — assinatura, local, tamanho e doc de cada funcao.
- `undocumented.md` — funcoes sem `///` (lista de trabalho de documentacao).
- `duplicates.md` — candidatos a duplicacao, por confianca.
- `functions.json` / `functions.csv` — censo machine-readable (inclui `body_hash` e `structural_hash`).

## Metodologia e limitacoes

- Parser linha/token heuristico (sem clang AST): cobre funcoes livres, metodos, templates, operadores, construtores/destrutores e declaracoes `;`/`= default`/`= delete`/`= 0`. Lambdas sao contados, nao censados.
- Doc = comentario contiguo (ou com 1 linha em branco) imediatamente acima da assinatura; `///`/`//!` contam como documentacao formal, `//` como prosa.
- `cyclomatic_approx` = 1 + ocorrencias de `if/for/while/case/catch` e `&&`/`||` no corpo. Tipos de parametro sao heuristicos.
- `body_hash` ignora comentarios/espacos; `structural_hash` alem disso ignora nomes de identificadores e valores de literais. Igualdade de hash e indicio, nao prova de duplicacao.
