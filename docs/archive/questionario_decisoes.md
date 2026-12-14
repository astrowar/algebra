# Questionário de decisões pendentes — SymMath

> **RESPONDIDO — ARQUIVADO (higiene documental).** Todas as decisões D1–D7 deste questionário foram
> marcadas pelo usuário; o REGISTRO VINCULANTE (com ordem de execução) vive em
> **`docs/decisiones.md` §PACOTE PÓS-QUESTIONÁRIO**. Resumo do desfecho por item:
> D1 = GO só F1+F2 (executado; report `docs/solver_engine_report_fecho.md`) · D2 = LTO Fase 1 agora
> (`65a88f2`), Fase 2 aguarda hardware físico · D3 = onda S encerrada POR MEDIÇÃO (S1 revertido,
> S2 sem alvo — linha SZ-P2 no TODO) · D4 = high-water-mark entregue (`7c424ce`+`b311d4e`; resíduo
> humano = SZ-P4) · D5 = híbrido (D)+(C) para DES-12 ((B) só com F9/DES-01) · D6 = (A) com timing
> pós-EQU-001+hipóteses-de-sinal · D7 = mantida REJEITADA. Bônus: SR-14 condicional ao roteamento;
> SOLV-D1 isolado (`26b2416`); sampler nintegrate REJEITADO por medição (zero allocs economizados
> ⇒ P-SAMPLER-RATIONALS na mesa humana). Texto original preservado íntegro como histórico.

Gerado pelo orquestrador para decisão humana. Cada item: características do problema → opções → prós/contras → recomendação. Contexto fixo: ESP32 (flash ~1 MiB crítico, pilha FreeRTOS 3,5–8 KB por task), ausência > palpite, additive-only em headers públicos, goldens D01/D04 intocáveis, F10 (Estimated nunca Rigorous).

---

## D1. SOLVER-ENGINE — go/no-go da execução faseada
**Características.** Plano pronto (`docs/missao_solver_engine.md`, 512 linhas, ancorado em evidência executada). Estado por bloco: polynomial ~85% maduro; trigonométrico ~5% (famílias não resolvidas; é o gap que test-box pinou com sin(kL)=0); exp/log 0%; EDO simbólico zero (numérico existe); Manager ~30% (bloqueado por SOLV-D1+COR-05). Budget folgado (solver-symbolic 41/200 KiB). Pré-requisitos F0: SOLV-D1 triado ✓, retomada auditoria ✓, COR-05 parcial ✓, DES-10/11 auxiliares na fila. Conflito mapeado: SLD-03 já entregou RootOf end-to-end desde o plano.

| Opção | Prós | Contras |
|---|---|---|
| **GO total (F0→F5)** | Fecha os 5 blocos do seu pedido original; cada fase com contrato de status provado; elimina NotSupported sistemático | ~1000+ LOC distribuídas; várias ondas de workers; trig exige π não-opaco antes de valores especiais (TRG-03 depende) |
| **GO só F1+F2 (poly+trig)** | Maior valor matemático early (famílias n∈ℤ são o que falta p/ solve físico); custo contido | Exp/log e EDO ficam NotSupported por mais tempo; Manager adiado |
| **NO-GO / adiar** | Zero risco de churn; máquina segue nas frentes DEC/CONV | O Solve permanece o módulo menos completo do CAS; gaps pinados viramDébito formal permanente |

**Sub-decisões acopladas:**
- **DEC-S1 (veículo de família trig):** (A) Replacement paramétrico — pró: sem símbolo novo, reusa infra existing; contra: convenção menos explícita. (B) Novo tipo SolutionFamily público — pró: clara; contra: superfície pública + regen (viola espírito additive mínimo). Recomendação: **A**.
- **DEC-S2 (casuística expoente-nulo em exp/log):** exigir Nonzero(exp-base) vs tratar base=1 como caso fechado por algarismo. Recomendação: hipótese explicitada (coerente com DEC-09=A).
- **DEC-S3 (superfície EDO primeira entrega):** (A) pipeline interno integrate+solve sem API nova — pró: validado na prática pelo cilindro, zero surface; contra: usuário escreve a decomposição à mão. (B) API dsolve() dedicada — pró: ergonomía; contra: redefine escopo grande. Recomendação: **A agora, B só com demanda real**.

---

## D2. SZ-P1 — LTO no perfil embarcado
**Características.** Medição honesta pós-correção: ganho inter-TU real −8 192 B (−20,7%) no proxy x86; **xtensa real medido −92 680 B (−48%)** sobre controle correto (gc-sections sem LTO); baseline IDF oficial NÃO inclui LTO (sem dupla-contagem); goldens byte-idênticos nolto-vs-LTO; UBSan limpo; frames quase neutros (integrate_node −96 B); build time +95% em x86, neutro em xtensa; MinGW-LTO quebrado (irrelevante — portão é COFF sem LTO). Riscos residuais: GCC do ESP-IDF com IRAM/ISRs (zero avisos no bare-metal testado), hardware físico não testado.

| Opção | Prós | Contras |
|---|---|---|
| **Fase 1 agora** (sectioning+gc garantido via option SYMMATH_LTO default-OFF, guard GNU-não-MinGW) | Ganho grande medido, risco baixo, opt-in preserva workflow atual | Muda toolchain/linkagem do perfil; exige re-verificação quando ligado |
| **Fase 2 agora também** (LTO ON default no perfil) | −48% flash medido em xtensa real | Sem teste em hardware físico ainda; pilha sob inlining cross-TU merece high-water-mark primeiro |
| **Adiar tudo até hardware** | Máxima cautela | Desperdiça medição já feita; fila de tamanho espera |

**Recomendação:** Fase 1 sim agora; Fase 2 após você rodar um build de exemplo no seu hardware (protocolo de pilha já especificado no lto_report).

---

## D3. SZ-P2 — Onda S (deduplicações restantes)
**Características.** Candidatos medidos: S1 dump/format ~3,2 KB no consumer mínimo (melhor ganho/risco); S2 clones Rational ~1,7 KB; S3 vector<uint> temporários ~0,76 KB (casa com SZ-P3); S4 structural_order exige prova prévia de equivalência canônica (caro). Contexto novo: CPL-07 provou que sonoridade no caminho S1 custa +32 B mas delta LINKADO ZERO (dead-strip) — somar S1 não regressiona o que já foi corrigido.

| Opção | Prós | Contras |
|---|---|---|
| **S1+S2+S3 sequencial** | ~5,6 KB cumulativos no consumer; riscos individualmente baixos-médios | Três ciclos revisão-commit; S3 toca representação bignum (vizinho de SZ-P3) |
| **Só S1** | Melhor ganho/risco isolado | Deixa mesa na metade |
| **Todas c/ S4** | Teto máximo | S4 exige prova de equivalência prévia — vira missão própria disfarçada |
| **Adiar** | Foco nas features | Flash fica em 44 KB quando dava p/ ~38 KB |

**Recomendação:** S1→S2→S3; S4 só se.after meta de feature.

---

## D4. SZ-P3 — heap (arena/small-buffer) + pilha (high-water-mark)
**Características.** Heap: ~80% das ~14k allocs/op em integrate 1/(x²−1) são temporários bignum (Integer vector<unsigned>) — patch local não resolve, exige design small-buffer ou arena COM partilha de ownership revisada. Pilha: pior-caso integrate_node ~32–42 KB host-comparativo ×profundidade vs tasks FreeRTOS 3,5–8 KB ⇒ risco de CRASH ortogonal ao tamanho; CORE-DEPTH-ABORT (em execução) trata o abort de árvores profundas mas não o orçamento de pilha por task. Sampler nintegrate: 1,1M allocs/op (pré-avaliar árvore uma vez = proposta registrada).

| Opção | Prós | Contras |
|---|---|---|
| **Missão design dedicada** (small-buffer Integer + high-water-mark de pilha instrumentado) | Ataca causa raiz dos dois riscos reais de embarcado | Design sério (ownership/determinismo C1); ~1 sessão |
| **Só high-water-mark agora** (instrumentação de profundidade×frame nos probes) | Barato, dá números para decidir a arena depois | Não reduz nada por si |
| **Ambas em sequência** | Cobertura completa ordenada | Duas frentes |
| **Adiar** | — | Dois riscos de crash permanecem documentados sem mitigação |

**Recomendação:** high-water-mark primeiro (dias), arena como missão seguinte aprovada pelos números.

---

## D5. DES-12 — política "identidade vs ausência" na fronteira algébrica
**Características.** Hoje as APIs top que devolvem Expression puro usam a IDENTIDADE da entrada como sinal de recusa (indistinguível de identidade-correta): apart((x²+1)/(x²+x)) devolve forma intacta embora a decomposição exista. Pinado por testes de NÃO-nulo (fixed_point oscilante, nest_while) que bloqueiam flip direto. COR-02 fechou o slice sound (truncamento ≠ identidade) mas a política geral continua implícita.

| Opção | Prós | Contras |
|---|---|---|
| **(B) canal FrontierReport aditivo** (~6–10 símbolos + regen) | FailureKind estruturado visível ao consumidor | Superfície pública cresce; pins existentes exigem coordenação; recomendação da fila: só quando F9/Matrix entrar |
| **(C) campo trailing opcional nos options structs** | Quase-zero superfície; alcança APIs com options | Só cobre quem passa options; demais continuam mudos |
| **(D) contrato escrito em docs/reference** | Custo zero, imediatista | Continua sem mecanismo — só formaliza o mudo atual |
| **(D)+(C)-opcional** híbrido | Formaliza AGORA e dá canal onde options existem | Duas entregas pequenas em vez de uma |

**Recomendação registrada na fila:** (D)+(C) agora; (B) adiado até F9/DES-01.

---

## D6. GAP-02 — direção de dependência core↔solver para √n·√n=n
**Características.** Reusar exact_sqrt (solver_detail) dentro do canonical-kernel (core/internal) exige decidir direção: core NÃO pode descer para solver hoje (regra arquitetural). Pré-requisito de CONV-100c (regras de radicais √n·√n=n com hipóteses x≥0) e pegadinhas #4/#5.

| Opção | Prós | Contras |
|---|---|---|
| **(A) mover exact_sqrt p/ internal compartilhado** | Um dono, sem ciclo; core usa lícito | Refactor de dono (coordenação CONS-01/poly_canon) |
| **(B) callback/injeção de primitive no kernel** | Core stays puro | Indireção extra; performance embed duvidosa |
| **(C) duplicar sqrt exata no kernel com paridade provada por teste** | Zero refactor | Duplicação vigiada pelo revisor-redundância; histórico de bugs de duplicação nesta codebase |
| **(D) adiar** — CONV-100c fica bloqueado | — | Regras de radicais seguem ausentes |

**Recomendação:** (A) se aceitar o refactor de dono; senão (C) com teste de paridade forte.

---

## D7. TRG-04b — trig_factor_aggressive
**Características.** Extensão aditiva sobre o MESMO pipeline de fatoração: regras inversas de ângulo-duplo incondicionais (cos²−sen²→cos(2x); 1−cos(2x)→2sen²x; s·c→½sen(2x)). REJEITADA na primeira onda porque cria PORTA DUPLA para identidade já estabelecida em simplify/trig_reduce (drift futuro + bytes embarcados). A porta conservadora atual (TRG-04, produto de anel) está landed.

| Opção | Prós | Contras |
|---|---|---|
| **Ativar com coordenação de porta** (fatoração só colapsa quando simplify NÃO cobrir, definido por teste de precedência) | Formas compactas p/ usuários de factor() | Bytes embarcados (+identidade duplicada em duas portas = manutenção dupla); drift risk real |
| **Manter rejeitada** (status quo conservador) | Zero drift, zero bytes | Quem quer forma colapsada usa simplify/trig_reduce (já funciona) |
| **Flag compila-time opt-in** | Usuário escolhe | Superfície extra de configuração no embed |

**Recomendação:** manter rejeitada salvo você ter caso de uso concreto que simplifique/trig_reduce não atenda.

---

## Bônus (não bloqueantes, entram na fila se autorizados)
- **SR-14 flip barato**: split_reciprocal aceitar Pow(base,−k) roteando pro motor INT-03 pronto → provável +1 na métrica G&R (79→80+) com esforço mínimo
- **SOLV-D1 (proven_empty enganoso)**: correção isolada (~canal identemente-satisfeita) ou junto do Manager (Bloco 5)? Isolada destrava confiança antes do engine
- **Sampler nintegrate (1,1M allocs/op)**: missão própria de pré-avaliação — maior alavanca de RAM medida da sessão