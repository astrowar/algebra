# Decisões do dono — registro vinculante (2026-12-16)

Registro das decisões dadas pelo dono em resposta ao questionário D1–D7+Bônus (`docs/archive/questionario_decisoes.md`, preservado íntegro como histórico; registro anterior vivia em TODO.md §3/PACOTE PÓS-QUESTIONÁRIO @`bc70a88` e `docs/solver_engine_report_fecho.md`). Este documento é a camada DONO sobre o estado pré-existente: onde divergir do registro/arbitragem anterior, **o dono prevalece**; divergências factuais são sinalizadas item-a-item sem apagar histórico.

Nota de escopo: esta fila é DISTINTA de `docs/mesa_decisoes.md` (arbitragens de cartões SHC-163..187 da auditoria/lands do dia 2026-12-16), que permanece aberta aguardando resposta.

---

## D1. Solver-engine — GO faseado

**Decisão do dono:** GO faseado: F0, depois F1+F2 agora, e F3–F5 com portão de reavaliação. Motivos: trigonométrico é o maior gap (~5%) e é o que o test-box pinou com sin(kL)=0; polinomial ~85% maduro ⇒ F1 barato; juntos F1+F2 entregam o valor matemático faltante; Manager bloqueado por SOLV-D1+COR-05 de qualquer forma; exp/log (0%) e EDO simbólico (zero) são território novo. Portão de reavaliação DEPOIS de F2 (quando houver custo real de famílias e de π). NO-GO não faz sentido: budget folgado (41/200 KiB) e os gaps virariam débito permanente.

**Condições:**
- **π não-opaco antes dos valores especiais (TRG-03).** Sem isso sin(π/6) sairia de um π opaco = palpite.
- **F1 reusa o RootOf do SLD-03.** Conflito já mapeado; não deve haver segunda implementação.

**Sub-decisões:** DEC-S1 = **A** (Replacement paramétrico — não cria superfície pública; a família n∈ℤ precisa carregar a hipótese "n inteiro" de forma EXPLÍCITA e TESTADA, para nunca ser lida como lista finita de raízes — a fraqueza "convenção menos explícita" de A é mitigada por teste). DEC-S2 = **hipótese explícita** (base numérica ⇒ fecha-se por cálculo, base=1 decidível; base simbólica ⇒ solução condicionada a base≠1, e base>0 para log — coerente com DEC-09=A e "ausência > palpite"). DEC-S3 = **A** (já validado na prática pelo cilindro; não cria superfície; B só com demanda real; pipeline integrate+solve herda o problema de pilha de D4 ⇒ só no perfil embarcado DEPOIS do high-water-mark).

**Estado no HEAD (reconciliação):** F1+F2 EXECUTADOS (`docs/solver_engine_report_fecho.md`; preps `docs/solver_engine_prep_f1.md`/`f2.md` conservados como proveniência de goldens); SOLV-D1 triado ✓ (`26b2416`); COR-05 parcial ✓; DES-10/11 auxiliares na fila. **Disposição:** direção aprovada com portão; F3–F5 = futuro-gated (reavaliação pós-F2 com custos reais).

## D2. LTO (SZ-P1) — Fase 1 agora; Fase 2 só após hardware

**Decisão do dono:** Fase 1 agora (opt-in, default OFF, com CI). Fase 2 só depois do teste em hardware físico. Motivos: ganho medido grande (−48% em xtensa real contra controle correto com gc-sections); baseline IDF não inclui LTO (sem dupla-contagem); goldens byte-idênticos; UBSan limpo; frames neutros; default-OFF preserva fluxo atual ⇒ risco baixo. Fase 2 espera porque ainda não há hardware físico e IRAM/ISR com GCC do IDF é o risco residual real (zero avisos no bare-metal não prova nada sobre IRAM); rodar o protocolo de pilha do lto_report no hardware e a Fase 2 sai com evidência.

**Condição extra:** um job de CI que compile com `SYMMATH_LTO=ON`. Opção opt-in que ninguém compila apodrece.

**Estado no HEAD:** option `SYMMATH_LTO` existe (CMakeLists.txt:506, default OFF, guard GNU-não-MinGW) ✓; Fase 1 landeada (`65a88f2` conforme registro anterior). **CI-job: NÃO EXISTE** (repo sem `.github/workflows`) ⇒ **acionável AGORA** (condição do dono não atendida).

## D3. Onda S (SZ-P2) — S1+S2 agora, com condição de medição LTO-ON

**Decisão do dono:** S1+S2 agora (S1 melhor ganho/risco; S2 pequeno e isolado). S3 fundido na missão de D4 (0,76 KB mexe na representação bignum = mesmo código que a small-buffer Integer de D4 vai reescrever; fazer S3 antes é trabalho que provavelmente se perde). S4 fora (exige prova de equivalência canônica = missão disfarçada).

**Condição expressa:** antes de commitar S1 e S2, medir o ganho **também com LTO ligado** — o `-fipa-icf` do GCC já pode fundir parte das duplicatas idênticas e o ganho medido sem LTO talvez encolha; se encolher, o custo-benefício muda.

**Estado no HEAD (CONFLITO SINALIZADO):** registro anterior dizia "onda S encerrada POR MEDIÇÃO (S1 revertido, S2 sem alvo — linha SZ-P2 no TODO)". **O dono PREVALECE**: reabre S1+S2 sob a condição de medição LTO-ON. A medição anterior permanece como fato histórico; a decisão nova manda. ⇒ **Acionável AGORA** (medir primeiro; commits só se o ganho sobreviver ao LTO-ON).

## D4. Heap e pilha — high-water-mark primeiro; arena depois, guiada pelos números

**Decisão do dono:** High-water-mark primeiro (estático já, dinâmico no hardware). Arena como missão seguinte, guiada pelos números. Motivos: pilha é o risco que derruba o dispositivo; pior caso de integrate_node = dezenas de KB contra tasks de 3,5–8 KB; CORE-DEPTH-ABORT trata profundidade, não orçamento de bytes.

**Direcionamentos práticos do dono:** começar SEM hardware (`-fstack-usage` com toolchain xtensa dá frame real de cada função; grafo de chamadas dá o pior caso); números "host-comparativos" atuais não valem para decidir nada em ESP32; dinâmico (`uxTaskGetStackHighWaterMark`) entra quando houver hardware ou no QEMU da Espressif. Se o pior caso real continuar acima de 8 KB, o resultado honesto é que integrate não roda numa task pequena — a resposta passa a ser task dedicada maior ou iteração com pilha explícita no heap, **nunca "torcer para caber"**.

**Estado no HEAD:** HWM estático ENTREGUE (`7c424ce` frames reais esp-13.2.0 por família recursiva + `b311d4e` canal único stack_budget_max_depth acessor por modo); SZ-P4/DEC-23: MANTER 512 + fronteira N*=509/510 documentada (lowering/raising ambos rejeitados pelo árbitro; recalibração somente no gate HWM dinâmico xtensa — SZ-HWM/CADENA elo2). **Disposição:** alinhado com o dono; dinâmico + arena = hardware-gated (QEMU/espressif aceito como caminho intermediário pelo próprio dono).

## D5. Identidade vs ausência (DES-12) — (D)+(C)

**Decisão do dono:** (D)+(C) é a recomendação da fila e ele concorda. (B) cresce superfície pública para ganhar pouco antes do F9/Matrix; (D) sozinho só formaliza o mudo, mas junto com (C) dá canal onde já existem options.

**Cuidados expressos:**
- Confirmar que o campo trailing, com default, mantém o struct como **aggregate** no padrão C++ usado (antes do C++14 default-member-initializer tira aggregate e quebraria inicialização existente). [Projeto é C++17 ⇒ aggregate preservado desde C++14; verificar código concreto ao landear.]
- O canal deve poder ser **compilado fora** ou ter custo desprezível no perfil embarcado.
- O contrato (D) deve dizer explicitamente que os testes "NÃO-nulo" (**fixed_point oscilante, nest_while**) são **pins de caracterização, não contrato** — assim o canal (C) pode reportar `NotConverged` sem mudar o valor devolvido.

**Estado no HEAD:** contrato registrado (`docs/reference/contrato_des12_identidade_vs_ausencia.md`); registro anterior: "D5 = híbrido (D)+(C) para DES-12 ((B) só com F9/DES-01)". **Disposição:** híbrido reconhecido; os três cuidados do dono integrados ao registro (ver Diretiva 2 abaixo — rotulagem contract×characterization — que formaliza genericamente o cuidado dos pins NÃO-nulo).

## D6. √n·√n=n — (A) move puro

**Decisão do dono:** (A) mover `exact_sqrt` para internal compartilhado. (C) duplica código e aqui duplicar custa flash (crítico) + histórico de bugs de duplicação citado pelo próprio documento; (B) adiciona indireção sem benefício; (D) bloqueia CONV-100c.

**Modo de execução expresso:** fazer como **move PURO, em commit próprio, sem mudança de comportamento e com goldens verificados, antes de qualquer regra nova** — assim a revisão do refactor não se mistura com a revisão da regra.

**Estado no HEAD:** `exact_sqrt` referenciado em múltiplos módulos (`src/calculus/integ_detail.cpp`, `src/linalg/eigen.cpp`, `src/numeric/roots.cpp`, `src/solver/cardano_detail.cpp`); NÃO existe em `src/internal/` ⇒ move ainda não feito. Registro anterior tinha timing-condicional ("pós-EQU-001+hipóteses-de-sinal"); **a instrução do dono (move puro-commit-próprio-primeiro) prevalece**. ⇒ **Acionável AGORA** (ordem 2 da fila do dono).

## D7. trig_factor_aggressive — MANTER REJEITADA

**Decisão do dono:** manter rejeitada. Uma segunda porta para uma identidade que simplify/trig_reduce já cobre é drift garantido e bytes embarcados duplicados; flag compile-time seria pior (dobra a matriz de testes do perfil).

**Ações ordenadas:** documentar em `factor()` que ele NÃO colapsa ângulo-duplo e aponta para simplify/trig_reduce; **pine isso com um teste**, para ninguém adicionar o colapso por acidente.

**Estado no HEAD:** rejeição registrada ✓; documentação-em-`factor()`+teste-pin ⇒ **acionável AGORA** (fronteira pequena docs+test).

## Bônus

- **SOLV-D1 isolado e antes do engine:** `proven_empty` enganoso é bug de sonoridade (afirma "vazio" com tom de prova); o engine novo gera mais casos que passam por esse canal ⇒ corrigir depois multiplica o dano. **Estado:** ENTREGUE isolado (`26b2416` — identity SystemSet honesto, proven_empty=false + conditions Equal). ✓ conforme ordenado.
- **SR-14 flip: SIM, com condição.** A justificativa tem de ser MATEMÁTICA (Pow(base,−k)=1/base^k, com hipótese base≠0), não "79→80" (mirar a métrica em vez da correção é o risco). Testes de não-regressão nos goldens D01/D04. **Estado:** instância 2.173-1 JÁ ASSERTADA (`tests/calculus_integral_series_test.cpp:1986-2000`); resta o roteamento genérico Pow(base,−k) = INT-11 **HOLD-usuário** (TODO:233) ⇒ **o dono libera o HOLD condicionalmente** = acionável AGORA (ordem 1).
- **Sampler nintegrate: SIM, depois de D4, como missão própria.** Ressalvas expressas: (1) a pré-avaliação pode mudar a ordem das operações em ponto flutuante ⇒ verificar se algum golden cobre nintegrate; (2) o resultado continua `Estimated` (F10); (3) "1,1M allocs/op" mede QUANTIDADE de alocações, não pico de heap. **CONFLITO SINALIZADO:** registro anterior dizia "REJEITADO por medição (zero allocs economizados ⇒ P-SAMPLER-RATIONALS na mesa humana; rota diádica §MED/QV2-2)". **O dono prevalece** (SIM-after-D4-com-ressalvas), mas a medição anterior permanece como fato até nova evidência; a missão fica ENFILEIRADA atrás do D4-dinâmico (hardware/QEMU-gated) + arena/S3-fundido. ⇒ Bloqueado-posterior (não descartado).

---

## Diretivas do dono (revisões permanentes às regras da casa)

Estas sete revisões emendam regras/briefs futuros (additive;不改历史 — registros anteriores permanecem como事实 histórico):

1. **"Additive-only em headers públicos" é ambígua.** Revisão: *additive-only vale para assinaturas, símbolos e layout. Correção de resultado inválido (unsound) não conta como quebra, desde que documentada, com o teste atualizado e justificativa.* (Motivo: literalmente impediria consertar SOLV-D1 ou o caso identidade-vs-ausência de D5, mesmo sendo bugs de sonoridade.)
2. **Pins de teste sem distinção.** Revisão: *todo teste que fixa comportamento é rotulado `contract` (promessa ao usuário) ou `characterization` (retrato do estado atual, pode ser derrubado por correção de sonoridade com justificativa).* (Motivo: em D5, pins de NÃO-nulo bloqueiam o flip e ninguém sabe se são promessa ou acidente.)
3. **"Ausência > palpite" não chega à fronteira das APIs.** Revisão: *toda API pública nova distingue "não consegui" de "resultado correto idêntico à entrada", por status ou canal. APIs antigas ficam grandfathered com contrato escrito em docs/reference.* (Motivo: hoje o `apart` devolve a entrada intacta e o consumidor não distingue recusa de resposta correta — palpite na prática.)
4. **Meta "elimina NotSupported sistemático".** Revisão: *a métrica do solver é cobertura com status provado. NotSupported com motivo é resposta válida e não deve ser minimizada como fim em si.* (Motivo: zerar NotSupported pressiona devolver palpite onde o honesto é recusar.)
5. **Falta orçamento de pilha por API.** Revisão: *toda API pública recursiva documenta a pilha mínima por nível de profundidade e por perfil. O limite de profundidade deriva do orçamento de pilha do perfil. Ao excedê-lo, devolve status estruturado (nunca crash), e o caminho de abort usa pilha mínima.* (Motivo: D4 mostra que CORE-DEPTH-ABORT cobre profundidade mas não orçamento de bytes por task.)
6. **Medidas de tamanho sem denominador e portão sem LTO.** Revisão: *toda medida de flash declara artefato (biblioteca completa, consumer mínimo ou solver), target, toolchain e flags. O portão de tamanho existe por perfil, incluindo uma linha LTO-ON, e os goldens D01/D04 são verificados byte a byte em cada perfil.* Se ainda não existe registro global de budget por módulo dentro do ~1 MiB, criar um ("41/200 KiB folgado" só vale contra o total da imagem). (Motivo: o documento mistura −92 680 B (−48%) com "44 KB" de consumer sem reconciliar artefatos; portão em COFF sem LTO esconde regressões/ganhos quando LTO ligar.)
7. **Métrica de heap só em allocs/op.** Revisão: *relatórios de heap incluem pico de bytes vivos e maior bloco livre, além de allocs/op.* (Motivo: no ESP32 o que mata é fragmentação e pico; contagem de alocações sozinha não mostra isso.)

## Ordem sugerida pelo dono (mapeada ao estado do HEAD)

1. **SOLV-D1 isolado antes do engine** ✓ entregue (`26b2416`) · **SR-14 flip condicional** ⇒ ACIONÁVEL (libera HOLD INT-11 com justificativa matemática + goldens D01/D04) · **LTO Fase 1** ✓ opção entregue (`65a88f2`); **job CI SYMMATH_LTO=ON** ⇒ ACIONÁVEL (condição pendente) · **high-water-mark estático** ✓ entregue (`7c424ce`+`b311d4e`; dinâmico hardware-gated) · **D5 (D)+(C)** ✓ híbrido registrado (cuidados integrados; diretiva 2 formaliza a rotulagem).
2. **S1+S2 com medição LTO-ON primeiro** ⇒ ACIONÁVEL (sobrepõe "encerrada por medição" anterior; medir→commitar-só-se-ganho-sobrevive) · **move puro `exact_sqrt`** ⇒ ACIONÁVEL (commit próprio, goldens verificados, antes de qualquer regra nova).
3. **Solver F1+F2 com TRG-03 primeiro** ✓ executados (report_fecho; sequência TRG-03-conforme-registro) · F0 pré-requisitos triados · **F3–F5 portão de reavaliação** pós-F2 (futuro).
4. **Sampler nintegrate** ⇒ enfileirado atrás de D4-dinâmico (hardware/QEMU) com as três ressalvas do dono + conflito-de-medição-registrado · **arena fundida com S3** ⇒ guiada pelos números do HWM.
5. **LTO Fase 2** ⇒ hardware-gated (protocolo de pilha do lto_report no hardware físico) · **reavaliação F3–F5** ⇒ portão pós-F2.

## Plano de despacho (orquestrador, respeitando max-1-tarefa/agente e frentes correntes)

Frentes em andamento neste momento (NÃO cancelar — entregas já em curso): conversão-[cases-c35] (feat-pythag-oracle) e fix-SHC-186 (feat-shc056). Assim que liberarem, a fila do dono entra nesta ordem: **(1)** SR-14 flip condicional (INT-11 liberado) → **(2)** move puro exact_sqrt → **(3)** medição-LTO-ON-da-Onda-S (S1+S2; medir primeiro, commitar condicionalmente) → **(4)** doc+pin do D7 em factor() → **(5)** job-CI-LTO (infra menor; sem infra CI no repo — criar gate script-workflow mínimo e documentar). Sampler/arena/Fase-2/F3-F5 permanecem gated (hardware/portão) e anotados como tal. Cada PACKAGE passa pelo protocolo normal: gate mesclado em extração pristina → QA conforme risco → permanência. Diretivas 1–7 vigoram para todos os briefs futuros (aditivo-vs-correção-insound; rótulos contract/characterization; ausência>palpite-na-fronteira; métrica-cobertura-com-status-provado; orçamento-de-pila-por-API; protocolo-de-medida-de-tamanho-com-LTO-row; heap-pico+bloco-livre).

---

## Diretiva-8-do-dono (2026-12-16, segunda rodada) — Triagem-de-bugs: limitações-reais permanecem "Não Suportado"

Contexto (citação literal do dono após ler o registro BUGS.md B-01..B-16): *"tem muitos bugs .. talvez muitos deles sejam coisas causadas por uma tentativa de dar um passo maior que a perna, vamos ver quais são limitacoes reais e deixar como Nao usportado."*

Regra vinculante derivada — cada defeito-aberto é triado em três classes:
1. **RL→NS (REAL-limitação → Não Suportado):** o caso excede a capacidade SOUND atual → o comportamento DEVE ser recusa-nomeada (NotSupported / resource-limit / domain-error com motivo); NÃO-expandir-capacidade-para-mascarar-insoundness; publicação-somente-do-que-foi-provado.
2. **DEF→FIX (defeito dentro-de-domínio-já-suportado):** comportamento contraria o PRÓPRIO contrato declarado → correção-mínima-de-honestidade (alinhar-publicação-com-prova), sem semântica-nova.
3. **INV (dívida/investigação):** sem-repro-completo → investigar-quando-a-zona-for-tocada.

Consequências registradas para arbitragens pendentes (DIREÇÃO do dono; execução segue os portões normais):
- **Cluster-definedade (mesa D1 / BUGS B-03):** indeterminados (0·∞, 0⁰, log(-1)-portante, 0·x⁻¹) são limitações MATEMÁTICAS REAIS → harmonizar-para-RECUSA nos sítios (kMulZero recusa Extended; fold_pow guarda pow(0,0) Following o pin da casa "0⁰-recusado-em-toda-parte"; simplify guarda 0·x⁻¹; series/integral gateiam ANTES-do-fold-cancel; XDO-03 cobre base−1). A questão central-vs-local (mesa D4/node_invariants) Narrowa-se a WIRING dos canais-de-recusa, NÃO a permissão-de-publicar.
- **B-06 solve_values multi-incógnita:** lean = recusa-tipada (op-B) até publicar-completa-ser-projetada; descarte-silencioso NUNCA aceitável.
- **B-08 bare-catalog-name (DEC-49-Q2):** lean = recusa-tipada+diagnóstico (op-B); notação-devocional = capacidade-futura-com-gatilho-de-demanda.
- **B-09 teto-texto-32bits (DEC-49-Q1/Q3):** teto PERMANECE como limitação-real + diagnóstico-honesto (motivo+coluna, op-B); parser-bignum = trigger-deferred.
- **B-14 ODE auto-classificadas:** preferir recusa/downgrade-unverified À publicação sob residual-self-consistent-questionável.
- **B-01/B-02 (179/180/O1):** bracketing-sob-descontinuidade e massa-fora-amostra são limitações REAIS dos métodos numéricos → converter-publicação-em-recusa/warning-ausência (as opções-com-custo-do-c34 permanecem válidas como ESCOLHA-de-mecanismo-de-recusa, não como permissão-de-publicar).
- **B-12 ponte-gr-X03:** documentação-sozinha INSUFICIENTE frente à diretiva; normalizar-para-fixpoint-acotado (Gate-1-medido-zero-pins) OU recusar-aplicações-encadeadas-que-deixam-parâmetro-stale.
- Itens já PERMANENTES/CORRIGIDOS hoje permanecem inalterados (as correções-alinharam-publicação-com-prova — exatamente-o-espírito-desta-diretiva).

Execução: disposições gravadas em `docs/BUGS.md` §0; itens RL→NS entram na fila-executor como lotes-de-minimal-refusal-harmonization (protocolo gate+QA padrão); arbitragens formalmente-resolvidas-por-esta-diretiva onde indicado acima.