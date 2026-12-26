# TEST_IMPROVEMENT_PLAN — Cobertura, alcançabilidade e código morto

> Registro unificado de pendências: `docs/PENDENCIAS.md` (T-01, T-02, T-09). O resto está executado.

Baseline: HEAD `32b52bad` (2026-12-25). Missão `cobertura.md` (Fase 4 — plano;
implementação em lotes pequenos, um por commit, com `ctest` a cada um).
Percentuais: `CODE_COVERAGE_BASELINE.md` (método corrigido).

## Prioridade 1 — API-only de alto valor (lib + corpus)

- `src/linalg/eigen.cpp` (16,9% lib-only, **0,0% via REPL `ctest`**) — corpus
  ✅: casos `446_eigen_charpoly` (multiplicidade de Jordan, não-quadrada,
  recusas nomeadas). Pins de lib ✅: `tests/linalg_eigensystem_test.cpp`
  (zero/rank-1/nilpotente/Jordan, verificação por substituição A·v == λ·v,
  recusas não-quadrada/0×0).
- `src/linalg/linear_programming.cpp` (46,5% lib-only, **0,0% via REPL
  `ctest`**) — corpus ✅: caso `447_lp_minimize_maximize` (`at_least`/`at_most`,
  recusa `lp_senses_dim_mismatch`). Restam pins de recusa
  `unsupported_constraints` (B1) e de ótimo irrestrito; caminhos de
  fronteira (degenerado) subcobertos.
- `src/solver/ode_special.cpp` (61,3% lib-only, 57,4% via REPL): parâmetros
  simbólicos e recusas de Airy/Bessel/Hermite; corpus dsolve já cobre
  parte — pins de lib ✅: `tests/ode_special_degenerate_test.cpp` (portas
  de parâmetro/qx/coeffs, Airy degenerado, quantização de Hermite,
  fábricas degeneradas).

## Prioridade 2 — Ramos de guarda (lib)

- `src/engine/rules.cpp` (41,3% lib-only, **0,0% via REPL `ctest`**) e
  `src/internal/walk.cpp` (51,3% lib-only, 41,0% via REPL): pins ✅ em
  `tests/engine_guards_test.cpp` (tetos de iteração/nós/memória, ciclo,
  regra vazia; LevelSpec profundidade/include_self/nulo/pos-ordem).
- `src/calculus/differentiate.cpp` (69,8% lib-only): pins ✅ no mesmo
  `engine_guards_test.cpp` (ordem negativa nomeada, |x| sem hipótese,
  Gamma sem regra, derive_vector bloqueado).

## Prioridade 3 — Diagnósticos públicos sem caller

- ✅ Pins de fumaça executados: `tests/public_diagnostics_smoke_test.cpp`
  (ctest `public_diagnostics_smoke`, 28 verificações) cobre os 19 nomes.

## Prioridade 4 — REPL

- **Face `eigensystem` no REPL: DECISÃO RESOLVIDA** (`7ea7ba83`:
  `eigenvalues`/`eigenvectors`/`charpoly`/`lp_minimize`/`lp_maximize`).
  Resta só o corpus (Prioridade 1).
- `ui/` está em 84,7% via `ctest` (acima do limiar); foco em
  `adapter_main.c` (modos de saída/CLI) e nas faces novas sem corpus
  (`groebner`, `roots_system`, `ndsolve`, `ode_series`, `logistic`,
  `transform` — verificar caso a caso no corpus).
  `adapter_main.c` ✅: `main` dividido em `run_c_mode`/`run_script_file`/
  `run_selftest`/`run_doctor`/`run_repl` + dispatch fino, comportamento
  idêntico (adapter 396/396).

## Regras

- Nenhum teste para estado impossível; nenhuma exclusão de cobertura para
  inflar % (proibido pelo §20 do brief).
- Cada lote: build + `ctest` (lib e adapter) + diff de goldens vazio.
