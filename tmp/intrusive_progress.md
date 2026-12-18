# Progresso — refcontagem intrusiva do Node (F3 portabilidade, via intrusiva)

- [x] F1 probe de encaixe MEDIDO (tmp/intrusive_probe_f1{,b}.cpp): sizeof(Node)=88, buraco 4B pós-type,
      união 56B@off8, args 24B@off64; bloco atual por nó = 104 B (controle _Sp_counted 16 + Node 88);
      decisão: SIDECAR [u32 rc+pad][Node] = 96 B/nó, sizeof(Node) intocado em 88 → pin ≤88 preservado.
      Plano completo: tmp/intrusive_rc_plan.md.
- [x] Baselines embed (worktree tmp/wt-intr @696a068, build tmp/build-intr-base, MinSizeRel+EMBEDDED_*):
      libsymmath.a 3.972.314 B · symmath_api_tour.stripped 867.854 B · embedded_min.stripped 76.814 B ·
      símbolos _Sp_counted*: 146 ocorrências no archive, 72 no exe embed (nm -C).
- [ ] F2 handle IntrusivePtr + fábricas próprias (RED-first: pin estático anti-shared_ptr).
- [ ] F3 equivalência total (goldens byte-a-byte, ctest raiz+ui, DAG×200 com contagem de nós vivos,
      ninho 120, micro-bench cópia/destruição).
- [ ] F4 ganhos medidos (.text/link/nm/RAM) + docs (portabilidade §F3 EXECUTADO, size_ledger sub-seção)
      — AGUARDANDO agente irmão terminar commits dos docs dele (coordenação registrada).

Coordenação: irmão folly-vector ativo (poly_canon/integ_detail/linear_form/solve_detail + docs).
Baselines em dirs isolados (tmp/wt-intr, tmp/build-intr-base); rebuilds longos em build/ avisados por agent_send.