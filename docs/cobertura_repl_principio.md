# Princípio: cobertura do REPL ≠ cobertura da API (teste C++ não basta)

## A distinção

Cobertura medida em `build-cov` + `ui/build-ui-cov` (suítes completas, 41/41 e
383/394 em HEAD `32b52bad`) é cobertura de **execução do binário** — inclui os testes de API
C++ e o corpus do REPL. Um teste C++ direto sobre uma face da biblioteca é
fácil de escrever e faz a linha virar verde. **Isso não prova que o REPL
cobre o caminho.**

Quando um caso só é coberto por teste C++ e nunca pelo REPL, uma das três
situações é verdadeira — e as duas últimas são **defeitos do REPL**, não
"falta de teste":

1. **O REPL é incompleto**: a face existe na API mas não tem comando/forma
   de expressão (ex.: Bessel/Airy em `ode_special.cpp` — "fora da casa" no
   `adapter_dsolve.cpp`; `SumMethod` explícito em `n_sum`; política
   `ClosedFormPolicy::Radicals` em `solve` — o default do REPL é
   `RootObjects`). Aceitável abaixo de 90%: código API-only, fora do
   escopo atual.
2. **O REPL roteia para outro path**: o mesmo input que o teste C++ manda
   direto na face ideal chega ao REPL e é desviado para uma rota mais fraca
   (ex.: `roots` usa `n_roots` numérico em vez do caminho exato de Cardano;
   `solve` com `RootObjects` publica `rootof` em vez da forma trig/radical).
   A cobertura sobe no teste C++, mas o usuário do REPL não vê o resultado
   melhor. **Roteamento subótimo.**
3. **O REPL tem defeito**: o input deveria chegar à face ideal e não chega
   (ex.: `numv(intg(tanh(-z/2)/z, z, 1, 1000))` mascara `<no_verified_primitive>`
   como `entrada invalida` genérica — bug registrado ABERTO em
   `docs/bug_audit_folds_2026-12.md`).

## Regra de trabalho

- **≥ 90% por módulo** (`solver`, `calculus`, `numeric`, `inequalities`,
  `core`; `linalg` excluído por decisão do dono) é o alvo. Abaixo de 90%
  só é aceitável se o arquivo for API-only (sem chamador no `ui/adapter`)
  ou se as linhas restantes forem trapas de invariante (`reject()` —
  testá-las aborta o binário; `src/core/trap.cpp` é 0% por construção).
- **Todo novo teste de cobertura deve nascer no REPL primeiro** (corpus
  `ui/tests/repl_corpus/`) quando o recurso já está exposto. Só se o REPL
  não expõe a face é que o teste vai para o C++ — e aí o arquivo é
  declarado API-only e o gap de exposição é registrado, não escondido.
- Se um teste C++ verde revela que o REPL nunca atinge o path, isso é um
  **achado de roteamento**, não uma vitória de cobertura: registrar como
  bug ou decisão de exposição, nunca fechar com o teste C++ sozinho.
- Código morto (zero chamadores em `src/`, `ui/`, `tests/`, `examples/`)
  é **removido**, não testado: ex. `is_constant`/`is_rational`/`is_operator`
  (`src/core/symbol.cpp`, removidos em `fe56b971`).

## Estado medido (agregado build-cov + ui/build-cov)

| Área | Cobertas | Total | % |
|---|---|---|---|
| `src/core` | 1.999 | 2.185 | 91,5% ✓ |
| `src/calculus` | 7.114 | 8.468 | 84,0% |
| `src/solver` | 4.370 | 5.971 | 73,2% |
| `src/numeric` | 2.247 | 2.763 | 81,3% |
| `src/inequalities` | 934 | 1.221 | 76,5% |

Arquivos < 90% (agregado): `ode_special.cpp` 56,5% (Bessel/Airy —
API-only), `cardano_detail.cpp` 56,7% (só sob `Radicals` — API-only),
`solve.cpp` 57,8%, `analysis.cpp` 63,2%, `series.cpp` 64,3%,
`differentiate.cpp` 67,0% (faces `Derivative` — API-only),
`integrate.cpp` (numeric) 66,7%, `numeric.cpp` (solver) 69,9% (API-only),
`transformations.cpp` 70,7%, `ode_exact.cpp` 77,0%, `ode.cpp` (numeric)
71,6%, `solve_detail.cpp` 72,2%, `num_detail.cpp` 72,5%, `assumptions.cpp`
73,4% (fábricas testadas nesta rodada), `algebraic.cpp` 74,6%,
`integ_detail.cpp` 74,8%, `sum_product.cpp` 80,5%, `ode_families.cpp`
77,8%, `limit_detail.cpp` 83,7%, `inequality_solve.cpp` 84,4%,
`series_extensions.cpp` 86,8%, `format.cpp` 86,9%, `failure.cpp` 87,5%
(`?` inalcançável), `diff_detail.cpp` 87,6%.

Saíram da lista < 90% nesta rodada: `trig_solve.cpp` (corpus 444),
`vector_ops.cpp`, `rational_shape.cpp`, `sum.cpp`, `limit.cpp`,
`node_invariants.cpp`, `index.cpp`. Roteadores AUTO adicionados:
`ClosedFormPolicy::Auto` (solve) e `reduce_inequality_system` (conjunções
de desigualdades) — ambos exercitados via REPL (corpora 443/444/445).

## O que já foi feito neste lote (e onde nasceu)

| Lote | Onde nasceu | Por quê |
|---|---|---|
| `attributes.cpp` (55,9→97,1%) | teste C++ (`core_context_test`) | tabela de nomes + `with()` — diagnóstico, sem comando REPL |
| `cardano_detail.cpp` (36→60,7% per-TU) | teste C++ (`solver_cardano_test`) + corpus 442 | `Radicals` é API-only; `roots` do REPL é numérico (roteamento) |
| `sum.cpp` (32→94,3% per-TU) | teste C++ (`numeric_result_test`) | `SumMethod` explícito não é exposto pelo REPL |
| `limit.cpp` (61,7→83,4% per-TU) | teste C++ (`calculus_limit_api_test`) | `limit_vector`/`limit_nested`/`limit_multivariate` não têm comando REPL |
| `symbol.cpp` | remoção | código morto (zero chamadores) |
| `vector_ops`, `rational_shape`, `value`, `interval`, `result`, `numeric_core`, `head`, `index`, `continuity` | testes C++ sobre faces já expostas | **pendente de validação no REPL** — verificar se o corpus exerce os mesmos ramos (ver §Regra) |

O próximo lote deve, para cada arquivo acima, primeiro tentar o corpus
REPL e só então o teste C++, registrando qualquer desvio de roteamento
como achado (bug ou decisão de exposição).

Pendentes conhecidos: `algebraic.cpp` (raiz n-ésima binária, `refine_by_sign`,
tabelas de nomes), `series_extensions.cpp` (recusas de `radius_of_convergence`),
`diff_detail.cpp` (`rational_slope_of` de `sign(u)`), `format.cpp`,
`analysis.cpp` (fator π), `series.cpp`, `integ_detail.cpp`, `ode_exact.cpp`,
`sum_product.cpp`, `limit_detail.cpp`.

## Medição só-REP (2026-12-25, commit 22741b12)

Driver `tools/repl_coverage_test.py` (490 casos) + mutação (73/73 + 3/3) +
`ctest` do REPL, sobre `build-repl-cov`/`ui/build-adapter-cov` (gcovr).
Os percentuais da época (**lib 89% / ui 88%**) foram medidos com varrimento
`gcovr` sem busca restrita e **não são reproduzíveis** com o método
corrigido do `CODE_COVERAGE_BASELINE.md` (REPL via `ctest`: 56,1% em
`src/`, 84,7% em `ui/`); o driver de 490 casos exerce mais que o `ctest`
sozinho, mas o percentual só-REP com driver completo não foi re-medido.
Aplicando o princípio acima, faces API-only viraram comandos REPL:
`eigenvalues`/`eigenvectors`/`charpoly` (`eigen.cpp` 16,9% lib-only → exercido pelo driver de 490 casos; percentual só-REP não re-medido),
`lp_minimize`/`lp_maximize`, `ode_series`, `logistic`, `transform`, `ndsolve`,
`groebner`, `roots_system`, `find_maximum`, `gcd`/`numerator`/`denominator`/
`degree`/`coefficient`/`collect`/`part`, nomes `zeta`/`polygamma`/`binomial`/
`harmonic_number`/`zeta_deriv`/`sec`/`csc` — gramática em `ui/docs/grammar.md`,
restantes e razões em `docs/repl_coverage.md`. Bugs achados pelo driver:
`Si` computava `sin` (recorrência sem o fator `(2k+1)/(2k+3)`); `Ei` não
digitizava; `simplify` não dobrava `floor`/`sign` de literais nem `binomial(n,k)`;
segfault em `lp_minimize` (temporários de `args()`).
