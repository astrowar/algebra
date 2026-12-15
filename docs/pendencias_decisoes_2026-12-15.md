# Pendências que dependem de decisão do dono — situação, opções e impactos

Documento de 2026-12-15, escrito pela camada de orquestração após a publicação dos seis commits
da sessão (`51b49fa..555c322` em `origin/v2`).

**Natureza deste documento:** ele NÃO toma decisões. Cada item traz a situação verificada no código,
as opções reais, o impacto mensurável de cada uma e uma leitura factual separada da escolha. Nenhum
executor nem QA pode decidir itens marcados aqui como pendentes (regra dura 4 de `docs/mission_rules.md`:
decisões marcadas como pendentes não são tomadas por executores ou QA; tarefa que precise de uma é BLOCKED).

**Proveniência:** todos os números citados vieram de medição reproduzível (portões merged-state, probes
públicos, SymPy/mpmath dps≥60, aritmética racional exata). Relatórios em `tmp/orch-integration/gate_report_*.md`,
vereditos espelhados em `tmp/qa/verdicts/*.md`, registro git em `tmp/mantenedor/git_readiness.md`.

---

## ESTADO APÓS ARBITRAGEM (2026-12-15, hash `555c322`) — TODOS OS SEIS ITENS DECIDIDOS

O agente árbitro decidiu os seis itens sem devolver pergunta. Registros aplicados em `docs/TODO.md §3`
como **DEC-26..DEC-31**, todos marcados *decidida por árbitro, aguarda revisão de design*. Este documento
mantém-se como material de contexto e rastro de proveniência; ele NÃO é mais fila.

| Item | Decisão | Impacto | Confiança do árbitro | Onde |
|------|---------|---------|----------------------|------|
| 1. COB-10 passo 5 | Condição "branch separado" substituída por LOTE ISOLADO atômico; pré-requisito de sonda record_trace INTACTO e eliminatório | **ALTO** (revisar primeiro) | MÉDIA (bytes não medidos) | DEC-26 |
| 2. SLD-05 | Hold QV2 LIBERADO em slice acotado: quadrados não-singulares sobre Q(átomos-livres) com nonzero publicado | MÉDIO | MÉDIA (custo estimado) | DEC-27 |
| 3. B2 SER-HANG | Recusa nomeada é CONTRATO FINAL; reabertura por gatilho duplo (consumidor concreto OU prova de polo-exclusão) | BAIXO | ALTA | DEC-30 |
| 4. SOLV-F3 | PACOTE D1 reformalizado: F3 FATIADO; fatia-1 autorizada (injetividade + exp/log linear grau-1) | MÉDIO | MÉDIA-AlTA | DEC-28 |
| 5. INT-PAR(c) | Publicar `∫ln(x²+a²)` SOMENTE sob `nonzero(a)` declarado + Real; ConditionalUnchecked REJEITADO | MÉDIO | MÉDIA | DEC-29 |
| 6. `604c07c` | Aceitar; norma de request formal ratificada; **premissa factual deste documento corrigida pelo árbitro** | BAIXO | ALTA nos factos | DEC-31 |

**Correções factuais que o árbitro fez neste documento** (registradas para a revisão de design ler):
- A alegação de que `604c07c` foi "publicado sem COMMIT REQUEST formal" está FACTUALMENTE IMPRECISA: o log do
  canal (`tmp/mantenedor/git_readiness.md §8+§12`) mostra request escrito com lista fechada conferida contra
  `diff --cached`, portão e QA citados na mensagem do commit. O único não-facto é a IDENTIDADE DO EMISSOR,
  que a identidade de committer compartilhada estruturalmente não discrimina.
- As duas suspeitas de pré-requisito oculto que levantei foram ambas REFUTADAS no código: F3↔B2 são
  independentes (o bloqueio de B2 é ENUMERABILIDADE da rede k, não o canal de hipóteses), e COB-10 passo 5 não
  invalida premissa alguma de INT-PAR(c) (passo 5 é dado-solver; integ consome primitiva/família, não nomes
  de stage). Nenhuma linha de código compartilhada entre eles.

---

## Sumário executivo

| # | Item | Natureza do bloqueio | Custo se liberado | Risco principal |
|---|------|----------------------|-------------------|-----------------|
| 1 | COB-10 passo 5 (cadeia solver TR A-37..41) | condição de arbitragem exige branch separado, inexequível sob a regra de git | pequeno (dados-only) | MUDA-CASAMENTO em goldens de stage |
| 2 | SLD-05 (sistemas lineares não-racionais) | HOLD por escolha sua (QV2); sem bloqueio técnico | médio | superfície pública nova / honestidade de ausência |
| 3 | B2 do SER-HANG (fold com geradores k-radicals) | decisão de design não tomada | alto | ramos complexos; completude falsa |
| 4 | SOLV-F3 (solve exp/log) | diferimento PACOTE D1; pré-condição "arena" REFUTADA | alto (~20 goldens) | escopo grande em ciclo único |
| 5 | INT-PAR(c) (`∫ln(x²+a²)`) | política de ramos DEC-04 pendente | baixo-médio | som publicada sob ramo não declarado |
| 6 | Autorização do `604c07c` | governança: publicado sem request formal | zero técnico | auditabilidade do histórico |

Itens latos com menor urgência estão na última seção.

---

## 1. COB-10 passo 5 — cadeia de stages do solver TR A-37..41

**Situação verificada.** Passos 1–4 da migração CAT estão executados (`f6ba677` GLD-01; catálogo
`src/internal/fn_catalog` + consumidores diff/integ/gates/liate/notáveis, hashes nos commits CAT-A/B/C).
Passo 5 foi ARBITRADO em `DEC-21 @bb7bbb0` como **AUTORIZADO-condicionado em branch separado**, data-only,
com oráculo ctest integral e varredura `record_trace` antes/depois. A evidência nova registrada na própria
arbitragem diz que o bloqueio original ("goldens pinam strings de stage do solver") está **DEFASADO**: zero
pins em `tests/` na HEAD atual. Passo 6 (fusão de identidades TRA-13..16) permanece PARADO com gatilho,
precedente EQ-23.

**O conflito concreto.** A condição foi escrita quando cada executor trabalhava em seu próprio branch. A
regra de ouro do git do repositório (decisão sua, não negociável) reserva toda escrita git ao agente
`mantenedor-docs`; worktrees por frente foram vacados por essa regra. Logo "branch separado" é
inexequível literalmente hoje.

**Opções.**

- **(A) Adaptar a condição preservando a intenção.** Publicar o passo 5 como commit ISOLADO, classificado
  ALTO IMPACTO e revertível sozinho, com a varredura `record_trace` antes/depois anexada à mensagem e ao
  card. O integrador monta o candidato, mede portão merged-state, e o mantenedor commita um único lote
  daquele conteúdo — isolamento por lote atômico em vez de por branch.
- **(B) Manter parado até haver worktree real.** Só viável se você autorizar explicitamente que o
  mantenedor crie worktrees para fins de isolação, o que amplia a autoridade de git escrita de um agente.
- **(C) Fatiar menor.** Publicar apenas parte da cadeia TR (por exemplo os estágios cujo casamento já foi
  provado imune por sonda), deixando o resto com gatilho explícito.

**Impactos.**

| Opção | Bytes (estimativa, medir antes) | Risco | Reversibilidade | Esforço |
|-------|--------------------------------|-------|-----------------|---------|
| A | pequeno — migração de dados/catálogo, sem lógica nova esperada | MÉDIO-AlTO: muda CASAMENTO, que é o que goldens pinam | boa: commit isolado, revert cirúrgico | baixo-médio (sonda de não-mudança + portão) |
| B | zero enquanto parado | zero | n/a | médio (mecanismo de worktree + novo precedente de git) |
| C | proporcional à fatia | MÉDIO numa fatia pequena | muito boa | baixo |

**Leitura factual (não é recomendação executiva).** O pré-requisito registrado pela arbitragem é
"prova prévia de não-mudança de casamento". Nenhuma das opções dispensa esse pré-requisito, e é ele — não
o mecanismo de branch — que reduz o risco. Se a sonda provar casamento idêntico, a opção A entrega o mesmo
isolamento reversível que o branch dava; se a sonda mostrar mudança, todas as opções exigem decisão sua
sobre mover goldens (regra dura 3: golden quebra = a mudança está errada, e ninguém autoriza mover
referência por conta própria).

**O que destrava:** sua autorização da adaptação (A), ou da manutenção (B), ou da fatia (C) — mais a ordem
de rodar a sonda de casamento antes de qualquer commit.

---

## 2. SLD-05 — sistemas lineares multi-incógnita não-racionais

**Situação verificada.** Card declara HOLD POR ESCOLHA DO USUÁRIO (QV2). A alegação de que não há bloqueio
técnico foi VERIFICADA por varredura nesta sessão: `parametric_linear_root` existe desde `08a3ce8`
(`solve_detail.hpp:86` / `solve_detail.cpp:420`, consumida em `solve.cpp:687`). Ou seja a machinery está
landea e接线 pronta; o que falta é despacho e contrato de recusa.

**Opções.**

- **(A) Liberar o hold e despachar** com BRIEF exigindo: testes-first com expectativas independentes,
  recusas nomeadas quando símbolo livre não tem hipótese, e pin de ausência nas famílias fora do alcance.
- **(B) Manter o hold** e registrar gatilho observável (consumidor concreto precisando do caso).
- **(C) Despachar apenas a sondeagem** antes de decidir: probe público medindo o que a engine faz hoje em
  sistemas não-racionais, sem escrever produção nem teste definitivo.

**Impactos.**

| Opção | Bytes | Risco | Superfície pública | Valor entregue |
|-------|-------|-------|--------------------|----------------|
| A | a medir; machinery existente sugere delta pequeno | MÉDIO: publica respostas onde hoje há NotSupported — mexe no contrato de honestidade | idealmente ZERO se a rota existing cobre | capacidade real |
| B | zero | zero | nenhuma | nada agora; evita retrabalho se o consumidor nunca vier |
| C | zero em produção | muito baixo | nenhuma | dado objetivo para decidir A ou B |

**Leitura factual.** A opção C custa quase nada e resolve a assimetria信息: hoje a decisão está em hold sem
medição do comportamento atual. Um probe diria se existe lacuna real ou só ausência contratual, e é read-only.

**O que destrava:** liberação explícita do hold (A), manutenção com gatilho (B), ou autorização da sondagem (C).

---

## 3. B2 do SER-HANG — fold com geradores k-radicals

**Situação verificada.** No redelivery do SER-HANG a dobra com geradores `k` ficou explicitamente FORA de
escopo por ruling meu: `tan(poly)=c` permanece recusa NOMEADA (`trig_solve.cpp:473-489` despacha só
mono/afim-concreto/zeros-lineares; `solve.cpp:726 principal_trig_of` exige `args()[0]==unknown`), com
testes negativos pinando a ausência tanto para argumento simbólico quanto literal. O contrato preparatório
`trig_solve.hpp:16-34` declara fora as redes paramétricas, e `cbd34f1 §5` pinou ausência correta informando
que "red própria exigiria polo-exclusão paramétrica".

**Opções.**

- **(A) Implementar a dobra nova** com geradores `a ± √(arctan(c)+πk−b)` sob BranchLimited/DEC-S1=A.
- **(B) Manter a recusa nomeada** como contrato final (ausência é resultado, não gap).
- **(C) Registrar gatilho** e só retomar quando consumidor legítimo aparecer.

**Impactos.**

| Opção | Bytes | Risco | Completude | Observação crítica |
|-------|-------|-------|-----------|--------------------|
| A | alto — estimativa de roadmap para o vizinho era +300–700 B na fatia trivial; a rede completa é maior e NÃO estimada | ALTO: ramos complexos exigem prova de completude ou status rebaixado | BranchLimited/Publicação parcial | **A lição do S1 desta sessão aplica-se diretamente:** qualquer identidade sobre potência/raiz aqui precisa declarar condição de ramo (expoente externo inteiro OU `positive(base)` no ponto; indeterminável ⇒ ausência) |
| B | zero | zero | ausente por contrato | cliente atual recebe recusa nomeada com FailureKind — distinguível de sucesso |
| C | zero | zero | idem B | mantém fila limpa |

**Leitura factual.** A opção A é o único caminho que entrega capacidade, mas também o único que exige prova
de completude — publicar família com geradores sem demonstrar que todas as soluções parametrizadas foram
cobertas seria exatamente a classe de defecto S2 (status maior que o provado) que a auditoria do solver
caçou em lotes anteriores (SOLV-001/002, SOLV-D1). O precedente DEC-S1=A já registered o padrão: família sai
Partial/BranchLimited sem prova de completude.

**O que destrava:** sua decisão entre A, B ou C; se A, define-se se o status publicado será Partial ou
BranchLimited e qual prova de completude é exigida.

---

## 4. SOLV-F3 — solve exponencial/logarítmico

**Situação verificada.** O card registra ADIADO por decisão vinculante ("reavaliar depois de F1+F2+arena").
Varredura sem truncamento nesta sessão mostrou **ZERO** ocorrências de `arena`/`LONG-03`/`DES-04` em
`src/solver/**` — a pré-condição "arena" está tecnicamente REFUTADA. F1+F2 estão landeados (`08a3ce8`), e
SLD-08(b) em `ca6cc11` prova que a mecânica do canal de hipóteses landeia SEM arena. Logo o diferimento
remanece puramente FORMAL (texto do PACOTE D1, linha 328: "GO solver-engine só F1+F2; F3–F5 adiados").

**Escopo do item (do próprio card):** injetividade `exp(a)=exp(b) ⇔ a=b` Real-first; log sob `positive`;
`exp(ax+b)=c → (log c − b)/a` sob `positive(c) ∧ nonzero(a)`; `a^x=c → log(c)/log(a)` sob `positive(a) ∧
nonzero(a−1)` com casus base-1 publicado; expoente possivelmente-nulo exige `nonzero(n)`. Critério de
pronto: ~20 goldens red→green a partir do catálogo exp/log recuperável em `git show 1560c95^:docs/missao_solver_engine.md`.

**Opções.**

- **(A) Reavaliar e liberar F3 agora**, respeitando a ordem binding F1→F2→F3→F4a→F4b→F5 (que já está satisfeita
  até F3) e DEC-S3=A (pipeline interno, ZERO API nova).
- **(B) Manter o diferimento** e registrar gatilho observável.
- **(C) Reduzir o escopo de F3 a uma fatia** (por exemplo só `exp(ax+b)=c` com hipóteses declaradas), usando
  o resto do catálogo como backlog.

**Impactos.**

| Opção | Bytes | Risco | Escopo de ciclo | Dependência |
|-------|-------|-------|-----------------|-------------|
| A | médio-alto (não estimado no card além dos ~20 goldens) | MÉDIO-AlTO: publica inversas exp/log sob hipótese — mexe em honestidade de domínio | GRANDE para um ciclo; missão §4.5 manda pedir design doc para tarefa grande | nenhuma técnica; só decisão formal |
| B | zero | zero | nenhum | mantém PACOTE D1 coerente |
| C | baixo-médio | MÉDIO em fatia pequena | cabível num ciclo | idem A |

**Leitura factual.** Este é o item cuja premissa de bloqueio já caiu por verificação — a única barreira
restante é texto administrativo. Mas é também o maior escopo da lista: ~20 goldens é lote de vários ciclos,
e a missão §4.5 instrui pedir documento de design curto em vez de despachar implementação direto. Escolher
entre A e C é escolher tamanho de lote, não risco de corretude; ambos exigem as hipóteses declaradas
(`positive`/`nonzero`) para não cair na classe de defecto BUG-15/DEC-13 (identidades "seguras" que colapsavam
sem prova de base não-nula).

**O que destrava:** reavaliação formal do PACOTE D1 liberando F3, com definição de se o lote completo ou uma
fatia entra primeiro.

---

## 5. INT-PAR(c) — política de ramos para `∫ln(x²+a²)`

**Situação verificada.** Recusa nomeada NotSupported presente; DEC-04 está ANCORADO EM CÓDIGO
(`src/calculus/integ_detail.cpp:706`, comentário registrando explicitamente a positividade de ramo como gap
DEC-04 documentado). `ln(x)` e `ln(x²)` já publicam closed-form sãos. O bloqueio é decisão de política de
ramos, não lacuna técnica.

**Opções.**

- **(A) Adotar convenção de ramo** e publicar o resultado sob hipótese declarada (`positive(a)` ou equivalente),
  seguindo o padrão já usado em BUG-15/DEC-13 e DEC-11 (coletor geral por argumento-de-função-de-domínio-restrito).
- **(B) Manter ausência nomeada** como contrato final.
- **(C) Publicar sob `ConditionalUnchecked`** — o canal existe e foi usado em gr-X04/XDO-03 para FTC-formal.

**Impactos.**

| Opção | Som publicada | Honestidade | Coerência com precedent |
|-------|---------------|-------------|-------------------------|
| A | sob hipótese explícita que viaja em `conditions` | alta | DEC-13/BUG-21 establishes o padrão |
| B | nenhuma | máxima | consistente com DEC-04 como está no código |
| C | marcada como não-checada | média | precedente real, mas aceita som não-provada em borda simbólica |

**Leitura factual.** A distinção relevante é quem carrega a responsabilidade pelo ramo: na opção A o
chamador declara a hipótese e a engine a propaga; na C a engine publica sabendo que não provou. Para uso
em cálculo simbólico automatizado, C é o caminho que historicamente gerou achados de auditoria.

**O que destrava:** escolha da convenção de ramo; sem ela o item permanece correctamente recusando.

---

## 6. Autorização do commit `604c07c` (EDO-007) — questão de governança

**Situação verificada.** O commit `feat(numeric): [EDO-007] ...` foi publicado às 05:51 porFF simples
`51b49fa..604c07c`, contendo exatamente `src/numeric/ode.cpp` (+203) e `tests/numeric_solver_test.cpp` (+435).
Nenhum COMMIT REQUEST para ele passou pelo canal git nem pela mesa do integrador. Os três lotes seguintes
(`a50a294`, `94b00dc`, `b5bbdfc`, `bc4489f`, `555c322`) saíram sob request formal meu com lista fechada e
portão medido. Autoria permanece registrada como NÃO-ATRIBUÍDA em `tmp/mantenedor/git_readiness.md §12`,
porque conjectura sobre comunicação alheia não é facto observável.

**Nenhuma ação destrutiva é proposta nem necessária.** Retirar commit publicado exigiria force-push ou
reescrever histórico — proibido pela regra dura 9 absoluta, inclusive sob pressão de procedência. O canal
git manteve-se correto ao recusar desfazer.

**Opções.**

- **(A) Aceitar como está** e tratar a prática corrente (request formal nomeando arquivos + portão medido)
  como norma daqui em diante, registrando `604c07c` como exceção histórica aceita.
- **(B) Aceitar o commit mas endurecer o protocolo** — exigir que todo pedido de commit passe por registro
  assinado/arquivado no scratch do canal, tornando autoria verificável por artefato em vez de relato.
- **(C) Investigar origem** — pouco productive: identidade de committer é compartilhada por todos os agentes
  (`ERM rangel <astro@email.com>`), então não discrimina quem pediu.

**Impactos.** A é custo zero e fecha o item; B adiciona uma linha de burocracia mas elimina ambiguidade
futura; C consome tempo sem evidência discriminante disponível.

**O que destrava:** sua posição sobre o commit; nada depende disso para trabalho em andamento.

---

## Itens latos (menor urgência, registrados para não esquecer)

- **EDO-005 — métodos implícitos/BDF para rigidez.** BACKLOG com número: estimativa ≥8–12 KiB (~3× o lote DP5);
  exige decisão de ESCOPO antes. `OdeMethod::BDF` segue devolvendo NotSupported honestamente. Sem decisão, fica
  parado; com decisão, é lote grande de módulo numeric.
- **SER-RAD — acessor nomeado do RAIO de convergência em `SeriesData`.** Exige campo/acessador público novo ⇒
  regen HY-07 (ordem D→E) + pin `api_shape` + revisão de design. Enquanto isso os testes afirmam AUSÊNCIA
  (`capability_gap SER-RAD`), preferida ausência nomeada a raio chutado. Bloqueio é aditivo-permitido mas passa
  por revisão de superfície pública.
- **Limites residuais do SER-HANG** (em trabalho agora, sem decisão necessária): produtos de bases distintas
  não-monomiais permanecem superexponenciais; `tan(x²)` o12 ≈ 97 s; guardas conservadoras devolvem desempenho
  ao regime pré-lote quando a base não é racional estritamente positiva no ponto. Estão sendo convertidos em
  ausências pinadas por teste. Candidato de otimização nasce disso se consumidor pedir.
- **Gaps honestos já pinados**, sem ação pendente: Puiseux `sqrt(x)`@0; expoente simbólico e `(a·b)^p` (DEC-25);
  `tan(arg quadrático)`; colapso de dupla raiz sob hipótese (N1); leitor `coefficient(normal_series(...))` em
  grau alto; `equivalent` incompleto em identidade de ramo único (S5 observacional); IntegrateOverRegion
  congelado atrás de DEC-F4 (doc de design de sessão dedicada).

---

## Como responder rapidamente

Cada item aceita uma palavra de você para destravar. Formato sugerido:

```
1. COB-10 passo 5   -> A | B | C          (adaptação | manter | fatiar)
2. SLD-05           -> A | B | C          (liberar | hold+gatilho | só sondar)
3. B2 SER-HANG      -> A | B | C          (implementar | recusa final | gatilho)
4. SOLV-F3          -> A | B | C          (liberar lote | manter | fatia)
5. INT-PAR(c)       -> A | B | C          (convenção+hipótese | ausência | ConditionalUnchecked)
6. 604c07c          -> A | B | C          (aceitar | aceitar+endurecer protocolo | investigar)
```

Nenhum item bloqueia trabalho em andamento; todos deixam valor parado enquanto aguardam. A pipeline mantém
zone map, classificação §4, portão replicável (`tools/../tmp/orch-integration/merged_gate.sh`) e fila de
integração prontos para despachar assim que as decisões chegarem.