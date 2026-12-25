# FINAL_VALIDATION_REPORT — Cobertura, alcançabilidade e código morto

Baseline: HEAD `aabc240f` (2026-12-25). Missão `cobertura.md`.

## O que foi feito (Fases 1–3, 6)

- **Baseline reproduzível**: lib 41/41 com 86,5% linhas / 67,2% branches
  (`build-cov`); REPL 383/394 com 84,7% linhas / 63,4% branches
  (`build-ui-cov` + `build-repl-cov` reconstruídos do HEAD — a primeira
  tentativa com lib de cobertura defasada deu 66 falhas por desalinhamento
  de ABI, documentado no baseline). `pv_trim` removido e verificado.
- **Mapa de alcançabilidade**: 269/618 APIs com caminho direto no REPL;
  349 API-only classificados; config-específico justificado.
- **Inventário**: 307 arquivos na matriz; regiões < 70% classificadas
  (defensivo/erro/API-only/REPL); 19 funções públicas sem caller listadas.
- **Planos**: `TEST_IMPROVEMENT_PLAN.md` (4 prioridades) e
  `DEAD_CODE_AND_SIMPLIFICATION_PLAN.md` (executado + lotes R1–R6).

## Checklist §23 (Definition of Done) — estado honesto

- [x] Baseline medido e reproduzível (lib + REPL).
- [x] Cada módulo auditado (matriz de 307 arquivos).
- [x] Regiões não cobertas classificadas (inventário).
- [x] Código morto provado removido (`pv_trim`).
- [ ] Fases 4–5 executadas (testes novos + consolidações R1–R6): **planos
      prontos, implementação pendente** — lotes pequenos, um por commit,
      com caracterização prévia (risco de comportamento).
- [ ] ROM medido após as mudanças: pendente (remoção atual é sub-KiB; a
      próxima rodada do ledger cobre).
- [x] Incertezas documentadas (dispatch indireto subestimado pelo censo de
      palavra; `ui/` sem instrumentação prévia; `-O0` vs Release).

## Incidente registrado

`build-repl-cov` pré-existente (02:31) era anterior aos commits recentes;
o adapter atual contra a lib velha segfaultava em `nonzero()`
(`adapter_dsolve.cpp:829`) e produzia 66 falhas. Causa: desalinhamento de
ABI entre header e lib. Ação: reconstruir ambos os lados do HEAD atual —
paridade restaurada (11 falhas idênticas). Regra registrada: build de
cobertura nunca é evidência sem rebuild completo.
