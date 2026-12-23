# folly F2b — progresso da missão (agente folly-vec)

## Estado
- Fase A: DECIDIDA — vendorizar folly/container/small_vector.h (SBO real). tmp/folly_vector_decision.md.
  Facts corrigidos do briefing: FBVector.h NO HEAD tem deps folly/*; Dynamic.h mora em folly/json/ (JSON, irrelevante); SmallObject.h NÃO EXISTE no HEAD b25e572.
- Fase B: COMMITADA (696a068) — src/internal/folly_vec.hpp portado+adaptado; probe tmp/symvec_probe.cpp OK vs std::vector (inclui caso não-trivial/spill/insert-meio); check_internal_strings verde. Sanitizers indisponíveis no MinGW (registrado).
- Fase C: COMMITADA (18aaf6d) — sítios substituídos:
  * poly_canon.cpp: canon_polynomial Add/Mul (terms/factors), PowGroup::slots (size_t,4), groups (PowGroup,2); sum_poly/product_poly templatizados (range-for puro)
  * integ_detail.cpp: read_poly children, tally_product factors
  * solve_detail.cpp: read_x_term factors, is_zero_term factors, read_product_monomials factors, read_poly_monomials parts
  * linear_form.cpp: is_zero_term_local factors, decompose Mul factors
  * poly_canon.hpp: canon_flatten template-overload p/ contêineres + include folly_vec
  Goldens byte-idênticos (harness alloc_bench + f2b_probe dirigido); ctest raiz 25/25 + ui 25/25.
- Fase D (ROM): MEDIDO em builds isolados embed (§10.1) tmp/build-folly/{before@696a068, after} —
  resultado REGRESSIVO: pós-link +1.536…+3.072 B por binário classe-tour; .text TU +880…+1.344 B cada;
  extern-template ROM-02 aplicado NÃO recuperou (pós-link idêntico). Decisão pela disciplina da casa
  (política flash-prime §10.1 + lição ROM-04): REVERTER C+D-experimental, documentar com dados,
  arbitragem final fica com o dono (churn+ vs flash−).
  CAVEAT de medição: o build 'after' usou a árvore principal durante edição ativa do agent-2
  (F3 IntrusivePtr) — números a serem CONFIRMADOS em worktree isolado do estado final antes do
  commit dos docs (coordenação enviada por agent_send).

## Números medidos (host proxy, harness tmp/alloc_bench.cpp; antes→depois grupo C)
| Workload | alocs ant → dep | churn_B ant → dep |
|---|---|---|
| W_expand_n192 | 208512 → 208510 | 3.928.851 → 3.928.803 |
| W_expand_n384 | 878009 → 878007 | 26.449.596 → 26.449.548 |
| W_ode_lin2_familia | 10103 → 9793 (−310) | 400.769 → 390.065 (−10.704) |
| W_integrate_racional | 3485 → 3413 (−72) | 144.581 → 142.349 (−2.232) |
| W_factor_grau5 | 495 → 480 (−15) | 31.511 → 31.111 |
| W_simplify_racional | 802 → 774 (−28) | 37.245 → 36.517 |
| W_roots_grau10 | 3457117 → 3457090 | 41.145.726 → 41.144.798 |
TOTAL harness: −130.456 alocs (−2,8%). Probe dirigido f2b_probe: S_integrate_sqrt −20 alocs/−480 B; demais workloads dirigidOS sem delta nos sítios (caminhos densos cardano não passam pelos sítios tocados).

## ROM medido (embed §10.1; before@696a068 worktree isolado vs after árvore principal — PENDENTE confirmação isolada)
stripped exes: demo_integral_quadrature +2048 · demo_solve_verify +2048 · quartic +2048 · api_tour +2560 · contract_core +2560/+3072 · physics/wolfram +1536 · ode_adaptive/embedded_min 0.
Obj .text+.rdata+.data (symmath.dir): poly_canon 48544→49760/49888 · integ_detail 58928→59984/60240 · solve_detail 21760→22656/22848 · linear_form 4608→5296/5488 · folly_vec.cpp (instância única, tentativa extern-template) +8480 · LIB TOTAL 1.057.792→1.070.128 (+12.336 fonte; gc-sections absorve até +3 KB pós-link).

## RESOLUÇÃO
Grupo D commitado (dee5720 + correção 3e3e3f0): revert C+D-experimental [REVERTIDO-MEDIDO]; confirmação ISOLADA worktree limpo @dee5720 = Δ0B nos 10 binários embed + lib total; ctest raiz 25/25 verde no estado consolidado final (F3 agent-2 + meu revert); docs size_ledger §15 + portabilidade §3 atualizados com números reais; agent-2 notificado (docs liberados).

## Pendências antigas (concluídas)
1. AGUARDAR agent-2 (árvore quebrou com edição IntrusivePtr em andamento) para: rebuild+ctest finais, commit grupo D (revert+docs), re-medição ROM isolada.
2. Docs a atualizar no commit D: size_ledger nova §15 (tabela acima, estilo §14, separando fonte vs pós-link — lição ROM-04) + portabilidade_stdcpp §3 F2b marcado EXECUTADO-MEDIDO-REVERTIDO com números reais no lugar de [MEDIR-DEPOIS].
3. folly_vec.hpp PERMANECE (artefato fase B, zero custo quando não instanciado) como base para arbitragem futura do dono.