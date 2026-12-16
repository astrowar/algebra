# TODO mínimo — só os próximos passos

Resumo operacional de `docs/TODO.md` (~634 linhas, difícil de navegar). Uma linha por item. Gerado em 2026-12-15; ATUALIZADO em 2026-12-16 pelo orquestrador após sinc com a mainline `04aebfe` e despacho do pipeline orchestrator→executores→QA→commit. O detalhe completo, file:line e esperados medidos permanecem no arquivo original — este documento não substitui a fonte única.

## Em voo agora (protocolo de integração ativo — zonas em tmp/orch-integration/zone_map.md)

- SHC-109 piragórico-wiring — **PERMANENTE** (v2 `c87e6b9` + v2b `40e94eb`): produto aprovado-em-todos-os-eixos-pelo-re-veredito (F1/F2-corrigidos-nas-causas; fallback-qx-cru-sem-publicação-falsa; drift-tri-estado-aditivo) + PIN-F1-trocado-para-gatilho-H1-real-com-prova-dupla-de-não-vacuidade (RED-rc=127-na-lib-defeituosa-b3aa099 + verde-na-atual). Gate mesclado final verde (mstate-s109v2b: 31/31+fl). v1 `b3aa099` revertido `be5cd41` no histórico (S1-null-propagation capturado pelo QA adversarial — pipeline funcionando como projetado).
- Auditoria ciclo 15 ENCERRADA (3 áreas, zero S1-WRONG): residual acionável = SHC-098 acima; SHC-101 anotado (dono-da-zona limit alinha doc-vs-impl em `limit.hpp`/apply_point); SHC-102 HOLD-YAGNI (framework assintótico geral >200 LOC EST até consumidor-medido). REPORT FINAL: tmp/briefs/reports/shc_cycle_015_FINAL_consolidated.md.
- SHC-046 follow-up — **LANDADO** (`d4d1479`): guard-de-word-size na base de exact_power fecha bigint-sem-cota; REDUX de escopo medido — exponenciação binária JÁ existia no dono (Integer::pow square-and-multiply desde sempre; reimprimir seria segunda-verdade proibida). Gate mesclado do orquestrador: build RC=0, suíte completa verde, function_length pristine RC=0, include/ intocado. Risco LOW.
- SHC-097 binder-colisão charpoly (S1 candidato, QA-provado) — frente ATIVA (executor `fix-charpoly-binder`, branch `fix/shc097-charpoly-binder`); `characteristic_polynomial([[x,1],[0,y]], x)` publica 0 → guarda de colisão + recusa-nomeada; RED primeiro com pin da QA; risco MEDIUM ⇒ QA antes de integração. Risco paralelo registrado: mesma classe de colisão pode existir em outras portas que aceitam nome-de-variável — varredura éfollow-up do card.
- SHC-056 charpoly — CONSUMIDO/STALE: PACKAGE do executor constata que já foi landado em `61fc17e` sob DEC-51 (repin do pin :647 no mesmo commit); zero diff, portões verificados 2/2 verde. Nada a integrar.
- Assimetria harmonics × menos-unário — frente ATIVA (executor `feat-harm-fold`, branch `feat/harm-fold-unario`); wire `read_affine_folded` no call-site do fold harmônico (~1 LOC); hoje `sin(-(2x))+cos(-(2x))=0` recusa apesar de ambos os lados funcionarem isoladamente. Verificação prévia exigida: GAP-AL já consumado (abaixo) — não re-implementar.
- Auditoria soundness ciclo 15 (READ-ONLY) — front `audit-shc-c15`, relatórios em `tmp/briefs/reports/shc_cycle_015_*`; começa pela área de maior churn, STOP imediato em S1 core-path.
- QA spec-tests antecipadas — frente `qa-spec` (slot QA 1/2), specs dos dois cards ativos em `tmp/qa-spec/specs/`; não-linkadas no produto até integração.

## Recém-landado na mainline (confira antes de qualquer frente nova nesta zona)

- SHC-052 reconciliação-de-comentário — **LANDADO** (`5bfa9b2`): constant_leaf_allowed declara alcance real medido (base concreta obrigatória; expoente símbolo permitido), probe-medir-antes-documentar cumprido, diff 100% comentário, gate mesclado verde (lib+family solver). Risco LOW.

- SHC-051 dedup-borda-\|c\|=1 — **PERMANENTE**: veredito QA APPROVED (prova de que gatilho==condição-de-duplicação exata; pares-idênticos-como-conjuntos em ℝ; repin-legítimo por history — nasceu sem matrícula-de-intencionalidade, contraste com golden_fam_c_sin_zero_unfolded; drift delta exatamente-a-classe-autorizada). Nota S4-info backlog: normalizar radicais-pura-de-inteiros antes do teste-gatilho é opcional-futuro.
- SHC-097 binder-colisão charpoly (S1) — **PERMANENTE**: veredito qa-s097 APPROVED (12 variantes colidentes recusam; goldens byte-idênticos pre/post; negctl duplo diverge; varredura-mesma-classe informativa S5 sem espelhos do bug). Findings registrados: SHC-108 (residual-fold-raiz pré-existente + spec-scratch não-flipa).
- Assimetria harmonics × menos-unário — **LANDADA** (`33f2c79`: retry read_affine_folded no fold, wiring vivo trig_solve.cpp:467 [HARM-UN]; confirmado pelo fragmento tmp/orch-integration/frag-harmfold.md + verificação do orquestrador; probe da QA corrobora sin(-(2x))+cos(-(2x))=0 resolvendo).
- GAP-AL — **LANDADO** (`90e364f`): canonicalização pré-Laurent fecha formas aninhadas + corrige drop-latente de coeficiente; excedeu o card: T2/L1 (adição `1/x+2/x`) fechado com execução confirmada sob esse hash (registrado em SHC-095).
- Parser público revertido — revert-forward executado e COMMITADO (`cae86f0` DEC-50) + portões fechados no estado publicado (`1b0ecf8` PAR-ATÔMICO parser). Texto-I/O vive em `ui/src/parser.c`; políticas Q0–Q7 seguem válidas como design lá.
- SHC-054/GAP-AB UAF `match_squared` — correção DEC-54 **LANDADA** (`e7e696e`): hoisting de `factors` + pino-discriminante declarado.
- SHC-078 FTC-de-polo — fatia-i **LANDADA** (`ef8d145` DEC-55): FTC deixa de publicar Closed atravessando polo de primitiva Fn-transcendental; guard fail-closed segue o resto das fatias conforme DEC-55.
- SHC-088/GAP-AX dono único de tabela-notável — **LANDADA** (`04aebfe` DEC-65 Q3): `src/internal/notable_angles.{hpp,cpp}`; condición-(2) da QA pendente-de-ratificação-arbitral (mecânica cumprida, texto do literal Q3 merece registro). Estimativa-corrigida F1: +3 KiB link-level, não ±144 B.
- SHC-087 busy-loop `exp_arg_add` — **LANDADO** (`e0b7575` DEC-58-B, ~1 LOC); residuais citados pela QA viraram card-consolidado SHC-096 (DEC-67) com gatilho íncode.
- ArcCos `[0,pi]` — guarda `hi:=pi` **LANDADA** (`00f8b9f` DEC-58).
- GAP-AJ quarticas fatoráveis sobre Q — **LANDADO** (`e85c8e1`).
- SHC-073/GAP-AM aridade-excedente + convenções add/mul vazias — **LANDADOS** (`531467e`).
- GAP-AF charpoly simbólico — **LANDADO** (`61fc17e`) sob gate-Q; irracionais numéricos seguem recusados por exact-core.
- Half-slope no fold harmônico — **LANDADO** (`33f2c79` DEC-53).

## Despachável sem decisão nova (backlog puro, zona livre)

- SHC-109 — collapse_pythagorean spelling-only; equivalent()-da-casa prova o resíduo mas nunca é consultado (flip sin²/cos² medido; remoção-vetada-por-ablação, fix=wiring) — frente ATIVA: executor feat-pythag-oracle. NOTA-staleness-confirmada-pelo-ciclo-17: linhas antigas de SHC-050 (landed ccd6b72) e SHC-054/GAP-AB (landed 42cf13b, tan-afim Working) seguem descrivendo estado-pré-fix nos cards-fonte — varredura-de-staleness é responsabilidade-do-orquestrador no próximo ciclo documental.

- SHC-098 — **LANDADO** (`77239a8`): row_pow_parametric no dispatch Pow (+15/−0), RED 14-falhas, esperados sympy-exatos, gate mesclado verde 31/31, Δ+144B module_budget. QA VEREDITO **APPROVED** (zero S1/S2/S3; 15×54 pontos exatos independentes) ⇒ LOTE PERMANENTE. Follow-up registrado: S4-N1 coerência nonzero(slope).

- ~~SHC-046 follow-up~~ — EM VOO desde 2026-12-16 (ver seção acima): guard de word-size da base e exponentiação binária em `exact_rational_power` (src/numeric/num_detail.cpp:70).
- SHC-091..SHC-095 (auditoria ciclo 14) — backlogs numerados com gatilhos: canal-de-domínio-ramo-gated (DEC-66) · reach-map descritores (Legendre/Hermite) · forcantes-com-raízes-complexos-na-variação · Bernoulli/Riccati-com-verificação-DEC-39 · integral-de-cot-na-separável. Backlogs-sem-DEC: CAND-D/I/J.
- SHC-096 normalizações-de-exp-residuais — gatilho DE ABERTURA: consumidor-fraseado-medido OU promoção-por-exemplo-errado-medido; nenhuma frente de código enquanto o gatilho permanece íncode.

## Aguardando decisão arbitral antes de implementação

- ⚠️ SHC-110 —DirectIntegrate/Separable publicam solução-com-residual-autoconsistente-mas-refutado-por-sympy (y''=y → série-em-y com residual_verified=1); auditor delega severidade ao dono: wrong-value-publicado (S1 máx) vs semântica-current-como-contrato (gap-de-validação). Decide-se a política-de-verificação-de-soluções. Relatório: tmp/briefs/reports/shc_cycle_017_*.md.

- ⚠️ SHC-104 — **S1 SOUNDNESS NA MAINLINE (prioridade-alerta)**: kMulZero publica 0·(±∞/complex-inf)=0 enquanto equivalent() da própria casa RECUSA a igualdade; DEC-13 governa ⇒ guarda-a-vencedora é decisão do dono. Endurecimento ~5–10 LOC EST. Relatório: tmp/briefs/reports/shc_cycle_016_*.md. PREP canônico-independente LANDADO (`a764a18`, gate mesclado verde 31/31): specs-i-ii pendentes-com-marcação + controls duros verdes; RED próprio reproduziu triplo-concorde; land futuro = flip-de-uma-linha de kShc104GuardLandado. PREP-complex-collapse LANDADO (`fa0b3d6`, gate mesclado verde 31/31): specs-i/ii sob PENDENTE-SHC-093A (corpus 16 pares, esperados Fraction-zero-flutuante) + controles-duros duráveis; descoberta-extensão: controles RACIONAIS também opacos ao colapso ((1+i)+(1−i) não fecha — confirma SHC-103); SOME-asymptotics deliberadamente-fora até arbitragem-definir-corte. Destrava fatia-i do 093-A E S2/R2 do design-Real num flip único. PREP-SHC-108 LANDADO (`56f8f3e`, gate mesclado verde 31/31): specs-i/ii sob PENDENTE (corpus 7 raízes m+s√d por polinômio-mínimo-mônico, esperados Q-exatos) + controles-duros; RED refinou o problema — formas nuas (√d)²−d JÁ colapsam e simplify×2 fecha em 0 ⇒ falta normalizar-antes-de-dobrar na rota poly_canon (possível fix-de-ORDEM-no-registro, NÃO machinery-novo); sub-decisões-de-domínio listadas-em vez-de-presumidas. PREP-SHC-111/108 LANDADO (`f203ed9`, gate mesclado verde 31/31): idempotência+paridade sob a MESMA flag kShc108FoldLandado — o land normalizar-pré-dobra flipa os 11 pendentes-de-uma-vez; medições-c18 REPRODUZIDAS-no-HEAD-pelo-executor (não-especificou-sobre-premissa-de-relatório); pins BUG-20/21 intactos-coerentes-com-ABL-C18-1. PRÉ-MEDIÇÃO-complex pronta (tmp/orch-integration/premeasure-complex.md): âncora HY-03 limpo 921104B/dono-44656B (headroom ~157KiB); rota-(A2)-pré-desugar-ADD/MUL-com-átomo-i PROVA-VIÁVEL-por-probe-hoje (~25–45 LOC EST, zero superfície pública, +2–6 KiB, sem-risco-de-ramo); ⚠️ SUB-DECISÃO-DE-ESCOPO p/ árbitro: colapsar também i-SÍMBOLO flipa pin CPL-07/D28 core_format_test.cpp:39-42 ('3+xi não colapsa') — excluir-símbolo mantém verde; P3-reconciliado-por-medida (aparenta-real-sem-colapso confirmado).
REGRESSÕES-cases-c16 LANDADAS (`c7ec028`, gate mesclado verde 31/31): 7 ausências-documentadas + asserts-duros determinísticos (A23/E05/B02/B05/B06) + D03 sob-PENDENTE; não-cobertas com motivos (duplicação-prep-104, crash-B01..B04-awaiting-guards, zonas-c17).
- SHC-105 — quinto-sítio-cru + Pow-arity-3-B05 publica-x-descartando-args; decisions node_invariants.hpp (junto SHC-044) bloqueiam guards ad-hoc.

- SHC-103 (TIPO-REAL-COM-EXPRESSAO, demanda do dono) — DESIGN ENTREGUE (tmp/design-real-type/DESIGN_REAL_TYPE.md): aguarda 3 arbitragens do dono — R1-tipo-novo vs R2-preservação-aditiva-nos-nós [medições favorecem R2-primeiro]; fatia-S2≡SHC-093-A-i (união/split); S6 canal-numérico-opt-in agora-vs-YAGNI. Perdas medidas P1-P8 nomeadas com file:line; reconciliação kComplexRealOnly pré-código (§5.7).
- SHC-100 — normalização-canal-condições: fix PRONTO (+7/-1, donos integ_detail.cpp:755 etc.) mas bloqueado: pins l8/dec11 em TU com WIP alheio + escolha-de-canon (a) constant-first pleno vs (b) zero-only-fold — aguarda arbitragem do dono + serialização atrás do land SHC-098 + REPIN-R2. Frag: tmp/orch-integration/frag-cond-normal.md.
- SHC-132 sextos-racionais-forward — **PERMANENTE**: veredito qa-s132 APPROVED (zero S1/S2) — lattice-completo k=0..11 provado-exato via sympy (verificador-self-testado-contra-flips-deliberados), formas-equivalentes-convergem-mod-2π sem divergir, PROVA-do-tan-confirmada-independentemente (todo-sextos-nonzero∈{±√3/3,±√3,zoo} — nenhuma-marca-racional-faltante; omissão-consistente-com-DEC-65Q2-não-gap-disfaraçado), repin-FORTALECIDO (remove só sen(π/6)-obrigatório + adiciona negativos-mais-fortes), goldens-quartos/tan/polo byte-idênticos. Observações-pré-existentes-registradas-O1(simplify/limit-não-consomem-marcas-forward — idêntico pré/pós, cartão-futuro-candidato)/O2(simetria-arctan-vs-tan-coerente-design-da-tabela). Repro-mínimo: tmp/qa-s132/probe_post.exe|diff-out_pre.txt.
- SHC-125 square_free S1 — **PERMANENTE** (`22e358a`): veredito qa-s125 APPROVED com soundness-POR-CONSTRUÇÃO provada (Σm_j·deg(C_j)=deg(f) ⇒ quociente-necessariamente-constante-exato em Q[v] ⇒ failure=None⟹recomposição-fecha independentemente-de-família; 331/331 publicações recompõem EXATO via Fraction externo); drift-tri-invariante limpo (as 155 mudanças-de-content SÃO-exatamente-os-casos-onde-o-pré-fix-publicava-recomposição-que-não-fechava); custo deg≤10 sem-overhead-visível (+25–35% micro-loop O(deg²) aceitável). S5-pre-existente-registrado: scaling super-linear-em-produtos-de-lineares (idêntico pré-fix) — cartão-performance-futuro-candidato fora-do-diff. Round-trip QA #3 do dia: aprovado direto no v2 pós-vacuidade-corrigida.
- REGRESSÕES-cases-c17 LANDADAS (`4ab1b0c`, gate mesclado verde 31/31): C17-07/08/09 sob marcadores-PENDENTE-SHC-110 com AMBAS-as-leituras-registradas (A=S1-wrong-value / B=contrato-literal-do-residual) e controles-duros-válidos-sob-qualquer-vencedor; não-convertidas-com-motivo (duplicação-edo006_6, zonas-alheias, SpecialODE-já-pinado). Flip-pós-arbitragem-documentado-no-comentário.
- SHC-093 — forcantes-complexos-na-variação: despacho bloqueado por medida (causa-raiz em src/algebra/complex.cpp NORMALIZAÇÃO + integrate.cpp com WIP de outra frente); opções (A) serialized-owner fatias i+ii [recomendada], (B) lote-parcial-local, (C) undetermined-coefficients HIGH-design — aguarda arbitragem do dono. Evidência: tmp/orch-integration/frag-ode-093.md.
- SHC-099 — caudas quadráticas com √d∉Q recusam CORRETAMENTE por DEC-63/65 mas sem golden_absence: pins-aditivos-agora vs esperar-política-de-radicais (card do auditor ciclo 15 p2; decisão NÃO tomada).

- GAP-AE (`sin(i·x)=i·sinh(x)`) — ausência declarada no código; publicar exige política de ramo/domínio na fronteira complexa onde o ciclo 6 achou S1.
- BUG-SHC-037/DEC-40 — `(e^t)^r` para expoente racional sem hypothesis; três formas candidatas roteadas ao árbitro (fronteira medida é π ⇒ condição pode ser RESTRIÇÃO MODULAR).
- GAP-AI — Ferrari sobre extensão algébrica (resolvente fora de ℚ ou negativa): toda quartica genérica recusa; custo médio-alto + design doc.
- GAP-AK — interseção de polinômios sem resultante/mgcd: `x²−2` e `x³−2x` compartilham raiz 0 mas publicam NotSupported total; custo alto.
- GAP-AD — disjunção para zeros-de-produto (`a·sin x=0`, `sin²x=0`): superfície pública nova ⇒ HIGH por §4.3.
- MAT-02 — BACKLOG-HOLD com gatilho declarado; limitação real em `linear_programming.cpp:49-51`.
- SHC-GAP-F motor de somatório geral — PENDENTE DE ARBITRAGEM (maior impacto usability do ciclo 2; zona `src/calculus/series.cpp` livre).
- Parser redirect capabilities UI — capacidades text-I/O pertencem a `ui/src/parser.c`; decisões de consumidor-de-UI (decimal-exato-vs-float) em aberto.

## Pendências técnicas nomeadas (não bloqueiam frentes)

- PAR ATÔMICO residual — pin api_shape dos símbolos removidos pelo revert + regen HY-07 ordem D→E no merged-state serial (domínio do integrador).
- Beta/gamma do fold harmônico — c≠0 e frequência incomensurável ficam para fatia futura após consumidor concreto; product-formas são GAP-AD.
- GAP-R — refinação modular k·r∈ℤ em potências exponenciais: condição sharp real, exige predicado novo de faixa-de-Im (HIGH desproporcional ao fix).
- BUG-MATCH-SQUARED-LIFETIME residual — read-after-free a jusante sob reuso agressivo do alocador; material preservado no espelho da frente.
- G1 follow-up — menos-unário não dobrado continua recusando em outras portas além do solver (fronteira de canon-core; mudar forma canônica global seria drift de goldens).
- Ratificação condición-(2) SHC-088 — literal Q3 vs implementação (zeros em fn_catalog por critério Q3(i)); mecânica verde-byte-idêntica, texto depende do árbitro.

## Fila antiga de decisões (DEC-F) — retomar quando houver capacidade

- DEC-F1 — medir consumidores de `x^0→1` antes/depois; poucos fecham, muitos revertem para convenção C com header.
- DEC-F2 — consolidar troca de convenção temporal por domínio lateral; golden pin existente marca exatamente o que muda.
- DEC-F3 — avaliar `allow_approx` default-off somente APÓS a variante B ser avaliada (guardas ESP32 via size_budget.sh).
- DEC-F4 — escrever design doc de integração-definida-region-first (IntegrateOverRegion congelado atrás desta decisão).

## Linha de corte — o que NÃO é próximo passo

Linha BS3(2) está descartada definitivamente por impossibilidade analítica provada (nó-set {0,1/2,3/4} não admite estimador universal; busca exaustiva em ℝ⁴ fecha a família). GAP-X permanece HOLD observational (a capacidade existe por caminhos públicos; fechar pagaria combo HIGH desnecessário). Sistemas acoplados e upgrade de status Generic→Complete estão em backlog-HOLD com gatilhos declarados, colidindo com pins vivos SOLV-002. SHC-089 (GAP-AU múltiplos-ângulos) em HOLD até consumidor-fraseado-medido (DEC-65 Q5).