# Consolidation Roadmap

> Registro unificado de pendências: `docs/PENDENCIAS.md`. Lotes R1–R6 e T0–T11 estão fechados (ver seção “Fechados” lá).

Baseline: HEAD `32b52bad` (2026-12-25). **Re-execução 2026-12-25**
(baseline `d4fb3b4a`): os lotes novos abaixo (R1–R6) nascem dos achados
SC-40…SC-46 re-verificados nesta passada. **Executados (2026-12-25, árvore de
trabalho): R1, R2, R4, R5 e R6** (build + 41/41 lib + 383/394 adapter, sem
mudança de goldens); R3 executado após decisão do dono (contrato forte). Os lotes 0–11 da campanha
original **já foram resolvidos** na campanha `TODO_CONSOLIDATION.md`
(T0–T11, baseline `ea43dac7`) como DONE/NO-ACTION com evidência — ver a
tabela de reconciliação ao final. Não re-despachar sem re-verificação
individual. Every batch is independent and reviewable; no batch
depends on a pending owner decision unless marked **DECISION-GATED**.
Global gates for every batch (from `agents.txt`):

- Build with `cmake --preset host-dev` and `cmake --preset host-embed`;
  measure ROM with the `wsl-embed` preset and `docs/size_ledger.md` §8.1
  methodology (linker map attribution, not `nm` symbol sums — they account for
  only ~28% of `.text` on this toolchain).
- Run the full `ctest` suite in both presets; embedded `contract_core` failure
  is pre-existing (`size_ledger.md` §4) and must not grow.
- Golden/corpus expectations (`ui/tests/repl_corpus/*.expect.txt`, `*.gt.txt`)
  are never edited. A golden break means the change is wrong.
- Public headers: additive-only. Internal files (`src/internal/`) are free to
  be reorganized.
- No batch may weaken a refusal: `nullopt`/`NotSupported`/`ResourceLimit`
  semantics and reason strings are preserved exactly.
- First rebuild a fresh baseline (`build/` via `host-dev` preset) — `build-gcc/`
  is stale and must not be used as evidence.

Estimated LOC savings are source-level estimates from this audit; ROM impact
must be measured per batch and reported in `docs/size_ledger.md` style.

---


## Lotes da re-execução (2026-12-25)

### Batch R1 — Duplicações byte-idênticas / triviais (P0, zero-risk) — ✅ EXECUTADO
- **Scope:** `literal_rational_of` (mover para dono único em `internal/` ou
  `core`; `equivalence.cpp` delega), `covered_kind` (extrair para
  `fn_catalog`), `horner` sobre span de `Rational` (ou justificar os dois
  containers), `collect_symbols` (dono único + adaptador de saída).
- **Dependencies:** nenhuma. **Preserve:** comportamento byte-a-byte; os
  dois `literal_rational_of` são idênticos, então a delegação é segura.
- **Characterization:** pins existentes de `equivalence` e `simplify`
  cobrem os dois lados; rodar `contract_core` + `math_algebra`.
- **Acceptance:** zero cópias restantes (grep); suíte verde sem mexer em
  goldens.

### Batch R2 — Raízes n-ésimas com dono único (P1) — ✅ EXECUTADO
- **Scope:** unificar `integer_nth_root` (`solve.cpp`, com budget) como
  dono; `vector_geometry.cpp` e `algebraic.cpp::rational_nth_root`
  delegam. Preservar o canal de ausência por budget e os guards de índice.
- **Dependencies:** Batch R1 (mesmo padrão de delegação).
- **Characterization:** pins de `solve` (raízes radicais) e
  `vector_geometry`; verificar que o chamador de `vector_geometry` não
  depende da rejeição de negativos de grau ímpar (hoje "fora do escopo" —
  se depender, preservar o guard no chamador, não no dono).
- **Acceptance:** um `integer_nth_root` e um `rational_nth_root` na base.

### Batch R3 — `provably_positive`: decisão de semântica — ✅ EXECUTADO
- **Decisão do dono (2026-12-25):** adotar o contrato forte de
  `limit_detail` (qualquer expoente racional de base positiva) também na
  impressão. Núcleo único extraído para `src/internal/positivity.hpp`
  (`provably_positive_core`); `format` delega a ele (Fn/`exp(u)` fora por
  decisão de apresentação) e `limit_detail` adiciona `exp(u)` sobre o
  núcleo (auditoria de domínio). A divergência restante é deliberada e
  localizada, não mais duas cópias com contratos divergentes.
- **Preserve:** goldens intactos (lib 44/44, adapter 396/396); ROM
  wsl-embed `embedded_min` `.text` 65.433 → 65.481 B (+48 B, stripped
  idêntico a 80.136 B).

### Batch R4 — Renomear `collect_denominators` de `trig_solve` (P2) — ✅ EXECUTADO
- **Scope:** renomear para algo como `collect_negative_power_bases` para
  parar de sugerir que é o mesmo `collect_denominators` de
  `simplify_detail` (que delega a `walk_denominators`).
- **Dependencies:** nenhuma (renomeio local).

### Batch R5 — Higiene de referências a `docs/TODO.md` inexistente (P2) — ✅ EXECUTADO
- **Scope:** 22 arquivos em `src/`/`include/` citam `docs/TODO.md`
  (inexistente; a consolidação vive em `TODO_CONSOLIDATION.md` /
  `docs/gaps.md`). Reapontar as citações para o documento vivo ou remover
  o marcador quando o fato já está provado por pin.
- **Dependencies:** nenhuma. **Acceptance:** `grep -r docs/TODO.md src include` vazio.

### Batch R6 — `eval_expression_op` em tabela de handlers (R5 da fila anterior) — ✅ EXECUTADO
- **Scope:** converter a cadeia de 74 `if (name == …)` de
  `ui/adapter/adapter_expr_ops.cpp` em tabela `nome → handler`, um handler
  por commit, preservando ordem e recusas (ver `docs/archive/refactor_repl_plan.md`).
- **Dependencies:** nenhuma. **Risk:** MEDIUM (borda de expressão inteira).
  **Acceptance:** `ctest` do adapter a cada handler; 383/394 mantido.

## Reconciliação dos lotes 0–11 da campanha original

Resolvidos em `TODO_CONSOLIDATION.md` (baseline `ea43dac7`, HEAD da
campanha `13debc84`). `[ ]` ali significa `NO-ACTION` (fechado com
evidência de leitura), não pendência. Veredito resumido por lote:

| Lote | Escopo (SC) | Veredito | Evidência |
|---|---|---|---|
| 0 | Baseline + harness de caracterização | DONE | T0.1–T0.4 (`consolidation_characterization_test.cpp`, 27 checks) |
| 1 | Cleanups mecânicos internos | DONE / NO-ACTION | T1.1 `same_var`→`expr_equal` (DONE); T1.2 `integer_literal` (NO-ACTION — dono único em `rules.cpp`); T1.3 `boundary_less` (DONE); T1.4 `rat_*`/`abs_ratio`/`pv_abs` (DONE parcial) |
| 2 | Destino de `pattern_match` | DONE (decisão tomada) | T2.1: módulo + teste + `add_test` **removidos** (~1.100 LOC); opção `SYMMATH_PATTERN_MATCH_ENABLED` mantida inerte |
| 3 | Adoção de `linear_form` | NO-ACTION | T3.1: `affine_shape` é racional-only por desenho; T3.2: `eigen`/`solve` são sistemas de matriz, já usam `rat_rref` |
| 4 | Unificação Exact-Gauss | NO-ACTION | T4.1 coberto por pins T0.4; T4.2 `mat04_*` é eliminação paramétrica (domínio distinto); T4.3 `eigen` já reusa `rat_detail` |
| 5 | Núcleo de ponto fixo | DONE (parcial por desenho) | T5.1: `src/internal/iterate.hpp` (`iterate_until_stable`) usado por `patterns` e `composition`; `rules`/`simplify` deliberadamente fora (contratos de orçamento distintos) |
| 6 | Núcleo polinomial | DONE (núcleo) | T6.1: `DensePoly` é alias de `densepoly::Dense`; `poly_divrem.hpp` é o único loop Euclidean (`poly_div` + `pv_divrem`); GCDs não fundidos (estruturas distintas) |
| 7 | Decisões de integração | NO-ACTION | T7.1 `pick_liate` já delega a `liate_rank`; T7.2 detecção de polos já é dono único; T7.3 verificação definitiva é oráculo único |
| 8 | Classificação ODE + ângulo trig | NO-ACTION | T8.1: classificadores já consomem `spec.coeffs` pré-extraídos; T8.2: `read_affine` (simbólico) ≠ `affine_shape` (racional) |
| 9 | Propriedade de `rational_to_double` | DONE (autônomo, interno) | T9.1/T9.2: duplicata estática removida; `NumericValue::to_double()` delega a `num_detail::rational_to_double` |
| 10 | Geração ESP32 + auditoria do adapter | DONE / NO-ACTION | T10.1/T10.2: `esp32/sync_nolib_ui.sh` regenera a UI de `ui/` (byte-idêntico); T10.3: checks de aridade por-op, sem ganho em helper |
| 11 | Leftovers investigate-first | DONE / NO-ACTION | T11.1 `Assumptions::has_negative` (DONE); T11.2–T11.4 NO-ACTION; T11.5 close-outs SC-04/06/16/30–32/35/36 (DONE) |

## Explicitly out of scope
- Unifying failure/status vocabularies (SC-27) — harmful.
- Merging `integrate.cpp` and `integ_detail.cpp` (SC-11) — boundary is correct.
- Unifying `CanonPoly` with `DensePoly` (SC-01) — different invariants.
- Deleting `trace` (SC-23) — measured and refused in `size_ledger.md`.
- Any public-header change beyond additive declarations.
- Editing golden/corpus data to make tests pass.
