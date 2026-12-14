# SHC-SLV-01 — SLVF-001 · S1 WRONG (false-Complete) · captura de binder nas dobras trig mono/afim

| Campo | Valor |
|---|---|
| Atalho | Famílias trig n∈ℤ (sub-lotes B/C, commits 884773c/16a2c67) — geradores com `symbol("k")` FIXO |
| File:line (falta de guarda) | `src/solver/trig_solve.cpp:115` (`gated_family`: `integer(symbol("k"))`), `:252` (mono shift `pi()*symbol("k")` / `2π·k`), `:277` (afim `number(2)*pi()*symbol("k")`) |
| File:line (contraste — guarda EXISTS) | `trig_solve.cpp:332` `fresh_parameter()` (tenta 'k', fallback 'n', recusa se capturado) consumida em `:429` (`trig_zeros_folder`, sub-lote D) |
| Hipótese semente (iv) | "família completa ou gatilho estreito?" → resposta: **gatilho estreito E, quando dispara com incógnita=='k', publicação ERRADA** |
| Veredito | VALIDADO (defeito real). Disparo: incógnita nomeada literalmente `k` + dobra mono/afim (B/C). B/C não compartilham a guarda de binder de D |
| Evidência dinâmica | `slv_trig_probe.cpp` KN-02/03/04 (@467de06): `sin(k)=0`→complete `{k=2πk, k=π+2πk}`; ponto-fixo gerador2 `π/(1−2π)`≈−0.594639875554 resíduo `\|sin\|=0.56021≠0`; `sin(2k)=1/2` ponto-fixo −0.12224518391 resíduo 0.742062≠0; solução verdadeira k=π perdida sob status Complete. mpmath dps=60 (`kn_capture_check.py`, self-test anti-mudo primeiro) |
| Evidência ablação | `ablation_trig_dispatch.patch` (dispatch `solve.cpp:541` comentado): KN-02/03 → branch-limited vazio, KN-04 → NotSupported ⇒ sem a família é AUSÊNCIA HONESTA; a família estreita mascara a lacuna quando dispara |
| Cobertura ausente (S3 componente) | goldens `tests/modules/solver_solve_test.cpp:635/:895` pinna só incógnita x; `:937` usa unknown=k mas VIA sub-lote D (guardado). Nenhum golden exercises mono/afim com unknown=='k' |
| Severidade | **S1** (raiz errada publicada sob Complete — §7: interrupt imediato enviado ao despachante em conforme) |
| Proposal-if-any | Generalizar `fresh_parameter` (:332) para as dobras B/C: parâmetro da rede escolhido com guarda de captura ANTES de montar geradores/conditions; golden de regressão `solve(sin(k)=0,{k})`→rede com param fresco |

Repro: `.szwork/shc-slv/{slv_trig_probe.cpp, cases_467de06.jsonl, kn_capture_check.py, kn_capture_evidence.jsonl, ablation_trig_dispatch.patch}` build `.szwork/build-slv` (Debug, SYMMATH_ALLOW_EXCEPTIONS=ON) @467de06.