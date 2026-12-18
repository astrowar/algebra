# SPRINT-2 remainder na LIB — progresso (anti-bloqueio do dono)

Missão: itens P1 do roadmap `docs/design/repl_roadmap.md` que NÃO são face pura:
(1) `integrate_iterated` ranges-lista/E6-superfície; (2) `n_integrate` multidimensional.

## Estado inicial MEDIDO (tmp/s2lib_probe.cpp + tmp/s2lib_measure_before*.txt)
- E6 simbólico (specs N2 §2 mediram 3 lacunas de SUPERFÍCIE — todas em ui/, fora deste território):
  * {x,0,1},{y,0,x} f=x·y ⇒ Closed 1/8 ✓ (motor pronto, superfície pública OK);
  * profundidade 3 encadeada ⇒ Closed 1/4 ✓; borda π ⇒ Closed 2 ✓; lista vazia ⇒ recusa InvalidArgument ✓;
    ordem invertida ⇒ ConditionalUnchecked + iter_range_inverted ✓ (SPRINT-0/DEF-2);
  * **DEFECTO NOVO medido**: variável DUPLICADA `{x∈[0,1]},{x∈[0,2]}` publica Closed sem validação
    (f=x ⇒ 2; WL devolve forma ambígua 2·y — input semanticamente inválido). Domínio incoerente
    (critério 7 do roadmap) ⇒ fix: recusa tipada append-only `DuplicateRangeVariable`.
  * Gauss ℝ² (WL=π) ⇒ unevaluated honesto (precisa identidade √π·√π sobre faixas infinitas — [ADIADO]
    com plano: closure-level product identity; pin de caracterização aqui).
  * Região círculo ({y,0,√(1−x²)}) ⇒ no_verified_primitive honesto (polar coords = feature futura).
- n_integrate multidim: `ranges.size()≠1` ⇒ default {} (NotConverged/NotSupported) — RED confirmado.
  GT Wolfram medido (tmp/s2lib_gt.wl, sessão aquecida rc=0):
  * NIntegrate[x y,{x,0,1},{y,0,x}] = 0.125 (=1/8); NIntegrate[x y,{x,0,1},{y,0,2}] = 1.0;
  * NIntegrate[x y z,{x,0,1},{y,0,x},{z,0,y}] = 0.020833… (=1/48).

## Decisões registradas
- D-S2L-1 SUITE: suíte NOVA autônoma `tests/noint_multidim_test.cpp` (+ runner local + ctest
  `noint_multidim`) seguindo a receita append-only dos blocos integration_campaign/transformation_stress
  (CMakeLists raiz). Motivo: campaign é "integrais INDEFINIDAS"; n-dim + contrato E6 não cabem lá.
- D-S2L-2 MÉTODO n-dim: quadratura adaptativa ANINHADA por dimensão (Fubini-consistente), reusando
  QuadKernel/refine/integrate_kernel existentes via Sampler encadeado — NÃO produto tensorial de grade:
  produto simples não expressa faixas dependentes ({y,0,x}); custo multipera mas o budget global
  max_evaluations é compartilhado entre níveis. Cost L×profundidade documentado; ADIAR adaptive-aninhado
  mais caro se > L (não foi necessário).
- D-S2L-3 RÓTULO: campo APPEND-ONLY `NumericOrigin origin = MachineApproximation` no FIM de
  NIntegrationResult (molde n_ode OdeSolution.origin); todo n_integrate é amostragem ⇒ rótulo honesto.
  Layout/aggregate-init inalterados (campo no fim, default declara comportamento antigo).
- D-S2L-4 BORDAS n-dim: constantes racionais (caminho exato vigente) ou pi/e puros digitalizados
  (witness δ como no 1D + aviso BoundaryDigitized); dependentes avaliadas EXATAMENTE em Q nas
  coordenadas já amostradas (avaliador racional local: Add/Mul/Pow-inteiro via canon_rat_*/exact_power);
  formas fora (Composed transcendentais pi·x, Fn em borda) ⇒ ausência honesta {} nomeada por gap.
- D-S2L-5 INVALID order/duplicata no numérico: estrutura NOT-converged + FailureKind::InvalidArgument
  (canal de dados da família numeric; sem literal novo — política strings).
- D-S2L-6 caminho 1D do n_integrate PERMANECE byte-a-byte (código intacto; multi-d só size≥2).

## Log
- medição antes: tmp/s2lib_measure_before.txt / _extra.txt; GT: tmp/s2lib_gt.wl
## FECHAMENTO (medido)
- Item 1 E6: veredito MEDIDO — superfície pública de ranges-lista JÁ existia (profundidade 3,
  dependências encadeadas, borda pi, orientação invertida, lista vazia recusada; as 3 lacunas do
  doc N2 §2.E6 eram REPL/ui — território do irmão uiR1). Defecto de domínio NOVO encontrado e
  corrigido: variável duplicada {x01}{x02} publicava Closed sem validação → recusa tipada
  append-only IntegrationRefusal::DuplicateRangeVariable ('duplicate_range_variable', 24B ≤ teto
  SYM_UI_MAX_QUAL 32; RED: tmp/s2lib_measure_before_extra.txt + tmp/s2lib_red_compile.log).
  Gauss ℝ² e região-círculo permanecem AUSÊNCIAS honestas pinadas como caracterização
  ([TODO-E6-GAUSS]: identidade √π·√π sobre faixas infinitas = plano futuro registrado).
- Item 2 n_integrate multidim: motor ANINHADO por dimensão (Fubini; produto tensorial rejeitado —
  não expressa faixas dependentes). GT Wolfram aquecido (tmp/s2lib_gt.wl): 1/8 ✓ · 1.0 ✓ ·
  1/48 ✓ · π-borda rotulada BoundaryDigitized ✓ · black-box multidim com ponto completo ✓ ·
  zero-exato sem amostras ✓ · ordem inválida/duplicata → InvalidArgument ✓ · budget global
  compartilhado → EvaluationLimit+SlowConvergence ✓ · determinismo 2x ✓ · teto 8 dimensões ✓.
  Caminho 1D preservado BYTE-A-BYTE (dispatch só para size≥2; mesmo código dentro).
  Costura nova mínima: num_detail::sample_double_with (coordenadas externas viram bindings na
  trajetória de amostragem existente — dona única; símbolo livre segue nullopt nas faces antigas).
- Suite: tests/noint_multidim_test.cpp (38 verificações, ctest `noint_multidim`) — decisão
  D-S2L-1 registrada. ctest RAIZ final: 28/28 verde (era 27/27). Guard strings OK (20 arquivos).
- ROM [MEDIR-DEPOIS]: slice ≈ +8,8 KiB objeto (-Os) / +15,6 KiB host -O3 → ledger §20 escrito;
  post-link gc-sections fica para o gate R-wave do dono (§19 é o precedente).
- Bug achado DURANTE o GREEN (registrado): classify espúria Diverged quando nível interno aborta
  em orçamento e o kernel externo marca falha-de-amostra na posição — corrigido com sticky-halt
  (causa precisa prevalece); pin de orçamento cobre a regressão.
- Pendências p/ ciclo seguinte: Sturm/root-isolation dos pedidos uiA; face REPL intg ranges-lista
  + adapter n_integrate multi-range (irmão uiR1 — lib já expõe); gauss ℝ² iterada (identity product);
  adaptive-aninhado cross-dim (custo multiperativo medido: caso xyz 94.953 amostras < budget 100k —
  apertado para integrandos não-polinomiais; memoization de painel interno é a próxima alavanca).
- Push NÃO executado. Nenhum golden alterado.
