# Progresso — refcontagem intrusiva do Node (F3 portabilidade, via intrusiva) — FECHADO

- [x] F1 probe de encaixe MEDIDO (evidence/intrusive_probe_f1{,b}.cpp): sizeof(Node)=88, buraco 4B pós-type,
      união 56B@off8, args 24B@off64; bloco atual por nó = 104 B (controle _Sp_counted 16 + Node 88);
      decisão: SIDECAR [u32 rc+pad][Node] = 96 B/nó, sizeof(Node) intocado em 88 → pin ≤88 preservado.
      Plano completo: evidence/intrusive_rc_plan.md. (commit a9d216a)
- [x] Baselines embed (worktree evidence/wt-intr @696a068, build evidence/build-intr-base):
      libsymmath.a 3.972.314 B · symmath_api_tour.stripped 867.854 B · embedded_min.stripped 76.814 B ·
      símbolos shared_ptr-family: 166 occ archive / 72 occ exe embed.
- [x] F2 handle IntrusivePtr + fábricas próprias (commit ec65bc5). RED-first medido: pins
      [INTRUSIVE-RC] falharam antes (rc=1, "2 falhas") e passaram depois (76 verificações, 0 falhas).
- [x] F3 equivalência total: ctest raiz 25/25 + ui 131/131 verdes; goldens byte-idênticos exceto o
      custo DECLARADO estimate_footprint (modelo 16→8 B/nó — atualização prevista); DAG×200 e
      ninho-120 com saldo-de-heap-vivo sem drift (alloc_stress 624 verificações, 0 falhas);
      micro-bench cópia+destruição −37% (846→532 ns), pico harness −13%.
- [x] F4 ganhos medidos (builds isolados evidence/build-intr-after ↔ base): lib −40.092 B;
      api_tour.stripped −7.168 B; embedded_min.stripped −512 B (saída byte-idêntica);
      símbolos _Sp_counted família: archive 166→0, exe embed 72→0; churn/pico/tempo em
      docs/size_ledger.md §16 + docs/portabilidade_stdcpp.md §3-F3 EXECUTADO.
- Descoberta registrada (anti-bloqueio): a destruição NÃO revelou ciclo — AST acíclica por
  construção confirmada empiricamente (rc chega a zero em todos os nós no saldo-vivo ×200 rounds;
  nada que shared_ptr mascarava existia). Dreno iterativo QV2 existente cobriu o ninho-120 sem
  necessidade de fila heap nova.
- Pendências honestas: PatternPtr ainda DECLARA shared_ptr na superfície pública (nunca instanciado
  na lib — registrado como resíduo p/ F4 do plano); pool/slab R2 segue ADIADO pelo dono.