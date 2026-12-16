# FRAG — [cases-c34] superfícies-residuais do ciclo-34 → pins-de-regressão permanentes

Commit-lote: ver PACKAGE do dispatcher · Fonte READ-ONLY: `tmp/briefs/reports/shc_cycle_034_cases.tsv`
(30 casos) + `shc_cycle_034_residual_surfaces_map.md`. Padrão absorvido da série: `f1d5eec`
([cases-c27..c31]) e `2d767b0` ([cases-c33]). TU novo aditivo `tests/numeric_layer_c34_test.cpp`
(família `solver`, runner existente) + hunk +1-no-`CMakeLists.txt`. ZERO-produção-tocado.

## 1 O que foi escrito (tests + frag; ZERO-produção)
**24 verificações / 6 grupos**, suíte VERDE nos dois perfis:
- **Recusas-honestas-as-current-behavior** (guard-post-fix `9b4d7cd`): R_A instância-original-c33
  [0,1] + vizinhos-de-margem B6/B9/B12/B13/B14 — brackets-de-polo-um-lado recusam com canal tipado
  invalid-argument SEM testemunha-confiável (bound Unknown). MEDIDO≠TSV-corrigido-para-o-medido: o TSV
  publicava "goal-not-reached"; o canal-medido é failure=invalid-argument+point-sem-trust (§7 ativa).
- **Controles drift-zero-verdes**: R_D 1e12·(x−2/5)[0,1] Rigorous-confiável-com-2/5-DENTRO-de-±err
  (|diff|=8.88e-17 ≤ 4.44e-16 conferido-Fraction-independente); I_G exp(−1e6·x²)[−10,10] convergente-
  Estimated ≈ √π·10⁻³ dentro-de-1e-12 (violação-real-medida=4.84e-16 ≤ cota mp mpmath-dps60).
- **Multipolos honestos**: I_H dois-polos-interiores ⇒ Diverged; I_I polo-duplo ⇒ evaluation-limit +
  slow-convergence honesto (evals=100003 medidos).
- **Paramétrica-livre-honesta**: I_J a·x ausencia-tipada (rótulo-Diverged p/ forma-não-amostrável =
  REFUSED-HONEST-MAPPING/assimetria-OBS-d-c33 registrada); N_C nroots(a·x−1) multivariado-fora-da-porta.
- **nroots-irmã FECHADA-por-validação-de-entrada**: N_A canon_polynomial-recusa-na-PORTA (flip-de-polo
  impossível-na-grade — GAP-informacional §5/§7); N_B sanidade ±1 exatos completos.
- **Witness-cross-módulo por substituição**: eigensystem([[2,1],[1,2]]) publica λ∈{1,3} EXATOS com bases
  inteiras (1,−1)/(1,1) EXATAS — substituição (A−λI)v=0-inteira re-verificada-INDEPENDENTEMENTE-no-teste.

## 2 Evidência de medição (§7 ativa cumprida)
TODAS as linhas RE-MEDIDAS pré-conversão contra lib PRISTINA (`git archive HEAD | tar -x -C
tmp/exec-cases-c34`; probe `repro_c34.cpp`). Contenção R_D conferida-vs-**Fraction-python**
(`2/5 − witness ≤ err` ✓). Re-verificação PÓS-F1-WIP-do-colega: live-tree verde (WIP-numérico-presente)
E extração-pristina-new-HEAD `2ce9943` roda **ctest COMPLETO 31/31 verde** + math_solver verde nos
DOIS perfis — atribuição-clean (lição-canônica-build-base2 da série). Dois desvios-TSV→MEDIDO capturados
e corrigidos-para-o-medido antes-do-commit (canal-B-série; rótulos-I_H/I_J confirmados-idênticos).

## 3 Marcadores-PENDENTE / flip-table
**NENHUM marcador**: nenhum caso-selecionado aguarda arbitragem-real dentro-do-escopo-convertido. Flip-
futuro só-via-missão-posterior (§7): quando a arbitragem-do-dono-arbitrar-SHC-179/180, o fix-forward que
landar QUEBRA-os-pins-de-recusa-daqueles-casos-e-devolve-o-gatilho-ao-owner (padrão-casa-drift-visível).

## 4 DEDUP reportado (não-repitição — regra-da-série)
Varredura-repo-wide + base-commitada de `numeric_solver_test.cpp` e `numeric_layer_c33_test.cpp` ANTES-da-escrita:
| Caso-já-coberto | Local file:line | Decisão |
|---|---|---|
| R_E sqrt2-bracketed [1,2] Rigorous ±1e-15 | numeric_solver_test.cpp:82-90 | pulado (drift-zero-da-série-já-pinado) |
| Cardano/quartic-witness-reconstrução | solver_quartic_factor_test.cpp:222(GAP-AI/AK)+:258 | pulado (reconstrução-já-provada-lá) |
| charpoly-substituição-zera-exato | cross_domain_test.cpp:638(dec51) | pulado |
| eigensystem grau-2 fecha | api_shape_test.cpp:1993 | complementado-aqui-só-pela-SUBSTITUIÇÃO-exata-λ/bases |
| fast-path-zero-literal / DEC-07=B leitura | c33(:test_trajetoria…) + api_shape | não-duplicado |
| Polos/Newton/cos-x/somas-c33 | numeric_layer_c33_test.cpp (todo-arquivo) | complementares (superfícies-c34-distintas) |
Colisão-live-de-nomes ("c34") varrida-pré-escrita: única (`dec34`=DEC-34-distinto-em-cross_domain).
Coordenação-anti-colisão: `src/numeric/{roots,integrate}.cpp`+`numeric_solver_test.cpp` em WIP-VIVO-do-fix-
forward-F1 → TU-NOVO-distinto, nunca-editado-o-arquivo-do-colega; CMakeLists-checkado-limpo-pré-staging.

## 5 Omissões-com-motivo (nem-todo-caso-vira-pin)
- **SHC-179 (R_B15/B16/B18/B20 + contexto R_C/R_F)**: vazamento-de-margem S1-nova AGUARDANDO-arbitragem-
  do-dono (opções-com-custo-no-relatório); pin-defeituoso-agora-colidiria-com-a-arbitragem. Cobertura-fica-
  no-fix-forward/decisão-do-owner. (B16/B18/B20 publicavam Converged/Rigorous-EM-equação-sem-raiz.)
- **SHC-180 (I_C vacuidade-BB massa-escondida)**: S1/S2-candidato aguardando-arbitragem-severidade-ao-dono.
- **SHC-178-i (I_F subnormal-rotulada-Diverged)**: classificação-overflow NÃO-pinada (mesma-raiz-de-178;
  aguarda-arbitragem — técnica-irmã-documentada-no-map-report).
- **O1 gauss-coef −300/−2900 guard-desligado-por-amostra-única**: mesma-classe-176, cobertura-no-fix.
- **F1-do-qa-s1fix (bisseção-testemunha-local fmid-vs-mid)**: S1-pré-existente-fix-forward-CORRENDO-AGORA
  pelo-colega em src/numeric+WIP numeric_solver_test; cobertura-no-PACKAGE-do-fix-forward.
- **Regressões-de-propagação 176/177 (I_A/I_B/I_D/N_E/N_D)**: instâncias-do-fix-landado `d000548`; suas
  recusas/ausências-já-preservadas-pelos-pins-do-fix-forward (não-duplicadas-aqui).
- **EXPR_FACE OBS (I_E zero-estrutural não-literal regrediu Converged→ausência)**: direção-HONESTA (perda-
  de-reach-fast-path-só-try_rational-literal), documentado-como-OBS-SEM-pin-de-defeito (decisão-ao-dono,
  Técnica-3-do-map-report) — registrador-aqui, não-pinado.
- **Capacity-172**: omitido-com-mesma-raiz-de-f1d5eec/2d767b0 (18.9 s/chamada ctest-unsafe).

## 6 Portões medidos
build-dir-PRÓPRIIO-declarado `tmp/exec-cases-c34/build-tests` (+`head/build`,`head/build-exc`) · suíte
**24/24 nos DOIS perfis** · **ctest-COMPLETO-pristina-new-HEAD 31/31 verde** (`head/build`, lição-canônica
`-C` explícito; "Not Run" inicial era-alvo-não-construído, resolvido-com-build-total) · live-run-verde-
mesmo-com-WIP-F1-presente · `function_length.py --check` RC=0 (nenhuma-violação-fora-da-baseline; corpos ≤30) ·
module_budget N/A (tests-only) · staging-explícito só-{CMakeLists(+1), tests/numeric_layer_c34_test.cpp,
docs/regressoes_cases_c34.md}; WIP-alheio-nunca-stagiado (`agents.txt`, `integ_detail.cpp`, `roots.cpp`,
`numeric_solver_test.cpp`).

## 7 Gaps-registrados-como-GAP (missão-posterior-transforma-em-feature-quando-arbitrada)
Recusas/ausências pinadas-COMO-ATUAL (drift-visíveis); cada-uma-quebra-quando-arbitrada-devolve-gatilho:
1. SHC-179 vazamento-de-margem (k≥16 accepts em equação-sem-raiz): NÃO-pinado-aqui (aguarda-arbitragem);
   missão-posterior = decisão-do-dono sobre cap×4-pontas vs resíduo-atingível.
2. SHC-180 vacuidade-BB (massa-escondida-fora-amostra publicada): NÃO-pinada; severidade-ao-dono.
3. SHC-178-i subnormal rotulada-Diverged (técnica-classificação): NÃO-pinada; aguarda-arbitragem-overflow.
4. canon_polynomial-porta-recusa-formas-com-polos/símbolos-livres (N_A/N_C): defesa-atual=honesta; feature-
   futura = polos-racionais-certificáveis-na-grade quando arbitrado.
5. EXPR_FACE reach-loss (I_E zero-estrutural não-literal): direçãoo-honesta; nó-decisão-Técnica-3-ao-dono.