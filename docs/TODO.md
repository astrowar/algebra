# TODO universal do SymMath — FILA ATIVA (reestruturado 2026-12-16 a pedido do dono)

> **Proveniência:** este arquivo contém APENAS itens na fila para serem tratados/executados.
> O registro histórico completo (todos os cartões SHC/NUM/LIM/SZ/INT/SLD/MAT/EDO/CPL/DES/DEC/COB/MED/HIST,
> bugs corrigidos antigos §1.1, decisões respondidas §3, procedência §9) vive em **`docs/TODO_old.md`**
> (renomeado de TODO.md via `git mv`, histórico preservado). Referências antigas do tipo "TODO.md:NNN"
> em relatórios/briefs resolvem contra `docs/TODO_old.md`.
> Divisões irmãs: **`docs/BUGS.md`** (defeitos conhecidos medidos) · **`docs/BLOCKING.md`** (tudo que
> atrasa o desenvolvimento: decisões-do-dono, hardware, gatilhos dormentes).
> Regras duras da casa: `docs/mission_rules.md` (+ addendum-do-dono 2026-12-16 com as 7 diretivas).
> Decisões do dono 2026-12-16 (questionário solver/embedded D1–D7+Bônus): `docs/decisoes_dono_2026-12-16.md`.
> Arbitragens de cartões SHC da auditoria (fila DISTINTA, ainda aberta): `docs/mesa_decisoes.md` D1–D17.

Legenda de status: 🔨 EM-ANDAMENTO · ⏳ ENFILEIRADO (despacha-assim-que-executor-liberar) · 🔎 VERIFICAR-ANTES (staleness-check no HEAD antes de despachar).

---

## 1. Frentes ativas (não despachar duplicatas)

| ID | Item | Zona | Status/Dono |
|---|---|---|---|
| SR-14 | Flip roteamento-genérico Pow(base,−k)=1/base^k em split_reciprocal — DONO autorizou (ordem-1 da fila): justificativa MATEMÁTICA obrigatória + hipótese base≠0 explícita (canais existentes, estilo DEC-S2); NÃO-mirar métrica (79→80 é o risco nominal); goldens D01/D04 byte-a-byte não-regressão; vizinhos anti-SOLV-003; instância 2.173-1 já assertada (tests/calculus_integral_series_test.cpp:1986-2000); primeiro-uso-da-rulagem-contract×characterization (diretiva-2) registrado no frag | src/solver + engine (recíprocas) | 🔨 EM-ANDAMENTO (feat-pythag-oracle; dispatch N+112; PACKAGE⇒gate+QA-adversarial) |
| SHC-186 | fix guarda-de-escala format_fixed/to_string(d) commitado (`47ae900`) — PACKAGE formal + gate mesclado + QA-adversarial pendentes de chegada (risco MEDIUM declarado no dispatch) | src/internal/text.cpp | 🔨 AGUARDANDO-package/gate/QA (feat-shc056) |
| cases-c36 | Conversão do TSV do ciclo-36 (96 casos, camada de saída/serialização) em pins-permanentes seguindo a convenção da série c27..c35 (arquivo-novo-aditivo; exclusões: casos 179/180/O1/178/O5-stale/F1-corridos-na-época; dedup vs pins existentes) | tests/ | ⏳ ENFILEIRADO (próximo slot-executor-disponível) |

## 2. Fila-do-dono 2026-12-16 — acionáveis agora (ordem sugerida pelo dono: `docs/decisoes_dono_2026-12-16.md`)

| ID | Item | Condições-do-dono incorporadas | Status |
|---|---|---|---|
| SZ-P2a | Onda S: re-medir ganho S1+S2 **com LTO ligado** antes de qualquer commit (`-fipa-icf` pode fundir duplicatas; se o ganho encolher, custo-benefício muda) | medir-primeiro; só-commita-se-o-ganho-sobreviver; S3 fundido na missão arena (BLOCKING-B); S4 fora (prova-de-equivalência = missão disfarçada) | ⏳ após SR-14/186 liberarem |
| D6-move | Mover `exact_sqrt` (referenciado em integ_detail/eigen/roots/cardano_detail) para internal compartilhado como **MOVE PURO**: commit próprio, zero mudança-de-comportamento, goldens verificados, ANTES de qualquer regra nova (refactor e regra revisados separadamente) | move-puro-expresso; instrução-do-dono prevalece sobre timing-condicional anterior | ⏳ |
| D7-pin | Documentar em `factor()` que trig_factor_aggressive NÃO colapsa ângulo-duplo → apontar simplify/trig_reduce; **pine com teste** anti-acidente (REJEITADA mantida; flag compile-time piora matriz-de-testes do perfil) | doc-em-código + pin-de-caracterização (rulagem diretiva-2) | ⏳ |
| CI-LTO | Job de CI que compile com `SYMMATH_LTO=ON` (condição-extra-do-dono: "opção opt-in que ninguém compila apodrece"). Repo SEM infra-CI (.github/workflows ausente) ⇒ criar gate mínimo (script-toolchain GNU + workflow-documentado) que configure-builde o perfil embarcado com LTO ON e rode suíte+goldens D01/D04 | condition-express; sem infra existente — registrar decisão-de-formato no frag | ⏳ |
| PORTÃO-F3F5 | Análise-de-reavaliação do portão pós-F2 (dados-de-custo-reais-de-famílias-e-π existem post-execução): produzir report-de-custos para o dono decidir F3–F5 (NÃO implementar — portão é decisão) | análise-only | ⏳ |

## 3. Fila-menina (caminho-livre-sem-arbitragem; despachar-when-zone-livre)

| ID | Item | Nota-de-zona |
|---|---|---|
| BUG-null-subst | Harmonizar face `substitute` à recusa-nomeada-upfront para substituto-nulo (irmã replace_part já recusa; hoje: null-in-tree→reject vazando pela face-pura→ABORT exit=127 no perfil NO_EXCEPTIONS; topo-null silencioso indistinguível-de-resposta) — cards SHC-159/153; RED-primeiro; dois-perfis; drift-zero-isolado | src/engine (patterns/substitute-face) — coordenação-com-SR-14-corrente(mesma-área-engine; announce-se-colidir) |
| SHC-046 | Early-return em rules.cpp:170 priva pares recíprocos CANCELÁVEIS subsequentes (~3 LOC; direção-segura-recusa-jamá-valor-errado; backlog-puro-sem-colisão-de-pin desde ciclo-7) | src/engine/rules.cpp — coordenação-com-SR-14 |
| SLD-08c | Recusa-NOMEADA por teto (índice acima de limits.iterations cai hoje em NotSupported genérico sem trace nomeado); família-de-recusas-nomeadas já existe | src/solver |
| NUM-01 | Trace da bisseção/nintegrate ligando record_trace declarado ao caminho-real (frente-morta-reclassificada; BLOCK-FRONT caducou — frente numeric liberou com PAR-176+177+F1 permanente) | src/numeric — zona-livre-agora (fix-186 commitado; re-view pendente usa isoladas próprias) |
| ROAD-003 | `apply_at_levels` aridade-de-lambda: docs-first recomendado (contrato atual pinado head_swap preserva operands; enforcement só se decisão contrária — docs-task, não código) | docs/ui |
| DES-10/11 | Pré-requisitos-auxiliares-F0-do-solver-engine já-enfileirados-pelo-plano: DES-10 colapso-de-trig-em-pontos-especiais sob hypothesis (sin(0)→0/cos(0)→1; ψ(0)=B; normalização ∫₀ᴸψₙ²=1 não fecha); DES-11 avaliação-integração-sobre-átomo-π (n_value/nintegrate recusam amostrar pi() em src/numeric/value.cpp:74) | coords-com-F0/portão-F3F5 |
| COB-02 | Backlog-de-suítes-de-integração POR-PAR-de-módulos (não executado; integration_core_expression_engine/core_head_definitions/structural_index_matrix/ratio… — lista completa em TODO_old §4) | tests/ — missão-de-coverage |
| DIR-2 sweep | Rotular todo teste-que-fixa-comportamento como `contract` ou `characterization` (diretiva-2-do-dono; mecânico-em-tests; começa-pelo-lote-SHC/pins-de-hoje-que-já-usam-a-rulagem-no-frag) | tests/ |
| DIR-6 infra | Portão-de-tamanho por perfil INCLUDING linha LTO-ON + registro-global-de-budget-por-módulo dentro-do-~1MiB (denominador-expresso-da-diretiva-6); toda-medida-declara artefato/target/toolchain/flags | tools/ + CMakeLists (shared-zone: orquestrador-ou-BRIEF-explicit) |
| DIR-7 infra | Relatórios-de-heap incluem pico-de-bytes-vivos + maior-bloco-livre além de allocs/op (diretiva-7; no-ESP32-o-que-mata-é-fragmentação-e-pico) | tools/reporting |
| DIR-5 docs | Toda-API-pública-recursiva documenta pilha-mínima/nível/perfil; limite-de-profundidade deriva-do-orçamento-de-pilha-do-perfil; excedente→status-estruturado nunca-crash; abort-path usa pilha-mínima (frames xtensa-reais já-existem em 7c424ce) | docs/API.md + src headers |
| DIR-3 contracts | API pública nova distingue "não-consegui" de "resultado-correto-idêntico-à-entrada" (status/canal); APIs antigas grandfathered com contrato escrito em docs/reference (começar-pelo-caso-`apart`-devolve-entrada-intacta) | docs/reference/ + additive-headers |
| HIGIENE-docs | Verificar se apêndices D/E de docs/API.md precisam regen (scripts canônicos) após os lands-de-hoje que tocaram comportamento-publicado (SHC-152ff classe reject_overflow; SHC-186 guarda format_fixed; F1 testemunha-local) — assinaturas não mudaram mas semântica-de-status-sim | scripts-only |
| CLUSTER-harm | Harmonizar-indeterminados→RECUSA-nomeada-em-todos-os-sítios(diretiva-8-do-dono-2026-12-16-FECA-a-postura-da-arbitragem-mesa-D1:recusa>publicação):kMulZero-recusa-Extended(rules.cpp:102-131)/fold_pow-guard-pow(0,0)-seguindo-pin-da-casa-"0⁰-recusado-em-toda-parte"/simplify-guard-0·x⁻¹(integ_detail-BUG-21-comment-site)/series-integrate-limites-gateiam-ANTES-do-fold-cancel(log(-1)−log(-1))/XDO-03-cobre-base−1(colapsando-em-zero-LITERAL);RED-primeiro-por-sítio(casos-exatos-dos-relatórios-c16/c18/c24/c28)+drift-zero-isolado-por-face-legítima+DOIS-perfis+canais-de-recusa-existentes(non-inventar-canais;wiring-central-vs-local-segue-mesa-D4-mas-cada-sítio-funciona-com-guard-local-nomeado)+QA-adversarial-obrigatório(produção-multicamadas);pins-flip-ready-já-landados(kClusterDefinedLandado-kShc158ColapsoLandado)servem-como-registro-do-estado-atual-migrando-para-contract-posts-land | src/engine+algebra+calculus (multicamada;coordenação-com-SR-14-engine-corrente) | ⏳ ENFILEIRADO(próximo-slot-executor-dispacho) |
| MISSION upkeep | Auditor-recorrente-90min (schedule ativo); manter tmp/briefs/state/shc_state.json (hash-classificado-lacunas) + espelhos shc_cycle_NNN.md/.tsv | tmp/briefs |

## 4. VERIFICAR-ANTES-de-despachar (staleness-check no HEAD; cards podem ter sido superados por lands recentes)

| ID | Item | Verificação |
|---|---|---|
| DEC-55 slice-i | SHC-078 fatia-i AUTORIZADA-agora (guard fail-closed FTC-atravessando-polo-de-Fn); SHC-080 fatia-ii SERIALIZADA atrás da i [SYNC-c25/SHC-149] | confirmar-no-HEAD-que-slice-i-não-landou-e-que-o-guard-fail-closed-existe-antes-de-despachar |
| DEC-48 #1 | Fusão RATIFICADA + despacho-IMEDIATO-do-#1 (aritmética-matricial aditiva/escalar+comutador, zona linalg disjoint; scratch tmp/exec-linalg-arith existiu) | confirmar-land-commitado-e-fechar-card-senão-despachar |
| TRG-03 | π-não-opaco antes-de-valores-especiais (condição-do-dono-D1): F1+F2 foram EXECUTADOS (report_fecho) — confirmar-que-TRG-03 foi-honrado-na-sequência-e-registrado | ler report_fecho + prep_f2; se-honrado-fechar-marcar-confirmado |
| SER-SUM-slice | Fatia-geométrica-série_sum: PENDENTE-exigia-decisão-de-superfície-API-nova — MAS series_sum JÁ-EXISTE-em-produção (consumido-pelo-c35/assimetria) | checar-se-o-card-está-superseded-pela-Implementação-existente; se-sim-atualizar-TODO_old-em-vez-de-implementar |
| SHC-099 | Caudas-quadráticas-√d∉Q sem golden_absence (ausência-não-pinada-pode-flipar-silenciosamente): opções pins-aditivos-agora vs esperar-política-de-radicais — card diz AGUARDA-DECISÃO | permanece-em-BLOCKING-A até escolha; se-dono-escolher-"pins-agora"-executa-aditivo |
| EDO-009 slice-1 | Variação-de-ordem-≥3 AUTORIZADA-agora-por DEC-39 (remove gate ode_exact.cpp:924 + Wronskiano n×n por cofatores; zero superfície-nova) | confirmar-gate-exato-no-HEAD-e-despachar-fatia-autorizada (BERNOULLI=fatia-2 HOLD; sistemas/status HOLD) |

## 5. Missão-recorrente (rodando)

- **Auditor-de-atalhos-de-família** (mission_shc_audit.md + §0 notas-de-encaixe): ciclos 001–036 concluídos (espelhos em tmp/briefs/reports/); ciclo-37 lançado sobre extração-isolada do último-commit-verde-publicado (hash declarado-no-header-do-report); cadência 90-min agendada; state em tmp/briefs/state/shc_state.json.
- Protocolo-de-casa para tudo-que-chegar: PACKAGE ⇒ gate-mesclado-em-extração-pristina (git archive|tar -C explícito; ambos-projetos lib+ui quando aplicável) ⇒ QA-conforme-risco (§4.6-overflow: testes/docs/comment-only=mecânico; produção/classificação=adversarial) ⇒ permanência ⇒ índice.

*Fim-da-fila-ativa. Nada-aquisto-está-nesta-lista-sem-motivo: defeitos-medidos-vão-para BUGS.md; gates/dependências-vão-para BLOCKING.md.*