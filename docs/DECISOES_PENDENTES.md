# Decisões pendentes — documento para arbitragem

> **Para quem lê este documento:** você é um modelo capaz que **não tem
> acesso ao código-fonte**. Este documento é autocontido: cada decisão
> descreve o que existe, por que a decisão é necessária, as opções, os
> prós e os contras de cada opção, a recomendação quando uma fonte já
> contém uma (marcada como *não vinculante*), os riscos e o que fazer
> depois de decidir. Não é preciso abrir o repositório para julgar a
> maioria das decisões; onde uma verificação no código é indispensável,
> ela está sinalizada explicitamente.
>
> **Estado da escrita:** 28 de dezembro de 2026, HEAD `582d0483`
> (branch `v2`, remoto `https://github.com/astrowar/algebra.git`).
> Suítes verificadas em 28/dez: biblioteca principal **50/50** (CTest);
> UI/REPL **447/449** — os únicos dois falhando são 441 e 443 (decisões
> do dono — ver §A.1 e §8). O caso 444 foi re-gravado (só ordem de
> termos: `2πk + π/2` ≡ `π/2 + 2πk`, verificado) e já passa.
> **Correção ao rascunho:** o estado intermediário com 441, 443 e 444
> falhando era 446/449, não 447/449 — o número acima é o verificado
> após a re-gravação.
>
> **Atualização (2027-01-02, HEAD `8c5b91dc`):** as contagens acima
> estão superseded — biblioteca **62/62** e UI/REPL **563/563** em
> CTest (incl. `smoke_adapter`, modos `adapter_*` e corpus; goldens
> 41 e 439 re-pinados por drift de apresentação). As decisões abaixo
> permanecem como estavam; só o estado das suítes mudou.
>
> **Como decidir:** cada item tem um campo **"Decisão pedida"** ao fim.
> Responder apenas com a letra da opção escolhida é suficiente; o
> executor traduz a letra para o trabalho. Itens que dependem de outro
> item dizem isso explicitamente.

---

## 0. Regras da casa (não negociáveis — afetam todas as decisões)

Entenda estas regras antes de julgar qualquer opção, porque várias
opções "boas" são proibidas por elas:

1. **Fechamento só com evidência.** Um item só é marcado `[x]` com
   código, teste ou recusa nomeada. Decisão formalizada sozinha não
   fecha item — ela só marca a decisão.
2. **Golden/pin nunca é editado para forçar teste verde.** Se um
   golden muda, o novo valor deve ser verificado matematicamente de
   forma independente (à mão, por diferenciação, por resíduo ou por
   oráculo externo) antes de re-gravar.
3. **DEC-13 — `0^0` é indeterminado em toda parte.** Nunca colapsar
   silenciosamente para `1`. Afeta D-06, L-SHC e F-02.
4. **Política aditivo-only (append-only).** Novos membros de enum
   (`FnKind`, `FailureKind`, …) só são acrescentados no fim; jamais
   renumerar ou inserir no meio. Renomear uma API pública é quebra.
   A migração é feita primeiro por ponte aditiva, depois por troca
   de retorno, com testes verdes nos dois canais.
5. **Família `Quantum` reservada até `v0.8.0`.** Os nós
   `Commutator`, `AntiCommutator`, `Adjoint`, `TensorProduct` (e
   também `Tensor`, `SpecialFunction`, `Interval`) existem como enums
   não construtíveis e **não devem ser implementados** antes da
   auditoria completa do passo 2 (ver §A.13/D-19). A versão atual
   é `v0.4.x`.
6. **Nenhuma família `pFq` hipergeométrica nova via `FnKind`.**
   Expansões de `₂F₁`, `₃F₂`, `₄F₃`, `₅F₄` são feitas por
   `hyperexpand_*` com base em parâmetros; criar um `FnKind` por
   família viola a regra 4 e é proibido.
7. **Nunca editar `docs/PENDENCIAS.md` sem evidência**, e nunca
   apagar documentação-fonte para "melhorar" métricas de progresso.
8. **Limite duro de 8 minutos por comando de teste/build.** Se algo
   travar, matar e diagnosticar; não esperar.
9. **Convenções de exibição são contrato.** Por exemplo, `2/3` exibir
   como `0.67` no REPL é a convenção documentada do renderizador
   (corpus 430), não um bug. Mudar isso exige decisão explícita.
10. **A convenção de raiz real `(-8)^(1/3) → -2` é DEC-02, não bug.**
    Não trocar para raiz principal complexa sem decisão nova.

---

## 1. Estado atual (para orientação)

O índice único de pendências é `docs/PENDENCIAS.md` (119 itens no
total). Contagem medida em 28/dez: **89 fechados `[x]`, 18 parciais
`[~]`, 12 abertos `[ ]`**. A auditoria que gerou a lista foi feita em
27/dez; desde então 60+ lotes de implementação foram empurrados, e a
maioria dos itens "P1" já foi fechada com evidência.

O que **não** está fechado divide-se em quatro categorias, e só a
primeira é decisão do dono:

| Categoria | Itens | O que é |
|---|---|---|
| **A. Decisões pendentes do dono** | 13 (lista §A) | Perguntas reais, sem resposta nas fontes. |
| **B. Decisões já tomadas, rollout pendente** | 20 (D-01…D-20) | A deliberação está formalizada em `Decisoes.md §8`; falta implementar, com condições e precondições. |
| **C. Decisões já tomadas por arquitetura** | várias | Adotadas a partir de `docs/design_*.md` / `docs/architecture/*`; não reabrir sem nova evidência. |
| **D. Residuais de redesign** | C-G02, L-MATCHER, L-LIMITS, L-INEQ (parcial) | Não fecham por patch; são programas de trabalho, não decisões binárias. |

> **⚠ Inconsistência de fontes que você deve conhecer:** `Decisoes.md`
> tem duas tabelas de status. A tabela de §4 (detalhamento item a item)
> ainda marca D-01…D-20 como `ABERTA`/`PARCIAL` com "Awaiting owner".
> A seção §8, porém, é a **deliberação do dono** e já decide D-01…D-20,
> substituindo os marcadores de §4. **Confie em §8 sobre §4.** O mesmo
> vale para `docs/PENDENCIAS.md` §D: o `[x]` ali significa "decisão
> formalizada", **não** "implementado". Por isso D-01…D-20 aparecem
> como `[x]` em PENDENCIAS e ao mesmo tempo pendentes em §8.

---

## 2. Parte A — Decisões pendentes do dono

### A.1 — F-02: política de apresentação do corpus 441 e 443

**Pergunta.** O corpus de teste do REPL tem dois casos que falham
apenas por **apresentação**, não por erro matemático. Qual é a
política: mudar o código para casar com o golden, ou mudar o golden
para casar com o código?

**Contexto (o que está acontecendo, sem código).**

- **Caso 441** (`calc_especiais`, 9 divergências): o código publica
  formas já dobradas, como `4 * pi^(-1/2) * exp(...)`, onde o golden
  antigo espera a forma não dobrada `1/2 * (…)^(-1/2) * 2`. A dobra
  `1/2 * 2 → 1` acontece em `normalize_basic` (normalização básica do
  núcleo). A forma dobrada é **matematicamente correta** e mais curta.
- **Caso 443** (`solve_auto_formas_fechadas`, 3 divergências): o
  código publica a solução cúbica em **forma de Cardano** (radicais
  explícitos), onde o golden espera `rootof` (forma implícita:
  "a raiz de este polinômio"). O resíduo numérico foi verificado
  (~1e-16): as duas formas são a mesma raiz.

**Opções.**

- **A — Regravar os goldens** para as formas atuais (dobrado / Cardano).
- **B — Restringir o código** para casar com os goldens antigos
  (desligar a dobra `1/2·2` em `normalize_basic`; forçar `rootof`).
- **C — Misto:** uma opção por caso (ex.: regravar 441, restringir 443).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** (regravar goldens) | Forma dobrada é a resposta que um usuário espera; `rootof` é menos útil que Cardano quando a forma fechada existe; nenhuma regressão de matemática; custo zero de código. | Os goldens passam a "aprovar" o que o código já faz — perde-se o papel do golden como especificação independente; qualquer dobra futura invisível escapa. |
| **B** (restringir código) | Golden permanece especificação independente; `rootof` é a forma canônica em muitas CAS (SymPy, Maple); desliga uma dobra que pode mascarar erros de normalização. | Desligar a dobra `1/2·2` pode deixar vazamento em outros lugares (a dobra é de `normalize_basic`, caminho quente — desligar afeta tudo, não só o corpus); forçar `rootof` pode ser mais trabalhoso do que parece e perder informação (Cardano dá a raiz; `rootof` exige seleção de raiz). |
| **C** (misto) | Permite tratar cada caso pelo mérito. | Precisa de justificativa escrita para a assimetria, senão vira precedente arbitrário. |

**Recomendação da fonte:** nenhuma vinculante. O relatório de
remediação (`docs/audit/REMEDIATION_REPORT.md`, F-10) deixou os dois
deferidos explicitamente ("pending decisions are not taken by
executors") e registrou o risco: "2/429 corpus entries fail by
owner-decision deferral, not by defect" — ou seja, **não é defeito,
é decisão**.

**Risco principal:** re-gravar golden sem verificação matemática
independente (viola a regra 2). Se escolher A, cada golden novo deve
ser conferido por substituição/diferenciação ou por oráculo externo.

**Próximo passo após decidir:** A → re-gravar com `corpus_runner
--record` após verificação matemática; B → mudança em `normalize_basic`
e/ou no caminho de Cardano, com testes de regressão.

**Decisão pedida:** A, B ou C (e, se C, qual caso fica com qual política).

---

### A.2 — D-07: faces duplicadas — alias, deprecar ou implementar?

**Pergunta.** Várias funções públicas são duplicatas exatas ou
quase-exatas (`match`/`match_q`, `series`/`taylor`, `simplify`/
`full_simplify`, `expand`/`expand_all`). O que fazer com elas?

**Contexto.**

- `match` e `match_q` fazem exatamente a mesma coisa: ambos delegam
  para `match_with_bindings(...).matched()`. `match_q` não tem
  comportamento futuro previsto.
- `series`/`taylor` é alias literal. `simplify`/`full_simplify` são
  idênticos quando `transformations` é explícito. `expand`/`expand_all`
  idem.
- Existem também taxonomias paralelas de EDO: `OdeClass` (solver
  exato) vs `OdeFamily` (famílias), e `OdeMethod` (numérico) vs
  `OdeSolutionMethod` (famílias). Não são duplicatas: são dois eixos
  (classificação vs método de solução).
- **Nenhum** `[[deprecated]]` existe em nenhum desses headers.
- Há faces que parecem duplicatas mas têm capacidade futura
  pendente: `factor_complete` (delega para `factor`, sem extensão
  algébrica — ex.: `x²−2` não fatora) e `power_expand(bool)` (ver
  §B.8). Deprecar essas seria fechar a porta para a capacidade.

**Opções.**

- **A — Deprecar só duplicatas exatas sem futuro** (só `match_q`).
- **B — Deprecar todas as duplicatas** (incluir `series`/`taylor`,
  `expand`/`expand_all`, `simplify`/`full_simplify`).
- **C — Manter tudo, documentar como aliases oficiais.**
- **D — Unificar as taxonomias de EDO** (`OdeClass`/`OdeFamily`,
  `OdeMethod`/`OdeSolutionMethod`) num modelo único.

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Custo mínimo; não quebra quem usa `series`/`taylor`/`expand_all`; preserva faces com futuro; segue a regra já registrada: "deprecar só duplicata exata sem futuro". | Deixa a superfície com aliases restantes; `[[deprecated]]` gera warning em todo chamador — com `-Werror` em CI vira quebra de build. |
| **B** | Superfície mínima e limpa; um nome por conceito. | Quebra código de usuário em `series`, `taylor`, `expand_all`, `full_simplify` — todos amplamente usados; exige inventário de chamadores primeiro. |
| **C** | Zero risco de quebra. | Duas verdades por conceito; novos usuários aprendem dois nomes; documentação duplicada. |
| **D** | Um eixo de classificação limpo. | É redesenho de API, não depreciação; alto risco de regressão em todo o código de EDO; fora de escopo de "duplicata". |

**Recomendação da fonte (não vinculante):** A, com a condição de
inventariar warnings em CI antes de qualquer `[[deprecated]]` em
header público. A fonte de §8 (`Decisoes.md §8`, D-07) **já decidiu
A** ("deprecar somente duplicatas exatas e sem capacidade futura";
`match_q` entra em trilha de depreciação; `factor_complete` não é
candidato). Ou seja: esta decisão está resolvida em §8 — o que falta
é o rollout com o inventário de warnings. **Trate como B-pendente,
não como A-pendente**, salvo se você quiser reverter a deliberação.

**Decisão pedida:** confirmar A (rollout) ou reverter para B/C.

---

### A.3 — D-14: bases de índice (1-based vs 0-based)

**Pergunta.** `Matrix::at` é 1-based e documentado. Outras faces
(`interpolate(component)`, `BvpCondition::component`,
`OdeCrossing::event_index`) não declaram base. Uniformizar para
1-based, ou apenas declarar as bases atuais?

**Contexto.**

- `Matrix::at`/`block`: 1-based, declarado em `linalg/matrix.hpp`.
- `interpolate(solution, component, point)`: `long long component`,
  base não declarada.
- `BvpCondition::component`: `std::size_t component = 0`, índice em
  `unknowns`, base não declarada.
- `OdeCrossing::event_index`: `std::size_t = 0`, 0-based só por
  convenção.

**Opções.**

- **A — Declarar as bases atuais nos headers** (aditivo, sem mudar
  valores): `event_index` fica 0-based por contrato.
- **B — Uniformizar tudo para 1-based** (mudar valores de
  `interpolate`, `BvpCondition::component`, `event_index`).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Zero risco de regressão silenciosa; aditivo; casa com a convenção de cada estrutura (índice em vetor C++ é 0-based). | Duas convenções coexistem; usuário deve ler o header para saber a base. |
| **B** | Uma convenção só, coerente com `Matrix::at` (que é o único tipo "matemático" da API). | **`event_index` é `std::size_t` — mudar 0→1 não gera erro de compilação em lugar nenhum** e o consumidor lê o evento errado em silêncio. Exige inventário completo de produtores/consumidores. |

**Recomendação da fonte:** A. A recomendação do auditor em §4 foi
explícita: "não fazer" a troca. A §8 já decidiu A ("não uniformizar
bases por quebra silenciosa potencial"; `event_index` fica 0-based
por contrato; formalizar as bases nos headers). **Trate como
B-pendente (rollout aditivo), não como A-pendente.**

**Decisão pedida:** confirmar A ou insistir em B (com inventário).

---

### A.4 — L-DEC-STACK: teto de profundidade 512 e 5 stubs

**Pergunta.** O teto defensivo de profundidade é `stack_budget_max_depth()
== 512` (centralizado, derivado de `floor(HWM / frame_bytes)`). E
cinco operações reportam "stub": `ExpToTrig`, `FunctionExpand`,
`ComplexExpand`, `LimitMultivariate`, `IntegrateOverRegion`. O que
fazer com o teto e com os stubs?

**Contexto.**

- O teto já é centralizado e derivado de medição (HWM do stack vs
  tamanho de frame por modo de build: 144 bytes embarcado, 224 host).
  O valor 512 é o que a medição atual sustenta nos dois modos. A
  única coisa que falta para recalibrar é uma medição dinâmica de
  HWM em xtensa (residual de L-CORE-DEC).
- Os 5 stubs: `operation_is_stub()` nomeia exatamente esses cinco.
  `IntegrateOverRegion` não tem nem API pública (lacuna formal).
  `ExpToTrig`/`FunctionExpand` são faces de expansão sem conversão
  observável nos casos discriminantes. **`ComplexExpand` existe**
  como face (`include/symmath/algebra/complex.hpp:18,25`, usada em
  `src/solver/ode_exact.cpp:647`) — o probe mede identidade/null nos
  casos discriminantes, não ausência da face. O que falta nela é a
  avaliação de `Assumptions` (D-08, ordem 3).
- `LimitMultivariate` é stub permanente deliberado: a existência
  simultânea de um limite multivariado **não** decorre dos limites
  iterados; implementá-lo exige critério de existência simultânea,
  não um patch.

**Opções.**

- **A — Manter o teto 512 e os 5 stubs como recusas honestas**
  (implementar stubs só quando houver plano de design).
- **B — Implementar os stubs** (prioridade: `ExpToTrig`,
  `FunctionExpand`, `ComplexExpand`; `LimitMultivariate` com
  critério simultâneo; `IntegrateOverRegion` com API nova).
- **C — Subir o teto** (ex.: 1024) sem nova medição de HWM.

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Honestidade: recusa nomeada é melhor que implementação apressada; teto sustentaado por medição. | Usuário vê "stub" em operações que espera existirem; `IntegrateOverRegion` sem API é lacuna visível. |
| **B** | Fecha lacunas reais; `ExpToTrig`/`FunctionExpand`/`ComplexExpand` são utilitários comuns. | `LimitMultivariate` é armadilha: implementar errado (usar iterados) publica limites falsos; `IntegrateOverRegion` exige API nova (domínio, medida, ordem) — decisão de design, não patch. |
| **C** | Expressões mais profundas passam. | Sem medição de HWM, o teto vira número mágico — exatamente o que L-CORE-DEC acabou de eliminar. Pode estourar stack em xtensa. |

**Recomendação da fonte:** A para o teto (não mexer sem medição);
para os stubs, implementar um a um com design, não em lote.

**Decisão pedida:** A, B (e em que ordem) ou C (com medição de HWM
antes de subir).

---

### A.5 — L-LIMITS: coeficientes simbólicos em limites (redesenho)

**Pergunta.** Limites com coeficientes simbólicos (ex.:
`lim_{x→a} (c·x² + …)` onde `c` é símbolo, não número) bloqueiam um
workflow canônico. Como resolver?

**Contexto.**

- O motor de limites é mono-variável e o `CanonPoly` (polinômio
  canônico) só tem coeficientes `Rational` (flat map
  `MonoKey → Rational`). Sem coeficientes simbólicos, o motor não
  consegue representar `c·x²` como polinômio.
- A fonte `docs/design_falha_limites_mono_variavel.md` (19/dez/2026,
  severidade ALTO) registra: a derivação pela definição é
  inalcançável com o `CanonPoly` atual; a fonte **proíbe border
  patch** ("não contornar com patch de borda").
- Relação com D-12/D-19: `limit_multivariate` é stub por decisão §8
  (manter face, recusar honestamente). L-LIMITS é diferente: é sobre
  coeficientes simbólicos no limite **univariado**, não sobre
  multivariável.

**Opções.**

- **A — Generalizar `CanonPoly` para coeficientes simbólicos**
  (domínio de coeficientes polinomial em outros símbolos).
- **B — Tratar coeficientes simbólicos como parâmetros opacos**
  (não expandir polinomiais em `c`, mas provar limites em termos
  de `c` via regras de limite).
- **C — Deixar como recusa nomeada** e documentar como limitação
  conhecida.

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Solução "certa": polinômio em `x` com coeficientes em `ℚ[c₁…cₖ]`; desbloqueia o workflow canônico de forma completa. | Mudança profunda no núcleo (`CanonPoly` é usado por toda a álgebra); alto risco de regressão; semanas de trabalho. |
| **B** | Custo menor: só o caminho de limites precisa tratar `c` como parâmetro; não toca `CanonPoly`. | Pode não cobrir casos onde `c` aparece em expoentes/raízes; solução parcial. |
| **C** | Zero risco; honestidade. | Workflow canônico continua bloqueado; usuário perde confiança. |

**Recomendação da fonte:** nenhuma vinculante. A fonte proíbe patch
de borda, mas não escolhe entre A e B.

**Decisão pedida:** A, B ou C — e, se A/B, orçamento de tempo.

---

### A.6 — L-E3: política para bytes não-ASCII/controle no REPL

**Pergunta.** No REPL, bytes inválidos, de controle e acentuados
são removidos silenciosamente (o que muda a semântica da entrada).
O que fazer: manter o descarte silencioso, recusar a linha, ou
mapear acentos para ASCII?

**Contexto.** Achado E3 da bateria de auditoria do REPL
(`docs/audit_repl_bateria.md:39`), severidade BAIXO. Os vizinhos já
foram corrigidos: E1 (`solve()` sem causa nomeada) e E2 (última linha
sem newline descartada no EOF). E3 ficou aberto como decisão do dono.
Exemplo de dano: digitar `x̂` ou um byte de controle pode virar `x`
sem aviso, mudando o que o usuário pediu.

**Opções.**

- **A — Manter o descarte silencioso** (status quo).
- **B — Recusar a linha com causa nomeada** (ex.: `byte_invalido`).
- **C — Mapear acentos para ASCII** (`â→a`, `é→e`) e recusar só
  controle/inválidos.
- **D — Ecoar a entrada sanitizada** antes de executar (avisar o que
  foi descartado).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Zero código; tolerante a teclado internacional. | Silêncio é o pior defeito de um REPL: usuário não sabe que a entrada mudou. |
| **B** | Honestidade total; simples de testar. | Rejeita entrada que "quase funciona" (ex.: usuário digitou `π` esperando `pi`); fricção. |
| **C** | Amigável para teclados PT-BR (acentos são comuns); mantém a maioria dos casos. | Mapeamento é tabela ad hoc; `π`/`√`/`∫` não têm equivalente ASCII óbvio; risco de colisão (`ê` vs `e`?). |
| **D** | Transparência sem fricção. | Barulho na saída; não resolve o problema semântico (ainda executa a forma alterada). |

**Recomendação da fonte:** nenhuma vinculante. Severidade BAIXO
sugere custo baixo de qualquer opção.

**Decisão pedida:** A, B, C ou D.

---

### A.7 — L-API-SIG: unificar faces numéricas em `NumericalResult`

**Pergunta.** Várias faces numéricas retornam structs próprias
(`OdeSolution`, `FindRoot` result, `OptimizationResult`, …). Unificar
todas no contrato canônico `NumericalResult`?

**Contexto.**

- `NumericalResult` é o contrato canônico (`include/symmath/numeric/result.hpp`).
- As pontes hoje cobrem só 5 witnesses: `results_from_find_root`,
  `results_from_roots` (**mantém só a primeira raiz** — perda de
  informação), `result_from_n_integration`, `result_from_optimization`,
  `result_from_n_sum`. `OdeSolution` não tem ponte. Nenhum retorno
  foi migrado.
- `Approximation` não-opcional (zero-mágico) convive com
  `std::optional<Approximation>` em `NumericalResult` — dois padrões
  de "sem valor".
- A regra anti-bagunça de `docs/api_map.md:45`: "Resultado de
  algoritmo novo publica `NumericalResult` direto — não nasce mais
  struct-witness paralelo; witnesses legados recebem ponte, não Face
  nova."
- D-11 (§8) já decidiu: `NumericalResult` é canônico; ponte aditiva
  primeiro, migração depois, com testes verdes nos dois canais.
  D-06 precede D-11 (política de canal de recusa).

**Opções.**

- **A — Ponte aditiva primeiro, migração depois** (decisão §8).
- **B — Migrar retornos de uma vez** (quebra de API imediata).
- **C — Congelar: nenhuma face nova em `NumericalResult`; só pontes.**
- **D — Manter structs próprias como contrato** (reverter §8).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Zero quebra imediata; cada face migra quando testada; `results_from_roots` pode ser corrigido para devolver todas as raízes. | Trabalho longo (face por face); período com dois canais. |
| **B** | Um contrato só, rápido. | Quebra todo consumidor; `results_from_roots` perdendo raízes é bug se migrado sem cuidado. |
| **C** | Seguro; faces novas seguem a regra. | Legado nunca converge; `OdeSolution` fica órfão. |
| **D** | Nenhum trabalho. | Contradiz a regra de `api_map.md` e a decisão §8; proliferação continua. |

**Recomendação da fonte:** A (decisão §8). A ordem de migração é a
única coisa aberta: qual face primeiro (sugestão da fonte de §6:
`OdeSolution` e `find_root`).

**Decisão pedida:** confirmar A e escolher a primeira face, ou C/D.

---

### A.8 — L-LIB-AUDIT: atacar P0–P3 do `lib_content_audit`?

**Pergunta.** O `docs/lib_content_audit.md` lista 13 itens P0–P3
("não atacar sem arbitragem"). Autorizar o ataque, e em que ordem?

**Contexto.**

- O documento é um **snapshot histórico** de 27/dez (HEAD
  `0b1b0750`), re-auditado na mesma data; as pendências vivas
  foram centralizadas em `docs/PENDENCIAS.md` §L.
- A única coisa registrada sobre o estado atual: "ataque P0–P3
  segue pendente de arbitragem do dono (L-LIB-AUDIT); §3 (`args()`)
  já tratado".
- Um ponto concreto que o documento levanta: tetos de bits
  (64 e 4096) embutidos em lugares diferentes — "Não unificar os
  tetos sem arbitragem".
- **Importante:** o conteúdo detalhado dos 13 itens está no
  `docs/lib_content_audit.md` original; este documento resume
  apenas o que foi confirmado nas fontes consultadas. Antes de
  autorizar, leia a seção 8 do arquivo original.

**Opções.**

- **A — Autorizar P0 só** (os mais graves), com relatório de
  impacto antes de cada item.
- **B — Autorizar P0–P3 em ordem** (programa de trabalho).
- **C — Manter congelado** até revisão do audit (snapshot de 27/dez
  pode estar desatualizado após 60+ lotes).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Risco controlado; valida a metodologia antes de escalar. | P1–P3 continuam abertos indefinidamente. |
| **B** | Fecha o audit inteiro; previsível. | Alto esforço; snapshot pode estar obsoleto (itens já resolvidos por lotes posteriores — risco de trabalho duplicado). |
| **C** | Seguro; evita reabrir itens já fechados. | Audit nunca fecha; tetos de bits divergentes continuam. |

**Recomendação da fonte:** nenhuma — o documento diz explicitamente
"não atacar sem arbitragem".

**Decisão pedida:** A, B ou C — e, se A/B, re-auditar o snapshot
antes de começar (recomendado).

---

### A.9 — L-STRINGS: `CanonAtoms` / `intec_closure` (aprovação)

**Pergunta.** Aprovar a migração para um schema `CanonAtoms` chaveado
por `AtomId` (proposta F1) e a política de `intec_closure`?

**Contexto.**

- `docs/politica_strings.md:74` registra: schema `CanonAtoms` keyed
  por `AtomId` (proposta F1 — "aguarda decisão do dono").
- O plano priorizado por churn: P1 `poly_canon` (alloc-r5, ativo);
  P2 `algebra/*` (69 sítios); P3 `calculus/*` (15); P4 `trig_identities`
  — fechado (formato próprio `RatZ` permanece por decisão EQ-23);
  P5 `REF` imediato.
- O contrato interno de `canon_atom_key` (optional<string> estável)
  está sob arbitragem alloc-r5; consumers solver/linalg dependem dele.
- L-CORE-DEC (escaping de nomes) já foi decidido e implementado
  parcialmente; L-STRINGS é sobre o schema de átomos, não escaping.

**Opções.**

- **A — Aprovar F1 (`CanonAtoms` keyed por `AtomId`)** e migrar por
  camada (P1 → P2 → P3).
- **B — Manter `canon_atom_key` atual** (string) e só endurecer o
  contrato interno.
- **C — Aprovar F1 só para `poly_canon`** (P1) e adiar P2/P3.

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Chave por ID elimina custo de string e risco de colisão de nomes; escala para P2/P3. | Migração ampla; contrato interno de solver/linalg muda; risco de regressão em `poly_canon` (caminho quente). |
| **B** | Zero risco; mantém o contrato estável. | Não resolve o churn de alocação; `AtomId` continua não existindo. |
| **C** | Captura o maior ganho (P1 é o ativo) com risco contido. | Deixa P2/P3 pendentes; dois schemas coexistem. |

**Recomendação da fonte:** nenhuma vinculante; a priorização por
churn (P1 primeiro) sugere C como passo seguro.

**Decisão pedida:** A, B ou C.

---

### A.10 — L-F2B: F2b (small-vector) e re-medição `NO_EXCEPTIONS`

**Pergunta.** Implementar o small-vector optimization (F2b) e
re-medir isoladamente o perfil `NO_EXCEPTIONS`?

**Contexto.**

- `docs/portabilidade_stdcpp.md:237`: "Permanecem abertas: decisão
  do dono F2b/R2 (§5) e re-medição `NO_EXCEPTIONS` isolada se F0
  mudar o funil de alloc."
- Medições atuais (§6.2): probe gc stripped 61.440 B; `libsymmath.puxado`
  131.768 B (~73%), `libstdc++/libgcc` REAL 38.758 B (~21%), shim
  3.100 B, MiniCRT 6.642 B, probe ~1.100 B. O binário final
  freestanding fica ABAIXO do `embedded_min` (61.440 < 76.814)
  porque `--gc-sections` deleta instâncias órfãs presas junto do CRT.
  Dado direto para a §5 (piso ~39 KB vs teto 836 KiB).
- F0 (o funil de alloc) é pré-requisito: se F0 mudar, a re-medição
  de `NO_EXCEPTIONS` precisa ser isolada (senão confunde efeito de
  F0 com efeito de `NO_EXCEPTIONS`).

**Opções.**

- **A — Implementar F2b (small-vector) + re-medir `NO_EXCEPTIONS`
  isolado.**
- **B — Só re-medir** (sem F2b) para ter baseline confiável.
- **C — Adiar** até F0 estabilizar.

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Reduz alocações em vetores pequenos (caminho quente); baseline medido corretamente. | F2b toca a representação interna de vetores; risco de regressão em performance exata; exige medição cuidadosa. |
| **B** | Baseline limpo sem tocar código; barato. | F2b continua pendente; sem baseline, F2b não pode ser avaliado depois. |
| **C** | Seguro. | Sem dados, §5 (piso/teto) não pode ser decidida. |

**Recomendação da fonte:** nenhuma vinculante; a sequência lógica
é B (baseline) → A (F2b), mas a fonte lista os dois como abertos
juntos.

**Decisão pedida:** A, B ou C (e se B, quando retomar A).

---

### A.11 — L-INT-SZ-5: gating por compile-definition de subsistemas pesados

**Pergunta.** Adotar `INT-SZ-5` (gating de subsistemas por
compile-definition) e o candidato R3 (cluster ODE-exact ≈47 KiB,
LP+eigen ≈27 KiB, séries ≈9 KiB, tabelas trig ≈34 KiB)?

**Contexto.**

- `docs/size_ledger.md:195`: INT-SZ-5 está **BLOCKED pending owner
  decision**. Exigência: zero regressão funcional — ctest verde nos
  DOIS perfis (completo e embarcado, incluindo o loop de testes
  embarcado: `math_calculus`, `math_ode_families`, `math_ode_advanced`,
  `wolfram_recipes`).
- INT-SZ-4 (reduzir strings/catálogo) foi avaliado como baixo valor:
  `.rdata` mede 4.5–31.9 KiB por binário; remover tudo ganha < ~25 KiB
  contra gap de ~400 KiB. Rejeitado por enquanto.
- Candidatos R1–R5 (§ size_ledger): R1 interned-key refactor dentro
  das TUs (~20–40 KiB, baixo-médio risco); R2 accessors zero-copy
  (até ~50–80 KiB ao longo do tempo); **R3 gating (INT-SZ-5)**
  (−100…−150 KiB stripped se aprovado amplamente) — **BLOCKED**;
  R4 unity-build; R5 strings (rejeitado).
- Não-alavancas medidas: strip/`--gc-sections` (já máximas),
  exceção/RTTI removal.

**Opções.**

- **A — Adotar INT-SZ-5/R3** (gating por compile-definition, com
  ctest verde nos dois perfis como portão).
- **B — Só R1 + R2** (refactor interno, sem gating) e adiar R3.
- **C — Manter tudo ligado** (sem gating; aceitar o tamanho).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Maior economia de tamanho (−100…−150 KiB); permite perfil embarcado enxuto sem tocar código de algoritmo. | Faces gated reportam diferente (muda o que faces testadas retornam); dois perfis para testar sempre; risco de gate esquecido virar segunda verdade. |
| **B** | Sem quebra de comportamento; ganhos incrementais. | Ganhos menores e lentos; não resolve o gap de ~400 KiB. |
| **C** | Simplicidade total. | Binário embarcado continua acima do piso alvo. |

**Recomendação da fonte:** nenhuma vinculante; o ledger marca R3
como "product decision". O portão (ctest verde nos dois perfis) é
obrigatório em qualquer opção.

**Decisão pedida:** A, B ou C.

---

### A.12 — L-INEQ: desigualdades (redesenho, não patch)

**Pergunta.** O sistema de desigualdades (AND/OR multi-variável,
tautologias polinomiais, predicado `nonnegative(...)`) fecha por
patch ou exige redesenho?

**Contexto.**

- Auditoria 2026-12-27: "não fecha por patch". Desde então, muito
  foi implementado incrementalmente: `decide_strict_inequality` via
  `prove()`, camada de intervalos/pontos críticos racionais,
  grade π, AND/OR multi-variável por partição de células de sinal,
  Gram-SOS para polinômios univariados até grau 12, multivariados
  até grau 4 (2–4 variáveis) e grau ≤ 2 até 28 variáveis.
- O que falta: SOS geral (grau > 4 multivariado, > 28 variáveis),
  argumentos trig não-polinômios, e o fechamento formal do
  `sign_of`/`nonnegative` como contrato completo.
- `docs/inequalities_redesign.md` (avaliado 27/dez) e
  `docs/desigualdades.md:107,280` são as fontes de design.

**Opções.**

- **A — Continuar incrementalmente** (slices por classe, como até
  aqui) e fechar quando o residual for só "grau alto".
- **B — Redesenho completo** (novo motor de desigualdades).
- **C — Congelar no estado atual** (documentar o residual como
  limitação conhecida).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Cada slice é verificável e reversível; já provou funcionar (30+ slices). | O residual "grau alto" nunca acaba; é uma fila mecânica (o padrão `N+1` já foi criticado internamente). |
| **B** | Solução unificada; pode ser mais simples que a soma dos patches. | Risco de regressão em tudo o que já está verde; semanas de trabalho; sem garantia de ganho. |
| **C** | Zero risco. | Residual vira limitação permanente; `prove()` fica incompleto. |

**Recomendação da fonte:** nenhuma vinculante para a estratégia
geral; a prática até aqui foi A e é a recomendada pela fonte de
§6 (slices verificadas). Se você preferir B, defina o critério de
"fechado" antes de começar.

**Decisão pedida:** A, B ou C — e, se A, qual é o critério de
fechamento (ex.: "grau ≤ 6 multivariado" ou "residual só trig
não-polinômio").

---

### A.13 — L-SHC: specs com `k*Landado=false` vivas

**Pergunta.** Quatro specs de teste ficam com o marcador
`k*Landado=false` ("esperado-falhar-ate-land" — teste que deve
falhar até a correção "landar"). O que fazer com elas?

**Contexto.**

- As specs: **SHC-108/111** (fold de literal zero `pow(0, r)` para
  `r` racional > 0 — `pow(0,1/2) → 0`, `pow(0,3/2) → 0`, com
  controles `pow(0,−1)` sem valor e `pow(0,0)` sem colapso DEC-13),
  **SHC-093A** (determinismo de `shc093a_prep_*`) e **SHC-158**
  (canal GUARDED Positive: `positive(x−1)` com `x→1` PUBLICA
  `positive(add(1,−1)) = Positive(0)` sem sinal — contraste com o
  `Nonzero` que colapsa; `pow(0,−k)` é pego pelo guard SHC-138v2).
- O padrão é deliberado: o teste existe, mede o baseline atual e
  nunca falha enquanto o marcador estiver `false`; quando a correção
  "landa", o marcador vira `true` e o teste passa a exigir o
  comportamento novo.
- As decisões de cada SHC estão registradas no contexto de cada
  spec (ex.: SHC-158 op-A/op-B "registrada" em `docs/tests/cross_domain.md:198`).

**Opções.**

- **A — Resolver cada SHC no sentido de sua op registrada** (ex.:
  SHC-158 op-A ou op-B) e virar o marcador.
- **B — Manter os marcadores `false` como contrato permanente**
  (documentar como limitação conhecida).
- **C — Resolver só as que não dependem de decisão** (ex.:
  SHC-108/111 são correção de fold, não decisão de política).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Fecha as 4 specs; baseline vira comportamento garantido. | Cada SHC tem sua própria decisão (SHC-158 tem op-A/op-B); resolver no sentido errado é pior que manter `false`. |
| **B** | Zero risco; baseline continua medido. | Specs nunca "landam"; o marcador `false` vira dívida permanente. |
| **C** | Baixo risco; SHC-108/111 são correção mecânica. | SHC-093A/SHC-158 ficam abertos; o usuário vê `Landado=false` como "incompleto". |

**Recomendação da fonte:** nenhuma vinculante; o padrão
"ESPERADO-FALHAR-ATE-LAND" foi criado exatamente para não travar o
trabalho em decisões pendentes.

**Decisão pedida:** A, B ou C — e, se A/C, a op de SHC-158 (A ou B).

---

### A.14 — L-LIN-RECT: `linear_solve` retangular (aceitar ou recusar)

**Pergunta.** `linear_solve` hoje **recusa** sistemas m×n com m≠n
(BUG-12). Aceitar sistemas retangulares (com solução particular +
base do núcleo) ou manter a recusa?

**Contexto.**

- A recusa é conservadora e estruturada (mesmo padrão de
  `require_square`): o comentário no código registra que o Gauss
  racional-exato indexaria `rhs[row]` fora de bounds (leitura OOB =
  UB) se tentasse. A variante ACCEPT está registrada como "decisão
  humana em `docs/TODO.md §BUG-12`".
- O caminho quadrado já existe e é exato: `[[1,1],[1,1]]·x=(1,2)` →
  `Consistency::Inconsistent`, prova de `0 = nonzero` emergente da
  eliminação, `particular` vazio, `consistency_name` diagnosticável.
- Não é só aceitar: é decidir o contrato (solução particular +
  base do núcleo? só consistência? mensagem de recusa?).

**Opções.**

- **A — Aceitar retangulares** com solução particular + base do
  núcleo (API nova, aditiva).
- **B — Manter a recusa** como contrato permanente.
- **C — Aceitar só a detecção de consistência** (sem particular/núcleo).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Fecha BUG-12 de forma completa; útil para sistemas super/subdeterminados. | API nova (campos em `LinearSolution`); risco de UB se a eliminação não for reestruturada; testes extensos. |
| **B** | Zero risco; recusa é honesta e diagnosticável. | Usuário com sistema retangular precisa de outra ferramenta. |
| **C** | Menor esforço; resolve "é consistente?" sem API nova grande. | Contrato parcial; usuário ainda não obtém a solução. |

**Recomendação da fonte:** nenhuma vinculante; a recusa atual foi
escolha conservadora do implementador, não deliberação.

**Decisão pedida:** A, B ou C.

---

### A.15 — KF-2: limitações honestas (6 itens)

**Pergunta.** `docs/known_failures.md` lista 6 limitações honestas.
Quais são decisões e quais são trabalho? (Dois já foram auditados
como obsoletos.)

**Contexto (estado auditado em 27/dez).**

| Item | Estado | Natureza |
|---|---|---|
| `∫arctan(x)/√(a+bx²)³ dx`, caso `a > b` (G&R 2.859) | Recusa honesta — oráculo não prova a forma `log` sem a identidade de produto | **P1 de implementação** (falta identidade de produto no oráculo). |
| `arcsinh`/`arccosh` com `xⁿ` (G&R §2.74x) | Não digitável: sem `FnKind::ArcSinh`/`ArcCosh` no catálogo | **P1 de implementação** (catálogo novo + regras). |
| `∫exp(x³)` | Sem primitiva elementar | **Obsoleto** — recusa é correta; não é decisão. |
| `numv(erfi(x))`, `\|x\| > 3` | Recusa honesta — série de Taylor truncada em `\|x\| ≤ 3` | **Redesenho** (ampliar raio por continuação analítica / outra série). |
| `∫arcsin·cosh` | Sem primitiva elementar | **Obsoleto** — recusa é correta; não é decisão. |
| `intg(1/cosh(x))` (sech) | Recusa nomeada `<no_verified_primitive>` — falta lei de expoentes `eˣ·e⁻ˣ=1` na canonização | **P1 de implementação** (lei de expoentes na canonização). |

**Opções.**

- **A — Tratar os 3 P1 de implementação** (arctan `a>b`, arcsinh/arccosh
  `xⁿ`, `intg(1/cosh)`) e arquivar os 2 obsoletos como "recusa
  correta".
- **B — Tratar os 3 P1 + redesenhar `numv(erfi)` `\|x\|>3`.**
- **C — Só documentar** (manter tudo como limitação conhecida).

**Prós e contras.**

| Opção | Prós | Contras |
|---|---|---|
| **A** | Fecha o que é fechável com esforço contido; remove 2 itens mortos. | `numv(erfi)` continua limitado a `\|x\|≤3`. |
| **B** | Fecha tudo. | Continuação analítica de `erfi` é redesenho (não patch); alto risco numérico. |
| **C** | Zero risco. | Lista de falhas conhecidas cresce sem fechar nada. |

**Recomendação da fonte:** A (os 3 P1 são os únicos itens com
caminho de implementação claro; `erfi` é redesenho).

**Decisão pedida:** A, B ou C (e, se B, orçamento para `erfi`).

---

### A.16 — Q-09: CI workflow não empurrado (operacional, não design)

**Pergunta.** `.github/workflows/ci.yml` existe localmente (3 jobs:
`host-dev` completo, `host-sanitize`, `identity`/`function_census`)
mas **não foi empurrado**: o push é recusado com
`refusing to allow a Personal Access Token to create or update
workflow '.github/workflows/ci.yml' without 'workflow' scope`.

**O que é preciso:** o dono deve fazer um push com um token que tenha
o scope `workflow` (ou configurar a autenticação do remoto para
incluir esse scope). Não é decisão de design — é acesso. Até lá, o
arquivo fica fora dos commits (o executor usa `git add -A -- ':!.github'`).

**Decisão pedida:** fazer o push com scope `workflow` quando
conveniente (sem prazo; nada depende dele).

---

## 3. Parte B — Decisões já tomadas (Decisoes.md §8), rollout pendente

Estas decisões **já foram deliberadas**. Não re-decida-as; implemente
na ordem e com as condições abaixo. Se você quiser reverter uma,
diga explicitamente que é reversão de §8.

### B.1 — D-01: defaults de `FailureKind` → `NotSupported`

**Decisão:** padronizar defaults de resultados computacionais para
`FailureKind::NotSupported` quando o cálculo não foi executado.
Exceção: caminhos sem falha estrutural podem manter `None` só com
atribuição explícita + comentário de intenção.

**Condição de rollout:** varrer default-construction
(`SolutionSet result;` sem atribuição de `failure`) e atribuir
explicitamente em todos os retornos. **Armadilha:** `identity_system_set`
em `src/solver/solve.cpp:140` devolve `SolutionSet{}` com `failure`
deliberadamente `None` ("processável, mas não fecha") — se o default
virar `NotSupported`, esse caminho passa a parecer falha.

**Desbloqueia:** D-11.

### B.2 — D-02: manter construtores implícitos de `NumericValue`

**Decisão:** manter `int`/`long long`/`Rational`/`double` implícitos
como contrato oficial; usar fábricas nomeadas (`integer`, `rational`,
`machine`) quando a legibilidade exigir explicitar exato vs
aproximado. **Não pagar migração duas vezes:** só depois de D-03.

### B.3 — D-03: congelar `Numeric` público (curto prazo)

**Decisão:** congelar `Numeric` visível (sem remoção agora). Plano em
duas fases: (1) reduzir uso interno novo de `Numeric`; (2) preparar
trilha de depreciação aditiva antes de qualquer remoção. D-03
precede D-02 e D-13.

### B.4 — D-04: `gaussian_pow_signed` (nome distinto)

**Decisão:** preservar a assinatura atual e adicionar face nova com
nome distinto (`gaussian_pow_signed`), sem sobrecarga ambígua e sem
tocar `Integer::pow(unsigned)`. **Armadilha:** adicionar `long long`
ao lado de `unsigned long long` torna `gaussian_pow(z, 2)` ambíguo e
quebra a compilação.

### B.5 — D-05: não reordenar parâmetros existentes

**Decisão:** não reordenar assinaturas existentes. Novos overloads
públicos seguem `..., Assumptions assumptions, Options options`.
Sentinelas convergem gradualmente para opcionais tipados em APIs
novas; legado permanece estável. Tratar família por família, nunca
em lote global.

### B.6 — D-06: política de canal de recusa

**Decisão:** retornos puros (`Expression`, coleções) ganham face
irmã `*_report`; retornos em struct carregam `failure` tipado e
`reason` quando houver literal canônico. **Prioridade imediata:**
`factor_list` (sem report) e `SquareFreeResult` (sem `reason`).
Aditivo — pode ser feito por família sem decisão de quebra.
Precede D-11.

### B.7 — D-07: deprecar só duplicatas exatas sem futuro

Ver §A.2. Rollout: inventário de warnings em CI **antes** de
`[[deprecated]]` em header público.

### B.8 — D-08: `Assumptions` efetivo por família

**Decisão:** implementar semântica por família, com pin de
comportamento antes de cada mudança. **Ordem aprovada:** (1) alinhar
`power_expand(bool)` ao caminho com hipóteses; (2) avaliar `limit`;
(3) avaliar `complex_expand`. Mudanças de resultado exigem testes/
pins novos; golden não é editado para forçar verde.

### B.9 — D-09: build compartilhado só depois de saneamento

**Decisão:** suporte oficial atual é estático/header-only. `shared`
só retorna ao roadmap após saneamento de `SYMMATH_API` em aliases/
campos e cobertura dedicada de build.

### B.10 — D-10: remover `src/` do include path público

**Decisão:** remover `src/` da interface pública. Condição: preservar
testes internos com includes privados por alvo de teste. Higiene
aprovada: remover/sanar a sombra de `src/core/identifier.hpp` vazio
durante a migração. D-09 precede D-10.

### B.11 — D-11: `NumericalResult` é canônico (ponte aditiva primeiro)

**Decisão:** ponte aditiva primeiro, migração de retornos em segundo
passo, com ciclo de compatibilidade e testes verdes nos dois canais.
Ver §A.7. D-06 precede D-11.

### B.12 — D-12: manter `limit_multivariate` e `factor_complete`

**Decisão:** manter ambas as faces públicas. `factor_complete`
permanece face de capacidade futura com recusa nomeada quando
necessário (nunca deprecada). `limit_multivariate` permanece como
API, podendo recusar honestamente até implementação simultânea
robusta. (Relacionado a L-LIMITS, §A.5 — que é sobre coeficientes
simbólicos univariados, não sobre multivariável.)

### B.13 — D-13: `numv_eval` é a rota oficial de composição

**Decisão:** reconhecer `numv_eval` como rota oficial para
composição estrutural. `transcendental_digits` continua escopo
folha (π/e) por contrato. **Ação mandatória de documentação:**
re-testar `cos(pi/4)`, `2*pi*sqrt(5)/7`, `pi*pi` contra `numv_eval`
atual e atualizar `docs/design_falhas.md` / `docs/transcendentes_digitados.md`
(se ainda marcarem composição como `[ADIADO]`).

### B.14 — D-14: não uniformizar bases; declarar as atuais

Ver §A.3. Rollout aditivo nos três headers sem declaração
(`numeric/ode.hpp:132`, `numeric/ode_advanced.hpp:127,88`).

### B.15 — D-15: congelar `esp32/` no curto prazo

**Decisão:** congelar a cópia embarcada em trilha própria. Migração
para `NodeIdentity` só por esforço dedicado, sincronizado via
`esp32/sync_nolib_ui.sh`.

### B.16 — D-16: fechar (versionamento confirmado)

**Decisão:** confirmada como fechada (commit `00ff144b`). Só falta
limpeza de docs: remover menções de "untracked" em
`docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md §I` e `docs/PENDENCIAS.md`.

### B.17 — D-17: subdivisão de `integrate_definite` só após testes de ordem

**Decisão:** autorizar subdivisão apenas após suíte de testes de
ordem por gate (DEC-FUT-01). Pré-requisito obrigatório: testes de
ordem antes de qualquer refatoração estrutural. Os gates já estão
extraídos como helpers nomeados (`integrate.cpp:4262-4310`).

### B.18 — D-18: manter recusas pinadas de `Piecewise`/`Apply`

**Decisão:** manter recusas pinadas como contrato no ciclo atual
(pins feitos em `00ff144b`). Implementação só reabre com proposta
técnica dedicada e matriz de risco de regressão.

### B.19 — D-19: bloquear novos nós até a auditoria completa

**Decisão:** bloquear expansão de novos nós até o fechamento da
auditoria completa do passo 2 (critérios §20: 17/23 `[x]`, 6 `[~]`,
pendências T-03…T-08). **Isso inclui a família `Quantum`.**

### B.20 — D-20: perfil de suporte auto-gerado (meta de engenharia)

**Decisão:** aprovar gerador automático como meta de engenharia.
Escopo mínimo: relatório em CI cobrindo construction, validation,
equality, hashing, cloning, printing, serialization, substitution,
differentiation, integration e numeric_eval. (Mesma pendência de
Q-08 em PENDENCIAS — não duplicar.)

---

## 4. Parte C — Já decidido por arquitetura (não reabrir)

Estas decisões foram adotadas a partir de `Decisoes.md §9`,
`docs/design_*.md` e `docs/architecture/*`. Não são decisões do dono
e não devem ser re-litigiadas sem nova evidência:

- **DEC-02 (legado, não é D-02):** `symbol("i")` é átomo opaco, nunca
  colapsa com o `I` tipado; fold `I² = -1` só para o átomo tipado;
  desaninhamento de radicais só com prova exata de sinal/ramo;
  `(-8)^(1/3) → -2` é a convenção de raiz real.
- **L-CORE-DEC:** teto de stack-budget centralizado
  (`frame_bytes × depth ≤ HWM`), escaping de nomes grammar-safe em
  `format()`/`serialize_expression()`/`format(MatchResult)`.
- **L-ARENA:** arena/pool recusados; `MonoId` só como experimento
  gateado.
- **L-NODE-OPT:** sem fast-path >2 limbs, sem hash-consing global.
- **C-F06:** sem tipo `Poly` (decisão registrada no header de
  `integrate.hpp`).
- **C-F21:** contrato `simplify ≠ together` (só `together()` explícito
  junta frações).
- **C-F22:** `expand(expr, Modulus{p})` sem domínio GF(p) no
  `CanonPoly`.
- **L-ROWS:** os 5 sites `row_*` foram medidos como load-bearing —
  0 removidos, pins de caracterização adicionados.
- **DEC-13:** `0^0` indeterminado em toda parte (ver §0).
- **KF-2 obsoletos:** `∫exp(x³)` e `∫arcsin·cosh` — sem primitiva
  elementar; a recusa é o comportamento correto (ver §A.15).

---

## 5. Observação operacional (não é decisão) — resolvida

Após o lote `graph-2` (L-FLAT: `match_flat` ligado a `simplify`/
`full_simplify`; C-F20: `₅F₄` terminante), a suíte da UI mostrou um
terceiro caso falhando além de 441/443: **corpus 444**
(`solve(2*cos(x)==0,x)`). A divergência era apenas ordem de termos —
esperado `1) x=2 * pi * k + 1/2 * pi`, obtido `1) x=1/2 * pi + 2 * pi * k`:
**a mesma solução**. O golden foi re-gravado com `corpus_runner
--record` após confirmação matemática (`2πk + π/2` e `π/2 + 2πk`
são idênticos) e o caso 444 já passa. Não era decisão do dono.

---

## 6. Ordem recomendada de trabalho (após as deliberações)

1. **Primeiro, decisões rápidas e baratas:** F-02 (§A.1), L-E3
   (§A.6), D-14 declaração (§A.3), D-16 limpeza (§B.16), D-13
   re-teste (§B.13).
2. **Depois, decisões de arquitetura que desbloqueiam outras:**
   D-01 (§B.1) → D-11 (§A.7/B.11); D-03 (§B.3) → D-02 (§B.2);
   D-09 (§B.9) → D-10 (§B.10); D-06 (§B.6) → D-11.
3. **Depois, decisões de capacidade:** L-LIMITS (§A.5), L-API-SIG
   (§A.7), L-STRINGS (§A.9), L-INT-SZ-5 (§A.11), L-F2B (§A.10).
4. **Programas de redesign (sem prazo binário):** L-INEQ (§A.12),
   C-G02 (Risch completo), L-MATCHER (AC-group/ACU).
5. **Bloqueados até o passo 2 fechar:** qualquer novo nó (D-19),
   incluindo `Quantum`.

---

## 7. Arbitragem recebida (28/dez/2026)

O dono decidiu **com base apenas neste documento** (antes das
correções desta seção). Cada decisão abaixo traz as condições que o
dono impôs; onde a condição dependia do código, ela foi conferida
a seguir. **Decisões A.1–A.16 registradas aqui; o rollout segue as
ordens da Parte B quando há decisão §8 correspondente.**

| Item | Decisão | Condição principal |
|---|---|---|
| A.1 F-02 | **A** (441 e 443) | Verificação independente antes de regravar |
| A.2 D-07 | **Confirmo A** | Inventário de warnings antes de `[[deprecated]]` |
| A.3 D-14 | **Confirmo A** | Um teste fixa cada base antes de documentá-la |
| A.4 Teto e stubs | **A** | Stubs um a um: `ExpToTrig`, `FunctionExpand`, `ComplexExpand` |
| A.5 L-LIMITS | **B** | Conferir `MonoKey` primeiro |
| A.6 L-E3 | **B** | Recusar indicando byte e posição |
| A.7 L-API-SIG | **A** | Primeira face: `find_root` |
| A.8 L-LIB-AUDIT | **A** (só P0) | Re-triar o snapshot antes |
| A.9 L-STRINGS | **C** | `intec_closure` não aprovado |
| A.10 L-F2B | **B** | F2b só se o baseline justificar |
| A.11 L-INT-SZ-5 | **B** | R3 espera uma meta de tamanho |
| A.12 L-INEQ | **A** | Critério de parada abaixo |
| A.13 L-SHC | **C** | SHC-158 continua `false` por ora |
| A.14 L-LIN-RECT | **A** | Face nova; `linear_solve` não muda |
| A.15 KF-2 | **B** | `erfi` bem mais barato do que o descrito |
| A.16 Q-09 | **Fazer o push** | Antecipar |

### Condições conferidas (código)

- **A.5 (MonoKey): CONFIRMADA.** `MonoKey = std::vector<MonoEntry>`
  com `MonoEntry = std::pair<AtomId, std::uint32_t>`
  (`src/internal/poly_canon.hpp:84-85`) — monômio multivariado.
  `c·x²` é representável em ℚ[c, x]; a opção B (reagrupar termos
  pelo grau de `x`) é viável e A (generalizar `CanonPoly`) é
  desnecessária. Se a implementação exigir mudar `CanonPoly`, parar
  e voltar à arbitragem.
- **A.4 (ComplexExpand): CORRIGIDA.** A face existe
  (`complex.hpp:18,25`); falta avaliar `Assumptions` (D-08, ordem 3).
- **A.15 (FnKind vs D-19): CONFIRMADA.** D-19 bloqueia novos
  **nós** (identidades `NodeIdentity`); `FnKind::ArcSinh`/`ArcCosh`
  são entradas de catálogo de função (append-only), fora do escopo
  de D-19. A lei de expoentes mexe na canonização — rodar o corpus
  inteiro.
- **A.16 (SSH): BLOQUEADO neste ambiente.** As chaves
  `~/.ssh/id_ed25519` (`SHA256:aU7rHn4csVN6IJhRF9qX+q5QdaiUPy3Gy8TIELLOdN8`)
  e `~/.ssh/id_rsa` (`SHA256:/TFGe90trRkFXsA9YdTomacWk1FqiLmvyBmeUEWAW8o`)
  não estão registradas na conta GitHub (`Permission denied
  (publickey)` para ambas). O push do `ci.yml` depende de o dono
  registrar uma das chaves públicas ou usar um token com scope
  `workflow`. O arquivo segue local e fora dos commits.

### Condições e razões (resumo)

- **A.1:** no 441, se o `4` saiu de dentro do radicando, a causa não é
  só a dobra `1/2·2`. Separar a potência é seguro para fator racional
  positivo, mas não para símbolo de sinal desconhecido. No 443, o
  resíduo prova que o valor é *uma* raiz, não *qual*: conferir o
  conjunto das três por Viète. Se a cúbica tiver três raízes reais
  (*casus irreducibilis*), manter `rootof` nesse caso.
- **A.5:** quando o limite depender de `c` ser nulo ou do seu sinal,
  usar `Assumptions` ou recusar com causa nomeada.
- **A.6:** mapear `é→e` pode transformar erro de digitação na
  constante de Euler. Tolerar tab, CR e o BOM inicial; para `π`
  sugerir `pi`.
- **A.7:** antes de migrar, adicionar uma ponte que preserve todas
  as raízes (`results_from_roots` descarta as demais). `OdeSolution`
  vem depois de `find_root`. Troca de retornos espera D-06.
- **A.9:** `AtomId` não pode definir a ordem dos termos (determinismo
  e goldens). Manter a chave string como ponte para solver e linalg.
- **A.11:** mesmo somando os máximos, R1 + R2 + R3 dão cerca de
  270 KiB contra um gap de cerca de 400 KiB. Definir a meta antes
  de criar dois comportamentos.
- **A.12:** o critério "grau ≤ 6 multivariado" **não é alcançável
  só com SOS**: o polinômio de Motzkin
  `x⁴y² + x²y⁴ − 3x²y² + 1` tem grau 6, é não negativo e não é soma
  de quadrados. Fechado quando: (i) toda resposta é verdadeiro
  provado, falso provado ou indeterminado nomeado; (ii) Motzkin
  fixado em teste e nunca respondido "falso"; (iii) novos slices só
  surgem de casos reais, com o resto documentado como limitação.
- **A.13:** aterrar SHC-108/111 e tratar SHC-093A como possível bug
  de determinismo. As ops de SHC-158 não estão descritas; o critério
  é rejeitar a opção que publique `Positive(0)` em silêncio.
- **A.14:** o escalonamento que testa a consistência já fornece a
  solução particular e o núcleo. Testar `A·x_p = b`, `A·N = 0` e
  `dim N = n − posto`.
- **A.15:** para `x` real, a série de Taylor de `erfi` converge
  sempre, com todos os termos do mesmo sinal (sem cancelamento):
  somar por recorrência, com cota de cauda, ampliando primeiro até
  `|x| ≤ 10`. Conferir antes por que o corte em 3 existe.

## 8. Apêndice — mapa de arquivos (para quem tiver acesso ao código)

| Decisão | Arquivos principais |
|---|---|
| F-02 | `normalize_basic` (núcleo de normalização); corpus `ui/` (goldens 441, 443); `docs/audit/REMEDIATION_REPORT.md` F-10 |
| D-07 | `include/symmath/engine/patterns.hpp:320`, `src/engine/patterns.cpp:558-560`; `include/symmath/calculus/series.hpp:50`; `include/symmath/solver/ode_exact.hpp:31`, `ode_families.hpp:42,73` |
| D-14 | `include/symmath/linalg/matrix.hpp:11,92-100`; `include/symmath/numeric/ode.hpp:132-133`; `include/symmath/numeric/ode_advanced.hpp:127-128,88` |
| L-DEC-STACK | `src/internal/stack_budget.hpp`; `operation_is_stub()` (`README.md:278,284`) |
| L-LIMITS | `include/symmath/calculus/limit.hpp`; `CanonPoly` (`poly_canon.hpp:109`); `docs/design_falha_limites_mono_variavel.md` |
| L-E3 | `ui/src/parser.c`; `docs/audit_repl_bateria.md:39` |
| L-API-SIG / D-11 | `include/symmath/numeric/result.hpp:53,86-111`; `docs/api_map.md:45` |
| L-LIB-AUDIT | `docs/lib_content_audit.md` §8 |
| L-STRINGS | `docs/politica_strings.md:74`; `canon_atom_key` |
| L-F2B | `docs/portabilidade_stdcpp.md:237, §5-6.2` |
| L-INT-SZ-5 | `docs/size_ledger.md:195,289` |
| L-INEQ | `docs/desigualdades.md:107,280`; `docs/inequalities_redesign.md`; `src/core/assumptions.cpp` (`gram_sos_nonnegative`) |
| L-SHC | `tests/algebra_simplify_rational_test.cpp:1261`, `tests/algebra_trig_structural_test.cpp:1031`, `tests/algebra_part_substitute_c27_test.cpp:139` |
| L-LIN-RECT | `linear_solve` (portão `require_square`); `docs/tests/linalg.md:140`; `docs/TODO.md §BUG-12` |
| KF-2 | `docs/known_failures.md:36-41`; `src/numeric/num_detail.cpp`; `src/calculus/integrate.cpp` |
| Q-09 | `.github/workflows/ci.yml` (local, não versionado) |
| D-01…D-20 | `Decisoes.md §8` (deliberação) e `§4` (estado histórico); `docs/decisoes_pendentes_api.md` (detalhe, verificado em `32b52bad`) |
| Índice único | `docs/PENDENCIAS.md` (119 itens: 89 `[x]` / 18 `[~]` / 12 `[ ]`) |
