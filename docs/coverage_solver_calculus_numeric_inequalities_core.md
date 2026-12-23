# Cobertura de linhas (gcov) — solver / calculus / numeric / inequalities / core

Medida em `build-cov` + `ui/build-cov` (Debug, `-O0 --coverage`), suítes
38/38 e 390/390 verdes, após a extração de corpos inline dos headers para
`.cpp` (commit `fae05ee0`). `src/linalg` excluído por decisão do dono
(módulo não implementado/testado). Apenas arquivos `.cpp` (headers
agregados por TU subestimam).

## Totais

| Área | Cobertas | Total | % |
|---|---|---|---|
| `src/calculus` | 7.026 | 8.457 | 83,1% |
| `src/solver` | 4.208 | 5.974 | 70,4% |
| `src/numeric` | 2.213 | 2.763 | 80,1% |
| `src/inequalities` | 782 | 1.029 | 76,0% |
| `src/core` | 1.947 | 2.195 | 88,7% |

Atualização pós-lote de testes (commit `ad7a56c9`): `src/numeric/sum.cpp`
32,0% → 94,3% (TU `symmath`) e `src/solver/cardano_detail.cpp` 36,0% →
60,7% (per-TU, após `solver_cardano_test.cpp`). `attributes.cpp` saiu da
lista < 70%.

## Arquivos < 70%

| % | Linhas | Arquivo |
|---|---|---|
| 32,0% | 63/197 | `src/numeric/sum.cpp` |
| 36,0% | 159/442 | `src/solver/cardano_detail.cpp` |
| 55,1% | 492/893 | `src/solver/solve.cpp` |
| 55,9% | 19/34 | `src/core/attributes.cpp` |
| 56,5% | 407/720 | `src/solver/ode_special.cpp` |
| 61,7% | 87/141 | `src/calculus/limit.cpp` |
| 63,2% | 194/307 | `src/inequalities/analysis.cpp` |
| 64,3% | 422/656 | `src/calculus/series.cpp` |
| 66,7% | 295/442 | `src/numeric/integrate.cpp` |
| 67,0% | 142/212 | `src/calculus/differentiate.cpp` |
| 69,9% | 79/113 | `src/solver/numeric.cpp` |

## Diagnóstico: código morto ou falta de testes?

Amostra das linhas nunca executadas em cada arquivo. **Não há código morto
identificado** — o que falta é cobertura de ramos raros/defensivos:

- **Tabelas de nomes de enum** (`sum_method_name`: `EulerMaclaurin`,
  `WynnEpsilon`, `AlternatingSigns`; `rule_index_of`/`name_of` de
  `SpecialFunction` em `ode_special.cpp`). `sum_method_name` É chamado pelo
  adapter (`ui/adapter/adapter_ops.cpp:1296`), mas o REPL nunca seleciona
  método — só `Auto`/`Direct` disparam. Bessel (J/Y/I/K) não tem face no
  REPL. São variantes de API/diagnóstico, não código morto.
- **Casos raros de cúbica** (`cardano_detail.cpp`): `ThreeRealTrig` e
  `MultipleRational` em `solve.cpp`; iteração de Newton de `icbrt_floor`.
  O corpus tem cúbicas racionais (`x^3-x`, `-λ³+9λ²-23λ+15`) e uma
  irredutível de raiz real única (`x^3-x^2-2x-1`), mas **nenhuma com três
  raízes irracionais reais** (ex.: `x^3-3x+1`).
- **Ramos de falha/ausência** (`root_failed`, `make_unknown`,
  `invalid_container`/`blocked` em `differentiate.cpp`, halts
  `Diverged`/`Singularity` em `numeric/integrate.cpp`,
  `validated_index_step`/`sample_window` em `sum.cpp`): exigem entradas
  malformadas ou séries divergentes que os testes atuais não produzem.
- **Análise de sinal com fator π** (`inequalities/analysis.cpp`): ramo de
  `saw_pi` para argumentos com fator π explícito.
- `src/core/attributes.cpp` (34 linhas): `without()` e construtores
  delegantes — trivial de cobrir.

## Plano para ≥ 95% (testes, não remoção de código)

Feito:
1. `attributes.cpp`: `with()` + tabela completa de `attribute_name`. ✓
2. Corpus 442 (`roots(x^3-3x+1,x)`) + `tests/solver_cardano_test.cpp`
   (Trig/Multiple/real + quárticas biquadráticas sob `Radicals`). ✓
3. `scenario_n_sum_semi_infinito` em `numeric_result_test.cpp`. ✓

Restante:
4. API tests: `dsolve` com Bessel J/Y/I/K (família `ode_special`) e
   `limit` multivariado / `DerivativeVector` inválido.
5. API tests: halts de quadratura (`Diverged`/`Singularity`) via
   `n_integrate` divergente e singular, e análise de sinal com fator π.
6. `cardano_detail.cpp` (60,7%): helpers internos anônimos
   (`probe_rational_root` capped, `icbrt_floor` correções de fronteira)
   exigem entradas de magnitude específica — retorno decrescente.
