# SHC-SLV-02 — SLVF-002 · S4 (fragilidade-de-representação) · slope na forma divisão recusa no folder afim

| Campo | Valor |
|---|---|
| Atalho | `trig_affine_folder` (sub-lote C): leitura de coeficiente por `try_rational()` por filho |
| File:line | `src/solver/trig_solve.cpp:157-168` (`linear_coefficient`: filhos não-Rational ⇒ nullopt); canon emite divisão como `mul(x,pow(2,-1))` (CONS-01) e `pow(q,-1)` numérico NÃO é folded em Rational antes da leitura |
| Evidência | `iso_probe.cpp`: P1 `sin(x/2)=1/2` → NotSupported; P2 `sin(x*(1/2))=1/2` → Complete(2) — MESMA matemática, representações Canonicamente equivalentes pós-construção divergem. P3/P6 (div+offset) recusam; P4/P5 (mul+offset) fecham |
| Julgamento | Ausência HONESTA (nada errado publicado). Classificado **S4** (não S3): gatilho sensível à representação de entrada ambas construíveis via API pública (`operator/` vs `rational()`), inconsistência visível ao consumidor |
| Contorno parcial | c=0 escapa via sub-lote D (`read_symbolic_linear` aceita qualquer fator): FU-01 `sin(x/2)=0`→Complete rede 2πk verificada numericamente OK; FU-06 `sin(√2·x)=0`→Complete rede πk/√2 OK (demonstra que D não exige a∈Q para zeros) |
| Severidade | S4 |
| Proposal-if-any | Fold de potências numéricas concretas (`pow(Rational,negativo)`→Rational) na camada de leitura de coeficientes (antes de `linear_coefficient`), ou tratar `negative_power_of` de base racional em `linear_coefficient` espelhando `collect_denominators` (:353/:373) |

Repro: `.szwork/shc-slv/{slv_followup_probe.cpp,cases_followup.jsonl,iso_probe.cpp,iso_out.txt}` @467de06.
