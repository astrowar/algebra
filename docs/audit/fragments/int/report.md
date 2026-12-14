# Relatório executivo — AUDITORIA-ATALHOS / FRENTE INTEGRAIS (worker shc-int)

Commit auditado: 467de06 (worktree descartável C:/dev/algebra-shc-int, detached; base verde 37/37 ctest).
Método: probe JSONL próprio (94 casos, 10 famílias) + verificador independente adaptado de
tools/audit/verify_calculus.py (mpmath dps=60; FTC numérica quad(f) vs F(b)−F(a), 13 pares/caso;
self-test exercita claims certas E erradas antes de qualquer veredito). Ablação/mutação com
rebuild no worktree, patches salvos e restauração verificada (md5 baseline idêntico + ctest 37/37).

## Placar global: **ZERO S1, ZERO S2** na frente integrais
94 casos: 66 OK verificados · 8 OK-ABSENT (ausência esperada) · 11 ABSENCE-RECORDED (gaps mapeados)
· 2 Divergent pins · 1 PV declarado · 2 STRUCTURAL (O(...) contratual) · 0 WRONG.

| Card | Veredito | Severidade |
|---|---|---|
| SHC-INT-01 catálogo linhas GENÉRICA×FORMA-CASED | catalogado | OK |
| SHC-INT-02 oráculo anti-fabricação (MUT-1: 0 WRONG publicado) | defense works | OK |
| SHC-INT-03 fold_sum = regra geral declarada, sem tabela implícita | generalization real | OK |
| SHC-INT-04 parciais paramétricas: sqrt(Symbol) inexistente → disc=b² não fecha (LR-06/07, PQ-01/04/05) | gap instance/borda | **S3** |
| SHC-INT-05 oráculo compartilha camada de fusão canônica (fragilidade futura) | architectural note | **S4** |
| SHC-INT-06 leis a^m·a^n / torres: sombreamento de ramo analisado e sound sob log principal | provado+numeric | OK |
| SHC-INT-07 LIATE determinístico; empate⇒nullopt (:645); md5 idêntico 2 execuções | OK | OK |
| SHC-INT-08 definidas: pinos CAL-001 Divergent/PV verdes; FTC exige valor dobra-racional (DFN-03/05) | gap completo | S5 (+OK pins) |
| SHC-INT-09 INT-05/INT-06 AGUARDA-ESCOPO confirmados; gaps L8 declarados no código mantidos | mapa backlog | S5 |
| SHC-INT-10 closure órbita+Gauss genuinamente genérica (CL-01..06 corretos) | OK | OK |
| INT-002/003 (no failures_int.jsonl): definite racional-only; dispatch sem fold prévio (e^x·e⁻ˣ unevaluated), 3√x+√x não funde, O(x)+O(x²) sem absorção | completude | S5 |

## Variantes rodadas
- 94 probes base (18 fold direto + 76 end-to-end/integrais-definidas); 13 pares amostrais por caso
  (racionais, incluindo negativos e >polos) → ~1.100 avaliações independentes de FTC.
- MUT-1 (row_power divisor sabotado): 6 flips Closed→Ausência, 0 WRONG; restore + rebuild + md5 ok.
- ABL-1 (merge_same_base_powers removido): 2 flips para ausência (LR-05, PC-14), 0 WRONG; restore ok.
- Self-test do verificador: 4/4 (detecta claim certa/rejeita errada em FTC e fold).

## TOP-3 técnicas gerais ausentes (impacto / redução-de-código / risco)
1. **Caso-base Symbol em symbolic_square_root + rota paramétrica completa de parciais**
   (impacto ALTO: destrava toda família (Mx+N)/(Ax²+Bx+C) simbólica — LR-06/07/PQ-01/04/05;
   redução de código: MÉDIA — a máquina r± já existe, falta √(E²) sobre átomos com hipótese
   honesta/nonzero; risco BAIXO — oráculo confirma cada proposta).
2. **Substituição simbólica genérica com jacobiano (framework INT-05/N2)** — Weierstrass,
   racionalizadora u=√x (SR-29/66/67); impacto MÉDIO-ALTO (seções inteiras da tabela real);
   redução de código ALTA quando landear (uma infra serve N famílias); risco MÉDIO (canal de
   conditions+substituição já apontado como pré-requisito compartilhado com solver/SLD-06).
3. **Definida com bordas transcendenciais / avaliação simbólica de F(b)−F(a)** (integra_definite
   hoje exige dobra racional): impacto MÉDIO (toda definida log/trig/√ indisponível publicamente);
   redução BAIXA-MÉDIA (canal value símbolo já existe no resultado); risco BAIXO — mas requer
   engine de limites para convergência (XDO-03 declarado).

Artefatos: .szwork/shc-int/{int_probe.cpp,int_probe.jsonl,int_verdicts.jsonl,verify_int.py,
cards.md,failures_int.jsonl,mut1_row_power_sabotage.patch,abl1_no_merge_same_base.patch,
int_probe_{mut1,abl1}.{jsonl},int_verdicts_{mut1,abl1}.jsonl,int_tally*.txt}.
Git: nenhuma escrita; working tree limpo exceto .szwork/ (untracked); patches de ablação salvos
e produto RESTAURADO (ctest 37/37 pós-restauração).