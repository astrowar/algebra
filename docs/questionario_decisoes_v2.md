# Questionário de decisões pendentes — v2
Gerado pelo orquestrador para decisão humana. Responda por referência (ex.: "1c, 2ii, DEC-B=B3..."). Cada item: contexto com evidência → opções → prós/contras → recomendação. Contexto fixo da casa: ESP32 (flash crítico, pilha FreeRTOS 3,5–8 KB), ausência > palpite, additive-only em headers públicos, goldens intocáveis, F10 (Estimated nunca Rigorous), medição antes de escrita.

---

## 1. SZ-P4 / DEPTH-N\* — teto de profundidade da AST e destruição recursiva
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** Bisseção empírica fechou N\*=202 (201 falha; 202 passa os sete binários sob perfil contratual completo). Construção é iterativa (não aninha); **destruição recursiva** (~Expression sobre owned children) custa ~32–64 B/nível ⇒ N\*=202 consome **~6,5–13 KB de pilha — INCOMPATÍVEL com task FreeRTOS de 3,5–4 KB e apertado numa de 8 KB**. Estado interino seguro na tree ([PROVISÓRIO-TODO] no accessor, canal stack_budget_max_depth funcionando desde b311d4e).

| Opção | Prós | Contras |
|---|---|---|
| **(a)** Reduzir casos legítimos profundos da biblioteca | Zero código novo | Limita uso real; qual é "legítimo" é subjetivo |
| **(b)** Aumentar task stack/margem do perfil contratual | Trivial de declarar; preserva capacidades atuais | Empurra o risco para o integrador do chip; cada consumer deve saber configurar |
| **(c)** ITERATIVIZAR a destruição (walk/destructor sobre owned children) | Elimina o mecanismo caro; permite teto muito menor viável em qualquer task; casa com DES-04/LONG-03 (arena/nó compacto/traversal iterativo) | Requer sessão dedicada de refactor; ownership/determinismo C1 revisados |

**Recomendação:** (c) definitiva, com (b) como mitigação intermediária declarada enquanto (c) não pousa. Inclinação unânime orquestrador+escalonador.

---

## 2. P-SAMPLER-RATIONALS — dominador de heap do nintegrate
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** Medição fechada ANTES de escrever: pré-avaliação da árvore economizaria **zero** (compartilhamento de frames = 0,00% das 1.134.599 allocs/op). Dominador real: **98,4% via Integer::divmod→vector<unsigned>** — aritmética bignum da refinação de intervalo por painel (denominadores crescendo até escala decimal). Pin reexecutável exige reproduzir evals=1837 byte-idêntico em qualquer refactor.

| Opção | Prós | Contras |
|---|---|---|
| **(i)** Profundidade racional limitada nos pontos de painel | Ataca a RAIZ (denominadores explodem na refinação); reduz allocs E tempo | Mudança numérica sutil — exige prova de que a cota de erro permanece dentro da política F10 |
| **(ii)** Memoização de conversões (cache de racional→double por ponto) | Sem mudança de semântica numérica (bit-exatidão preservada por construção) | Só elimina conversões repetidas, não o divmod em si; ganho limitado ao padrão de repetição |
| **(iii)** Não atacar (status quo medido documentado) | Zero risco | Deixa ~1,1M allocs/op como fato conhecido |

**Recomendação:** (i) com validação F10 rigorosa — mas só depois do item 1 (destruição) ou em paralelo se autorizar duas frentes.

---

## 3. SZ-P1 — LTO Fase 2 (ligar o opt-in já implementado)
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** Option `SYMMATH_LTO` default-OFF landeda (65a88f2). Medições honestas: x86 incremental −8.192 B (−20,7%); **xtensa real −92.680 B (−48%)** sobre controle correto; goldens byte-idênticos nolto-vs-LTO; UBSan limpo; baseline IDF oficial NÃO inclui LTO (sem dupla-contagem); MinGW-LTO quebrado (irrelevante). Pendências: hardware físico do usuário não testou; pilha sob inlining cross-TU merece high-water-mark.

| Opção | Prós | Contras |
|---|---|---|
| **(Fase 2 agora)** LTO ON default no perfil embarcado | Ganho medido grande em xtensa proxy | Sem teste em hardware físico; frames sob LTO subestimam (inline cross-TU) |
| **(Esperar hardware)** Você roda build de exemplo no seu ESP32 primeiro | Máxima cautela; números reais do SEU chip | Desperdiça medição já feita; fila de tamanho espera |
| **(Esperar high-water-mark)** Primeiro instrumentar pilha sob LTO ( xtensa/QEMU) | Cobre o risco específico de LTO (frames maiores) | Mais uma etapa antes do ganho |

**Recomendação:** esperar hardware OU HWM — sua preferência; a option já está pronta para ligar quando quiser.

---

## 4. SLD-04 / XDO-06 — tag de origem List-vs-Matrix (gap F9)
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** Encoding 0×0 ambíguo; replace_part/Index tipado adiado junto. Bloqueia o canal container-aware genérico (XDO-06/OPCAO_B de N4: traversal element-wise cobrindo List hoje e Matrix amanhã). Adiado explicitamente por você para DES-01/LONG-03 anteriormente.

| Opção | Prós | Contras |
|---|---|---|
| **(A)** Tag de origem NO NÓ agora (design DES-01 dedicado) | Destrava XDO-06 + MAT-06 + replace_part tipado; representações deixam de ambiguous | Design sério (identidade de nó, serialização, custo flash por nó) |
| **(B)** Manter adiado; consumers usam loop manual | Zero trabalho | Dois itens AGUARDA-DECISÃO forever; boilerplate repetido |
| **(C)** Solução pontual só para replace_part (sem tag geral) | Destrava UM consumidor | Não resolve a ambiguidade raíz; dívida crescente |

**Recomendação:** (A) se você tiver demanda concreta de Matrix no dispositivo; senão (B) consciente.

---

## 5. COR-01b / COR-01c — namespace símbolo↔função no engine
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** Namespace único símbolo↔função vs separação por kind exige guardar kind por entrada = **mudança de semântica pública** de `with_rule(Identifier)` + regen coordenado. COR-01c compartilha exatamente essa mesa semântica; escalonador recusou-se a destravar por conta própria.

| Opção | Prós | Contras |
|---|---|---|
| **(Go)** Autorizar a mudança de semântica pública agora | Engine fica coerente; COR-01c destrava | Goldens/pins de comportamento público mudam (regen + labels de origem); exige cuidado extra de regressão |
| **(No-go)** Manter separação atual documentada como contrato | Zero risco | Incoerência permanente registrada |

**Recomendação:** depende de quem consome o engine internamente — se nenhum consumer externo depende da semântica antiga, go vale; senão no-go.

---

## 6. XDO-07 — política de emissão do status `PrincipalValueOnly`
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** O enum existe mas NUNCA é emitido: pedido de valor principal em [-1,1] para 1/x sai `divergent` embora o PV de Cauchy exista e seja publicável (medido pelo tour, api_tour.cpp:375/:383). Distinto do DEC-11=A (que cobriu primitivas resolvidas).

| Opção | Prós | Contras |
|---|---|---|
| **(A)** Emitir sempre que houver polo simples interior tratável | Status rico de imediato; usuário sabe que PV existe | Pode induzir confiança onde o usuário não pediu PV explicitamente |
| **(B)** Exigir hypothesis/pedido explícito de PV | Honestidade máxima (só emite o que foi pedido) | Mais verboso para o usuário; discoverability pior |
| **(C)** Manter divergent + condition nomeada explicando o PV disponível | Zero mudança de status público; informação presente | Status continua "errado"semanticamente para quem quer PV |

**Recomendação:** (B) com condition em (C) como complemento — pedido explícito emite o status; pedido implícito ganha a condition informativa.

---

## 7. DEC-B — política de diferenciabilidade em funções abstratas
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** d/dx f(x) devolve f'(x) sem checar nada estilo Mathematica. Recon confirmou: ausências honestas já são o comportamento natural do diff_detail (nullopt), e o canal de condições existe (GuardedExpression.conditions). Nada no código contradiz nenhuma das três.

| Opção | Prós | Contras |
|---|---|---|
| **B1** Permissiva (sempre f'(x), condição implícita) | Máxima usabilidade estilo Mathematica | Menos honesta: f não diferenciável ⇒ f' não existe |
| **B2** Conservadora (sempre publica differentiable(f) nas condições) | Honestidade total | Verbosidade em todo resultado derivado |
| **B3** Híbrida (permissiva default + modo estrito opcional) | Usabilidade E honestidade disponíveis; nada novo na Fase 1 (default permissivo), estrito é parâmetro posterior sem impacto de assinatura | Dois comportamentos possíveis exigem documentação clara |

**Recomendação:** B3 (convergente com a regra da casa e com o recon).

---

## 8. DEC-C — onde vivem as propriedades (fatia Final)
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** Real/Positive/Nonzero JÁ existem e são consumidos de verdade (Fase 3 parcial grátis). Falta even/odd/periodic/continuous/differentiable. Sua fatia orientada: Even/Odd → Periodic → Continuous/Differentiable. Verificação do recon: Greater/Less NÃO carregam campo de intervalo (Assumption{kind,subject,lhs,rhs} — lhs/rhs são lados da comparação); adicionar enumeradores dispara -Wswitch em 4 sítios + regen api_surface (custo pequeno e acotado). Property-paramétrico único foi avaliado e REFUTADO pelo recon (dois canais convivendo ferem o canal-único; perda de type-safety).

| Opção | Prós | Contras |
|---|---|---|
| **C1-enumerada** (sua fatia confirmada) | Type-safety; cultura da casa (enums fechados D15); custo por lote mensurado e pequeno | Continuous/Differentiable exigirão决定 de campo auxiliar novo em Assumption (intervalo/ordem) |
| **C-paramétrico** (Property tag+args único) | Zero -Wswitch futuro nunca mais | Parser+validação novos; DOIS canais convivendo; menos tipado |

**Rótulo pendente embutido em C1:** quando Continuous/Differentiable chegarem, o campo de intervalo em Assumption é decisão própria (formato do intervalo). Confirmar C1-enumerada nesta ordem fecha DEC-C.

---

## 9. DEC-D — parciais na primeira entrega
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** Identidade não carrega aridade (f(x) e f(x,y) distinguem-se só pelos args); guardas existentes assumem 1 argumento; derivative_term já suporta orders multi-variável NOS DADOS.

| Opção | Prós | Contras |
|---|---|---|
| **D1** Só aridade 1 na Fase 1 | Cases ambiguity evitados; extensão futura barata (dados já suportam) | Derivadas parciais ficam fora por ora |
| **D2** Já suportar Derivative(n1,n2,...) | Completeness desde o início | Precisa convenção de variáveis por order (GAP dependente) | 

**Recomendação:** D1 (adiar é barato; D2 não desbloqueia nada antes de GAP-G1/G3).

---

## 10. GAP-G1 — representação de f' COM argumento aplicado
**Status: RESPONDIDA pelo usuário — ver §APÊNDICE QV2 em docs/decisiones.md (decisão vinculante).**
**Contexto.** Revelado pelo recon: a fábrica derivative_term existe e o ODE numérico já a consome, mas NÃO há canal aplicado de Derivative-term a argumento. Como f'(x) deve existir estruturalmente?

| Opção | Prós | Contras |
|---|---|---|
| **(i)** Apply-inerte: nó Apply(Derivative(f,1), x) | Composição explícita e uniforme; reaproveeta machinery de aplicação existente | Nó Apply novo papel semântico; formatação/impressão precisa regra própria |
| **(ii)** Convenção ODE estendida: y_i'=g_i já usa orders — generalizar esse canal | Reusa código que PROVA funcionar em produção (ode.cpp:93) | Acopla conceito matemático à convenção numérica interna |
| **(iii)** Mini-canal engine dedicado | Controle fino | Superfície nova sem necessidade comprovada ainda |

**Recomendação:** (ii) generalizar a convenção ODE — evidência de produção wins; decide-se no rascunho de contrato (.szwork/recon_funcoes_abstratas_fase1_contrato.md) se preferir ver detalhes antes.

---

## Bônus — autorização de onda executável
Enquanto as decisões acima aguardam, a fila tem itens EXECUTÁVEIS sem dúvida nenhuma: INT-08/11/12 · SLD-05 · MAT-04 · XDO-03/04 · NUM-02 · CPL-01/02/04/06 · CONV-100b. Quer que alguma onda comece já? (Responda "onda: <itens>" ou "aguardar".)