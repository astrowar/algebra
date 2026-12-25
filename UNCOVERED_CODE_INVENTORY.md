# UNCOVERED_CODE_INVENTORY — Cobertura, alcançabilidade e código morto

Baseline: HEAD `32b52bad` (2026-12-25). Cobertura medida com o método
corrigido do `CODE_COVERAGE_BASELINE.md` em `build-cov` (suítes da lib,
41/41) e em `ui/build-ui-cov` + `build-repl-cov` (REPL, 383/394 — as 11
falhas são as goldens pré-existentes). Classificações: **DEFENSIVO**
(só dispara em entrada inválida), **ERRO** (caminho de ausência/recusa),
**API-ONLY** (só alcançável pela API pública), **REPL** (alcançável pelo
REPL, sem teste), **MORTO?** (candidato a remoção, exige prova).

Correção de método: a primeira passada listava mais de 100 arquivos abaixo de 70% porque contava linhas não-código no denominador e somava os `.gcda` de todos os builds; com o método corrigido restam **16** arquivos.

## Arquivos com cobertura de linhas < 70% (lib-only)

| Arquivo | Lib-only | Via REPL | Classificação dominante |
|---|---|---|---|
| `src/core/trap.cpp` | 0/6=0.0% | 0/6=0.0% | DEFENSIVO/config |
| `src/internal/embedded_eh_shim.cpp` | 0/3=0.0% | 0/3=0.0% | DEFENSIVO/config |
| `src/internal/unreachable.hpp` | 0/2=0.0% | 0/2=0.0% | DEFENSIVO/config |
| `src/linalg/eigen.cpp` | 95/561=16.9% | 0/552=0.0% | API-ONLY + ERRO (priorizar) |
| `src/internal/input_guards.cpp` | 6/15=40.0% | 6/15=40.0% | API-ONLY + ERRO (priorizar) |
| `src/engine/rules.cpp` | 117/283=41.3% | 0/272=0.0% | API-ONLY + ERRO (priorizar) |
| `src/linalg/linear_programming.cpp` | 146/314=46.5% | 0/300=0.0% | API-ONLY + ERRO (priorizar) |
| `src/solver/solve.cpp` | 625/1222=51.1% | 608/1219=49.9% | API-ONLY + ERRO (priorizar) |
| `src/internal/walk.cpp` | 20/39=51.3% | 16/39=41.0% | API-ONLY + ERRO (priorizar) |
| `src/engine/term_apply.cpp` | 64/124=51.6% | 0/119=0.0% | API-ONLY + ERRO (priorizar) |
| `src/solver/cardano_detail.cpp` | 272/452=60.2% | 208/442=47.1% | API-ONLY + ERRO (priorizar) |
| `src/solver/ode_special.cpp` | 462/754=61.3% | 431/749=57.5% | API-ONLY + ERRO (priorizar) |
| `include/symmath/core/error.hpp` | 8/13=61.5% | 0/13=0.0% | API-ONLY + ERRO (priorizar) |
| `src/linalg/solve.cpp` | 531/837=63.4% | 306/815=37.5% | REPL + ERRO |
| `src/inequalities/analysis.cpp` | 246/356=69.1% | 82/345=23.8% | API-ONLY + ERRO (priorizar) |
| `src/calculus/differentiate.cpp` | 157/225=69.8% | 50/213=23.5% | API-ONLY + ERRO (priorizar) |

## Código morto confirmado

- `pv_trim` (`src/algebra/polynomial.cpp`, namespace anônimo): zero call sites — **removido** nesta missão (commit `32b52bad`); suíte `math_algebra` + `contract_core` verdes após a remoção.

## API pública sem referência interna nem no REPL (19 funções)

Diagnósticos `*_name` e helpers declarados em `include/` sem caller em árvore (re-verificado 2026-12-25: definição única, zero call sites em `src/`, `ui/`, `tests/`): `transcendent_refusal_name`, `sign_name`, `relation_verdict_name`, `combine_additive`, `constraint_sense_name`, `convergence_verdict_name`, `convergence_test_name`, `constant_policy_name`, `antiderivative_domain_name`, `hold_kind_name`, `algebraic_refusal_name`, `algebraic_order_name`, `special_function_name`, `is_special_function`, `special_function_kind`, `groebner_order_name`, `groebner_verification_name`, `default_rewrite_functors`, `matrix_negate`. Superfície pública legítima (§2 do brief); não remover — justificar e, onde barato, pin de teste. Ver `REACHABILITY_ANALYSIS.md`.

## Funções com cobertura parcial relevante

- `src/linalg/eigen.cpp` (95/561=16.9% lib-only, **0/552=0.0% via REPL**): as faces `eigenvalues`/`eigenvectors`/`charpoly` existem no REPL desde `7ea7ba83`, mas nenhum caso do corpus as invoca — a lacuna é de corpus, não de face. API-only justificado até lá; verificação só por testes de lib.
- `src/linalg/linear_programming.cpp` (146/314=46.5% lib-only, **0/300=0.0% via REPL**): idem — `lp_minimize`/`lp_maximize` existem no REPL, sem caso de corpus; simplex restrito recusa com `unsupported_constraints` (diagnóstico corrigido, capacidade ainda ausente, `docs/gaps.md` B1).
- `src/solver/ode_special.cpp` (462/754=61.3% lib-only, 431/749=57.5% via REPL): famílias especiais (Airy/Bessel/Hermite) — caminhos de recusa e parâmetros simbólicos; o dsolve exerce parte.
- `src/engine/rules.cpp` (117/283=41.3% lib-only, **0/272=0.0% via REPL**): regras de reescrita — exercidas via simplify nas suítes da lib, mas o REPL via `ctest` não as atinge (o `transform` do corpus ainda não as cobre); ramos de guarda subcobertos.
- `src/internal/walk.cpp` (20/39=51.3% lib-only, 16/39=41.0% via REPL) e `src/engine/term_apply.cpp` (64/124=51.6% lib-only, 0/119=0.0% via REPL): travessias genéricas; ramos de profundidade/orçamento subcobertos.
