# Princípio: cobertura do REPL ≠ cobertura da API (teste C++ não basta)

## A distinção

Cobertura medida em `build-cov` + `ui/build-cov` (suítes completas, 38/38 e
391/391) é cobertura de **execução do binário** — inclui os testes de API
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
| `src/core` | 1.990 | 2.180 | 91,3% ✓ |
| `src/calculus` | 6.845 | 8.442 | 81,1% |
| `src/solver` | 4.058 | 5.940 | 68,3% |
| `src/numeric` | 2.186 | 2.777 | 78,7% |
| `src/inequalities` | 764 | 1.030 | 74,2% |

Arquivos < 90% (agregado): `solve.cpp` 49,3%, `cardano_detail.cpp` 54,6%
(só sob `Radicals` — API-only), `ode_special.cpp` 56,5% (Bessel/Airy —
API-only), `analysis.cpp` 63,2%, `series.cpp` 63,2%, `differentiate.cpp`
66,5% (faces `Derivative` — API-only), `integrate.cpp` (numeric) 66,7%,
`trig_solve.cpp` 67,4%, `solve_detail.cpp` 69,4%, `numeric.cpp` (solver)
69,9% (API-only), `transformations.cpp` 70,7%, `ode_exact.cpp` 70,8%,
`ode.cpp` (numeric) 71,6%, `num_detail.cpp` 72,5%, `assumptions.cpp` 73,1%,
`algebraic.cpp` 74,6%, `integ_detail.cpp` 74,7%, `sum_product.cpp` 77,5%,
`ode_families.cpp` 77,8%, `limit_detail.cpp` 79,2%, `sum.cpp` 80,4%,
`roots.cpp` 81,0%, `inequality_solve.cpp` 82,2%, `node_invariants.cpp`
83,6%, `integrate.cpp` (calculus) 84,8%, `transcendent.cpp` 86,3%,
`series_extensions.cpp` 86,8%, `format.cpp` 86,9%, `failure.cpp` 87,5%
(`?` inalcançável), `diff_detail.cpp` 87,6%, `rational_shape.cpp` 88,1%,
`index.cpp` 88,9%, `vector_ops.cpp` 89,7%.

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
