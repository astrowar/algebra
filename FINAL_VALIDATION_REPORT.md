# FINAL_VALIDATION_REPORT — Cobertura, alcançabilidade e código morto

Baseline: HEAD `32b52bad` (2026-12-25). Missão `cobertura.md`.

## O que foi feito (Fases 1–3, 6)

- **Baseline reproduzível**: lib 41/41 com 81,2% linhas / 63,0% branches
  (`build-cov`); REPL 383/394 com 56,1% linhas em `src/` e 84,7% em `ui/`
  (`ui/build-ui-cov` + `build-repl-cov` reconstruídos do HEAD, com `.gcda`
  apagados antes do `ctest`). `pv_trim` removido e verificado.
- **Mapa de alcançabilidade**: 349/762 nomes de API com ocorrência direta
  em `ui/` (45,8%); 413 API-only classificados; faces de autovalores/LP
  existentes mas sem caso de corpus (correção registrada em
  `REACHABILITY_ANALYSIS.md`).
- **Inventário**: 210 arquivos na matriz (`COVERAGE_AUDIT_MATRIX.md`);
  16 arquivos de `src/`+`include/` < 70% classificados (defensivo/erro/
  API-only/REPL); 19 funções públicas sem caller listadas.
- **Planos**: `TEST_IMPROVEMENT_PLAN.md` (4 prioridades) e
  `DEAD_CODE_AND_SIMPLIFICATION_PLAN.md` (executado + lotes R1–R6 — R1, R2, R4, R5 e R6 executados; R3 decision-gated).

## Checklist §23 (Definition of Done) — estado honesto

- [x] Baseline medido e reproduzível (lib + REPL).
- [x] Cada módulo auditado (matriz de 210 arquivos).
- [x] Regiões não cobertas classificadas (inventário).
- [x] Código morto provado removido (`pv_trim`).
- [x] Consolidações R1–R6 executadas (R1–R6, R3 após decisão do dono): lib 44/44, adapter 396/396.
- [x] Fase 4 de testes novos (TEST_IMPROVEMENT_PLAN P1–P4) — executada 2026-12-25: corpus `446`/`447`, P3 smoke, P1 `linalg_eigensystem` + `ode_special_degenerate`, P2 `engine_guards`, P4 `adapter_main.c` dividido em modos; goldens C (11) regenerados/atualizados via fluxo de corpus. Lib 44/44, adapter 396/396.
- [x] ROM medido (preset `wsl-embed`, metodologia §8.1): `embedded_min`
      `.text` 65.433 → 65.481 B (+48 B, R3 header-only), stripped idêntico
      a 80.136 B vs HEAD `32b52bad`.
- [x] Incertezas documentadas (dispatch indireto subestimado pelo censo de
      palavra; `ui/` sem instrumentação prévia; `-O0` vs Release).

## Incidentes registrados

1. **Busca do `gcovr`**: a primeira passada rodou `gcovr --root ..` sem
   caminho de busca explícito; o `gcovr` varreu a raiz do projeto e somou
   os `.gcda` de todos os builds no mesmo relatório, e os denominadores
   incluíam linhas não-código. Resultado: "lib 86,5% / REPL 84,7%" e
   matrizes com percentuais irreprodutíveis (ex.: `eigen.cpp` 52% vs 16,9%
   medido limpo). Corrigido na re-medição: busca restrita ao build
   (`gcovr -r <pai> .` dentro de cada build), `.gcda` apagados antes do
   `ctest`, linhas não-código excluídas. Os números atuais vivem só em
   `CODE_COVERAGE_BASELINE.md` e derivados dele.
2. **`build-repl-cov` pré-existente (02:31)** era anterior aos commits
   recentes; o adapter atual contra a lib velha segfaultava em `nonzero()`
   (`adapter_dsolve.cpp:829`) e produzia 66 falhas. Causa: desalinhamento
   de ABI entre header e lib. Ação: reconstruir ambos os lados do HEAD
   atual — paridade restaurada (11 falhas idênticas). Regra registrada:
   build de cobertura nunca é evidência sem rebuild completo.
