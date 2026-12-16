# BLOCKING — tudo que atrasa o desenvolvimento (registro 2026-12-16)

> Itens que NÃO podem progredir agora por decisão pendente, dependência externa ou gatilho dormente.
> Nada-aqui-está-bloqueado-sem-motivo-registrado. Quando-desbloquear: migrar-para-TODO.md(fila) ou-BUGS.md(registro).
> Divisões: **A** = aguarda-decisão-do-dono · **B** = aguarda-hardware/dependência-externa · **C** = gated-por-gatilho(dormante).
> Detalhe-completo(prós/contras/checkboxes/opções-com-custo)evidência): `docs/mesa_decisoes.md`(D1–D17, fila-SHC-distinta-aberta) e `docs/decisoes_dono_2026-12-16.md`(questionário-solver/embedded-já-respondido-parcialmente-executado).

---

## A. AGUARDA-DECISÃO-DO-DONO

### A1. Fila-SHC (`docs/mesa_decisoes.md` D1–D17 — aberta; responder-no-formato-"D1=A, …"-ou-editando-checkboxes)
| Mesa-ID | Item-resumo | Estado-de-prontidão |
|---|---|---|
| D1 | Cluster-definedade #1 (indeterminados/pólos/gate-central-canônico; bugs B-03) | prep-verificado `kClusterDefinedLandado`; c30-b mediu-capacidade-sound-já-codificada-no-canônico(restante=contrato+wiring); c35-assimetria-limit.cpp:117-reforça |
| D2 | SHC-179 bracket-apertado-uni-lateral(vazamento-S1; bug B-01) | opções-A/B/C-com-custo-no-relatório-c34 |
| D3 | SHC-180/O1 guard-de-massa-generalizado-vs-warning(bug B-02) | veredito-de-classe-c34(instâncias-vs-classes); pins-colidentes-tabelados |
| D4 | node_invariants guard-central-vs-local(bug B-05 família) | custo-calculado-das-duas-opções(c30-a; dado-duro SEGFAULT-ablação) |
| D5 | SHC-169 solve_values-perda-incógnitas(op-A publicar-todas/op-B recusa-tipada; bug B-06) | pin-flip-ready(2abd48f runner-novo) |
| D6 | SHC-168 ponte-gr-X03 single-pass×fixpoint(op-A normalizar-Gate-1-verde-zero-pins/op-B declarar-header; bug B-12) | pin-flip-ready(2abd48f); Gate-1-medido(c29 ablação-31/31) |
| D7 | SHC-178-i/ii classificação-overflow(op-A post-assemble/op-B resource-limit-pré; bug B-07) | pin-flip-ready(b42555b kPrepMesa3Landado) |
| D8 | DEC-49-Q2 bare-catalog-name(aceitar-devocional/recusa-tipada/aceitar+warning; bug B-08) | pin-flip-ready(50a1ad4 SMU_PREP_SHC173_LANDADO) |
| D9 | DEC-49-Q1/Q3 teto-texto-vs-bignum(estender/diagnóstico-honesto/sequenciado; bug B-09) | pin-flip-ready(50a1ad4); tabela-Q0–Q7-linha-a-linha(c31-§3a) |
| D10 | SHC-100 canon (a)/(b)/(c) formas-canônicas(±0/roundtrip/cross-path; bug B-11) | inputs-medidos:c30-±0+c31-B3-disjunção+c36-análogos-lib-side; WIP-integ_detail-pausado-sha256-preservado(NUNCA-stagiado) |
| D11 | SHC-110 severidade-ODE-y''=y(gate-estrito/status-honesto/manter+documentar; bug B-14) | sem-prep-flag(decisão-de-policy-pura) |
| D12 | RADICAIS/GAP-AI(torre-algébrica-geral/recusa+boundary/estagiar-quadráticas-099) | reach-map-148+notas-G1/G2/G3 mapeados |
| D13 | SHC-147 ponte-charpoly×atalho-Ferrari(ablation-provhou-redundância-de-respostas; remover/wire-todos/manter+documentar) | regra-6-satisfeita-para-remoção(medir-perf-pré-commit-se-remover) |
| D14a–f | Bundle-menores-código: FailureKind-polo(shared-request-do-fix)/expr_face-risco(refutar-ou-aceitar)/refinar-guard-152(absoluto-vs-relativo)/políticas-de-teto-divergentes(unificar-cross-motores)/headroom-146(orçamento-global)/wd-warning(default-16>clamp-15) | cada-um-independente |
| D15a–e | Bundle-menores-doc/higiene: parser.c:439-string-literal/bundling-expansão-infix-vs-call-form(com-D8?)/tolerâncias-fundíveis-×4-módulos(custo≈0)/MAT-04↔121-ZeroTest(wire/deprecated/remover-additive-only-waiver)/condición-2-088(ver-cartão-source) | micro-decisões |
| D16a–b | Batch-registo: autorizar-sync-de-status-de-cartões-pós-PAR(sem-pergunta-cada-vez)/confirmar-política-de-limpeza-build(formalização-do-padron-6-rounds) | operacional |
| D17 | DEC-56 escape-símbolos/emissão(escaping-canônico/recusa-tipada/documentar+warning; bug B-10) | opções-com-custo-no-relatório-c36 |

### A2. Cartões-legados-AGUARDA-DECISÃO(não-cobertos-pela-mesa-SHC;detalhes-em-TODO_old)
- **GAP-A** caudas-infinitas-impróprias: ∫₀^∞dx/(1+x²) RECUSA embora valha π/2(mesma-integral-em-[−1,1] publica π/2); ablação-A3 mostrou-remover-improper_upper_limit-deixa-suíte-VERDE(cobertura-zero-na-borda-infinita; mascarado-por-fatia-lateral); limit() público JÁ-returns-Exists→falta-ligar-à-publicação(est.40–70-LOC,risco-MEDIUM); converter-recusa-em-publicação-toca-contrato-de-honestidade⇒arbitragem. Vizinhos-recusados-medidos:1/(x²−x+1), cos(2x)^{-2}, cos(x)^{-1}.
- **GAP-F** motor-GERAL-de-somatório-ausente: series_sum(fatia-geométrica `12008ab`) É-a-capacidade-inteira-da-família(abl-C2-1:nenhum-caminho-geral-atrás⇒nem-LEGIT nem-MASKING); propostas-baratas-registradas(split-linearidade~20–40-LOC+reindexação-r^{ck}); vizinhos-que-recusam-com-verdade-medida:Σk(½)^k=2,(½)^{2k}=4/3,soma=7/2,(⅔)^k=3,−ln2,três-termos=3/2; maior-impacto-usability-do-ciclo-2;zona-src/calculus/series.cpp-livre.
- **SHC-128** política-Fn-divergente: res/gcd aceitam sin(x)-como-variável-formal(sound,medido) enquanto quotient/degree recusam; consistência-de-política-em-poly-APIs=decisão-do-dono(c20).
- **SHC-165** hypothesis-matching-puramente-estrutural: −((1/2)π)-dispara-arcsin(sin x)=x mas (−1/2)π-plano e add(x,0)-subject não(par-consumidor-SHC-139-canais-inconsistentes); normalização-de-hypotheses-antes-do-cluster.
- **DEF-EVAL-CST** bordas-CONSTANTES-opacas(euler()/pi()) em integrate_definite: ∫₁ᵉdx/x devolve unevaluated/NotSupported embora log(x)+C exista(log(e)=1 já-dobra-via-local_identity_fold calc_detail.cpp:338; log(1)=0 pela tabela); bloqueador-NÃO-é-técnico:integrate.cpp:1295 exige-AMBAS-bordas-Rational antes-do-wiring-F(b)−F(a) e gate-CAL-001(integ_detail.cpp:1000) só-aceita-Rational—não-há-ordenação-de-constantes-opacas-no-motor(grep:nenhum-comparador); opções(A)-FTC-formal-sob-ConditionalUnchecked /(B)-Closed-pleno-só-integrando-structuralmente-LIVRE-de-polos+ConditionalUnchecked-restantes(composta~+300–600-B-est)/(C)-manter-ausência-POR-DESIGN; recomendação-da-missão-exec3:A+B.
- **INT-05** Weierstrass t=tan(x/2)(SR-66/67,famílias-2.55x): framework-novo-de-substituição-simbólicaOU-versão-mirada-linear-fracionária(N2=OPCAO_C); AGUARDA-ESCOPO-decidido(N2=OPCAO_A-diferiu;meta-batida).
- **INT-08 / INT-12** HOLD-POR-ESCOLHA-DO-USUÁRIO:L6-COMPLETA-recorrências-trig/hiperbólicas+(motivo-técnico-defasado:CAL-001 d980b5c/CAL-003 c9c48e7/SOLV-D1 26b2416;extensão-além-da-meta)/multi-radical-normalization(duas-bases-sqrt-distintas-no-mesmo-denominador).
- **SLD-06** interseção-multi-equação-estendida-a-radicals/símbolos(candidatos-cruzados-exigem-canal-conditions+subst-canônica>60-LOC sobre canon_rat_functions_equal); SKIPADO-no-sub-lote-F1; dono=G onda-GM/Bloco-5.
- **SHC-099** caudas-quadráticas-√d∉Q(recusam-corretamente-por-DEC-63/65-MAS-sem-golden_absence;ausência-não-pinada-pode-flipar-silenciosamente): opçõespins-aditivos-agoraOU-esperar-política-de-radicais; gatilho:qualquer-frente-na-zona-integrais-conferir-este-card-antes.
- **GAP-AE** ângulo-imaginário-trigonométrico(pergunta-do-dono-2026-12-15:sin(i*x)=i*sinh(x)?): NÃO-implementada;ausência-DECLARADA-no-código(trigonometric.cpp:180-181;i-como-CONSTANTE-SIMBÓLICA-opaca-sem-máquina-complexa);distinção-obrigatória-das-irmãs(sin(ix)=i·sinh(x)-perguntada-vs-sinh(ix)=i·sin(x)-nomeada-no-comentário)-nenhuma-com-rewrite-dedicado; publicaçãosin(ix)→i·sinh(x)-exige-política-de-ramo/domínio+toca-território-complexo(onde-o-ciclo-6-achou-S1-exp_power_rule-BUG-SHC-037/DEC-40).
- **ROAD-005** representação-de-TAUTOLOGIA-em-reduce_equations(nó-True?especialização-de-statement?):gap-real-é-tautologia,NÃO-implementação(premissa-JÁ-EXISTE-confirmada;reduce_equations-existe).
- **SHC-100-despacho-bloqueado-me-dido**(executor-stop-and-report;frag tmp/orch-integration/frag-cond-normal.md): dono-descoberto integ_detail.cpp:~755(caminho-denso-monta-nonzero(add(x,−raiz))SEM-fold-enquanto-irmãos:765/:820-canonicalizam-via-fold_exact); RED+fix-prontos(+7/−1,40/0-verde,drift-zero-de-valores-byte-a-byte,só-FORMA-muda); BLOQUEIO-DUPLO:(1)-COLISÃO-LIVE-test_l8_fracoes_parciais+dec11_guard_pins-em-tests/calculus_integral_series_test.cpp-com-WIP-vivo-da-frente-SHC-098⇒REGRA-PIN-ATÔMICA-proíbe-stage;(2)-DECISÃO-DE-CANON-(a)-fold-exact-constant-first(determinismo-pleno;repin-l8+reorder-declarado)-vs-(b)-zero-only-fold(drift-mínimo;deixa-inconsistência-rota-denso×paramétrica=a-própria-classe-do-card); executor-pede:arbitrar-canon+autorizar-serialização-atrás-do-land-SHC-098+REPIN-R2-dos-dois-asserts-no-MESMO-commit(precedente-DEC-51/DEC-53); código-pronto-e-verificado-nas-duas-leituras(conclui-em-minutos-após-decisão); WIP-preservado-sha256-na-tree.
- **SER-SUM-slice** fatia-geométrica:PENDENTE-exigia-decisão-de-superfície(API-pública-nova-series_sum)—MAS-series_sum-JÁ-EXISTE-em-produção⇒verificar-staleness(TODO.md-§4-fila-verificar-antes) antes-de-tratar-como-fila.
- **COB-10 passo-5** CAT-migração: arbitrado-como-LOTE-ISOLADO-atômico(DEC-26@bb7bbb0;pré-requisito-sonda-record_trace-INTACTO-e-eliminatório;ALTO-impacto-revisar-primeiro)—"aguarda-revisão-de-design"; passo-6(fusão-identidades-TRA-13..16)PARADO-com-gatilho(precedente-EQ-23).
- **Appendix-D design-decisions(DES-01..DES-09)**: DES-01-internalizar-Node+fábricas-validadas(pré-requisito-do-alvo-embarcado;dona-da-tag-F9);DES-02-normalização-NA-CONSTRUÇÃO(exceção-Hold/Inactive);DES-03-semântica-dos-relacionais(parcial);DES-04-orçamento-restrito-completo(arena/nó-compacto/traversal-iterativo;parcial;relacionado-à-missão-arena-B);DES-05-identifier-sem-heap-até-o-fim(<sstream>-do-formatador-pendente;parcial);DES-06-integrais-impróprias-GAUSSIANAS-⟨m|xᵏ|n⟩(fatia-9bb5c24-fechou-limite-da-primitiva+ray_pole_status+cauda-exponencial-afim;−inf-aberto;gaussianas-HOLD-pin-OSC-PT);DES-07-Hermite-nativos-H_n(pin-OSC-PT);DES-08-autovalores-NUMÉRICOS-iterativos(Jacobi/QR-simétrica;desbloqueia-rota-hamiltoniana-FD;pin-OSC-PT);DES-09(ver-TODO_old).
- **NUM-MULTIRANGE** integrate_definite-multi-range-com-limites-dependentes: failure-declarado(src/numeric/integrate.cpp:13;casa-com-XDO-03/DEC-03); BLOQUEADO-por-decisão:depende-da-FTC-plena/XDO-03,que-DEC-03=D-congela-atrás-do-doc-de-design-DEC-F4(sessão-dedicada); destrava-quando-DEC-F4-landear(registrado-para-não-ser-redescoberto-nem-reespelhado-como-executável).

## B. AGUARDA-HARDWARE/DEPENDÊNCIA-EXTERNA

| ID | Item | Dependência-exata |
|---|---|---|
| SZ-P1-fase2 | LTO default-OFF→ON no perfil embarcado(−48% xtensa real medido vs controle-gc-sections; goldens byte-idênticos; UBSan limpo; frames quase-neutros integrate_node−96B) | Hardware-físico-para-o-protocolo-de-pilha-do-lto_report+IRAM/ISR-com-GCC-do-IDF(risco-residual-real;zero-avisos-no-bare-metal-não-prova-nada-sobre-IRAM) |
| SZ-HWM-elo2 | HWM DINÂMICO(xtensa)→recalibração-do-teto-512(SZ-P4/DEC-23:MANTER-512+fronteira-N*=509/510-documentada;lowering/raising-rejeitados;recalibração-SOMENTE-aqui) | QEMU-exige-libSDL2-sem-sudo(+pool-404)ou-hardware-físico;uxTaskGetStackHighWaterMark |
| ARENA+S3 | Missão-arena(guidada-pelos-números-do-HWM)+S3-da-Onda-S-fundido(0,76-KB-mexe-na-representação-bignum=mesmo-código-que-small-buffer-Integer-de-D4-vai-reescrever) | Números-do-HWM-dinâmico(B-acima)+design-small-buffer/arena(SZ-P3:~80%-das-~14k-allocs/op-temporários-bignum-Integer-vector<unsigned>;exige-design-antes-de-patch) |
| P-SAMPLER-RATIONALS | Sampler nintegrate(re-AUTORIZADO-pe-lo-dono-2026-12-16:SIM-como-missão-própria-DEPOIS-de-D4;ressalvas-expressas:ordem-FP-pode-mudar⇒verificar-goldens-que-cobrem-nintegrate;resultado-continua-Estimated(F10);allocs/op≠pico-de-heap) | D4-dinâmico(B-acima)+conflito-registrado:a-rejeição-anterior-por-medição(zero-allocs-economizados⇒rota-diádica§MED/QV2-2-profundidade-racional-limitada-com-DOIS-pins)-permanece-como-fato-histórico-até-nova-evidência;o-dono-prevalece-enquanto-autoridade |
| PORTÃO-F3F5 | Solver-engine F3–F5(reavaliação-pós-F2-com-custo-real-de-famílias-e-π;análise-acionável-já-na-fila-TODO-§2) | Dados-post-F2existem(report_fecho);a-decisão-do-portão-é-do-dono-após-o-report-de-custos |

## C. GATED-POR-GATILHO(dormante;não-acionável-enquanto-o-gatilho-íncode)

| ID | Item | Gatilho-declarado |
|---|---|---|
| LIM-GLD-GAPS(a)(b)(c) | Resíduos-GLD-01:coeficiente-simbólico-em-Mul-aninhado(a·sen(a·x)/x@0-real-a²;exige-flatten-pré-canonicalização-antes-do-gate)/expoente-simbólico((1+x)^a−1)/x@0(Pow-com-expoente-não-inteiro-fora-do-catálogo-de-diferenciação)/parâmetros-simbólicos-na-rota-geral(eval_at-só-reduz-a-Q;hoje-cobre-via-fast-paths-CPL-08/09) | DEC-25@bb7bbb0:ausência-honesta-definitiva-enquanto-não-gatilhado;gatilhos=card-concreto-ou-canonical-kernel-ganho-redução-paramétrica;revisão-forçada-na-próxima-QV;custo-ordem-do-lote-GLD-01(+1088-B-compilados-medidos-§9.11) |
| DEC-17(COB-05) | Normalização √8→2√2 muda forma canônica⇒cascade-de-goldens-em-solver/cardano/format/tests | ADIADO-COM-GATILHO-OBSERVÁVEL(ALTO;bloqueado-pela-proteção-de-dado-de-referência) |
| DEC-44(BS3(2)) | Integrador-Bogacki-Shampine-3(2) | BACKLOG-HOLD:fatia-α-FALHOU-POR-PROVA-NEGATIVA(busca-exaustiva~400k-pts:melhor-pior-caso-θ=−2.4299,desvio×22.7,spread-4.15× vs gate<1.05;calibração-invariante-em-μ) |
| MAT-02 | LP-com-entradas-NÃO-RACIONAIS(constraints/rhs/bounds);ausência-honesta-declarada-em-produção(linear_programming.cpp:49-51) | Consumidor-concreto-medido-exigindo-LP-sobre-dados-não-racionais(symbol-livre-permanece-NotSupported;entrada-não-polynomializável-exige-decisão-de-sinal/DOMÍNIO-próprio) |
| NUM-OPT-CONST | Otimização-com-restrições(min s.t.constraint)—ausência-estruturada-hoje | Fora-da-trilha-atual(conformance-§1.15) |
| NUM-CONTOUR | nintegrate_contour:ausência-declarada(núcleo-sem-avaliação-complexa) | Depende-da-ilha-CPL(CPL-04) |
| ROAD-006 | Propagar BoundKind::Estimated do RK4 para interpolate(hoje-devolve-Unknown-sem-error-model-próprio) | BACKLOG-HOLD-com-gatilho(+100–300-B-EST;consumidor-de-interpolação-com-bound) |
| ROAD-011/012/013 | Açúcar gradient/jacobian/hessian(thin-wrappers/composições;hessian-INEXISTENTE-hoje) | BACKLOG-HOLD-abre-por-consumidor;ROAD-013-depende-conceitualmente-de-ROAD-012;goldens-triviais-estilo-∇ |
| EDO-002b | Eventos/cruzamentos-no-integrador-adaptativo(reusar-bisseção-de-roots.cpp) | +2–3 KiB EST.+superfície-pública-nova-OdeEvent(regen-HY-07+revisão) |
| EDO-005 | Métodos IMPLÍCITOS/BDF para rigidez(laço-implícito-sobre-rat_gauss_solve+jacobiana-via-diff*) | ≥8–12 KiB EST(~3× o lote DP5);prioridade-roadmap-#3-stiff |
| EDO-008.5 | Fallback-Frobenius-em-ponto-singular-regular(terceira-camada-de-casamento) | BACKLOG-deliberado;ausência-já-honesta;capacidade-nova(~KiB)⇒decisão-própria |
| EDO-R-MULT/R-LAPLACE/R-AUX | RKF4(5)+BS3(2)-alternativos(BS3(2)-hold-por-prova-negativa-DEC-44)/LAPLACE-símblica(machinery-de-transformada-não-existe;BACKLOG-HOLD-duro)/reinício-após-descontinuidade+preservação-de-invariantes+detectação-de-singularidade-DURANTE+análise-de-estabilidade(sem-card) | Unificação-roadmap-edo;cada-um-com-estimativas-em-TODO_old-§EDO |
| CPL-01/04/06/09/12/13 | Ilha-COMPLEXA-formal:prova-de-partes-reais(D11/D15)/Numeric-sem-slot-imag(CPL-04-pré-requisito-de-NUM-CONTOUR)/limites-direction-Complex+predicado-domínio(em-Assumptions)/motor-ASSINTÓTICO-novo(1^∞+dominância-exp×potência;fora-do-orçamento-de-lote;gap-formal-declarado)/parser-sem-literal-complexo(3+2i-não-parseia;borda/parser;decisão-de-superfície)/verificador-\|p(root)\|≈0-exige-avaliar-em-ponto-complexo(NUM-04) | GAP-FORMALs-registrados(desde-ciclos-de-complexos);CPL-07..11-já-landados-cobriram-onda-parcial |
| GAP-X | Camada-de-AVALIADOR-ausente-em-presets(zeros-algébricos,sin(pi),x−x-invisíveis-ao-transform);observacional,sem-wrong-value-publicado;adjacente:walkers-profundos-sob-Lambda/Hold/Piecewise-e-consumidores-ui/examples-não-executados(limitantes-declarados-do-ciclo-7) | Valor-de-usuário-não-medido;BACKLOG-PURO-sem-colisão-de-pin(abre-com-consumidor-medido) |
| OBS-RULE-DELAYED-NINHO | Engine-rules↔examples(card-TODO_old:169;mapeado-linha-a-linha-pelo-c35-NÃO-aderente-à-zona-séries) | Backlog-registrado;abre-com-frente-na-zona-engine-rules |
| SHC-126/127-trigger-gated | Cards-de-gatilho-registrados-em-ciclos-19/20(ver-TODO_old-§1) | Gatilhos-declarados-em-cada-card |
| SER-142-STALE | Card-aguarda-arbitragem/não-recriado(o-próprio-TSV-do-c35-declara;pin-shape-colidiria-com-a-mesa) | Arbitragem-da-mesa/quando-landear-atsérie-de-conversion-reativá-lo-com-dedup |

---

*Regra-de-manutenção: todo-item-aqui-precisa-de-MOTIVO-registrado(quem-decide/o-quê-conta-como-desbloqueio); desbloqueados-migram-para-TODO.md(com-status)ou-BUGS.md(correção-landada); nada-é-apagado-silenciosamente(histórico-completo-em-TODO_old.md).*