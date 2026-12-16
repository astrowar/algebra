# MESA DE DECISÕES DO DONO — fila para revisão

> **[ORCHESTRATOR NOTE, 2026-12-16 — read first / nota primeiro]**
> **English:** Items here are labeled **mesa D1–D17** and are DISTINCT from "owner D1–D7" recorded in docs/decisoes_dono_2026-12-16.md (that questionnaire is ANSWERED and partially executed; this queue is OPEN). Directive-8 (same owner doc) registered DIRECTIONS for several items below (cluster → refusal harmonization; D5/B-06 → typed refusal lean; D8/B-08 → named refusal lean; D9/B-09 → ceiling stays + honest diagnostic; D2/D3 → refusal mechanism; D6/B-12 → documentation alone insufficient; D11/B-14 → prefer refusal/unverified): those POSTURES are closed, do not re-ask without a new trigger. Official repo language is English; this body stays Portuguese until actively revised (answers may arrive in Portuguese — always translated alongside). Current one-line status per item: docs/BLOCKING.md §A1.
> **Português:** itens aqui são **mesa D1–D17**, DISTINTOS de "owner D1–D7" em docs/decisoes_dono_2026-12-16.md (esse questionário está RESPONDIDO e parcialmente executado; esta fila está ABERTA). A Diretiva-8 registrou DIREÇÕES para vários itens abaixo (cluster → harmonizar-recusa; D5/B-06 → recusa tipada; D8/B-08 → recusa nomeada; D9/B-09 → teto fica + diagnóstico honesto; D2/D3 → mecanismo de recusa; D6/B-12 → só-doc insuficiente; D11/B-14 → recusa/não-verificado): essas POSTURAS estão FECHADAS, não re-perguntar sem novo gatilho. Idioma oficial do repo é inglês; corpo permanece em português até revisão ativa. Status resumido por item: docs/BLOCKING.md §A1.

Gerado pelo orquestrador (ciclo N+108, HEAD `f3390bd`+) a pedido explícito do dono. Cada item traz: contexto medido (com apontadores de evidência), opções com checkbox `[ ]`, prós/contras de cada opção e impacto no projeto.

**Como responder:** marque `[X]` na opção escolhida (ou envie mensagem no formato "D1=A, D2=B+C…"). Itens não respondidos permanecem **BLOCKED** (house-rule: refusal-over-guess — executores/QA não decidem política pendente). Vários itens já têm **pins flip-ready** (bandeira única `k...Landado=false` → `true`): quando arbitrados, a implementação é imediata, sem fase de descoberta.

Prioridade: **P0** = soundness S1 medido · **P1** = contrato/honestidade (S2/overclaim/política) · **P2** = menores/higiene.

---

## P0 — SOUNDNESS (S1 medidos aguardando opção-com-custo)

### D1. Cluster-definedade (#1 da mesa) — indeterminados/pólos/gate-central-canônico
**Contexto medido:** `kMulZero` publica `0·(±∞)=0` enquanto o `equivalent()` da própria casa recusa (SHC-104; SHC-113; SHC-135 política-de-polo; SHC-141..144 prep-verificado `kClusterDefinedLandado`). Triplo corroboração (c24+c26-TG choke-point sem-guard+prep). **Evidência nova c30-b:** o canônico JÁ codifica a política de indeterminados sound (`rat_pow_integer`→nullopt, medido) que o engine-kMulZero NÃO consulta ⇒ gate-canônico-central herdaria semântica já-medirada; trabalho restante é contrato (canal-de-motivo-tipado)+wiring, NÃO capacidade. **c35 acrescenta:** assimetria `series_sum` consome hipóteses-do-chamador × `limit()` descarta-na-porta (`limit.cpp:117`, potencial-S1-futuro, adendo DEC-55, VIVA-no-HEAD).
- [ ] **A — Gate-central-canônico:** unificar a política de indeterminados no canônico/`equivalent()`; engine (+limit.cpp:117 e irmãos) consulta o gate único com canal-de-motivo-tipado.
  - Prós: única-fonte-de-verdade; herda semântica sound já-medirada; mata o cluster 104/113/135/141..144 + a assimetria-c35 de UMA decisão; alinha com o precedente do dia (guard-central-node_invariants também pede choke-point único).
  - Contras: maior escopo (estimativa c30-a: ~40-60+10-20 EST; blast-radius exige suíte completa + re-pins); risco MEDIUM-ALTO de regressão em faces legítimas (drift-zero obrigatório por-face).
  - Impacto: **máxima alavancagem da mesa** — fecha a família-defeito "status>provado"/política-inconsistente na RAIZ; desbloqueia 5+ cartões de uma vez.
- [ ] **B — Guards-locais sítio-a-sítio:** guardar kMulZero + limit.cpp:117 + irmãos individualmente, sem gate unificado.
  - Prós: risco-imediato-baixo; incrementos pequenos e verificáveis isoladamente.
  - Contras: divergência-permanente documentada (lição c30-a: ~18 fábricas × 20 call-sites já dependem de choke-point-de-2-LOC-sem-segunda-linha); NÃO fecha o cluster, anota instâncias; dívida acumulada.
  - Impacto: médio-baixo; resolve sintomas, mantém a classe viva.
- [ ] **C — Sequenciar atrás do SHC-100-canon:** resolver primeiro a forma-canônica (D10) e depois definir o gate-central sobre ela.
  - Prós: ordem reduz retrabalho (gate herdaria forma-canônica estável).
  - Contras: atrasa o #1; cluster segue vivo durante a espera;Dependencies circulares possíveis entre 104↔100.
  - Impacto: escolha-de-sequenciamento; neutro em soma, distinto em risco.

### D2. SHC-179 — bracket-apertado-near-polo-um-lado vaza `Converged/Rigorous` em equação SEM raiz (S1-NOVA, c34)
**Contexto medido:** bracket `[1/3−10⁻ᵏ,1]` (largura≈1, só UMA ponta near-polo) faz o cap ×4-pontas exceder qualquer resíduo-atingível ⇒ publicação Rigorous/trustworthy=1 sem raiz existir (k=16/18/20; f(w)≈3.4e15–5.1e15≠0 verificado-Fraction-exato; k≤15 recusado MAS por luck-magnitude-probabilístico). Brackets simétricos apertados fecham ACIDENTALMENTE (polo cai-no-mid-exato→non-amostrável). Distinção-de-inclinação-extrema-legítima é possível com maquinaria já-na-bisseção (|f(mid)| divergente-monótono). Opções-com-custo no relatório c34 (registro-central). Distingue-se do F1 (mecanismo diverso: F1=testemunha-local-errada-JÁ-CORRIGIDO-em-626c8ea).
- [ ] **A — Detecção-de-divergência-na-bisseção** usando a maquinaria existente (|f| crescimento-monótono→recusa/unknown nomeado).
  - Prós: usa código-já-existente; ataca a CAUSA (assinatura-de-polo); custo mínimo estimado.
  - Contras: requer calibração-de-limiar (falsos-positivos em inclinações-extremas-legítimas? medir antes de landar); drift-zero por-face obrigatório.
  - Impacto: fecha o S1-na-origem; mantém reach em casos-legítimos-calibrados.
- [ ] **B — Verificação-de-resíduo-relativa-à-escala-das-pontas** (generalizar o gate-F1-landado: resíduo-vs-f-nas-pontas, não cap-absoluto).
  - Prós: principio-sofisticado; reinfra-estrutural do F1 que acabou-de-landar (simetria-conceitual forte); cobre também vizinhos do cap×4.
  - Contras: pode recusar alguns legit-extremos (medir drift); mais código que A.
  - Impacto: fecha a CLASSE do vazamento-de-cap, não só a instância-medida.
- [ ] **C — Recusa-upfront-de-brackets-assimétricos-near-polo** (detecção-de-assinatura-de-singularidade-uni-lateral).
  - Prós: mais simples/seguro; falha-conservadora-barata.
  - Contras: perde casos-legítimos-uni-laterais-near-polo-contínuos (reach-narrower); recusa-por-heurística-structural(pode-flagrar-legítimo).
  - Impacto: honestidade-conservadora; alcança-menor-classe.

### D3. SHC-180/O1 — vacuidade-BB + amostra-única-nonzero-desliga-o-guard-de-massa (veredito-de-classe: fix fechou INSTÂNCIAS não CLASSES)
**Contexto medido:** `nintegrate_black_box` com massa-escondida-fora-amostra publica `Converged 0±1e-15 trustworthy=1` com verdade 2e-3 EXATA (violação≫cota; evals=5 todas-zero). O1 (QA-s1fix mediu): gauss coef−300 → UNA amostra-nonzero desliga o guard `zero_span/saw_nonzero` → publicado 0±1e-15 vs verdade 0.10233 (14 ordens acima da cota); coef−2900 (panel-subnormal) → 0.03291. MESMA classe-S1-do-SHC-176 via variação-trivial-de-parâmetro; o fix-landado fechou só o subconjunto trajetória-todo-zero. Ablação-c34 provou: guards-desligados⇒toda-matriz-reabre-ao-pré-fix.
- [ ] **A — Guard-de-massa-generalizado:** evidência-de-panel-vizinho/lower-bound-de-massa antes de `Converged`+cota-apertada (não só trajectory-todo-zero).
  - Prós: fecha a CLASSE não a instância; filosofia-consistente-com-176; veredito-de-classe-do-c34-mostra-que-isso-é-o-que-falta.
  - Contras: requer modelo-de-massa (custo no relatório-c34); risco-de-falsa-ausência-em-picos-estreitos-legítimos (medir).
  - Impacto: soundness-da-camada-numérica-fechada-em-classe; mata O1 junto.
- [ ] **B — Canal-de-warning-aditivo:** `trustworthy=0`+warn convergence-not-verified mantendo publicação-larga (sem apertar cota).
  - Prós: mudança-minima; direção-honesta-imediata; reusa-markers-existentes.
  - Contras: ainda publica NÚMERO (claim-fraco-depende-de-o-consumidor-lê-trust); não-fecha-classe-plenamente.
  - Impacto: parcial; consumidores-deveriam-filtrar-por-trust.
- [ ] **C — combinado A+B:** guard-generalizado onde-mensurável + warning-fallback-onde-não.
  - Impacto: cinto-e-suspensórios; maior cobertura, maior escopo.

### D4. node_invariants guard-central (SHC-044/045/131/154) — dado-duro: ablação do guard-null-central-de-2-LOC → 2 SEGFAULT distantes
**Contexto medido (c30-a):** remover as 2 linhas do guard-de-null-central-em-`push_operand` ⇒ ctest 29/31 verdes + 2 SEGFAULT distantes (contract_api_shape/usage_scenarios) ⇒ ~18 fábricas × 20 call-sites dependem de um choke-point-de-2-LOC-sem-segunda-linha-de-defesa. GAP-AW rebuild(Rational,{x})→"0" VIVO. Buracos-1/2-do-detector vivos. Custo-calculado-das-duas-opções no relatório c30.
- [ ] **A — Guard-central reutilizando-regras-do-detector** (~40-60+10-20 EST; blast-radius: 28 rebuilds em 8 TU).
  - Prós: única-linha-de-defesa-na-camada-de-fábricas; mata a classe-POD-bypass (SHC-154: OOB-read medido em 3 modos); custo-calculado-existe.
  - Contras: blast-radius-grande (superfície-de-regressão-ampla); exige suíte-completa+re-pins cuidadosos.
  - Impacto: robustez-estrutural-na-camada-fundamental; pré-requisito-paraquele-cluster-gate-central(D1-A)tenha-fundação-sólida.
- [ ] **B — Guards-locais-por-sítio** (15-30 EST + divergência-permanente-documentada).
  - Prós: incremental; risco-contido-por-sítio.
  - Contras: divergência-permanente (a-classe-154-persiste:contornar-UMA-fábrica-ainda-passa); 18×20-sítios-para-manter-consistentes.
  - Impacto: baixo-médio; dívida-de-consistência-registrada-para-sempre.
- [ ] **C — Adiar-com-gatilho** (crash-card-concreto-chega→atiua-A ou B).
  - Impacto: mantém-risco-vivo;零-custo-agora;justificável-se-D1-arbitrado-de-outro-modo primeiro.

---

## P1 — CONTRATO/HONESTIDADE (S2/overclaim ou política-de-semântica)

### D5. SHC-169 — `solve_values` descarta-SILENCIOSAMENTE-incógnitas-além-da-1ª (header-promete-"cada-incógnita"; possivelmente-o-cartão-máis-danoso-da-zona-solver)
**Contexto medido (c29):** sistema-2×2-completo→linha-size=1 `[3/2]`, y→1/2 SOME sem canal; `find_instance` entrega duas; zero-pins-cobrem-o-caso-hoje. Pin-prep-já-landado (`2abd48f`, flip-one-flag).
- [ ] **A — Publicar todas-as-incógnitas** (expansão-semântica: linha-size=n).
  - Prós: cumpre-a-promessa-do-header; elimina-perda-silenciosa-de-resultados(regra-ouro-da-casa); consumers-multi-variable-ganham-reach-real.
  - Contras: mudança-de-forma-de-saída-observável-de-contrato (size 1→n) exige revisão-de-pins/adapters/consumidores-ui; migração-cuidadosa.
  - Impacto: confiança-alta-do-consumidor; fecha-o-S2-MASKING-máis-danoso-da-zona.
- [ ] **B — Recusa-tipada-para-multi-incógnita-via-solve_values** (redireciona-para-find_instance/with_status).
  - Prós: refuses-over-guess; zero-mudança-de-forma; recusa-nomeada-canônica.
  - Contras: REDUZ reach (sistemas-2×2-legítimos-agora-recusados-nesta-face); usuários-perdem-conveniência.
  - Impacto: honestidade>conveniência; reach-documentado-como-limitação.
- [ ] **C — Estreitar-a-promessa-do-header** (aditivo-2-frases: "apenas-a-primeira-incógnita"; documentar-limitação).
  - Prós: mínima-mudança; honestidade-documental-imediata.
  - Contras: perda-silenciosa-PERSISTE para quem-não-lê-o-header; não-é-refusal-over-guess-pleno.
  - Impacto: baixo;Clareza-sem-soundness.

### D6. SHC-168 — ponte-vetorial-gr-X03: single-pass-NÃO-declarado vs fixpoint-irmã (Gate-1 MEDIDO: normalizar→fixpoint-acotado tem ZERO pins-quebrados, ctest 31/31-no-ablado)
**Contexto medido (c29):** solver-entrega-formas-encadeadas-exatamente-onde-single-pass-colide(geradores-trig-Complete `x→arccos(1)+2π·k`; fundir-{gen,k→1}-deixa-k-STALE-sem-canal; 7-famílias+síntética+guardada-medidas). Simetria-honesta: single-pass-alinha-se-à-semântica-paralela-de-Wolfram/sympy(fonte-citada-em-solve.hpp:10)—gap=ausência-de-declaração+colisão-com-a-irmã-fixpoint-da-casa. Resíduo-de-decisão(documentado): orçamento-de-nós(x→x+1-infla-32-níveis-sem-cap); paridade-de-oscilação-em-ciclos; lockstep-das-3-irmãs; texto-header-aditivo. Pins-prep-já-landados (`2abd48f`).
- [ ] **A — Normalizar-a-ponte-para-fixpoint-acotado** (Gate-1-verde; requer cap-de-orçamento-de-nós-novo-política-detalhe).
  - Prós: alinha-com-a-irmã-replace_all-da-casa; fecha-o-caso-k-stale-raiz; Gate-1-já-medido-zero-pins-quebrados(menor-superfície-de-surpresa-possível).
  - Contras: precisa-decap-de-nós(nova-política-de-recurso:x→x+1-infla-32-níveis-sem-cap-hoje); lockstep-das-3-irmãs-requer-consistência; comportamento-observável-muda(para-melhor-mas-muda).
  - Impacto: consistência-semântica-na-fronteira-pública-Operation::Substitute; elimina-armadilha-k-stale.
- [ ] **B — Declarar-single-pass-no-header** (aditivo-2-frases+documentar-colisão-com-a-irmã-fixpoint).
  - Prós: zero-mudança-de-comportamento; declara-honestamente-a-semântica(paralela-Wolfram/sympy-citada); menor-risco-absoluto.
  - Contras: usuário-cai-na-armadilha-k-stale SABENDO(decisão-informada-mas-still-trap); consistência-cross-irmãs-persistentemente-divergente.
  - Impacto: baixo-risco; claridade-sem-soundness-de-semântica.
- [ ] **C — B agora, A avaliado-depois-com-orçamento-medido.**
  - Impacto: sequenciado; declara-já, normaliza-quando-cap-de-nós-for-projetado.

### D7. SHC-178-i/ii — classificação-overflow×canal-de-status (pins-flip-ready `kPrepMesa3Landado`)
**Contexto medido (c33+QA-s1fix):** (i) ∫₀¹⁰⁰⁰e^x dx CONVERGENTE classificado `Diverged+InvalidArgument` por inf-no-double-na-borda (veredicto-FALSO-sem-sinal—anti-honestidade: recusa-excessiva-que-minte-sobre-a-causa); (ii) ∫₀²1e12·x → `Converged/failure=None` com payload ZEROED-DEFAULT (montagem≥1e12-ausente-sem-rebaixar-status—classify-before-assemble integrate.cpp:404-406). Nova-semântica-de-contrato(não-corrigível-sem-arbitragem).
- [ ] **A — Classificação-post-assemble-com-canal-honesto** (op-A-do-pin; flip-flag).
  - Prós: veredritos-VERDADEIRES(em ambos-os-sítios); elimina-a-classe-veredicto-falso-sem-sinal.
  - Contras: reordena-internos-classify/assemble; exige-testar-fronteiras-de-inf/nan-carefully.
  - Impacto: honesty-de-classificação-fechada; consumers-confiam-no-status.
- [ ] **B — Resource-limit-tipado-pré-assemble** (op-B-do-pin; detecta≥1e12-antes-de-classificar→recusa-nomeada).
  - Prós: previne-silent-zeroing-com-recusa-canônica; simples-de-validar(tokens-family-existentes).
  - Contras: RECUSA-alguns-integrais-convergentes-mas-grandes(absence-honesta-mas-perda-de-reach-real).
  - Impacto: conservador-honesto; reach-reduzido-em-troca-de-soundness.
- [ ] **C — combinado por-sítio:** A em (i)(veredicto-falso-raiz), B em (ii)(payload-zeroed-raiz).
  - Impacto: cobertura-completa-com-mínimo-excesso-em-cada-lado.

### D8. DEC-49-Q2 (SHC-173) — bare-catalog-name-seguindo-fator-sem-'(' → produto-símbolo SILENCIOSO
**Contexto medido (c31+prep-lote-1):** `sin x`→mul(sin,x)/`abs -3`→abs−3/`log 10`→log·10; end-to-end-via-adapter-real:`diff("sin x","x")` publica `[exato] sin` (controle-com-parênteses-dá-cos(x)-verde); fora-da-cobertura-documental(grammar.md-não-cobre); ZERO-tests-pinneiam(com campo-livre-para-arbitragem). Dual-read-honesta: gramática-consistente=gap-documental VS notação-devocional=S1-classe(se-usuário-espera-derivação-de-senx). Pin-prep-já-landado (`50a1ad4`, macro `SMU_PREP_SHC173_LANDADO`). Nota-na-fonte(higiene-175b): expansão=binding-"<'/'>"-infix-vs-call-form(DEC-49-relacionado).
- [ ] **A — Aceitar-notação-devocional**(extensão-de-gramática:sin x→sin(x) com regras-de-desambiguação).
  - Prós: user-friendly-combate-com-hábito-Wolfram/livro-texto; reach-de-entrada-expandido-real.
  - Contras: ambigüidade-aplicação-vs-produto-requer-regras-de-desambiguação(custo-de-gramática); pode-quebrar-scripts-que-HJ-existem-com-bare-form-com-outro-intuito.
  - Impacto: expressividade-de-entrada;requer-cuidado-de-ambigüidade.
- [ ] **B — Recusa-tipada+diagnóstico**("função-sem-parênteses;use sin(x)"—SYM_ERR-family-existente).
  - Prós: refuses-over-guess-matado-na-entrada;elimina-o-diff([exato]-sin-falso-end-to-end;diagnóstico-canônico-consistente-com-175b/175.
  - Contras: quebra-scripts-usando-bare-form(se-houver-ship'd);reach-reduzido(consciente).
  - Impacto: soundness-na-fronteira-de-entrada; o-S1-classe-da-dual-read-vira-recusa-honesta.
- [ ] **C — Aceitar+warning/canal-aditivo-de-nota** (publica-mas-avisa).
  - Impacto: meio-termo; warnings-requerem-chanal-de-avisos-existente(verificar-OBS-a-working_digits-pattern).

### D9. DEC-49-Q1/Q3 (SHC-174) — teto-de-inteiros-exatos-no-texto=LONG_MAX-32bits-do-MinGW vs lib-bignum-nativa
**Contexto medido (c31+prep-lote-1):** `2147483647` OK / `2147483648`→INVALID_ARG SEM motivo/coluna; `op_eval` descarta-o-`err_cat`; UNKNOWN_NAME usado-incorretamente-para-overflow-numérico. Lib guarda bignum nativamente⇒REACH-GAP-real: coeficientes-escalados-do-SHC-146(p|a₀/q|aₙ-teorema-LANDADO-exige-escalados!)existem-hoje-e-o-texto-NÃO-os-exprime. Q1/Q3-da-DEC-49-meio-implementados+tabela-completa-Q0–Q7-evidência-linha-a-linha(c31-§3a=insumo-à-arbitragem). Pin-prep-já-landado (`50a1ad4`).
- [ ] **A — Estender-parser-para-inteiros-arbitrários** (texto-tinge-o-bignum-da-lib).
  - Prós: fecha-o-reach-gap-express-coeficientes-146-no-texto; parity-entrada↔lib-completa.
  - Contras: trabalho-de-tokenizer(bignum-parse+overflow-diagnostic-still-needed); superfície-de-teste-amplia.
  - Impacto: expressividade-de-entrada-completa; teorema-146-agicvel-via-texto.
- [ ] **B — Diagnóstico-honesto-com-motivo+coluna** (mantém-teto; SYM_ERR_SIZE-family-nomeada-no-ponto-exato).
  - Prós: mínimo-mata-a-classe-diagnóstico-mentiroso(INVALID_ARG-sem-motivo→nomeado-com-posição);consistente-com-175/175b.
  - Contras: reach-gap-PERSISTE(inteiros>2³¹-inalcançáveis-por-texto-consciente).
  - Impacto: usabilidade-imediata;limitação-documentada-como-gap-informacional.
- [ ] **C — B agora, A quando-gatilhado**(card-concreto-de-consumidor-bignum-texto).
  - Impacto: sequenciado;higiene-já,expressividade-quando-necessário.

### D10. SHC-100 canon (a)/(b)/(c) — formas-canônicas; inputs medidos hoje: ±0-divergente (SHC-171) + roundtrip-disjunção (c31-B3) + paridade-cross-caminhos-9-pares (c30-(c))
**Contexto medido:** (SHC-171/c30) payload-Numeric±0.0→`expr_equal=false` MAS `structural_order=0` quebra-o-acoplamento-que-o-próprio-header-declara(equivalence.hpp:52-54-vs-equivalence.cpp:123); dedup-via-order-funde-±0/dedup-via-==-mantém-ambos. (c31-B3) disjunção-estrutural-total:format()=dump-prefixo≠gramática-infix-do-ui; só 7/28-átomos-RT=OK, 16-REFUSED, 3-reparseamentos-SILENTES-divergentes(`+infinity`→símbolo, `indeterminate`→símbolo, `3+4i`→Add/Mul-equivalent=F). (c30-(c)) tabela-paridade-9-pares:factory×operator==T;ctor-fold×defer-só-equivalent;±0-DIVERGENTE;colisões-display-known-re-confirmadas;parse-ui-boundary-fora-da-lib(DEC-50). WIP-preservado-SHC-100-pausado(`integ_detail.cpp` fold/dedup;sha256-triple-verificado;NUNCA-stagiado-por-outros). REPIN-R2(table-SHC-139-input)pendente-de-serialização-após-SHC-098.
- [ ] **(a) Kernel-canônico-unificado:** forma-canônica-única-para-valores-equivalentes(incl.±0);serialização-REPIN-R2-após-SHC-098.
  - Prós: mata-a-classe-de-divergência-na-raiz; habilita-dedup-via-order-com-segurança;consistência-fundamental-para-o-gate-central(D1-A).
  - Contras: escopo-grande(toca-muitos-TUs+re-pins-table-139);risco-de-regressão-em-formas-display;WIP-pausado-requer-retomada-cuidadosa(do-not-WIP-owner).
  - Impacto: consistência-fundamental;desbloqueia-serialização-honesta-roundtrip.
- [ ] **(b) Duas-representações+relação-de-equivalência-explícita** (dualidade-documentada;sem-migração).
  - Prós: zero-migração;respeita-WIP-pausado-como-está.
  - Contras: divergência-PERSISTE-como-fato-documentado;consumidores-continuarão-tropeçando(±0/roundtrip);não-é-unificação.
  - Impacto: baixo-mudou;claridade-sem-consistência.
- [ ] **(c) Resolver-±0-sozinho-como-fatia-inicial** (decisão-dedup-via-order-vs-== para o caso-medido;serIALIZAÇÃO-depois).
  - Prós: passo-concreto-pequeno;meça-apetite-antes-do-kernel-completo;pin-prep-já-landado(`50a1ad4` shc171prep).
  - Contras: deixa-restante(roundtrip/cross-path)para-depois;sequenciamento-longo.
  - Impacto: quick-win-medido;fundação-para-(a)ou-(b)-depois.

### D11. SHC-110 — severidade-delegation: DirectIntegrate/Separable publicam solução-residual-self-consistent REFUTADA-por-sympy-para-y''=y
**Contexto registrado:** portal-publica-solução-auto-consistente-em-resíduo-mas-refutada-por-verificação-externa-em-caso-conhecido(y''=y);severity-delegation-pendente-de-arbitragem(desde-ciclos-anteriores;sem-prep-flag-existe—décisão-de-policy-pura).
- [ ] **A — Gate-estrito:** recusar-publicação-quando-oráculo-externo(sympy/Fraction-substitution)discorda-em-casos-testáveis.
  - Prós: zero-soluções-falsas-publicadas;aligna-com-o-contrato-central-da-casa(nenhum-veredito-sem-verificador-independente).
  - Contras: requer-wiring-de-oráculo-no-caminho-ODE(perf+código);alcance-de-testabilidade-limitado(alguns-casos-não-testáveis-automaticamente).
  - Impacto: confiança-do-solver-restaurada;custo-de-integração-de-verificador.
- [ ] **B — Publicação-com-status-honesto:** marcar-como-self-consistent-UNVERIFIED(Estimated/untrusted)quando-sem-verificação-independente-executada.
  - Prós: preserva-reach-com-label-honesto;consistente-com-o-padron-Estimated/Rigorous-já-existentes(BoundKind).
  - Contras: consumers-devem-filtrar-por-trust(divulgação-obrigatória);não-elimina-o-caso-falso(y''=y-segue-publicado-com-label-fraco).
  - Impacto: médio;honestidade-sem-abloquear-reach.
- [ ] **C — Manter+documentar-counterexample-conhecido-em-destaque.**
  - Impacto: mínima-mudança;persiste-risco-conhecido-mas-divulgado.

### D12. RADICAIS/GAP-AI — Ferrari-over-algebraic-extension; SHC-099 caudas-√d∉Q; reach-map-SHC-148; notas-G1/G2/G3
**Contexto registrado:** fechamento-de-radical-over-extensions-algébricas(presentemente-recusa-tipada-honesta+reach-map-mapeado);GAP-AI(Ferrari-sobre-extensão-algébrica)é-capability-gap-de-longo-prazo;SHC-099(caudas-√d∉Q)é-instância-concreta-dentro-dele.
- [ ] **A — Investir-em-fechamento-de-torre-de-radical-geral.**
  - Prós: completa-a-história-quártica/quinta-onestamente(capability-leap-real);reach-map-já-mapeia-o-terrainho.
  - Contras: escopo-grande(representação+simplificação+domínios+serialização);risco-alto-de-regressão-em-caminhos-hot.
  - Impacto: salto-de-capacidade;diferencial-competitivo(main-competitors-resolvem-isto).
- [ ] **B — Manter-recusa-tipada+boundary-documentado**(reach-map-consumido-por-consumidores/como-limitação-oficial).
  - Prós: cheap-honesty;zero-risco-de-regressão;recusa-nomeada-canônica-já-existe.
  - Contras: reach-gap-persiste(consciente-e-documentado);usuários-ficarão-sem-Ferrari-completo.
  - Impacto: baixo;honestidade-sem-capability.
- [ ] **C — Estagiar: só-raízes-quadráticas-primero**(√d-caudas-099),torre-superior-depois-quando-gatilhado.
  - Impacto: intermediário;fecha-a-instância-concreta-sem-apostar-a-torre-toda.

### D13. SHC-147 — ponte-charpoly/eigen-wired-SOMENTE-na-shortcut-Ferrari; ablação-prova-redundância(resposta-mesma)
**Contexto registrado:** ablação(já-executada-em-auditoria-anterior)provou-que-a-rota-geral(charpoly/eigen-ponte) dá-respostas-IDÊNTICAS-à-shortcut-Ferrari-para-o-coberto-hoje⇒regra-6-da-missão-satisfeita-para-propor-remoção(sem-ablação-não-se-remove). Wire-intocado-durante-o-SHC-146-ff(arbitragem-pendente-respeitada-à-letra).
- [ ] **A — Remover-a-shortcut**(ablação-provrou-redundância-de-respostas;regra-6-ok).
  - Prós: redução-de-código-medida;caminho-único-consistente;remove-superfície-de-manutenção-duplicada.
  - Contras: PERF-regression-em-casos-hot-de-quártica?(ablação-mediu-respostas-idênticas-mas-NÃO-timing—medir-perf-antes-de-remover);remove-fast-path-legítimo-se-houver-ganho-de-cost-real.
  - Impacto: simplificação;requer-medição-de-perf-pré-commit(regra-caseia:measure-before-claim).
- [ ] **B — Wire-a-ponte-a-TODOS-os-publicadores**(quártica/cúbica/…consistentemente).
  - Prós: consistência-arquitetural-em-toda-a-repo;um-caminho-de-verdade-para-roots-de-polinômios.
  - Contras: custo-de-perf-em-caminhos-hot(ponte-mais-lenta-que-shortcut-em-casos-específicos?medir);maior-escopo-de-mudança.
  - Impacto: coerência-arquitetural;perf-a-monitorar.
- [ ] **C — Manter-fast-path+documentar-como-LEGIT-FAST-PATH**(classificação-missão-§7-OK).
  - Impacto: status-quo-com-clareza-classificatória;zero-mudança-de-código.

### D14. Bundle-menores-CÓDIGO-comportamental (cada-um-independente;todos-registrados-com-evidência-file:line)
- **D14a. FailureKind-dedicado-a-polo** (shared-request-do-executor-do-fix-176/177;hoje-polo-share-InvalidArgument-genérico-com-outras-causas).
  - [ ] A: novo-FailureKind-nomeado (`RootPoleInterior` ou similar) → diagnósticos-precisos;aditivo-na-enum(canônico-additive-only-ok). Prós: clareza-diagnóstica-canônica;consistente-com-o-padron-token-family. Contras: enum-público-extends(superfície-api);consumidores-devem-mapear-novo-token. Impacto: usabilidade-de-diagnóstico.
  - [ ] B: manter-InvalidArgument-genérico+mensagem-texto-descritiva. Prós: zero-mudança-de-API. Contras: diagnóstico-less-preciso(programs-devem-parsear-texto). Impacto: mínimo.
- **D14b. expr_face-risk-residual** (parametrização-caixa-preta-do-fix-176-preservou-comportamento-mas-risk-residual-notado-ao-dono-sem-medição-re-autoritativa).
  - [ ] A: medição-re-autoritativa-da-face-parametrizada(probe-comparativo-pré/pós-face-expressão-vs-black-box)→confirmar-ou-refutar-risk. Prós: diligence-completa;fecha-a-nota-com-evidência. Contras: custo-de-probe-baixo-mas-não-zero. Impacto: hygiene-de-registro.
  - [ ] B: aceitar-risk-como-registrado(notas-ao-dono-já-existem). Impacto: zero-custo;risco-documentado.
- **D14c. refinar-guard-152** (crescimento-relativo-vs-absoluto-trigger-reservado-em-3-sítios-pelo-executor-corretamente-§7;hoje-guard-ABSOLUTO-recusa-árvores-grandes-estáticas-mesmo-com-regra-convergente-que-nunca-cresce—MEDIDO-FALSO-no-comentário-original-JÁ-CORRIGIDO-em-5667dad).
  - [ ] A: refinar-para-crescimento-relativo(shape-change-de-política-de-recurso). Prós: preserva-álvores-grandes-legítimas-com-regras-convergentes(reach+). Contras: muda-comportamento-de-recusa(política-de-recurso);requer-calibração(crescimento-relativo-a-qual-base?). Impacto: reach-de-recurso-maior-complexidade-de-política.
  - [ ] B: manter-absoluto(comportamento-corrigido-documentado-JÁ-em-5667dad). Prós: simples/previsível/consistente-com-tetos-da-casa. Contras: recusa-árvores-grandes-estáticas-legítimas(se-regra-não-cresce). Impacto: status-quo-correto-documentado.
- **D14d. políticas-de-teto-divergentes-entre-motores** (node-ceiling-engine-vs-canonical-rewrite-policy;registradas-no-comentário-do-lote-152-como-NÃO-unificadas=decisão-do-dono-correta-§7).
  - [ ] A: unificar-política-de-teto-cross-motores(node+iteration+rewrite-canonical+series-6-tetos-c35-TODOS-nomeados-hoje). Prós: consistência-de-recurso-repo-wide;um-modelo-de-limites-canônico(insumo-à-fronteira-unificada-172/174/numérica-c33-(c)). Contras: escopo-cross-módulo;podem-haver-razões-legítimas-de-divergência(per-context). Impacto: consistência-de-política-de-recurso.
  - [ ] B: manter-divergentes-com-documentação-cross-reference(file:line-de-cada-política). Prós: zero-mudança;flexibilidade-preservada. Contras: divergência-persistentecomplexidade-mental-de-manutenção. Impacto: baixo.
- **D14e. fallback-headroom-146** (orçamento-global-de-avaliações-NÃO-adicionado-no-ff-por-drift-proibido;headroom-registrado-como-nota-ao-gate/dono;QA-confirmou-headroom-existente).
  - [ ] A: adicionar-orçamento-global-com-token-honesto-Capped(headroom-existente-confirmado-pelo-QA). Prós: proteção-adicional-contra-custos-combinatórios-residuais-em-outros-forms-de-ausência. Contras: nova-política-de-recurso(pode-Capped-em-entradas-hoje-sound—exactamente-o-que-o-ff-evitou);drift-em-status-publicado-requer-re-pins. Impacto: margem-de-segurança-de-recurso-com-custo-de-política.
  - [ ] B: manter-como-está(headroom-documentado;dedup-já-fechou-o-caso-medido-~11×). Prós: zero-mudança;drift-proibido-respeitado. Contras:-outros-forms-de-ausência-com-muitos-divisores-podem-ainda-custar(custo-medicional-só-no-form-146). Impacto: mínimo.
- **D14f. working_digits=16>teto-próprio⇒warning-em-toda-chamada-default** (OBS-a-c33-(b);default-emite-warning-porque-16>clamp-digits≤15).
  - [ ] A: ajustar-default-para-dentro-do-clamp(15) OU ajustar-clamp-para-16(escolher-lado-consistente). Prós: elimina-warning-ruidoso-em-toda-chamada-default(usability-imediata). Contras: mudança-de-default-observável(pode-affectar-precisão-de-consumidores-default);requires-decidir-qual-lado-é-o-intenção-original. Impacto: UX-de-warning-zero-no-default.
  - [ ] B: manter-warning(como-OBS-informacional-registrado). Impacto: mínimo;ruído-consciente.

---

## P2 — MENORES/HIGIENE (doc/registo/cleanup;baixo-risco-cada-um)

### D15. Bundle-menores-DOCUMENTAÇÃO/HIGIENE
- **D15a. parser.c:439 string-literal-"confirmed catalog"** (achado-da-varredura-175b:string-de-MENSAGEM-não-comentário;mudá-lo-seria-mudança-de-comportamento→veio-para-a-mesa-corretamente-comment-only-respeitado-em-1faec8f).
  - [ ] A: atualizar-a-string-de-mensagem-para-verdade-medida(24-nomes-catálogo-atual+reach-note). Prós: mensagem-de-erro-honesta-para-usuários-final(isso-É-output-de-runtime-não-doc). Contras: mudança-de-comportamento-de-mensagem(testes-de-mensagem-existem?varredura-primeiro);risco-baixo-mas-não-zero. Impacto: honesty-de-runtime-messages.
  - [ ] B: manter-string-como-está(stale-mas-fora-do-escopo-comment-only). Impacto: mínimo;stale-documentado-no-frag-175b.
- **D15b. expansão-binding-infix-vs-call-form** (nota-DEC-49-na-fonte-post-175b;relacionado-a-D8-Q2-mas-distinto:binding-de-operadores-"<'/'"-infix-vs-call-form-na-gramática).
  - [ ] A: decidir-com-D8(Q2)como-parte-da-mesma-arbitragem-de-gramática. Prós: coerência-de-decisão-de-gramática-em-um-só-lugar. Contras: acopla-duas-questões-que-podem-ter-respostas-distintas. Impacto: eficiência-de-arbitragem.
  - [ ] B: arbitrar-separadamente(quando-D8-resolution-mostrar-a-direção). Impacto: flexibilidade;mais-itens-na-fila.
- **D15c. tolerâncias-fundíveis-×4-módulos** (c33-(b):clamp-digits≤15+decimal_unit-duplicados-em-4-módulos;fundíveis-em-num_detail-custo≈0;constantes-por-módulo-legítimas-ja-mapeadas-file:line).
  - [ ] A: fundir-em-num_detail(refactor-interno;zero-API-pública-impact). Prós: limpeza-strutural-measures(custo≈0-declarado);reduz-duplicação-de-política-de-tolerância. Contras: refactor-interno-requires-suite-completa-verification(drift-zero-obrigatório);benefício-é-higiene-não-capability. Impacto: manutenção-fácil;zero-impacto-externo.
  - [ ] B: manter-duplicados-com-documentação-cross-reference. Impacto: mínimo;dívida-de-higiene-registrada.
- **D15d. MAT-04↔SHC-121: LinalgOptions{ZeroTest}-ZERO-consumidores** (opção-morta-na-API-pública;linalg-options-não-wired-em-solvers).
  - [ ] A: Wire-ZeroTest-aos-solvers-linalg(custom-zero-test-injection-para-casos-degenerados-edge). Prós: faz-a-opção-existir-realmente(capability-additive-sem-break). Contras: requer-design-de-como-zero-test-se-injeta(em-quais-points);escopo-de-feature-menor. Impacto: flexibility-real-para-linalg-users-com-domínios-degenerados.
  - [ ] B: Deprecated-marcar(additive-only-na-fronteira:pode-marcar-como-deprecated-mas-não-remover). Prós: honestidade-de-API-sem-break. Contras: opção-morta-persiste-com-label. Impacto: clarity-de-API.
  - [ ] C: Remover(opção-morta;ZERO-consumidores=zero-break-real-mas-violates-additive-only-em-headers-públicos⇒EXCEÇÃO-requer-owner-explicit). Prós: limpeza-de-API-real. Contras: QUEBRA-additive-only-house-rule(requires-owner-explicit-waiver);usuários-externos-podem-ter-consumido-não-visível-internamente. Impacto: API-surface-menor-com-risco-de-break.
- **D15e. condición-2 SHC-088** (registrado-como-condición-pendente-de-arbitragem-menordesde-ciclos-anteriores;sem-contexto-completo-neste-resumo—ver-cartão-SHC-088-em-TODO.md-para-details).
  - [ ] A: resolver-conforme-cartão-source(se-o-cartão-source-estiver-acessível). 
  - [ ] B: manter-como-registrado(até-revisão-dedicada).
  - Impacto: depende-do-conteúdo-do-cartão-source.

### D16. Batch-de-registo-higiene (orquestrador-pode-executar-sem-arbitragem-explicita-somente-confirmar)
- [ ] **A: autorizar-sync-de-status-de-cartões-em-TODO.md-após-cada-PAR-permanente**(pattern-já-executado-em-f3390bd-para-176/177;autorização-formal-para-replicar-sem-pergunta-cada-vez). Prós: registro-sempre-current;reduce-ruído-de-orquestrador. Contras: nenhum(real—é-higiene-de-registro-interna). Impacto: eficiência-de-registo.
- [ ] **B: confirmar-política-de-limpeza-build-dirs**(6-rounds-sem-fricção:binários-morram-com-propósito-medido;evidência-textual-nunca;dirs-em-review/ativas-nunca-sem-declaração;logs-de-gate-sempre-preservados-na-raiz). Prós: formaliza-o-padron-consolidado. Contras: nenhum. Impacto: housekeeping-preditável.

---

### D17. DEC-56 (SHC-187, NOVO) — Symbols/Extended emitem texto CRU sem escape → reparseamento silencioso-divergente no consumidor ui
**Contexto medido (c36):** `symbol("a b")`→reparseia MUL(a,b) silencioso; `"a+b"`→Add; `"(x)"`→nome-perdido; `"complex-infinity"`→SUB. Resposta-à-pergunta-(c)-do-c36: os 3 casos DIVERGENTES do c31-B3 (+infinity→SYM / indeterminate→SYM / 3+4i→infix-equivalent=F) TÊM análogos na camada-de-EMISSÃO-da-lib reproduzidos com harness independente ⇒ o boundary-ui NÃO é o lar isolado da classe; insumo-direto-à-D10-canon-(c)/DEC-50. Opções-com-custo-no-relatório-c36 (§registro-central); nenhuma execução (READ-ONLY respeitado). Addenda-SHC-130-registrada: colisões string MEDIDAS `symbol("+infinity")≡PosInfinity` e `symbol("indeterminate")≡Indeterminate` em nós bem-formados (+2 derivadas por leitura, rotuladas).
- [ ] **A — Escaping-canônico-na-emissão:** caracteres-estruturais/espaços/em-symbol-são-escapados(padron-grammar-aware) ou nome-special-token-protectido (`+infinity`→ quoted form recuperável).
  - Prós: fecha-a-classe-raiz(roundtrip-honesty Symbol↔text);mata-os-4-casos-medidos+análogos-lib-side;alinha-com-D10(a)-kernel-canônico-se-arbitrado.
  - Contras: formato-de-saída-muda(para-melhor-mas-muda)—pins/goldens-de-texto-exigem-re-visão;requires-decidir-gramática-de-escape-compatível-com-ui(D8/D9-gramática-work-interage).
  - Impacto: roundtrip-honesty-na-camada-de-saída;desbloqueia-DEC-50-completo.
- [ ] **B — Recusa-tipada-para-símbolos-non-grammar-safe:** symbol-com-espaços/operadores/parênteses→recusa-nomeada-na-emissão(em-vez-de-texto-cru-ambíguo).
  - Prós: refuses-over-guess;zero-mudança-de-formato-para-símbolos-seguros;diagnóstico-canônico-consistente-com-175/175b.
  - Contras: reach-reduzido(símbolos-com-espÇOS-legítimos-agora-recusados-em-texto);usuários-perdem-nomes-descritivos.
  - Impacto: honestidade-conservadora;reach-documentado-como-limitação.
- [ ] **C — Documentar-boundary+warning-aditivo**(emissão-crúa-continua+canal-de-avisa-risco-de-reparseamento).
  - Impacto: meio-termo;menor-mudança;warning-requires-chanal(existe-pattern-OBS-a-working_digits-warning).

*Fim-da-fila. Itens D1–D16; responda no formato "D1=A, D2=B+C, …" ou edite os checkboxes diretamente neste arquivo. Anything-blocked-permanece-BLOCKED-até-resposta.*