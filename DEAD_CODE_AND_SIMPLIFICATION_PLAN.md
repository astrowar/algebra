# DEAD_CODE_AND_SIMPLIFICATION_PLAN — Cobertura, alcançabilidade e código morto

> Registro unificado de pendências: `docs/PENDENCIAS.md`. Nada aberto aqui (execução e justificativas de não-execução abaixo).

Baseline: HEAD `32b52bad` (2026-12-25). Missão `cobertura.md` (Fase 5 — plano).

## Executado nesta missão

- **`pv_trim` removido** (`src/algebra/polynomial.cpp`): namespace anônimo,
  zero call sites (censo de 1.814 definições em `src/`). Verificado:
  `math_algebra` + `contract_core` verdes após a remoção.

## Não executar (justificado)

- 19 funções públicas sem caller em árvore: superfície pública legítima;
  remover quebra additive-only. Pin de fumaça (Prioridade 3 do plano de
  testes) em vez de remoção.
- `src/core/trap.cpp`, `embedded_eh_shim.cpp`, `unreachable.hpp` (0%):
  defensivo/configuração — manter.
- `fold_pow` ×3, `subst_node`/`scale_by`/`eval_at`/`exact_power` ×2:
  contratos distintos, exceções justificadas (ver `MATHEMATICAL_OWNERSHIP.md` §2).

## Simplificações consolidadas (de `correcao.md`, lotes R1–R6)

Lotes da re-execução. **Executados em 2026-12-25** (lib 44/44, adapter 396/396): R1, R2, R3, R4, R5, R6
(`literal_rational_of` ×2, `integer_nth_root` ×2, `rational_nth_root` ×2,
`covered_kind` ×2, `collect_denominators` de `trig_solve` vs
`simplify_detail`, 29 citações a `docs/TODO.md`, 74 `if (name == …)` no
adapter — duplicações/chain removidas):

- R1: `literal_rational_of` byte-idêntico (SC-41), `covered_kind` (SC-42),
  `horner` (SC-43), `collect_symbols` (SC-44).
- R2: `integer_nth_root`/`rational_nth_root` com dono único (SC-40).
- R3: `provably_positive` — núcleo único em `internal/positivity.hpp`, contrato forte (SC-45).
- R4: renomear `collect_denominators` de `trig_solve` (SC-46).
- R5: referências a `docs/TODO.md` inexistente (22 arquivos).
- R6: `eval_expression_op` em tabela de handlers.

Nenhuma fusão de comportamento sensível foi executada nesta missão: a
cobertura (§23 DoD) exige caracterização prévia, e os lotes acima já têm
aceitação definida no roadmap.

## Lotes 0–11 da campanha original

Já resolvidos como DONE/NO-ACTION na campanha `TODO_CONSOLIDATION.md`
(T0–T11, baseline `ea43dac7`) — ver a tabela de reconciliação em
`CONSOLIDATION_ROADMAP.md` e no topo do `SEMANTIC_CONSOLIDATION_AUDIT.md`.
Não re-despachar sem re-verificação individual.
