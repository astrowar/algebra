# Regras da missão SymMath (vale para TODOS os agentes implementadores)

Repositório: C:/dev/algebra (C++17, MinGW UCRT, ctest). Read this whole file before coding.

## Regras duras (não negociáveis)

> **ATUALIZAÇÃO 2026-12-14 (autorização explícita do dono do projeto):** a regra 1 abaixo deixa
> de ser eliminatória e passa a ser preferência forte: é permitido mudar pontualmente a API pública
> quando necessário (ex.: dar canal de falha alterando a assinatura existente em vez de criar função
> irmã duplicada; remover caminho duplo). Permanece a PREFÊNCIA por adição; toda alteração de API
> existente exige, no MESMO commit: atualização dos consumidores no repo (grep completo, incluindo
> `examples/`, `tests/`, `ui/adapter`), regeneração pelos scripts da casa (`bash tools/gen_api_surface.sh`,
> `bash tools/regen_api_inventory.sh` — apêndices D/E nunca editados à mão), nota no commit descrevendo
> o que mudou de contrato e por quê, marcação no TODO `API alterada — requer revisão de design` e
> classificação **ALTO impacto** em commit isolado/revertível (reportar hash + consumidores tocados).

1. NÃO alterar assinaturas em include/symmath/** nem criar headers públicos novos. Se uma
   implementação exigir assinatura nova: PARE esse item e documente como gap no relatório final.
   *(Substituída pela autorização acima de 2026-12-14 — manter esta linha apenas como histórico.)*
2. Corpo de função ≤ 30 linhas (duro); prefira ≤ 15. Extraia helpers privados (anonymous
   namespace no mesmo .cpp, ou arquivo privado novo sob o MESMO diretório, ex.:
   src/core/equivalence_canon.{hpp,cpp}). Arquivos novos DEVEM ser registrados em
   tools/modules.manifest (como parte do MESMO módulo) E adicionados à lista add_library do
   CMakeLists.txt. Antes de editar esses dois arquivos compartilhados, releia-os logo antes da
   edição e faça adições mínimas em âncoras estáveis (outros agentes podem editá-los também).
3. SYMMATH_NO_EXCEPTIONS é o caminho embarcado: NUNCA lance exceções na library (exceto nada —
   use reject()/reject_overflow()). Entrada inválida vira reject(). Zero dependências novas
   (nada de iostream/%f na library; std::function/vector/string já são aceitos).
4. Sem estado global, sem cache implícito; funções puras e determinísticas (contrato C1).
5. NÃO fazer git commit. NÃO editar tools/function_baseline.txt (o orquestrador gerencia).
   A baseline de módulos FOI REMOVIDA: a política atual é teto absoluto de 200 KiB compilados
   POR MÓDULO (tools/module_budget.sh mede os objetos de build-embed; MAX_KB ajustável).
6. Portões que VOCÊ deve manter verdes no seu build-dir:
   - cmake --build <seu-build-dir> -j<N/3> && ctest --test-dir <seu-build-dir> -j4 -R "<familia_do_modulo>|vizinhos" (100% da camada rápida + módulo+dependentes)
     REGRA DE CAMADAS: o executor NUNCA roda clean build nem a suíte inteira. Build é
     INCREMENTAL no build-dir PERSISTENTE (um por frente/worktree); reconfigurar o CMake só
     quando `CMakeLists.txt` ou `tools/modules.manifest` mudou. A suíte COMPLETA e o perfil real
     (HY-03) são papel do ORQUESTRADOR, uma vez por integração, no estado mesclado.
     NUNCA apague o build-dir: se o build parecer errado, REPORTE em vez de limpar.
     Com 3 frentes paralelas na mesma máquina, o `-j` de cada uma divide os núcleos.
   - python tools/function_length.py --check (corpo >30 linhas falha; violações grandfathered
     não podem PIORAR)
   - tools/module_budget.sh --check (mede bytes compilados por módulo via objetos do perfil
     embarcado): o módulo pode EXCEDER durante implementação se passar de 200 KiB compilados —
     capture os bytes finais por módulo afetado e reporte; particione apenas se estourar o teto.
     O portão global de flash (64 KiB) foi REMOVIDO da política.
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
- Bytes compilados por módulo afetado (saída de tools/module_report.txt) para registro.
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
  no diário, ecoando SYMMATH_STRICT_CHECKS); portões de tamanho continuam medidos na release.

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
de tools/embedded_size.sh é a casa canônica dos quatro flags do perfil contratual.
segundo caso: module_budget reportando 'linalg 204 KiB > teto' num build fora do
perfil contratual, verde no embed real). Regra vale para flash E module_budget por módulo:
antes de REPORTAR bytes, faça rebuild LIMPO do build-alvo (`rm -rf <build-dir>` + configure
com as flags do perfil correspondente, ou build-dir dedicado novo). Números de handoff sem
rebuild limpo devem virar rotulados "incremental-suposto" e nunca bloquear portões nem
escalas sozinhos.
