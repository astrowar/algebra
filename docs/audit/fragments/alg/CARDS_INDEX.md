# Índice ficha ↔ registro do fragmento — frente shc-alg

Complemento de `RESUMO_EXECUTIVO.md` (que já estava completo). Serve para a consolidação do
relatório-mestre (`docs/audit/shortcut_masking_report.md` §2 fichas e §8 anexo A) sem ambiguidade:
as **fichas** usam `SHC-ALG-NN`, o **fragmento** `failures_alg.jsonl` usa `ALG-NNN`. Nada foi
renomeado nem reescrito; este arquivo é somente índice.

| Ficha | Registro(s) no fragmento | Severidade | Atalho auditado (file:line @467de06) | Veredito da semente |
|---|---|---|---|---|
| `cards/SHC-ALG-01.md` | `ALG-006` (itens collect) | OK (+S5 mapa) | `src/algebra/polynomial.cpp` `collected_term`/`collect_powers`/`pv_split` (lote 35eaba5) | semente (iii-a): **REFUTADO** — regra genérica (coef K simbólicos, fusão, átomos opacos); Laurent/O(x)^k = ausências nomeadas honestas |
| `cards/SHC-ALG-02.md` | **`ALG-001`** | **S1** (+ componente docs/golden separado) | `src/algebra/rational.cpp` `proper_part()` ~l.305-318 (quociente de `canon_poly_div` descartado antes de `partial_fractions` ~l.299-302) | sementes (iii-b): fallback-Q **genérico** (provado por `ablation_2_apart_qfactor.patch`); div vs pow irrelevante; mas Q(x)some sob SUCESSO em frações impróprias |
| `cards/SHC-ALG-03.md` | `ALG-006` (itens trig_reduce) | OK (+S3/S5) | `src/algebra/trigonometric.cpp` `recombine_sums` ~l.175 | semente (iii-c): **REFUTADO** — normalização polinomial geral sobre átomos (4 sinais, hiperbólicos, coef≠±1, 3 termos, ângulo composto) |
| `cards/SHC-ALG-04.md` | `ALG-005` (+contribuição a `ALG-006`) | OK + **S3** | `src/internal/trig_identities.cpp:783-807` tabela de sinais; ablação `ablation_1_collapse.patch` | semente (vi-b): pins EQU-001/EQU-HYP fixed-verified honestos; tabela é o ÚNICO fornecedor da síntese angle-duplo; `2sen²x ≡ 1−cos2x` FALSE mesmo com ela |
| `cards/SHC-ALG-05.md` | `ALG-002` | S3 | `src/internal/trig_identities.cpp:879-881` (guard compara contagem pós-flatten vs args não-flat) + `simplify.cpp ~l.246-260` candidatas single-shot | achado da varredura vizinha: colapso piragráfico morto em somas ≥3 termos construídas por operador |
| `cards/SHC-ALG-06.md` | `ALG-004` (+ item engine de `ALG-006`) | S4 (+S5 drift) | `src/engine/rules.cpp:121-142` `reciprocal_cancel_rule`; π-table paralela `trig_identities.cpp:134-160` | semente (v): **ORDEM-DE-IF REFUTADA** (gemeos permutados confluentes 9/9 forward==reverse); fragilidade real = shape-dependência (Mul aninhado nunca cancela) |
| `cards/SHC-ALG-07.md` | `ALG-003` | S2-candidato (triagem humana) | rule sets "identidades seguras" × `core/equivalence` D01/D04/F4d/F6e-f; `rules.cpp kMulZero/kReciprocalCancel/kPowZero` | sementes (v-b/v): transform publica `0·(1/x)→0`, `x·x⁻¹→1`, `0⁰→1` que `equivalent()` RECUSA |

Cobertura reversa (fragmento → fichas): `ALG-001`→02 · `ALG-002`→05(+04) · `ALG-003`→07 ·
`ALG-004`→06 · `ALG-005`→04 · `ALG-006`→01/03/04/06 (mapa agregado de ausências S5, sem ficha
dedicada própria por design).

## Re-execução das evidências nesta retomada (sem refazer probes)

- `python verify_shc.py` roda sobre os JSONL já gravados: self-test (controles negativos N1/N2)
  **corretamente refutado** ⇒ verificador não é mudo; claims **12/13 PASS**. O FAIL único é
  proposital: **C8 confirma `ALG-001` (S1)** — saída 0.738095… vs original 1.738095… em x=4
  (diff EXATO = 1 = Q(x), mpmath dps=60).
- Worktree `C:/dev/algebra-shc-alg` permanece limpa: `git status --short` = só `?? .szwork/`;
  as duas ablações foram revertidas byte-a-byte (cópias `rational.cpp.bak`,
  `trig_identities.cpp.bak`) e os patches ficam como evidência (`ablation_1_collapse.patch`,
  `ablation_2_apart_qfactor.patch`) — nenhum commit de patch.
- Todos os 9 JSONL da frente são UTF-8 válidos (diferente dos `verdicts_*` de shc-lim, corrigido lá
  por cópias `_utf8`).

## Bloqueios

**Nenhum item BLOQUEADO nesta frente.**