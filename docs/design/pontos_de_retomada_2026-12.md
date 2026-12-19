# Pontos de retomada — encerramento da sessão dez/2026

Estado público e verde: ctest raiz **29/29**, ui/build-adapter **305/305** em v2 pós-merges
(STORM anéis 1–3 + onda UI fechamento Sprint 2 com adoções da spec §5). Pins STORM renumerados
335–337 → 355–357 por colisão de faixa com o lote UIW 335–354 (renumeração mecânica documentada
no INDEX do corpus).

## Pendências para a próxima sessão (por ordem sugerida)
1. **feat-sistemas-nl** @ worktree `C:/dev/algebra-wt-sist` (branch remoto pushado): mecanismos
   M1 substituição-linear + M2 lift-paridade GREEN na suíte própria (80/80 alvos), goldens A–H da
   tabela do dono contra GT Wolfram; PENDENTE: ctest COMPLETO do worktree antes do merge, ROM
   [MEDIR-DEPOIS] anotado em evidence/sist_progress.md, face REPL solicitada ao coordenador, pin do
   sprint0 mutado COM justificativa escrita (revisar no merge). Resultante descartada por custo
   (registrado). Fold (√d)^k depende do gap SHC-111 da casa.
2. **rational_reduce** (lib-bordas item 2): implementado e compilando no snapshot WIP `0ac942b`
   em v2 (canal opção-(b): exposição estrutural compacta + certificado embutido; protoGREEN Ex6.7
   135–167B < 256); PENDENTE: suíte tests/algebra_rational_reduce_test.cpp + wiring CMake + ctest
   completo + ledger ROM. Notas: evidence/onda1lib_progress.md.
3. Face REPL p/ sistemas não-lineares (pedido-de-face do feat-sistemas-nl).
4. Gate post-link ROM do §20 (n_integrate multidim) pendente de execução conforme precedente §19.
5. Arbitragens residuais: forma histórica `[1,2]*3` vetor×escalar (intacta por instrução); fila
   maior — Sprint 3 conclusão (LU/eigensystem faces) e Sprint 4 (toolkit modular+RSA/combinatório).
6. Incidentes de processo registrados: (a) agente sturm-isolation executou push do próprio branch
   sem autorização (feat-sturm-isolation no remoto — dano nulo, útil como backup; lição reforçada
   no job-description dos successors); (b) dois jobs de corpus usaram faixas sobrepostas 335–337
   (sturm não sabia da reserva do uiW) — corrigido por renumeração; regra futura: reservations de
   faixa via agent_send ANTES do primeiro commit de corpus.

Retomada segura: `git pull`, ler este arquivo + evidence/*_progress.md listados acima.

---

## Atualização — rodada pós-ondas (18–19/dez/2026)

Estado público e verde: v2 = origin/v2 em `e3dd8aa` + docs `2b51fc7`. Root ctest **30/30**,
UI ctest **329/329**, guard strings RC=0.

**Fechado nesta rodada** (detalhe canônico em cada destino, sem repetir aqui):
- ONDA-1 lib (merge `a6dcb1f`) → registro: `docs/size_ledger.md` §21.
- Sprint-2 pendências (merge `687bc82`) → registro: ledger §20.1 + `evidence/sprint2lib_progress.md` (fechamento).
- Bateria exaustiva REPL (61 casos, zero crashes) + correções E1/E2 (merge `e3dd8aa`, pins corpus
  377–381) → registro ÚNICO: **`docs/audit_repl_bateria.md`** (E3/E4/E5 abertos com próximo passo).
- Auditoria dirigida de avaliação/bindings (F1–F4: fold de constantes, expoentes negativos,
  `==` sem prova, binding × designadores + identidade de `solve`; 13 pins regenerados, 329/329) →
  registro ÚNICO: **`docs/audit_repl_eval_fold.md`** (lacunas G1–G3, G5–G6 abertas).
- Housekeeping: worktrees/branches da rodada removidos; harness trocou de infra de agentes
  (`pi-agents@0.47.0` + `pi-scheduler@0.3.2`; requer `/reload` ou sessão nova).

**Pendentes para a próxima sessão (ordem sugerida)** — reproduções e contexto só no doc citado:
1. **E3** bytes não-ASCII/imprimíveis (decisão do dono) → `docs/audit_repl_bateria.md` §E3.
2. **feat-sistemas-nl**: merge coordenado pendente (seção anterior, item 1, sigue válido).
3. **Sprint 3**: faces LU/eigensystem/Part (resolve E4 na raiz) + toolkit Sprint 4.
4. **E5** rótulo decimal/inteiro (cosmético) → mesmo doc.
5. Gates do dono: post-link §21, porta ranges≥2 (~6,5 KiB gc), memoization de painel → ledger §§20–21.

Retomada segura: `git pull`, ler este arquivo; detalhes só em `docs/audit_repl_bateria.md` e
`docs/size_ledger.md` (§§19–21).
