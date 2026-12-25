# Cobertura via REPL — medição e o que ficou abaixo de 90%

> **Correção de método (2026-12-25, HEAD `32b52bad`):** os percentuais
> de cabeçalho desta página (89% lib / 88% ui) foram medidos com um
> varrimento `gcovr` sem caminho de busca restrito, que soma os `.gcda`
> de vários builds — **não são reproduzíveis** com o método corrigido do
> `CODE_COVERAGE_BASELINE.md`, onde o REPL via `ctest` mede 56,1% em
> `src/` e 84,7% em `ui/`. O que se conserva aqui é o registro da rodada
> (drivers executados, faces novas, bugs pegos); os percentuais citam a
> medição da época e não devem ser comparados com os do baseline sem a
> ressalva acima. As faces `eigenvalues`/`charpoly`/`lp_*` são exercidas
> por `tools/repl_coverage_test.py` (490 casos), mas **não** pelo corpus
> — ver `REACHABILITY_ANALYSIS.md`.

Medido com `build-repl-cov` (lib) + `ui/build-adapter-cov` (adapter), compilados
com `--coverage -O0` e o compilador padrão (`/usr/bin/c++`, g++-11: o gcov do
sistema não lê `.gcno` de g++-13 e o gcovr descarta esses arquivos em silêncio —
lição registrada para reprodutibilidade). Drivers executados: `ctest` do REPL
(394 testes), `tools/repl_coverage_test.py` (490 casos), `tools/expr_mutation_test.py`
(73 grupos) e `tools/linalg_ode_mutation_test.py` (3 grupos).

## Resultado

| Árvore | Cobertura só-REP |
|---|---|
| `src/` (biblioteca) | **89%** (52.908 / 59.234 linhas) |
| `ui/` (adapter + core) | **88%** (9.787 / 11.095 linhas) |

Baseline antes desta rodada: 86% (lib) / 87% (ui). Os 11 testes que falham no
`ctest` do REPL são pré-existentes e idênticos no build canônico (goldens de
plataforma: `LONG_MAX` 32-bit no Windows vs 64-bit no Linux, ex. corpus 359).

## APIs implementadas no REPL nesta rodada

Formas-expressão novas (mesma face C++ da lib, recusas nomeadas):

- `eigenvalues`, `eigenvectors`, `charpoly` — `eigensystem`/`characteristic_polynomial`
  (antes inalcançáveis: `eigen.cpp` estava a 16%).
- `lp_minimize`, `lp_maximize` — `linear_programming` exata (sentidos como símbolos
  `at_least`/`equal`/`at_most`; maximize nega o custo).
- `gcd` (inteiros via `igcd`, polinômios via `polynomial_gcd`), `numerator`,
  `denominator`, `degree`, `coefficient`, `collect`, `part` (Index base 1).
- `groebner` (normaliza equações nuas para `== 0`), `find_maximum`, `roots_system`
  (caso de 1 polinômio delega ao univariado), `ndsolve` (RHS `y'=f(x,y)` →
  `n_ode_solve` via `substitute`), `ode_series` (séries de potência),
  `logistic`, `transform` (motor de regras sobre os RuleSets públicos).
- Nomes no catálogo: `zeta`, `polygamma`, `binomial`, `harmonic_number`,
  `zeta_deriv`, aliases definicionais `sec`, `csc`.

## Bugs pegos nesta rodada

1. **`Si` calculava `sin`** — a recorrência de `si_taylor`/`si_series`
   (`src/numeric/num_detail.cpp`) omitia o fator `(2k+1)/(2k+3)`, que é
   exatamente a recorrência do seno. `numv(Si(1))` devolvia 0.8414 em vez de
   0.946083. Corrigido nas duas implementações; `Ei` implementado (série +
   fração continuada de Lentz p/ x<−12, GT mpmath).
2. **`simplify` não dobrava `floor`/`sign` de literais** — dobras adicionadas
   ao lado de `abs` em `simplify_candidate.cpp`.
3. **`binomial(n,k)` inteiro não dobrava em `simplify`** — dobra exata
   multiplicativa com redução por gcd em `special_values.cpp`.
4. **Segfault em `lp_minimize`** — `Vector(args[2].args().begin(), args[2].args().end())`
   com `args()` por valor (dois temporários distintos); corrigido copiando uma vez.
5. **`ndsolve` devolvia só o nó inicial** — `Interpolant::values` é por
   componente, não por nó; loop corrigido.
6. **`roots_system` de 1 polinômio recusava com rótulo enganoso** (`converged`)
   porque o univariado devolve raízes em `.roots`, não `.points`.

## Por que não 90% (restantes medidos)

- `src/core/trap.cpp` (0%), `embedded_eh_shim.cpp`, `unreachable.hpp` — abort /
  shim de exceções / `SYMMATH_UNREACHABLE`: inalcançáveis por construção.
- `src/engine/rules.cpp` (70%), `term_apply.cpp` (51%), `composition.cpp` (72%),
  `patterns.cpp` (75%): o motor de regras genérico só tinha caller em teste de
  budget; `transform` expôs a superfície, mas as regras restantes são de
  literais/edge e os limites de memória são C++-only.
- Solvers: `ode_special.cpp` (61%), `cardano_detail.cpp` (71%), `series.cpp` (78%),
  `analysis.cpp` (69%), `solve.cpp` (79%), `matrix.cpp` (70%) — o restante são
  ramos de teto/orçamento e famílias que o classificador automático ainda não
  detecta (ex.: separável/homogênea em forma de equação recusam
  `nonlinear_dependent_term` — lacuna registrada, as formas por-classe funcionam).
- `ui/adapter/adapter_main.c` (64%), `adapter_dsolve.cpp` (79%): rotas de
  sessão interativa (stdin/TTY) e de argv fora do `-c`.
