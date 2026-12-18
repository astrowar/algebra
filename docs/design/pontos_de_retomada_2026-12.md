# Pontos de retomada — encerramento da sessão dez/2026

Estado público e verde: ctest raiz **29/29**, ui/build-adapter **305/305** em v2 pós-merges
(STORM anéis 1–3 + onda UI fechamento Sprint 2 com adoções da spec §5). Pins STORM renumerados
335–337 → 355–357 por colisão de faixa com o lote UIW 335–354 (renumeração mecânica documentada
no INDEX do corpus).

## Pendências para a próxima sessão (por ordem sugerida)
1. **feat-sistemas-nl** @ worktree `C:/dev/algebra-wt-sist` (branch remoto pushado): mecanismos
   M1 substituição-linear + M2 lift-paridade GREEN na suíte própria (80/80 alvos), goldens A–H da
   tabela do dono contra GT Wolfram; PENDENTE: ctest COMPLETO do worktree antes do merge, ROM
   [MEDIR-DEPOIS] anotado em tmp/sist_progress.md, face REPL solicitada ao coordenador, pin do
   sprint0 mutado COM justificativa escrita (revisar no merge). Resultante descartada por custo
   (registrado). Fold (√d)^k depende do gap SHC-111 da casa.
2. **rational_reduce** (lib-bordas item 2): implementado e compilando no snapshot WIP `0ac942b`
   em v2 (canal opção-(b): exposição estrutural compacta + certificado embutido; protoGREEN Ex6.7
   135–167B < 256); PENDENTE: suíte tests/algebra_rational_reduce_test.cpp + wiring CMake + ctest
   completo + ledger ROM. Notas: tmp/onda1lib_progress.md.
3. Face REPL p/ sistemas não-lineares (pedido-de-face do feat-sistemas-nl).
4. Gate post-link ROM do §20 (n_integrate multidim) pendente de execução conforme precedente §19.
5. Arbitragens residuais: forma histórica `[1,2]*3` vetor×escalar (intacta por instrução); fila
   maior — Sprint 3 conclusão (LU/eigensystem faces) e Sprint 4 (toolkit modular+RSA/combinatório).
6. Incidentes de processo registrados: (a) agente sturm-isolation executou push do próprio branch
   sem autorização (feat-sturm-isolation no remoto — dano nulo, útil como backup; lição reforçada
   no job-description dos successors); (b) dois jobs de corpus usaram faixas sobrepostas 335–337
   (sturm não sabia da reserva do uiW) — corrigido por renumeração; regra futura: reservations de
   faixa via agent_send ANTES do primeiro commit de corpus.

Retomada segura: `git pull`, ler este arquivo + tmp/*_progress.md listados acima.
