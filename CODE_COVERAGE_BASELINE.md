# CODE_COVERAGE_BASELINE — Cobertura, alcançabilidade e código morto

Baseline: HEAD `aabc240f` (2026-12-25). Missão `cobertura.md` (Fase 1).

## Configuração e infraestrutura

| Build | Flags | Papel |
|---|---|---|
| `build/` (`host-dev`) | Release, sem cobertura | Build canônico; 41/41 ctest |
| `build-cov` | `--coverage -O0` | Cobertura das suítes da lib (41/41) |
| `ui/build-ui-cov` + `build-repl-cov` | `--coverage -O0` (adapter + lib instrumentados) | Cobertura dirigida pelo REPL (383/394) |
| `ui/build-adapter` | Release | Referência de comportamento (383/394) |

Ferramentas: `gcov`/`gcovr`/`lcov` instalados; `tools/cov_report.py` parseia
`.gcov.json.gz` (formato antigo, sem uso nesta passada — os relatórios foram
gerados direto com `gcovr --json`).

## Resultados medidos

- **Lib-only** (`build-cov`): **86,5% linhas (31.655/36.577), 67,2% branches**.
- **Via REPL** (`build-ui-cov` + `build-repl-cov`): **84,7% linhas (40.416/47.689),
  63,4% branches** sobre `src/` + `ui/` (sem `tests/`/`examples/`/`esp32/`).
  Os 11 testes que falham são exatamente os 11 goldens pré-existentes do
  build otimizado (confirmado: mesmo conjunto) — o build de cobertura, quando
  reconstruído do HEAD atual, é comportamento-idêntico.
- **UI core** (`ui/build`): 9/10 (`test_session`, banner "86 funcs" defasado).

## Cobertura por módulo (linhas, lib-only)

| `src/core/` | 2495/3936 (63%) | 2357/3911 (60%) |
| `src/algebra/` | 4526/7251 (62%) | 4497/7113 (63%) |
| `src/calculus/` | 8226/13082 (62%) | 8121/13068 (62%) |
| `src/solver/` | 6512/10348 (62%) | 5493/10067 (54%) |
| `src/linalg/` | 1842/3411 (54%) | 1341/3411 (39%) |
| `src/numeric/` | 3214/5119 (62%) | 3209/5119 (62%) |
| `src/inequalities/` | 1041/1785 (58%) | 1040/1785 (58%) |
| `src/engine/` | 944/2073 (45%) | 857/2073 (41%) |
| `src/internal/` | 2606/4274 (60%) | 2556/4274 (59%) |
| `ui/adapter/` | — | 4497/6202 (72%) |
| `ui/src/` | — | 3552/5134 (69%) |

Piores arquivos (linhas, lib-only): `linalg/linear_programming.cpp` 51%,
`inequalities/analysis.cpp` 69%, `calculus/differentiate.cpp` 70%,
`linalg/matrix.cpp` 70%, `linalg/solve.cpp` 75%, `linalg/eigen.cpp` 76%,
`calculus/series.cpp` 78%. Via REPL os piores caem para `linalg/eigen.cpp`
16% (API-only) e `engine/rules.cpp` 41%.

## ROM

Sem medição nova nesta passada. Estado registrado em `docs/size_ledger.md`
(última seção §22, LTO+mold medido em dez/2026; perfil `host-embed`/
`wsl-embed`). A remoção de `pv_trim` é sub-KiB e não justifica uma rodada de
medição ROM isolada; será coberta pela próxima rodada do ledger.

## Limitações da instrumentação

- **ABI staleness**: `build-repl-cov` pré-existente (02:31) era anterior aos
  commits recentes; o adapter novo contra a lib velha produziu 66 falhas
  (segfault em `nonzero()`, `adapter_dsolve.cpp:829`) — artefato de
  desalinhamento, não do código. Reconstruir os dois lados do HEAD atual
  restaurou a paridade (11 falhas). Lição: build de cobertura nunca é
  evidência sem rebuild completo.
- `-O0` vs Release: budgets de recursão/tempo podem diferir; as 11 falhas
  idênticas indicam paridade de comportamento nos casos medidos, não prova
  geral.
- `gcovr` função-nível: 0 funções com execução 0 reportadas (funções
  inlined ou só declaradas não aparecem); o censo de mortos foi feito por
  grep de call sites (ver `UNCOVERED_CODE_INVENTORY.md`).
