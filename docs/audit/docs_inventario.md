# Inventário documental — higiene e consolidação (Fases 1–2)

## REGRA PERMANENTE DA CASA (determinação do usuário, registrada aqui como cânone)

**Documento ativo contém SOMENTE o que está vivo/pendente/aguardando. Histórico vive no git.**
Todo bloco/pergunta/linha cujo assunto JÁ FOI DECIDIDO ou FECHADO (verificável por hash no git log
ou registro em `docs/TODO.md` — decisões consolidadas em §DEC) é **REMOVIDO** do texto ativo — não rebaixado
com banner, não anotado com "RESOLVIDO:", simplesmente removido. Exceção pontual: no máximo UMA
linha-pointer magra onde um consumidor externo (tools/código citam o arquivo) precisa de âncora.
Documentos INTEIRAMENTE obsoletos vão para `docs/archive/` (move completo, não parcial). EXCEÇÃO
registrada: na unificação documental, os 13 documentos de pendências/bugs/features foram FUNDIDOS
em `docs/TODO.md` e apagados da working tree (§PROC mapeia cada um → seção de destino; conteúdo
íntegro recuperável no histórico git). Registros canônicos de decisão vivem agora em
`docs/TODO.md §DEC`; logs incidentais (`docs/incidentes.md`) são a própria casa do histórico.

>产出 desta missão de higiene: mapa vivo de todo documento com papel declarado + classificação
>por seção. Convenções: **VIVA** = canônica/normativa, manter; **OBSOLETA** = superseded (apontar
> substituto + hash quando aplicável) → mover para `docs/archive/`; **POLLUINDO** = duplicada/
> verborrágica/log-processual → compactar; **FROZEN** = evidência/dat-file intocável;
> **EXCLUÍDO-WIP** = tem escrita git não-commitada na working tree → fora desta missão.
> Auditor: ciclo 'higiene-consolidação-documental' sobre HEAD `5381f80` (origin/v2);
> varredura 2 (política acima) sobre HEAD `896192d`.

## Tabela mestra (documentos vivos)

| Arquivo | Papel declarado | Classificação | Ação nesta missão |
|---|---|---|---|
| `README.md` | porta de entrada / mapa de capacidades | VIVA | varredura 1: duplicação F1–F13 removida + métrica G&R 79/89 + painel humano; varredura 2: sentença-duplicata residual REMOVIDA e anotações 'RESOLVIDO/' nas células stub viram estado vivo puro |
| `docs/mission_rules.md` | regras operacionais normativas | VIVA-canônica | manter intacto |
| `docs/missao_worker.md` | ponteiro estável para briefings | VIVA-canônica | manter intacto |
| `docs/TODO.md` | fonte única da fila pendente | VIVA-canônica | varredura 2 (política nova): TODAS as linhas CONCLUÍDAS removidas (~34 linhas + parágrafos de campanha encerrada); seções DEC/N1-N4/ordem/pacote/sincronização/triage REMOVIDAS → pointer magro p/ decisiones.md (single-source); GAP-02/TRG-04b/DES-12 têm status-vivo explícito; 283→170 linhas |
| `docs/decisiones.md` | registro vinculante das escolhas DEC/N/D1–D7 | VIVA-canônica, cabeçalho OBSOLETO |HEADER falso "Nada aqui foi implementado" (todas marcadas e landeadas) → corrigido; rodapé truncado completado; ref ao questionário atualizada após arquivar  **APAGADO na unificação → fundido em `docs/TODO.md §DEC` (+§DEC-F follow-ups; conteúdo íntegro no histórico git)** |
| `docs/incidentes.md` | log persistente de incidentes | VIVA, seções POLLUINDO | COMPACTAÇÃO: séries de varreduras (#1–#38) → resumo com contagem + disposições vivas; INC-01..03, REG-01 (regra vigente) e REGISTRO PROCESSUAL (mecanismo ratificado) PRESERVADOS; incorpora WL-01 (watchdog_log) |
| `docs/watchdog_log.md` | log de travamentos (vigia) | OBSOLETA-superseded por `docs/incidentes.md §WL-01` | conteúdo fundido; vira stub-ponteiro (3 linhas) |
| `docs/integracao_roadmap.md` | roadmap L1–L12 de integração | SEMI-VIVA: coluna Estado = snapshot histórico | campanha G&R encerrada (79/89=88% medido; meta ≥80% batida) → banner de estado final; ref a notes_unit7 corrigida p/ archive  **APAGADO na unificação → fundido em `docs/TODO.md §INT`** |
| `docs/residual_inventory.md` | inventário residuais G&R SR-* | VIVA (histórico de medições empilhadas legível) | manter; valor corrente canônico 79/89 já registrado inline; sem ação  **APAGADO na unificação → fundido em `docs/TODO.md §COB-04` + §INT-11** |
| `docs/notes_unit7_design.md` | notas de design U7 | OBSOLETA-superseded (U7 entregue; INT-01 CONCLUÍDO `2bf3869`; retails residuais migraram p/ TODO/residual_inventory) | MOVIDA → `docs/archive/notes_unit7_design.md` (precedente unit5/unit6); refs em integracao_roadmap + test_conformance_plan + TODO atualizadas. Zero refs em código/tools |
| `docs/questionario_decisoes.md` | questionário D1–D7 p/ decisão humana | OBSOLETA-superseded: TODAS respondidas; registro vinculante = `docs/TODO.md §DEC` PACOTE (antes decisiones.md §PACOTE PÓS-QUESTIONÁRIO) (D1 executed→report_fecho; D2 fase1 `65a88f2`; D3 encerrada por medição; D4 HWM landeado `7c424ce`/`b311d4e`; D5 decidido híbrido (D)+(C); D6 decidida (A) c/ timing; D7 rejeitada mantida) | banner RESPOSTAS + MOVIDA → `docs/archive/`; ref "Fonte:" em decisiones.md atualizada |
| `docs/size_report.md` | relatório final campanha tamanho (`ccfff78`) | VIVA (fechamento formal; tools citam) | manter intacto  **APAGADO na unificação → fundido em `docs/TODO.md §MED` (§7 vira SZ-P1-proto; histórico MED-HIST)** |
| `docs/size_ledger.md` | trilha de medições da campanha | **EXCLUÍDO-WIP**: há modificação NÃO-COMMITADA na working tree (SZ-P4/gen_size_ledger) | fora desta missão por segurança absoluta — ver Recomendações |
| `docs/lto_report.md` | relatório missão irmã LTO | VIVA (tools citam) | manter intacto  **APAGADO na unificação → fundido em `docs/TODO.md §MED-SZ-P1`** |
| `docs/missao_otimizacao_tamanho.md` | canon da campanha tamanho (encerrada) | VIVA (referenciada por tools/jobs) | manter intacto |
| `docs/missao_auditoria_soundness.md` | canon da auditoria soundness (report-only) | VIVA | manter intacto |
| `docs/audit/soundness_report.md`, `failures.jsonl`, `phaseA_calculus.md` | evidência FROZEN da auditoria @ `6bf671a` + worktree limpo | FROZEN-evidência | não tocar (relatório é snapshot de reproduzibilidade); achados S1/S2 subsequentemente corrigidos (f40f496, 7f74405, 26b2416 etc. — rastreados no TODO) |
| `docs/missao_solver_engine.md` | plano-canônico Solve Engine (5 blocos) | SEMI-VIVA: GO F1+F2 CONCLUÍDO (`cbd34f1`) | banner de estado no topo: F1+F2 fechadas → report_fecho; F3/F4/F5 ADIADOS (linha SOLV-F3/F4/F5 do TODO); corpo permanece como briefing futuro  **APAGADO na unificação → planos vivos F3–F5 fundidos em `docs/TODO.md §SLD` (SOLV-F3/F4a/F4b/F5); corpo completo no histórico git** |
| `docs/solver_engine_prep_f1.md`, `_f2.md` | briefings de contrato read-only | semi-obsoletos MAS REFERENCIADOS POR CÓDIGO (`src/solver/trig_solve.{hpp,cpp}`, testes citam como origem de golden) | caminhos PRESERVADOS (mover quebraria proveniência); banner de uma linha "EXECUTADO — briefing consumado; citações de proveniência permanecem válidas" |
| `docs/solver_engine_report_fecho.md` | report-síntese de fechamento GO F1+F2 | VIVA-canônica | manter intacto |
| `docs/cross_domain_report.md` | relatório domínios cruzados (XD1–XD9) | VIVA (probe/testes citam casos XD*) | manter intacto  **APAGADO na unificação → fundido em `docs/TODO.md §XDO` + bugs gr-X01..X05 em §BUG 1.1** |
| `docs/parametric_audit.md` | auditoria paramétrica Parte B | VIVA (casos citados por testes/goldens) | manter intacto  **APAGADO na unificação → fundido em `docs/TODO.md §INT-PAR` + §BUG 1.1** |
| `docs/module_interaction_findings.md` | achados de interface F1–F13 | SEMI-VIVA: todos triados; correções landeadas na campanha correcao-interacoes (README) | banner de resolução: resquícios mapeados p/ fila (F2b→COR-01b humano; head()→COR-01c coordenação; F6→COR-06; F7→XDO-04; F9→DES-01/LONG-03; F10→NUM-05/DEC-07=B). Suíte proposta (§integração por par) = backlog não executado, registrado como tal  **APAGADO na unificação → F1–F13 fundidos em `docs/TODO.md §BUG`; suíte por par em §COB-02** |
| `docs/complex_analysis.md` | análise complexos + gaps D-complex-1..9 | SEMI-VIVA | seção "Decisões que escapam para o usuário" desatualizada → status explícito: D-ℚ(i)=DEC-02=A (POR-DESIGN até requisito), D29-c=DEC-07 (B agora, C depois), política ramos=DEC-04=B (TRG-02 entregue `16a3444`)  **APAGADO na unificação → gaps D-complex-1..9 fundidos em `docs/TODO.md §CPL`** |
| `docs/test_conformance_plan.md` | plano de conformidade v2 | SEMI-VIVA | §3 "DECISÕES PENDENTES" POLLUINTE (tudo decidido) → reescrita como tabela RESOLVIDAS: D02-a/b=DEC-01=B (`d5ffeea`), D02-c=DEC-08=A (`7ba71bb`), D03=DEC-03=D congelado, D04=DEC-07=B/C  **APAGADO na unificação → lacunas ⚠️ fundidas em `docs/TODO.md §COB` (+ponteiro de recuperação no topo da seção)** |
| `docs/proposta_suite_matematica.md` | spec dos 200 testes (entrada) | VIVA-histórica (tolerâncias ainda canônicas; código cita) | manter intacto  **APAGADO na unificação → tolerâncias/critério fundidos em `docs/TODO.md §COB-06`** |
| `docs/trace_design.md` | canon do tracing estruturado | VIVA-canônica | manter intacto |
| `docs/API.md` | inventário de API regenerável | VIVA (tools/regen_api_inventory.sh + ctests api_docs_inventory/api_surface_signatures) | NÃO tocar (regenerável) |
| `docs/reference/**` | dat-files de probes/testes/pins | FROZEN-data | NÃO tocar (probes/tools citam por caminho) |
| `docs/archive/**` | depósito de obsoletos por decisão registrada | ARCHIVE | +3 entradas novas (notes_unit7, questionario_decisoes; watchdog vira stub apontando p/ incidentes) |

## Avaliação move-vs-limpar (critério do usuário: doc INTEIRAMENTE obsoleto → archive completo)

| Documento | Decisão | Motivo |
|---|---|---|
| `docs/integracao_roadmap.md` | MANTER no caminho (não arquivar) | `src/calculus/integrate.cpp:447` cita "nível 4" como âncora de comentário de código — mover quebraria proveniência sem coordenação de código (vedado nesta missão). Banner gordo substituído por UMA linha-pointer. **Recomendação:** arquivar num ciclo futuro após a coordenação atualizar o comentário |
| `docs/size_report.md` + `docs/lto_report.md` | MANTER | relatórios-finais citados por tools; formato canônico de fechamento por missão |
| `docs/missao_solver_engine.md` | MANTER (limpo) | briefing vigente de F3–F5 (adiado mas vivo no painel GM/Bloco-5); banner → 1 linha; FASE 0 (gates todos fechados) REMOVIDA |
| `docs/solver_engine_prep_f{1,2}.md` | MANTER (limpo) | §§ citados como PROVENIÊNCIA de goldens em trig_solve/testes; banner → 1 linha |
| `docs/module_interaction_findings.md` | MANTER corpo, banner REMOVIDO | achados F1–F13 são a evidência citada por comentários de código (`F4:` etc.); o banner-resolvido era poluição → removido; resquícios vivos já estão na fila do TODO |

## Candidatos de fusão avaliados e NÃO fundidos (com motivo)

| Candidato | Veredito | Motivo |
|---|---|---|
| size_report + size_ledger + lto_report | NÃO fundir | size_ledger tem WIP congelado SZ-P4 (exclusão obrigatória); lto_report e size_report são citados por tools por caminho; papéis distintos (relatório vs trilha vs relatório irmão) já cross-linkados |
| questionario_decisoes vs decisiones | FUSEI (arquivei o questionário) | decisiones.md §PACOTE é o registro vinculante completo; questionário preservado íntegro em archive |
| cross_domain_report + parametric_audit + module_interaction_findings | NÃO fundir | escopos distintos (composições matemáticas vs parâmetros vs interfaces), cada um citado por código em âncoras específicas |
| test_conformance_plan v1 vs v2 | inexistente v1 | plano anterior nunca foi produzido (agente travado — registrado no próprio cabeçalho); v2 é o único |
| relatórios de missão encerradas (cross_domain, solver_engine_fecho, size_report, lto_report) | NÃO fundir | são o formato canônico de fechamento da casa (um por missão, citados por commit); fundir apagaria a rastreabilidade por missão |
| incidentes + watchdog_log | FUSEI | mesmo tema (registros operacionais de travamento); watchdog tinha 1 única entrada |

## Pontos em aberto → status explícito (Fase 2)

### Painel AGUARDANDO-DECISÃO-HUMANA (canônico; espelho no TODO/GAP-DEC)

| Item | Onde vive | Opções registradas |
|---|---|---|
| SZ-P4 / DEPTH-N* (=202) | TODO GAP-DEC; ledger §8 | (a) reduzir casos profundos · (b) aumentar stack FreeRTOS · (c) iterativizar destruição |
| P-SAMPLER-RATIONALS (i/ii) | TODO GAP-DEC; size_report §4 | (i) profundidade racional limitada · (ii) memoização de conversões |
| COR-01b (separação symbol↔function) | TODO COR | mudança de semântica pública with_rule(Identifier) + regen |
| COR-01c (canal head()) | TODO COR | dispatch condicionado a (i) COR-01b ou (ii) mínima additive-only acordada com lead core |
| COR-02/DES-12 | TODO COR | **atenção**: direção JÁ decidida pelo pacote D5 — híbrido (D)+(C), (B) só com F9/DES-01; o que resta é EXECUÇÃO (contrato escrito listando as APIs), não decisão humana (ver nota abaixo) |
| onda assintótica Ex3.1.4 c/e | TODO CPL-09; pegadinhas_limites_314.md | motor assintótico novo vs famous-form — fora do orçamento de lote; gap formal declarado |
| GM/Bloco-5 (+SLD-06 dono) | missao_solver_engine Bloco 5; TODO SLD-06 | composição entre famílias; adiada junto de F4/F5 (SOLV-F3/F4/F5 ADIADO) |
| SZ-P1/P-LTO Fase 2 | TODO GAP-DEC; lto_report | aguarda hardware físico do usuário + números HWM |
| SZ-P3 (P-HEAP-C4/P-PILHA) | TODO GAP-DEC; size_report §4 | design dedicado (arena/small-buffer + HWM) |

### Decisões JÁ TOMADAS que apareciam como pendentes (corrigidas nesta missão)

| Item | Estava como | Real |
|---|---|---|
| DEC-09/10/11 | questionário/decisões sugeriam abertas | DECIDIDAS e ENTREGUES: `4cc3b5c` / `8f7b975` / `c9c48e7` |
| Pacote D1–D7 | questionario_decisoes.md os apresenta como pendentes | TODOS decididos (registro = decisiones.md §PACOTE); D1 executado (GO F1+F2, `cbd34f1`), D2 fase1 `65a88f2`, D4 `7c424ce`+`b311d4e`, D7 rejeitada mantida |
| GAP-02 | TODO: AGUARDA-DECISÃO (design) | DECIDIDO pelo pacote D6=(A); execução condicionada a hipóteses de sinal em √ (fila, não humano) |
| TRG-04b | TODO: AGUARDA-DECISÃO | DECIDIDO pelo pacote D7: manter REJEITADA salvo caso de uso concreto |
| DES-12 | TODO: AGUARDA-DECISÃO HUMANA | DECIDIDO pelo pacote D5: híbrido (D)+(C); resta execução do contrato escrito |
| test_conformance_plan §3 D02/D03/D04 | "DECISÕES PENDENTES" | DEC-01=B `d5ffeea` / DEC-08=A `7ba71bb` / DEC-03=D / DEC-07=B(agora) |
| complex_analysis "decisões que escapam" | apresentadas como abertas | D-ℚ(i)=DEC-02=A; D29-c=DEC-07; ramos=DEC-04=B |
| README "Próximo passo" D02/ramos/canal F4 | pendentes | todos DECIDIDOS (acima); painel atual = tabela do humano acima |

### Hashes de fechamento verificados por Existência (git cat-file/log)

`4cc3b5c` `78e1ff4` `71b01f1` `00f1680` `cbd34f1` `26b2416` `89fb390` `8f7b975` `c9c48e7`
`2bf3869` `ccfff78` `8ef4395` `d5ffeea` `5bc728d` `7ba71bb` `ae7b030` `65a88f2` — TODOS existem no histórico v2. ✔

## Varredura 2 — política 'doc ativa = conteúdo vivo' (aplicada sobre 896192d)

Remoções reais por arquivo (histórico preservado somente no git log):

| Arquivo | O que saiu | Antes → Depois (linhas) |
|---|---|---|
| `docs/complex_analysis.md` | seção inteira "Decisões que escapam para o usuário" (4 perguntas já decididas) + banner | 251 → 230 |
| `docs/test_conformance_plan.md` | §3 "DECISÕES" inteira (removida; apêndices renumerados §4→§3); §2 podada: linhas L9/L7 (implementadas) saíram, parciais ficaram só com o gap vivo, linha transversal fechada saiu | 458 → 435 |
| `docs/module_interaction_findings.md` | banner STATUS F1–F13 resolvidos (resquícios vivos já no TODO) | 502 → 492 |
| `README.md` | sentença-duplicata F1–F13 residual; anotações RESOLVIDO nas células stub (rational_equivalent/trig_factor/eigen≥3/ODE movidas p/ coluna Funciona ou removidas) | — |
| `docs/TODO.md` | ~34 linhas CONCLUÍDAS + parágrafo "Concluídos nesta campanha" + "Nota de fechamento campanha tamanho" + seções DEC/N1–N4/ordem/pacote/sincronização/Triagem → pointer 1-linha p/ decisiones.md; DES-09 status só-gap-vivo | 283 → 170 |
| `docs/residual_inventory.md` | medições superseded (58/89, 76/89, projeções U6/U7), linhas SR-61/SR-86 (resolvidos), nota de contagem antiga; curva reduzida ao valor corrente | 86 → 75 |
| `docs/missao_solver_engine.md` | banner gordo → 1 linha; FASE 0 (pré-condições todas fechadas) removida | 519 → 502 |
| `docs/solver_engine_prep_f{1,2}.md` | banners → 1 linha cada | +2/-4 totais |
| `docs/integracao_roadmap.md` | banner gordo → 1 linha-pointer (âncora de código) | 36 → 32 |

Estado geral pós-varredura 2: docs vivos (docs/*.md + README) = **7 817 linhas** (era 8 129 pré-missão, −312); nenhum bloco 'decidido/fechado' permanece anotado como pendente em documento ativo.

## Recomendações (para decisão da coordenação/humano)

1. **size_ledger.md §6 (trilha processual)**: compactar SOMENTE §6 numa futura janela com a
   working tree limpa (hoje há WIP congelado SZ-P4 + gen_size_ledger.py modificado — mexer agora
   arriscaria entangled commit). §1–§8 numéricos ficam intactos em qualquer cenário.
2. **Consolidação size_report+lto_report**: só viável quando size_ledger estiver commitado e com
   nova auditoria de refs em tools — fora do escopo seguro desta missão.
3. docs/audit/*: manter FROZEN; futuras auditorias geram snapshot novo (não sobrescrever).