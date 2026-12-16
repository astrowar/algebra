# Regras da missão SymMath (vale para TODOS os agentes implementadores)

> **Retired tooling (owner decision).** The whole `tools/` tree (shell/awk/python gates, probes,
> manifests, baselines) and the historical audit records under `docs/audit/**` were deleted. Build
> tooling is CMake-only now and there is no Python in this project. Citations below to those paths
> are HISTORICAL records whose files no longer exist; recover them with `git show <commit>:<path>`.
> The ctest targets that ran them (`api_docs_inventory`, `trace_gate`, `api_surface_signatures`,
> `static_analysis_baseline`, `api_symbol_coverage`, `api_public_markers`, `text_boundary`,
> `module_budget`, `function_length`, `sanitize_wsl`) no longer exist.


Repositório: C:/dev/algebra (C++17, MinGW UCRT, ctest). Read this whole file before coding.

## Regras duras (não negociáveis)

> **ATUALIZAÇÃO 2026-12-14 (autorização explícita do dono do projeto):** a regra 1 abaixo deixa
> de ser eliminatória e passa a ser preferência forte: é permitido mudar pontualmente a API pública
> quando necessário (ex.: dar canal de falha alterando a assinatura existente em vez de criar função
> irmã duplicada; remover caminho duplo). Permanece a PREFÊNCIA por adição; toda alteração de API
> existente exige, no MESMO commit: atualização dos consumidores no repo (grep completo, incluindo
> `examples/`, `tests/`, `ui/adapter`), atualização DOS APÊNDICES D/E à mão (os geradores
> `tools/gen_api_surface.sh` / `tools/regen_api_inventory.sh` foram removidos com a árvore `tools/`; ordem
> canônica quando regerar manualmente: D primeiro, E por último), nota no commit descrevendo
> o que mudou de contrato e por quê, marcação no TODO `API alterada — requer revisão de design` e
> classificação **ALTO impacto** em commit isolado/revertível (reportar hash + consumidores tocados).

1. NÃO alterar assinaturas em include/symmath/** nem criar headers públicos novos. Se uma
   implementação exigir assinatura nova: PARE esse item e documente como gap no relatório final.
   *(Substituída pela autorização acima de 2026-12-14 — manter esta linha apenas como histórico.)*
2. Corpo de função ≤ 30 linhas (duro); prefira ≤ 15. Extraia helpers privados (anonymous
   namespace no mesmo .cpp, ou arquivo privado novo sob o MESMO diretório, ex.:
   src/core/equivalence_canon.{hpp,cpp}). Arquivos novos DEVEM ser registrados em
   ao manifesto de módulos (o arquivo `tools/modules.manifest` saiu com a árvore `tools/`: o registro
   vivo é o `add_library` do CMakeLists.txt) E adicionados à lista add_library do CMakeLists.txt. Antes de editar esses dois arquivos compartilhados, releia-os logo antes da
   edição e faça adições mínimas em âncoras estáveis (outros agentes podem editá-los também).
3. SYMMATH_NO_EXCEPTIONS é o caminho embarcado: NUNCA lance exceções na library (exceto nada —
   use reject()/reject_overflow()). Entrada inválida vira reject(). Zero dependências novas
   (nada de iostream/%f na library; std::function/vector/string já são aceitos).
4. Sem estado global, sem cache implícito; funções puras e determinísticas (contrato C1).
5. NÃO fazer git commit.
   A baseline de módulos FOI REMOVIDA e o portão de orçamento por módulo (`tools/module_budget.sh`)
   saiu com a árvore `tools/`: a política continua sendo teto absoluto de 200 KiB compilados POR MÓDULO,
   agora MEDIDO À MÃO (build-embed + `size`/`nm` sobre os objetos) e registrado no relatório, sem gate.
6. Portões que VOCÊ deve manter verdes no seu build-dir:
   - cmake --build <seu-build-dir> -j<N/3> && ctest --test-dir <seu-build-dir> -j4 -R "<familia_do_modulo>|vizinhos" (100% da camada rápida + módulo+dependentes)
     REGRA DE CAMADAS: o executor NUNCA roda clean build nem a suíte inteira. Build é
     INCREMENTAL no build-dir PERSISTENTE (um por frente/worktree); reconfigurar o CMake só
     quando `CMakeLists.txt` mudou. A suíte COMPLETA e o perfil real
     (HY-03) são papel do ORQUESTRADOR, uma vez por integração, no estado mesclado.
     NUNCA apague o build-dir: se o build parecer errado, REPORTE em vez de limpar.
     Com 3 frentes paralelas na mesma máquina, o `-j` de cada uma divide os núcleos.
   - [RETIRED] os dois portões abaixo deixaram de existir com a árvore `tools/` (decisão do dono:
     ferramentas de build são só CMake; não há Python no projeto). As disciplinas continuam valendo como
     convenção e DEVEM ser verificadas à mão e REPORTADAS no fragmento, não presumidas verdes:
     * comprimento de função ≤ 30 linhas (corpo);
     * bytes compilados por módulo ≤ 200 KiB no perfil embarcado — capture os bytes finais dos módulos
       afetados e reporte; particione apenas se estourar o teto. O portão global de flash (64 KiB) já
       havia sido REMOVIDO da política.
7. Testes: transforme cenários de fidelidade de stub em asserts matemáticos dourados no seu
   arquivo de teste atribuído. Tolerâncias sempre explícitas: inteiro/racional exato; decimal/trig
   1e-10; derivada/integral numéricas 1e-7; complexo 1e-6. Cenários stub removidos devem virar
   assert matemático ou ser removidos com justificativa no relatório.
8. Modo de compilação dos SEUS builds: configure SEMPRE com
   cmake -S . -B <build-dir> -DSYMMATH_ALLOW_EXCEPTIONS=ON -DCMAKE_BUILD_TYPE=Debug
   (rejeições observáveis via EXPECT_REJECT) e ANTES de terminar valide também que compila sem
   warning no modo padrão: cmake -S . -B <build-dir2> && cmake --build <build-dir2> -j6
   (esse é o caminho NO_EXCEPTIONS; -Wall -Wextra -Wpedantic limpos).

## Protocolo de verificação por etapa
Após cada grupo de mudanças: rebuild + seus testes do módulo + binários de teste vizinhos que
você tocar. No fim: suíte inteira do seu build-dir 100%, function_length --check verde,
compilação no modo default limpa.

## Fonte primária de casos dourados: C:/dev/algebra_old
Antecessor do projeto com testes de matemática REAL. O sistema de tipos difere (lá havia
DomExpr, EqualityContext.axioms etc.) — NÃO copie código; extraia ENTRADA→ESPERADO e adapte à API
atual. Onde o caso antigo exigir API inexistente aqui, documente como gap, não force assinatura.
- FORMULA_MANIPULATION_TEST_MATRIX.csv: matriz category,id,input,operation,expected,assertion.
- algebra/tests/*.cpp (~76 arquivos): equality_* (equivalência/adversarial), expression_* ,
  match_200_tests, solve/integrais/sqrt/validation.
- Docs: COMPLEX_VALIDATION.md, INVERSE_TRIG_VALIDATION.md, SQRT_INTEGRALS_VALIDATION.md,
  GENERAL_FORMULAS_INTEGRATION.md, Regras_Transformacao_Funcoes_e_Testes.md,
  algebra/tests/data/formulas_gerais_2_02.tsv.

## Formato do relatório final (self-contained, para o orquestrador)
- O que foi implementado por arquivo (resumo algorítmico, 1-3 linhas/arquivo).
- Casos dourados portados: contagem + origem (CSV id / arquivo old). Gaps documentados.
- Bytes compilados por módulo afetado (medidos à mão; o gerador `tools/module_report.txt` saiu com a
  árvore `tools/`) para registro.
- Violações function_length que melhoraram (podem pedir --update pelo orquestrador).
- Estado dos portões no seu build-dir e no modo default. Anything you skipped and why.
## Regra anti-travamento (política do usuário)
- TODO comando longo (build, ctest, scripts) DEVE rodar sob `timeout`: invocar como
  `timeout 480 <cmd>` (8 min = teto duro). Se um processo exceder, o vigia de processos
  (agente 'vigia-processos') mata e alerta o dono; comandos com timeout próprio matam antes.
- Ao notar build/ctest que apparently travou (sem saída por >5 min), NÃO aguardar passivamente:
  matar, diagnosticar a causa e reportar ao orquestrador em vez de bloquear a missão.

## Trace estruturado (canal de derivação/auditoria — docs/trace_design.md)
- Canal controlado por toggle de build: `cmake -S . -B <dir> -DSYMMATH_TRACE=ON ...`. Com o flag
  OFF (release/embarcado) a macro `TRACE_STEP(...)` compila a nada — custo zero, código não existe.
- Workflow de investigação: configurar com `-DSYMMATH_TRACE=ON`, reproduzir o caso, drena via
  `symmath::trace_drain()` (estagios `modulo/regra` com entrada/saída/nota). O coletador só existe
  nesse build opt-in; o caminho shipped mantém o contrato C1 (puro, sem estado global).
- Instrumentação é observadora pura: nunca alterar semântica ao redor do ponto gravado.

## TODO unificado
- A fonte única de trabalho pendente é docs/TODO.md. NÃO criar novos marcadores `TODO(...)`
  inline; registrar o item lá e, se o contexto local exigir, deixar apenas um ponteiro "T##".
- Goldens de passos rodam no build-diagnóstico dedicado (ctest opcional `trace_steps`, padrão OFF
  (o gate estático rotineiro, SYMMATH_STRICT_CHECKS, saiu com tools/); portões de tamanho continuam
  medidos à mão na release.

## Regra de ouro do Git (decisão do usuário — NÃO NEGOCIÁVEL)
SOMENTE o agente 'mantenedor-docs' executa operações git escritas (commit, push, add, stash,
checkout, reset, clean, revert, cherry-pick, merge). Qualquer outro agente (orquestradores,
workers, revisores) NUNCA toca em git: seu lote fica na working tree até o mantenedor commitar.
Se um agente não-mantenedor encontrar estado git anômalo (reset externo, lote apagado, índice
corrompido), NÃO conserta: reporta ao orquestrador com `git status`/`git reflog` colados no
relatório. Violação desta regra já causou perda de trabalho nesta sessão (incidente reflog 09:14).

## Higiene de medição de bytes (regra registrada pela auditoria — obrigatória)

Medições de flash/módulo em builds incrementais podem ser INFLADAS por objetos STALE do link
(incidente documentado: ~121 KB reportados vs 44.046 B reais — causa-raiz FINAL identificada:
CONFIGURE PARCIAL DE FLAGS, ver dupla evidência independente na linha HY-03 de docs/TODO.md; o header
O conjunto de flags canônico dos quatro flags do perfil contratual é o bloco SYMMATH_EMBEDDED_PROFILE
deste CMakeLists.txt (o script `tools/embedded_size.sh` saiu com a árvore `tools/`).
segundo caso: module_budget reportando 'linalg 204 KiB > teto' num build fora do
perfil contratual, verde no embed real). Regra vale para flash E module_budget por módulo:
antes de REPORTAR bytes, faça rebuild LIMPO do build-alvo (`rm -rf <build-dir>` + configure
com as flags do perfil correspondente, ou build-dir dedicado novo). Números de handoff sem
rebuild limpo devem virar rotulados "incremental-suposto" e nunca bloquear portões nem
escalas sozinhos.

**Corolário de higiene de LEITURA (registrado 2026-12-15 por dois incidentes independentes nesta sessão):** quando o
RC de um comando É o dado que fundamenta uma alegação ("portão verde", "sem violação"), NUNCA deixe esse comando passar
por pipe (`| tail`, `| grep`, `| head`) antes de ler o código: o `$?` medido é do último elemento do pipeline, não da
ferramenta. Dois casos reais no mesmo dia — um gate de tamanho lido como rc=0 por causa de `| tail`, e um `git add`
lido como ADD_EXIT=1 por causa de `| grep -v warning`. Regra prática: redirecionar para arquivo e depois inspecionar, ou
usar `set -o pipefail`; e ao reportar medidas, citar o COMANDO literal que produziram o número. Mesma classe de erro do
grep truncado com `head` que inventou ausência de artefato: medição mal lida vale menos que nenhuma medição.

**Corolário de PRAZO DE VALIDADE da medição (registrado 2026-12-15, terceira instância da classe nesta sessão):**
uma confirmação de estado vale somente até alguém escrever de novo. Três casos reais no mesmo dia provam a regra:
(a) dump POST congelado antes da última edição de produção no SER-HANG; (b) TU de teste tocado APÓS a medição do
portão de camada, gerando violação nova publicada e exigindo fix-forward `bc4489f`; (c) composição de lote
documental verificada como "zero código pendente" que deixou de sê-lo 7 s depois, quando uma frente paralela escreveu
seu TU — o canal git PAROU antes de stagear e reportou em vez de contornar (registro em tmp/mantenedor/_anomaly_tu.txt).
Consequência operacional: quem EMITE um request re-mede no momento de emitir; quem EXECUTA re-confere no momento do
stage; e ambos citam horário da medição junto ao número. Medição sem timestamp vale como indício, nunca como prova.

**Corolário de ISOLAMENTO do portão sobre linha publicada (registrado 2026-12-15):** enquanto qualquer frente tiver
escritura viva na working tree compartilhada, o portão de confirmação de um commit PUBLICADO roda sobre extração
isolada (`git archive <hash>` para dir dedicado), nunca reusando build-dir na árvore corrente. Caso real: o portão
pós-commit de `206691a` produziu suíte verde num instante e, minutos depois, FL rc=1 por violação nova em TU de outra
frente além de link-failure `undefined reference` capturando função ainda não definida de uma terceira frente — alvo em
movimento, veredito inutilizável para QUALQUER dos lados. Red estrangeiro tem dono nomeado e vira finding do PACKAGE
deste dono (§9), não bloqueio do portão do commit. Reuso de build-dir na árvore viva só é legítimo com árvore
quiesscente, declarada como tal por quem mede.

## Regra de cobertura DISCRIMINANTE (registrada pela orquestracao 2026-12-15, finding S4 do lote EDO-007)
Todo teste de RESÍDIO / substituição-de-volta / verificação de identidade só conta como cobertura se vier
acompanhado de EVIDÊNCIA DE QUE ELE FALHA sob perturbação deliberada. Procedure: corromper o coeficiente,
a rota ou a constante envolvida num snapshot de referência e mostrar o cenário específico caindo para vermelho.
Resíduo medido contra grandezas ARMAZENADAS pelo próprio integrador/engine é AUTORREFERENTE e NÃO vale:
caso concreto — `ado007_residuo_na_equacao` comparava inclinações guardadas pelo próprio RK/Adams, logo
`y'+y ≡ 0` por construção e o teste permanecia VERDE com um coeficiente AB4 corrupto enquanto outros 12
cenários falhavam (reprodução literal da QA em `tmp/qa/evidence/ado007_negctl_s4.txt`: stencil corrompido
`kAB4 = {55,-58,37,-9}`, saída "Verificacoes: 257, falhas: 12" sem nenhum FALHOU sob
`[ado007_residuo_na_equacao]`; o drift cross-librária do mesmo lote fica em
`tmp/qa/evidence/drift_{pristine,package}.txt`). A regra alcança a classe inteira:
FTC/integrate↔series, limites, solves, derivadas parciais mistas, resíduos de ODE.
Corolário já praticado nesta sessão: antes de REPORTAR divergência do motor, julgar se o ESPERADO está certo —
vários falsos positivos desta rodada eram bug de probe (sinal, polaridade de controle, expressão construída
diferente da descrita). Ausência declarada sem método declarado também não vale: inacessibilidade exige varredura
sem truncamento + enumeração `SYMMATH_API`, porque grep com `head` inventa ausência.

## Regra de IDENTIDADE com CONDIÇÃO DE RAMO declarada (registrada pela orquestracao 2026-12-15, S1 do lote SER-HANG)
Todo colapso/reescrita de identidade algébrica sobre POTÊNCIA (`(b^q)^p → b^{q·p}`, raízes, fold de torre) deve
declarar e testar a CONDIÇÃO DE RAMO sob a qual vale. Para base negativa no ponto de expansão `(b^q)^p = |b|^{qp}`:
fundir expoentes sem guarda troca o valor publicado por outro — caso concreto medido:
`taylor(pow(pow(x-2,2),1/2), x, 5)` = `sqrt((x-2)^2)` = `|x-2|`; SymPy dá `2-x`, HEAD sem o lote dava `2-x`
(CORRETO) e o pacote publicou `2+x` (FALSO, sinal trocado; mpmath dps=60 em x=1/2: verdadeiro 1.5, PRE 1.5, POST 2.5).
A fronteira é o SINAL DA BASE NO PONTO/ENTORNO, não a forma do ninho nem a ordem: bases positivas colapsam legitimamente,
bases negativas exigem AUSÊNCIA nomeada `<NULL>` (a função nem é analítica ali). Ordens diferentes erram igual.

Corolários obrigatórios para lotes que tocam identidade/canonicidade:
1. **Corpus diferencial PRE-vs-POST sistemático**: rode o MESMO corpus nas duas libs e diffie as saídas completas.
   A lacuna que custou este S1 foi testar apenas `pow(pow(x-a,1/2),2)` (seguro, NULL) e NÃO a ordem invertida
   `pow(pow(x-a,2),1/2)` (ferida). Um corpus diferencial pega a classe automaticamente; enumerar casos à mão não pega.
2. **Adversarial de ramo**: todo teste adversarial de potência precisa incluir base COM SINAL NEGATIVO no ponto de
   expansão, mais os controles positivos que DEVEMM continuar colapsando (prova de que a guarda não matou a técnica).
3. Não reverter/desligar genericamente um mecanismo validado por causa de um defecto de fronteira: corregir a CAUSA
   (guarda de ramo) mantendo o ganho onde a identidade vale.

Nota de estado do lote SER-HANG (2026-12-15): **RETURNED pela QA com S1** — linha principal NÃO foi afetada porque o
defecto só existia no pacote não-publicado (PRE estava correto). Correção em curso na zona do executor: guarda de ramo
em `power_pairs`. Ver card SER-HANG em docs/TODO.md e veredito em tmp/qa/verdicts/verdict_serhang_stop.md.

**LANDEADO `b5bbdfc` com QA APPROVED no redelivery.** Varredura da classe de defecto fora de `series.cpp` (29 probes,
`tmp/qa/branch_sweep/verdict_branch_sweep.md`) mostra que a classe NÃO SE REPLICA: cada outra casa que multiplica
expoentes ou extrai raiz tem uma das três guardas — expoente EXTERNO inteiro (`poly_canon rat_of_pow`/`canon_tower_read`,
`trig_identities.cpp:508`), hypothesis `positive(base)` declarada (`fold_same_base_powers:754`), ou recusa nomeada quando
o sinal não é decidível por aritmética literal (`solve radical_rhs_set`, dupla; `signed_sqrt`; filtro de candidatas;
`integ_radical:96`). Nenhuma publicação falsa em 29 casos.

COROLÁRIO OPERACIONAL (refina a regra acima — distinguir por TIPO DE EXPOENTE EXTERNO):
- expoente externo INTEIRO ⇒ colapso de torre permitido INCONDICIONALMENTE ((√u)²≡u em ℂ principal); exigir `positive`
  aqui criaria lacuna artificial e travaria integrais/simplifies legítimos;
- expoente externo FRACIONÁRIO ⇒ exige `positive(base)` NO PONTO ou recusa nomeada. É exatamente a configuração do S1.
Invariante auditável por grep: `is_integer()` junto a `canon_tower_read`/`merged_power_factor`/`rat_of_pow`.
Achado correlato S5 (observacional, sem valor falso envolvido): `equivalent` não prova identidades de ramo único
(`√u·√u ≡ u`, `(√x)² ≡ x`) por conservadorismo — incompletude documentada, não soma defeituosa.

## REGRA-PIN-ATOMICO — pin de superfície publica vive no mesmo commit que o header que declara o simbolo

Originada em incidente medido em 2026-12-15 10:46 (canal git parou ANTES do stage e reportou em vez de
consertar, exatamente como deve): o TU compartilhado `tests/api_shape_test.cpp` carregava simultaneamente o
pin de duas frentes vivas (DEC-33 core-axioms e DEC-32 series), com numstat real 49/1 contra 26/1 declarado.
Stagear aquele TU publicaria codigo referenciando `series_sum`/`SeriesSumStatus`, que existem apenas na
working tree suja e NAO em HEAD (`git grep ... HEAD -- include/symmath src` vazio; `git show HEAD:tests/
api_shape_test.cpp | grep -c series_sum` = 0) — ou seja build quebrada para todos. Mesma classe de
atomicidade do lote COB-02 ("registro nunca sem o fonte"), agora entre pin-de-superfice e o header que
declara o simbolo.

Consequencias operacionais obrigatorias:
1. Pin de superficie de fatia nova entra NO MESMO commit que o header que declara o simbolo (par atomico,
   igual TU+CMakeLists do COB-02). Nunca antes, nunca depois.
2. Enquanto um TU de teste tiver DOIS donos vivos simultaneos, stage nominal desse TU e arriscado por
   construcao: o orquestrador deve publicar as frentes em sequencia ou exigir que a segunda frente
   aguarde, em vez de isolar blocos alheios dentro do arquivo.
3. Isolar bloco de outra frente removendo linhas da working tree dela esta PROIBIDO: regra dura de
   reportar anomalia em vez de limpar arquivo estrangeiro. A saida correta é serializar (esperar a outra
   frente aterrissar) ou abortar o lote aditivo-inerte — esperar nao danifica nada quando o lote tem zero
   consumidores.
4. Numstat declarado no COMMIT REQUEST e parte da pre-condicao de stage: divergencia dispara abort e
   reporte, nao remediacao silenciosa pelo mantenedor.

## REGRA-ANCORA-CANONICA — portão de âncora HY-03 exige os QUATRO flags canônicos

Originada em incidente medido em 2026-12-15 (duas medidas divergentes da mesma ponta `c99c799`, reconciliadas por
causa-raiz no cache do CMake, sem força de igualdade): um portão paralelo configurou com
`SYMMATH_EMBEDDED_FLAGS=OFF` (+`NO_IO=OFF`) e mediu `embedded_min.stripped` = 130 062 B e tour stripped = 922 126 B,
contra 45 070 B (Δ=0) e 870 414 B da extração isolada com perfil canônico.

Causa-raiz medida: `CMakeLists.txt:435-436` mostra que esse option é exatamente quem injeta
`-ffunction-sections/-fdata-sections`; sem eles `--gc-sections` fica ÓRFÃO no link (presente, mas sem seções para
coletar), o que produz binários MAIORES na mesma direção para os dois alvos simultaneamente — assinatura de
configuração divergente, não de regressão de lote.

Consequências obrigatórias:
1. Toda medição de âncora (`embedded_min.stripped`, régua contratual 45 070 B Δ=0) deve confirmar PELO CACHE que os
   quatro flags canônicos estão ativos (`EMBEDDED_PROFILE`, `EMBEDDED_FLAGS`, `NO_IO=ON`, exceptions OFF) antes de
   declarar número;
2. divergência de âncora dispara INVESTIGAÇÃO DE CAUSA-RAIZ (flags/cache/profile), nunca ajuste de configure para
   "chegar" no número conhecido — isso produziria laudo sobre configuração que não é a contratual;
3. dois alvos desviando NA MESMA DIREÇÃO aponta perfil, não regressão; alvos desviando em direções opostas merece
   suspeita real de lote;
4. a cadeia clean-do-integrador governa contabilidade (§11.1); números de portão paralelo ficam rotulados como tal e
   reconciliados lado a lado, não sobrescritos.

---

## Addendum-do-dono (2026-12-16) — sete diretivas de revisão (texto integral em `docs/decisoes_dono_2026-12-16.md`)

1. **Additive-only reinterpretado:** vale para assinaturas/símbolos/layout; correção de resultado inválido (unsound) NÃO conta como quebra desde que documentada + teste atualizado + justificativa.
2. **Rotulagem de pins:** todo teste que fixa comportamento é `contract` (promessa ao usuário) ou `characterization` (retrato do estado atual; pode ser derrubado por correção de sonoridade com justificativa).
3. **Ausência>palpite chega à fronteira das APIs:** toda API pública nova distingue "não consegui" de "resultado correto idêntico à entrada" (status/canal); APIs antigas grandfathered com contrato escrito em docs/reference.
4. **Métrica do solver = cobertura com status provado;** NotSupported-com-motivo é resposta válida, não-alvo-a-zerar.
5. **Orçamento de pilha por API:** APIs públicas recursivas documentam pilha mínima/nível/profil; limite-de-profundidade deriva do orçamento-de-pilha-do-perfil; excedente devolve status estruturado (nunca crash); caminho-de-abort usa pilha mínima.
6. **Protocolo de medida de tamanho:** toda medida declara artefato/target/toolchain/flags; portão por perfil incluindo linha LTO-ON; goldens D01/D04 byte-a-byte por perfil; registro global de budget-por-módulo dentro do ~1 MiB se inexistente.
7. **Métricas de heap:** pico de bytes vivos + maior bloco livre além de allocs/op.

Estas diretivas vigoram para todos os briefs futuros de executores/QA/auditores (aditivas às regras existentes; registros anteriores permanecem como fato histórico).

- **LANGUAGE (owner, 2026-12-16):** the official language of the repository is ENGLISH. New artifacts in English; this document keeps its Portuguese body until actively revised (answers may arrive in Portuguese); items labeled "mesa D#" here are DISTINCT from "owner D1-D7" in docs/decisoes_dono_2026-12-16.md — always qualify the series. Dispositions registered by Directive-8 apply to several items below (see docs/BLOCKING.md section A1 note).

---

## Language and Communication Guidelines (owner directive, binding, recorded 2026-12-16)

The official language of this repository is English. All repository-related communication, source code, documentation, comments, commit messages, issue descriptions, technical specifications, and agent-generated content must be written in English. This repository contains the source code of a formal mathematics software system; the same level of precision, rigor, and consistency expected in mathematical definitions and formal specifications must be reflected in all written communication. Binding requirements for every agent and contributor:

1. **English as the official language:** always communicate in English within the repository. Do not introduce Portuguese or other languages into source files, documentation, comments, commit messages, or technical discussions unless explicitly required by a specific task.
2. **Clarity and precision:** express every idea clearly, directly, and unambiguously; avoid vague statements, ambiguous constructions, and wording that allows multiple interpretations.
3. **Professional and formal language:** use professional technical English; avoid slang, colloquialisms, conversational expressions, and unnecessarily informal language.
4. **Abbreviations:** avoid unnecessary abbreviations; prefer complete words and descriptive expressions; use established technical abbreviations only when widely recognized and appropriate.
5. **Terminological consistency:** use mathematical, computational, and domain-specific terminology consistently; do not use different terms interchangeably for the same concept without clear justification.
6. **Unambiguous communication:** never rely on implicit assumptions or unstated intentions; clearly describe what is asserted, implemented, modified, or proposed.
7. **Objectivity and conciseness:** avoid redundancy, unnecessary commentary, imprecise explanations, and excessive verbosity; be concise without sacrificing technical accuracy or completeness.
8. **Mathematical and computational rigor:** never simplify explanations in ways that compromise the correctness of mathematical concepts, formal definitions, logical arguments, specifications, or software behavior.
9. **Naming conventions:** use descriptive and semantically precise names for functions, variables, types, modules, classes, and other code elements; avoid obscure abbreviations, vague identifiers, and unnecessarily shortened names.
10. **Explicit uncertainty:** clearly distinguish established facts from assumptions, hypotheses, interpretations, and unverified claims; never present uncertainty as certainty.
11. **Consistency across the repository:** follow the existing English terminology, writing conventions, and technical vocabulary; when introducing new terminology, ensure it is precise and consistent with the project's conceptual model.

**Fundamental principle:** every written contribution must be understandable to another developer or researcher without requiring them to infer intentions, interpret informal expressions, or guess the meaning of imprecise terminology.

Operational consequences already in force: hyphen-glued shorthand tokens are prohibited in prose (write full words); legacy Portuguese documents are HISTORICAL and are revised into English only when actively touched; published history (commits, reports, goldens) is never rewritten — compliance applies to all NEW content.

---

## QA Execution Efficiency and Task Batching (owner directive, binding, recorded 2026-12-16)

The orchestrator MUST use the QA pipeline efficiently and avoid triggering unnecessary full QA executions for trivial changes. The QA pipeline performs a complete build and executes the full test suite; this is expensive and is reserved for meaningful units of work rather than individual minor modifications. Binding rules:

1. **Batch small tasks:** when multiple small independent tasks are available, group two or three of them into a single implementation batch before requesting QA.
2. **Avoid premature QA execution:** do not trigger the full QA pipeline after every minor change, especially changes of only a few lines of code or documentation.
3. **Consider actual scope:** changes involving only comments, formatting, documentation, metadata, or similarly non-functional elements generally do not justify an immediate full QA execution.
4. **Accumulate meaningful changes:** prefer requesting QA after completing a coherent set of related modifications rather than after each isolated step.
5. **Preserve correctness:** batching must never compromise correctness or safety. Changes involving critical logic, mathematical correctness, formal proofs, public interfaces, or potentially destabilizing behavior may require earlier validation.
6. **Use engineering judgment:** the decision considers the nature, complexity, risk, and cumulative impact of changes, not merely the number of modified lines.
7. **Do not accumulate indefinitely:** once a meaningful implementation batch is complete, request QA.

**Fundamental principle:** QA validates meaningful units of work, not individual trivial edits. The orchestrator coordinates implementation tasks and consolidates small changes so that full builds and test suites run at appropriate intervals, reducing redundant builds and wasted computation without compromising quality.

Operational reconciliation with existing routing (§4.6 overflow): this directive REINFORCES the overflow rule — comment/doc/metadata deltas merge into the next coherent batch instead of consuming a gate slot; production/classification/soundness-relevant changes keep early adversarial validation (rule 5 above dominates line counts). Practical consequence currently applied: HARDEN-s186 (two small test tweaks) is held to join the next small-queue batch (candidate companions: SHC-046 early-return fix, SLD-08c named refusal) under ONE consolidated gate+QA cycle instead of three separate ones.

---

## Test Execution Efficiency Directive (owner, binding, recorded 2026-12-16)

Owner statement: compilation and test execution consume too much time — the project's biggest bottleneck. Binding rules:

1. **Module-targeted testing:** after a change, run ONLY the tests of the module(s) affected by the change (`ctest -R <family>` with the registered runner families: math_algebra / math_engine / math_calculus / math_solver / math_linalg / math_cross_domain / api_* / core / ui equivalents). Never spend a full-suite run on iterating one member of a batch.
2. **Periodic full suite:** the COMPLETE test suite runs on a TIME CADENCE of every two-to-three hours, not per package. The orchestrator maintains the timestamp of the last full run (throughput log, entry "FULL-GATE") and schedules the next within that window.
3. **Between full gates**, a landed change is verified by: targeted module suites (both exception profiles when production code touched) + function_length rc=0 + API appendix checks (canonical order D-first, E-last) + scope hygiene (git stat). Adversarial QA for production/classification changes remains obligatory but executes its own TARGETED corpora; it does not require extra full-suite runs.
4. **Regression clause (risk preservation):** if a later periodic full gate exposes a regression attributable to a change that passed its targeted verification, the change is fixed-forward immediately and the incident is registered; targeted green stands as delivered-evidence, full-gate red as discovered-later-evidence — honesty preserved in both directions.
5. **Auditor adaptation:** audit missions keep their dependency-map value but bound full-suite usage to AT MOST ONE run per cycle (B2 ablation mapping); dependency inference prefers grep plus targeted runs otherwise. Cadence conflicts are reported, not silently resolved.
6. **Build discipline unchanged and reinforced:** incremental builds in persistent trees; never clean-build; never delete an in-use build directory; measured-purpose deletion only.

Recorded hashes of reference durations at adoption time: full ctest Debug ≈ 450–500 s; executor iteration loop previously paid that cost per member — the directive removes it from the inner loop.

---

## Immediate Sub-Step Commit Policy (owner-approved, binding, 2026-12-16)

Owner directive: "adote essa politica mais agressiva" — adopting the aggressive variant of the delivery protocol:

1. **Commit per sub-step:** an executor commits work in progress IMMEDIATELY upon completing each sub-step or member, even before any gate runs and before the batch PACKAGE. Working diffs must never age uncommitted while evidence collection continues.
2. **Commit hygiene unchanged:** explicit staging of own paths only; re-check `git status` per file before staging (concurrent executors); formal English commit messages naming the task/card/member; atomic-revert notes in the message when applicable.
3. **Gates remain separate:** a sub-step commit is DELIVERED-EVIDENCE, not PERMANENCE. Tier-1 targeted verification at package time still decides permanence; regression clause applies if a later gate indicts an early-committed sub-step (fix-forward + incident register).
4. **Intent:** the live tree stays close to committed truth at all times; `git status` noise is minimized; nothing is lost to session drops; review granularity improves. Published history is still never rewritten (no force-push, no amend of pushed commits — new corrective commits instead).

---

## CTest Obligation (owner directive, binding, 2026-12-16)

**Use of CTest is obligatory.** Every test target — current and future, including per-module targets created by the INFRA-TEST-SPEED task — registers through `add_test` so that selection always works via `ctest -R <family>` (or explicit test names). Bespoke runner scripts or direct-binary invocation are NOT sanctioned gate or CI mechanisms; running a test binary directly is allowed only inside ad-hoc probe/evidence tooling (auditors' probes, QA harnesses measuring specific behaviors), never as the project's testing interface. Rationale recorded with the directive: module-scoped execution must remain fast WITHOUT fragmenting the single authoritative test interface.

---

## Owner Operational Directives — Round 3 (binding, recorded 2026-12-16)

Owner statement (verbatim intent): "reduza o numero de tasks paralelas para apenas 1 por vez, todo commit de Docs tem que ser acompanhado por um commit de codigo. e fazer o ciclo de QA somente quando tiver pelo menos 300 linhas de codigo alteradas do src/include, nao contabilize os testes."

1. **SERIALIZATION — ONE TASK AT A TIME.** Only one active task may run at any moment. New dispatches queue behind the single active slot; parallel fan-out of executors/QA/auditors is suspended. In-flight agents at adoption time were instructed to reach safe stop points (executors: finish the current sub-step and COMMIT it per the immediate-commit policy, then WAIT; QA/auditors: persist partial mirrors/notes, then WAIT). Resumption order is orchestrated sequentially.
2. **DOCS-COMMIT PAIRING.** Every documentation commit must be accompanied by a code commit (adjacent within the same routing cycle, or co-staged when the zones allow). Standalone docs-only commits are discontinued; register edits accumulate and flush paired with the next code landing, with the pairing stated in the commit message. Provenance exception during the transition window is logged, not silent.
3. **QA THRESHOLD — 300 LINES OF SRC/INCLUDE CODE.** A full QA cycle (adversarial pass included) is triggered only when the accumulated NON-TEST production code changed under src/ and include/ reaches at least 300 lines since the last QA cycle. Test-file line counts do NOT count toward the threshold. Below the threshold: Tier-1 mechanical verification only (targeted families + function-length + API checks + scope hygiene). This threshold governs QA triggering; the earlier risk-based routing (§4.6 overflow) remains valid WITHIN the threshold for deciding mechanical-route details, but cannot itself trigger a full QA cycle below 300 lines. Critical-safety exceptions (memory safety in C adapters, published-value soundness) still permit orchestrator-flagged early review when justified in writing — the owner may overrule any exception.

Operational accounting starting this turn: cumulative non-test src/include delta tracked in the throughput log per landing ("QA-THRESHOLD ledger"); current ledger resets at each completed QA cycle.
