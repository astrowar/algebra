# Censo de funcoes — SymMath

> Gerado automaticamente por `tools/function_census.py` (stdlib Python). **Nao editar a mao** — regenerar com:

```sh
python3 tools/function_census.py
```

## Escopo

- Raizes: `src, include` · arquivos: **254** · funcoes: **4547** (3257 definicoes, 1290 declaracoes sem corpo).
- Excluidos: `build*` (artefatos), `esp32/` (copia vendorizada da lib — duplicacao por copia, nao por logica), `ui/`, `tests/`, `tools/` (passar `--roots` para inclu-los).
- `public` = `include/symmath/**`; `internal` = `src/**`.

## Resumo

| Metrica | Valor |
|---|---:|
| Funcoes (declaracoes + definicoes) | 4547 |
| Definicoes | 3257 |
| Declaracoes sem corpo | 1290 |
| API publica (`SYMMATH_API`) | 998 |
| Com doc `///`/`//!` ou `/** @details` | 3617 (79.5%) |
| So comentario `//` em prosa | 98 |
| Sem doc adjacente | 832 (18.3%) |
|  — das quais cobertas pela declaração em header | 529 |
|  — sem doc de fato (sem declaração documentada) | 303 |
| Linhas medianas de funcao | 5 |
| Maior funcao | 370 linhas |
| Lambdas (fora do censo de funcoes nomeadas) | 171 |

## Por modulo

| Modulo | Funcoes | Definicoes | `///` | Sem doc | Mediana | Max |
|---|---:|---:|---:|---:|---:|---:|
| `algebra` | 663 | 505 | 659 | 2 | 5 | 150 |
| `calculus` | 830 | 654 | 643 | 148 | 8 | 370 |
| `core` | 885 | 466 | 534 | 323 | 1 | 182 |
| `engine` | 295 | 194 | 192 | 94 | 3 | 104 |
| `inequalities` | 108 | 82 | 74 | 33 | 7 | 320 |
| `internal` | 514 | 329 | 504 | 8 | 3 | 118 |
| `linalg` | 300 | 248 | 240 | 60 | 8 | 81 |
| `numeric` | 357 | 302 | 280 | 72 | 7 | 241 |
| `solver` | 595 | 477 | 491 | 92 | 9 | 301 |

Documentacao automatica por modulo: [`algebra`](modules/algebra.md), [`calculus`](modules/calculus.md), [`core`](modules/core.md), [`engine`](modules/engine.md), [`inequalities`](modules/inequalities.md), [`internal`](modules/internal.md), [`linalg`](modules/linalg.md), [`numeric`](modules/numeric.md), [`solver`](modules/solver.md)

## Maiores funcoes

| Funcao | Local | Linhas | Ciclomatico aprox. |
|---|---|---:|---:|
| `PoleWalkBudget::integrate_definite` | `src/calculus/integrate.cpp:3922` | 370 | 72 |
| `symmath::inequality_solve_impl` | `src/inequalities/inequality_solve.cpp:454` | 320 | 101 |
| `symmath::decide_ode_class` | `src/solver/ode_classify.cpp:720` | 301 | 66 |
| `symmath::numv_evaluate_node` | `src/numeric/transcendent.cpp:974` | 241 | 80 |
| `symmath::collect_critical_boundaries` | `src/inequalities/inequality_solve.cpp:204` | 195 | 57 |
| `symmath::solve_linear_recurrence` | `src/solver/recurrence.cpp:136` | 188 | 43 |
| `symmath::dump_complex_node` | `src/core/format.cpp:100` | 182 | 56 |
| `symmath::evaluate_product` | `src/calculus/sum_product.cpp:1341` | 176 | 68 |
| `symmath::rational_reduce_impl` | `src/algebra/rational_reduce.cpp:115` | 150 | 32 |
| `symmath::limit_detail::infinite_limit` | `src/calculus/limit_detail.cpp:2268` | 150 | 30 |
| `symmath::num_detail::fn_double` | `src/numeric/num_detail.cpp:100` | 148 | 69 |
| `symmath::analyze_rational` | `src/calculus/rational_shape.cpp:160` | 145 | 35 |
| `symmath::solve_power_series` | `src/solver/ode_families.cpp:539` | 136 | 27 |
| `symmath::compute_basis` | `src/algebra/groebner.cpp:739` | 130 | 35 |
| `symmath::collect_ode_terms` | `src/solver/ode_classify.cpp:589` | 124 | 27 |
| `symmath::groebner_verify` | `src/algebra/groebner.cpp:1454` | 120 | 29 |
| `symmath::special_value_rule` | `src/internal/special_values.cpp:187` | 118 | 77 |
| `symmath::special::airy_residual_proven` | `src/solver/ode_special.cpp:1208` | 114 | 36 |
| `symmath::normalize_linear` | `src/inequalities/transformations.cpp:249` | 111 | 33 |
| `symmath::classify_critical_point_impl` | `src/calculus/vector_ops.cpp:409` | 110 | 23 |
| `convergence_analysis` | `src/calculus/sum_product.cpp:1561` | 106 | 53 |
| `symmath::numv_combine` | `src/numeric/transcendent.cpp:536` | 106 | 25 |
| `symmath::complex_candidate` | `src/internal/complex_rules.cpp:32` | 105 | 38 |
| `symmath::operation_name` | `src/engine/status.cpp:63` | 104 | 1 |
| `symmath::piecewise_expand_node` | `src/algebra/expand.cpp:476` | 102 | 34 |

## Candidatos a duplicacao

- Corpo identico normalizado: **0** grupos → [`duplicates.md`](duplicates.md) §1
- Mesmo esqueleto estrutural: **13** grupos → [`duplicates.md`](duplicates.md) §2
- Mesma assinatura em arquivos diferentes: **18** grupos → [`duplicates.md`](duplicates.md) §3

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
