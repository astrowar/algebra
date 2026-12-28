# Censo de funcoes — SymMath

> Gerado automaticamente por `tools/function_census.py` (stdlib Python). **Nao editar a mao** — regenerar com:

```sh
python3 tools/function_census.py
```

## Escopo

- Raizes: `src, include` · arquivos: **282** · funcoes: **5263** (3814 definicoes, 1449 declaracoes sem corpo).
- Excluidos: `build*` (artefatos), `esp32/` (copia vendorizada da lib — duplicacao por copia, nao por logica), `ui/`, `tests/`, `tools/` (passar `--roots` para inclu-los).
- `public` = `include/symmath/**`; `internal` = `src/**`.

## Resumo

| Metrica | Valor |
|---|---:|
| Funcoes (declaracoes + definicoes) | 5263 |
| Definicoes | 3814 |
| Declaracoes sem corpo | 1449 |
| API publica (`SYMMATH_API`) | 1153 |
| Com doc `///`/`//!` ou `/** @details` | 3948 (75.0%) |
| So comentario `//` em prosa | 190 |
| Sem doc adjacente | 1125 (21.4%) |
|  — das quais cobertas pela declaração em header | 613 |
|  — sem doc de fato (sem declaração documentada) | 512 |
| Linhas medianas de funcao | 5 |
| Maior funcao | 309 linhas |
| Lambdas (fora do censo de funcoes nomeadas) | 255 |

## Por modulo

| Modulo | Funcoes | Definicoes | `///` | Sem doc | Mediana | Max |
|---|---:|---:|---:|---:|---:|---:|
| `algebra` | 715 | 545 | 689 | 17 | 5 | 178 |
| `calculus` | 1066 | 836 | 807 | 190 | 8 | 207 |
| `core` | 1098 | 607 | 620 | 439 | 1 | 239 |
| `engine` | 299 | 196 | 190 | 98 | 3 | 129 |
| `inequalities` | 115 | 88 | 74 | 38 | 7 | 239 |
| `internal` | 551 | 365 | 519 | 25 | 3 | 192 |
| `linalg` | 308 | 255 | 245 | 63 | 8 | 157 |
| `numeric` | 439 | 376 | 301 | 121 | 8 | 147 |
| `solver` | 672 | 546 | 503 | 134 | 9 | 309 |

Documentacao automatica por modulo: [`algebra`](modules/algebra.md), [`calculus`](modules/calculus.md), [`core`](modules/core.md), [`engine`](modules/engine.md), [`inequalities`](modules/inequalities.md), [`internal`](modules/internal.md), [`linalg`](modules/linalg.md), [`numeric`](modules/numeric.md), [`solver`](modules/solver.md)

## Maiores funcoes

| Funcao | Local | Linhas | Ciclomatico aprox. |
|---|---|---:|---:|
| `symmath::decide_ode_class` | `src/solver/ode_classify.cpp:1027` | 309 | 78 |
| `symmath::prove` | `src/core/assumptions.cpp:490` | 239 | 215 |
| `symmath::classify` | `src/inequalities/analysis.cpp:522` | 239 | 130 |
| `symmath::parse_node` | `src/core/serialization.cpp:236` | 232 | 109 |
| `symmath::dump` | `src/core/format.cpp:344` | 221 | 56 |
| `ParsedPvFace::pv_transcendental_product` | `src/calculus/integrate.cpp:3657` | 207 | 108 |
| `symmath::solve_linear_recurrence` | `src/solver/recurrence.cpp:489` | 206 | 69 |
| `symmath::collect_critical_boundaries` | `src/inequalities/inequality_solve.cpp:204` | 195 | 57 |
| `symmath::limit_detail::infinite_limit` | `src/calculus/limit_detail.cpp:2599` | 192 | 40 |
| `symmath::complex_candidate` | `src/internal/complex_rules.cpp:32` | 192 | 90 |
| `symmath::inequality_solve_impl` | `src/inequalities/inequality_solve.cpp:613` | 191 | 52 |
| `symmath::limit_detail::finite_limit` | `src/calculus/limit_detail.cpp:1454` | 183 | 47 |
| `symmath::dump_complex_node` | `src/core/format.cpp:155` | 182 | 56 |
| `symmath::piecewise_expand_node` | `src/algebra/expand.cpp:974` | 178 | 79 |
| `PoleWalkBudget::integrate_definite_impl` | `src/calculus/integrate.cpp:5273` | 176 | 25 |
| `symmath::interval_of` | `src/core/assumptions.cpp:317` | 164 | 97 |
| `symmath::alpha_impl` | `src/core/equivalence.cpp:738` | 164 | 96 |
| `symmath::cardano_residual_is_zero` | `src/solver/ode_exact.cpp:1626` | 164 | 62 |
| `symmath::rational_tree_value` | `src/linalg/vector_geometry.cpp:26` | 157 | 77 |
| `symmath::combine_powers` | `src/algebra/expand.cpp:392` | 154 | 71 |
| `symmath::rational_reduce_impl` | `src/algebra/rational_reduce.cpp:268` | 150 | 32 |
| `symmath::invariants_hold` | `src/core/node_invariants.cpp:33` | 150 | 93 |
| `symmath::numv_leaf` | `src/numeric/transcendent.cpp:744` | 147 | 60 |
| `symmath::calc_detail::combine_same_base_powers` | `src/calculus/calc_detail.cpp:56` | 146 | 70 |
| `symmath::analyze_rational` | `src/calculus/rational_shape.cpp:160` | 145 | 35 |

## Candidatos a duplicacao

- Corpo identico normalizado: **0** grupos → [`duplicates.md`](duplicates.md) §1
- Mesmo esqueleto estrutural: **13** grupos → [`duplicates.md`](duplicates.md) §2
- Mesma assinatura em arquivos diferentes: **25** grupos → [`duplicates.md`](duplicates.md) §3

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
