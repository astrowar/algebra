# SPRINT-2 remainder na LIB — progresso (anti-bloqueio do dono)

> **SUPERADO (19/dez)**: ciclo FECHADO — merge `687bc82` em v2. Registro canonico:
> `docs/size_ledger.md` §20.1 + pins corpus 366+ (INDEX.md). Este arquivo é log histórico.

Missão: itens P1 do roadmap `docs/design/repl_roadmap.md` que NÃO são face pura:
(1) `integrate_iterated` ranges-lista/E6-superfície; (2) `n_integrate` multidimensional.

## Estado inicial MEDIDO (evidence/s2lib_probe.cpp + evidence/s2lib_measure_before*.txt)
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
  GT Wolfram medido (evidence/s2lib_gt.wl, sessão aquecida rc=0):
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
- medição antes: evidence/s2lib_measure_before.txt / _extra.txt; GT: evidence/s2lib_gt.wl
## FECHAMENTO (medido)
- Item 1 E6: veredito MEDIDO — superfície pública de ranges-lista JÁ existia (profundidade 3,
  dependências encadeadas, borda pi, orientação invertida, lista vazia recusada; as 3 lacunas do
  doc N2 §2.E6 eram REPL/ui — território do irmão uiR1). Defecto de domínio NOVO encontrado e
  corrigido: variável duplicada {x01}{x02} publicava Closed sem validação → recusa tipada
  append-only IntegrationRefusal::DuplicateRangeVariable ('duplicate_range_variable', 24B ≤ teto
  SYM_UI_MAX_QUAL 32; RED: evidence/s2lib_measure_before_extra.txt + evidence/s2lib_red_compile.log).
  Gauss ℝ² e região-círculo permanecem AUSÊNCIAS honestas pinadas como caracterização
  ([TODO-E6-GAUSS]: identidade √π·√π sobre faixas infinitas = plano futuro registrado).
- Item 2 n_integrate multidim: motor ANINHADO por dimensão (Fubini; produto tensorial rejeitado —
  não expressa faixas dependentes). GT Wolfram aquecido (evidence/s2lib_gt.wl): 1/8 ✓ · 1.0 ✓ ·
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

## CICLO SEGUINTE — pendências de lib FECHADAS (sprint-2-lib, branch sprint2-lib-pendencias)

Três itens da lista "Pendências p/ ciclo seguinte" acima, nesta ordem:

1. **Gate ROM §20 pós-link gc-sections — EXECUTADO** (docs/size_ledger.md §20.1, sub-seção aditiva).
   Metodologia §14/§19/§10.1 reproduzível em `evidence/s2lib_postlink/measure.sh` (builds isolados embed
   MinSizeRel+FLAGS+PROFILE: `evidence/rom_base_src`@cfff4da pré-fatia vs árvore viva@da2a491 pós-fatia;
   sondas de consumidor com as flags verbatim de `symmath_api_tour`, link `-Wl,--gc-sections -Wl,-Map`).
   Números medidos: fatia = +6.960 B `.text` num/integrate.cpp + 64 B num_detail + 176 B calculus/integrate
   ≈ **+7,0 KiB objeto (-Oz)**; póS-LINK RETIDO por consumidor: **0 B** para quem não linca integração
   numérica (precedente §19 confirmado), **6.560 B** para QUALQUER consumidor de `n_integrate` (mesmo 1D)
   — o dispatch multidim vive dentro da função pública, logo gc-sections não o separa do caminho 1D.
   Margem `probe_nd − probe_1d` = +3.072 B stripped com **0 B** atribuível a símbolos novos da lib.
   Artefatos inteiros (lib +81.944 B, tour.stripped +5.632 B) incluem commits intervencionados e estão
   marcados como tal na tabela. Ressalva registrada: colisão de basename no archive (`ar t` mostra dois
   `integrate.cpp.obj`) ⇒ atribuição por mapa é ambígua nesse nome; evidência primária = `nm`.
   Decisão deixada ao dono (não tomada aqui): porta separada para ranges≥2 devolveria ~6,5 KiB por
   gc-sections a consumidores 1D — é mudança de API pública.

2. **[TODO-E6-GAUSS] Gauss ℝ² iterada — ADIADA com motivo MEDIDO** (pins append-only
   `e6_gauss_inf_gap_medido` em tests/noint_multidim_test.cpp; sonda `evidence/s2lib_postlink/gauss_facts.cpp`).
   O bloqueio NÃO é a primitiva nem o √π (ambos existem e publicados: ∫₀^{+∞}e^{−x²}dx = ½√π Closed).
   Faltam duas peças, medidas:
   (a) **não existe caminho de borda INFERIOR infinita**: `integrate_definite(1/(x²+1), {x,−∞,0})` ⇒
   Unevaluated/NotSupported/`symbolic_bounds_not_rational` mesmo com primitiva elemental disponível;
   em src/calculus/integrate.cpp só há `improper_upper_limit` (+∞ com borda inferior RACIONAL) e
   NegInfinity nunca é referido no TU — a iteração cai em substituição formal sem convergência;
   (b) **não há cisão e^{a+b}→e^a·e^b**, portanto `exp(-x²-y²)` nunca fatoriza; e o DEFECTO DO WITNESS:
   o pin vigente usa `exp(add(-1,x²,-1,y²))` = e^{x²+y²−2} (expoente POSITIVO ⇒ DIVERGE em ℝ²) — o GT π
   pertence à forma sinalizada `e^{-(x²+y²)}`. Corrigir o witness ANTES de implementar (registrado no
   próprio comentário do pin). Custo/risco: máquina nova de improper-bound + identidade de produto no TU
   mais testado do repo (3.256 linhas, caminhos 1D que precisam ficar byte-a-byte) e espelho esp32
   byte-idêntico do header+impl fora deste território ⇒ decisão: permanece AUSÊNCIA honesta, agora
   PINADA com causa medida em vez de só "não resolve". Nada publicado sem prova (critério 7).

3. **Memoization de painel interno do quadrador aninhado — NÃO implementada (registrada como pendente)**.
   Motivo: qualquer cache altera a trajetória de amostragem/contabilidade de orçamento global, isto é o
   VALOR, a cota e `evaluations` observáveis — os pins GT (`nint_2d_dependente`, `nint_3d_encadeada`,
   `nint_determinismo`, `nint_orcamento_respeitado`) estão calibrados na trajetória corrente e a regra
   do lote era "sem alterar comportamento observável de resultados existentes". Memoização que
   preservasse
   bits exigiria chave por faixa resolvida + política de invalidação entre painéis externos (feature
   própria, com RED/GREEN dedicado) — fica para ciclo futuro com medição antes/depois de amostras.

### Validação do ciclo (medida)
- Configuração host: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSYMMATH_ALLOW_EXCEPTIONS=ON`
  — o comando SEM `-DSYMMATH_ALLOW_EXCEPTIONS=ON` NÃO compila `tests/alloc_stress_test.cpp` sob
  `-fno-exceptions` (`throw std::bad_alloc()`, linha 47); defecto PRÉ-EXISTENTE da base da branch
  (reproduzido em stash-free baseline: falha antes de qualquer edição minha) e é a mesma configuração
  usada pelo build raiz do repo (CMakeCache: SYMMATH_ALLOW_EXCEPTIONS=ON). Registrado, não corrigido.
- ctest raiz: **29/29 verde** (baseline idêntico antes das edições). Suíte noint_multidim: 38 → 47
  verificações, 0 falhas (pins novos append-only, nenhum pin 1..N renumerado). Guard de strings verde
  (20 arquivos). Nenhum arquivo sob ui/, esp32/, src/algebra/rational* tocado; §21 do ledger (irmão)
  não foi tocado — a sub-seção §20.1 é aditiva dentro do §20. Push NÃO executado.
