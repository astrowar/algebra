# Censo de funcoes — SymMath

> Gerado automaticamente por `tools/function_census.py` (stdlib Python). **Nao editar a mao** — regenerar com:

```sh
python3 tools/function_census.py
```

## Escopo

- Raizes: `src, include` · arquivos: **281** · funcoes: **5055** (3647 definicoes, 1408 declaracoes sem corpo).
- Excluidos: `build*` (artefatos), `esp32/` (copia vendorizada da lib — duplicacao por copia, nao por logica), `ui/`, `tests/`, `tools/` (passar `--roots` para inclu-los).
- `public` = `include/symmath/**`; `internal` = `src/**`.

## Resumo

| Metrica | Valor |
|---|---:|
| Funcoes (declaracoes + definicoes) | 5055 |
| Definicoes | 3647 |
| Declaracoes sem corpo | 1408 |
| API publica (`SYMMATH_API`) | 1112 |
| Com doc `///`/`//!` ou `/** @details` | 3834 (75.8%) |
| So comentario `//` em prosa | 150 |
| Sem doc adjacente | 1071 (21.2%) |
|  — das quais cobertas pela declaração em header | 588 |
|  — sem doc de fato (sem declaração documentada) | 483 |
| Linhas medianas de funcao | 5 |
| Maior funcao | 239 linhas |
| Lambdas (fora do censo de funcoes nomeadas) | 219 |

## Por modulo

| Modulo | Funcoes | Definicoes | `///` | Sem doc | Mediana | Max |
|---|---:|---:|---:|---:|---:|---:|
| `algebra` | 701 | 532 | 687 | 7 | 5 | 178 |
| `calculus` | 974 | 767 | 717 | 201 | 8 | 176 |
| `core` | 1054 | 576 | 608 | 413 | 1 | 232 |
| `engine` | 299 | 196 | 191 | 98 | 3 | 129 |
| `inequalities` | 115 | 88 | 74 | 38 | 7 | 239 |
| `internal` | 547 | 361 | 519 | 21 | 3 | 192 |
| `linalg` | 308 | 255 | 245 | 63 | 8 | 157 |
| `numeric` | 430 | 367 | 297 | 119 | 8 | 147 |
| `solver` | 627 | 505 | 496 | 111 | 9 | 200 |

Documentacao automatica por modulo: [`algebra`](modules/algebra.md), [`calculus`](modules/calculus.md), [`core`](modules/core.md), [`engine`](modules/engine.md), [`inequalities`](modules/inequalities.md), [`internal`](modules/internal.md), [`linalg`](modules/linalg.md), [`numeric`](modules/numeric.md), [`solver`](modules/solver.md)

## Maiores funcoes

| Funcao | Local | Linhas | Ciclomatico aprox. |
|---|---|---:|---:|
| `symmath::classify` | `src/inequalities/analysis.cpp:522` | 239 | 130 |
| `symmath::parse_node` | `src/core/serialization.cpp:236` | 232 | 109 |
| `symmath::dump` | `src/core/format.cpp:290` | 219 | 55 |
| `symmath::solve_linear_recurrence` | `src/solver/recurrence.cpp:370` | 200 | 60 |
| `symmath::decide_ode_class` | `src/solver/ode_classify.cpp:879` | 199 | 50 |
| `symmath::collect_critical_boundaries` | `src/inequalities/inequality_solve.cpp:204` | 195 | 57 |
| `symmath::complex_candidate` | `src/internal/complex_rules.cpp:32` | 192 | 90 |
| `symmath::inequality_solve_impl` | `src/inequalities/inequality_solve.cpp:613` | 191 | 52 |
| `symmath::dump_complex_node` | `src/core/format.cpp:101` | 182 | 56 |
| `symmath::piecewise_expand_node` | `src/algebra/expand.cpp:974` | 178 | 79 |
| `PoleWalkBudget::integrate_definite` | `src/calculus/integrate.cpp:4826` | 176 | 25 |
| `symmath::limit_detail::infinite_limit` | `src/calculus/limit_detail.cpp:2568` | 170 | 32 |
| `symmath::alpha_impl` | `src/core/equivalence.cpp:738` | 164 | 96 |
| `symmath::cardano_residual_is_zero` | `src/solver/ode_exact.cpp:1538` | 164 | 62 |
| `symmath::limit_detail::finite_limit` | `src/calculus/limit_detail.cpp:1454` | 162 | 39 |
| `symmath::rational_tree_value` | `src/linalg/vector_geometry.cpp:26` | 157 | 77 |
| `symmath::combine_powers` | `src/algebra/expand.cpp:392` | 154 | 71 |
| `symmath::rational_reduce_impl` | `src/algebra/rational_reduce.cpp:268` | 150 | 32 |
| `symmath::invariants_hold` | `src/core/node_invariants.cpp:33` | 150 | 93 |
| `symmath::numv_leaf` | `src/numeric/transcendent.cpp:744` | 147 | 60 |
| `symmath::calc_detail::combine_same_base_powers` | `src/calculus/calc_detail.cpp:55` | 146 | 70 |
| `symmath::analyze_rational` | `src/calculus/rational_shape.cpp:160` | 145 | 35 |
| `symmath::power_candidate` | `src/internal/power_rules.cpp:39` | 145 | 80 |
| `symmath::solve_power_series` | `src/solver/ode_families.cpp:565` | 140 | 27 |
| `symmath::parse_poly` | `src/algebra/groebner.cpp:574` | 139 | 64 |

## Candidatos a duplicacao

- Corpo identico normalizado: **0** grupos → [`duplicates.md`](duplicates.md) §1
- Mesmo esqueleto estrutural: **12** grupos → [`duplicates.md`](duplicates.md) §2
- Mesma assinatura em arquivos diferentes: **23** grupos → [`duplicates.md`](duplicates.md) §3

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
