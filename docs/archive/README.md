# docs/archive — documentos históricos concluídos/subsumidos

Convenção da casa (precedente: os trackers PLANO/TODO permanecem na raiz enquanto
houver trabalho vivo): quando um plano/guia/tracker fecha, sai da raiz para cá com
o **nome intacto** — citações em comentários de código (`ISSUES.md R32`,
`PLANO §5`, `docs/archive/<nome>.md`) continuam resolvíveis pelo nome.

Nada aqui é lido por scripts ou gates; é memória de projeto. Mover algo PARA cá
exige o mesmo critério de lá: trabalho fechado (caixas/checklists concluídos ou
seção Progresso que comprova), e ideally uma linha no índice do README apontando
para o substituto ativo, quando houver.

## Índice (por que cada um está aqui)

| Arquivo | Motivo do arquivamento |
|---|---|
| ALGEBRA_CPP20_REFACTOR_PLAN_EN.md | plano de refactor C++20 executado em 2026-10; estado atual vive em ARCHITECTURE.md + PLANO_DIVISAO_ARQUIVOS.md |
| MATHEMATICA_FORMULA_MANIPULATION_CPP20.md | referência conceitual anterior à implementação; material consumido |
| Funcoes_Algebricas_CAS.md | spec inicial das funções algébricas; subsumida pelo funclib implementado (include/algebra/funclib/) |
| eliminate_advanced_tests.md · elimination_examples.md | matriz/exemplos da eliminação de variáveis; suíte tests/expression_eliminate_tests.cpp é a fonte viva |
| PATTERN_MATCHING_200_TEST_PLAN.md | suíte PM-001…100 implementada; trabalho novo vive em PLANO_PATTERN_MATCHING_AVANCADO.md + TODO_PATTERN_MATCHING_AVANCADO.md |
| Integration_Adversarial_80_New_Cases.md · Integration_Core_100_Challenging_Tests.md · Integration_Remaining_33_AI_Implementation_Guide.md · Integration_Remaining_65_Pseudocode.md | guias de implementação da integração (2026-10), todos consumidos; Integration_v2.md permanece na raiz como documento de trabalho |
| ANALISE_CONSUMO_MEMORIA.md | retrato de medição de memória; PROFILING.md é o guia vivo |
| TODO_POLYNOMIAL.md | tracker fechado (todos os action items done; ver rodapé do próprio arquivo) |
| TODO_DUPRICAO_E_HELPERS.md | lotes 1, 2 e 5 feitos (§6 Progresso do próprio arquivo); análise histórica |
| Plano_Integracao_Simbolica.md | plano pré-código superado por `Integration_v2.md` + `GENERAL_FORMULAS_INTEGRATION.md` (estado medido); §14 (integrais definidas — projeto futuro) registrado em `TODO_CAPACIDAD.md` §11 para não ficar enterrado |