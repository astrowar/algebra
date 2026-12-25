# TEST_IMPROVEMENT_PLAN — Cobertura, alcançabilidade e código morto

Baseline: HEAD `aabc240f` (2026-12-25). Missão `cobertura.md` (Fase 4 — plano;
implementação em lotes pequenos, um por commit, com `ctest` a cada um).

## Prioridade 1 — API-only de alto valor (lib)

- `src/linalg/eigen.cpp` (16% via REPL, 76% lib-only): pin de
  `eigensystem` com multiplicidade e matriz singular; hoje só exercido por
  poucas suítes. Não criar face REPL (decisão de escopo do dono) — reforçar
  testes de lib.
- `src/linalg/linear_programming.cpp` (51%): pins de recusa
  `unsupported_constraints` (B1) e de ótimo irrestrito; caminhos de fronteira
  (degenerado) subcobertos.
- `src/solver/ode_special.cpp` (61%): parâmetros simbólicos e recusas de
  Airy/Bessel/Hermite; corpus dsolve já cobre parte — faltam pins de lib
  para os ramos de parâmetro degenerado.

## Prioridade 2 — Ramos de guarda (lib)

- `src/engine/rules.cpp` (41% via REPL) e `src/internal/walk.cpp` (51% via
  REPL): pins de profundidade/orçamento de travessia e de guarda de regra.
- `src/calculus/differentiate.cpp` (70%): ramos de derivada de funções do
  catálogo com hipóteses ausentes (recusa nomeada).

## Prioridade 3 — Diagnósticos públicos sem caller

- Pins de fumaça para os 19 `*_name`/`matrix_negate`/`is_special_function`
  listados no inventário: um teste por família verificando o literal
  devolvido (barato, sem risco de comportamento).

## Prioridade 4 — REPL

- Corpus de REPL para `eigensystem`-equivalente? Só se o dono aprovar a
  face (decisão pendente). Até lá, `ui/` está em 84–89% por arquivo —
  acima do limiar; foco em `adapter_main.c` (64%: modos de saída/CLI).

## Regras

- Nenhum teste para estado impossível; nenhuma exclusão de cobertura para
  inflar % (proibido pelo §20 do brief).
- Cada lote: build + `ctest` (lib e adapter) + diff de goldens vazio.
