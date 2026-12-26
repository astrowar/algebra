Auditoria de Consistência Intrafamiliar de NodeIdentity
1. Objetivo

Realize uma auditoria profunda de todo o código-fonte do CAS para identificar inconsistências no tratamento dos diferentes NodeTypes pertencentes às mesmas famílias de NodeIdentity.

A investigação deve responder à seguinte pergunta:

Quando uma função trata explicitamente um membro de determinada família, por que não trata os demais membros dessa mesma família?

Essa diferença de tratamento pode representar:

Uma especialização legítima.
Uma decisão arquitetural intencional.
Uma limitação funcional conhecida.
Uma implementação incompleta.
Um bug introduzido durante a evolução do CAS.
Uma omissão decorrente da introdução de novos NodeTypes.
Uma generalização incorreta.
Uma duplicação de lógica que evoluiu de maneira inconsistente.

O objetivo é descobrir essas situações, investigar suas causas e apresentar recomendações fundamentadas.

Não presuma que todos os membros de uma família devam receber o mesmo tratamento.

A obrigação é investigar e justificar as diferenças.

2. Contexto arquitetural

O CAS utiliza uma identidade composta, organizada em famílias:

Numeric
Atomic
Algebraic
Functional
Evaluation
Structural
Calculus
LinearAlgebra
Logic
Quantum

Cada família possui seus próprios subtipos.

A auditoria deve utilizar a definição efetivamente existente no projeto, incluindo os tipos implementados e os tipos reservados.

Não invente novos NodeTypes durante esta investigação.

Não considere que a existência de uma família implica que todos os seus subtipos estejam implementados.

3. Escopo da investigação

Percorra integralmente o código-fonte do projeto.

Não limite a análise a estruturas switch.

Investigue todas as formas pelas quais o comportamento de uma função pode depender da identidade ou da família de um nó.

Inclua:

Verificações de identidade.
Verificações de família.
Verificações de subtipo.
Predicados de classificação.
Condições de processamento.
Decisões de traversal.
Regras de transformação.
Regras de avaliação.
Reconstrução de expressões.
Tratamento de payloads.
Despacho de algoritmos.
Fallbacks.
Tratamentos especiais.
Caminhos de erro.

Considere também verificações indiretas, nas quais a decisão sobre um NodeType é delegada a outra função.

Não analise apenas a condição isolada. Investigue o comportamento completo da função e suas dependências.

4. Auditoria horizontal: consistência dentro das famílias

Para cada função que realiza tratamento específico de um NodeType, investigue os demais membros da mesma família.

Responda:

Quais membros da família são tratados?
Quais membros são ignorados?
Os membros ignorados possuem estruturas semelhantes?
Compartilham invariantes relevantes para a operação?
A operação matemática também deveria ser aplicável aos membros omitidos?
Existe uma justificativa para a diferença de tratamento?
A ausência de tratamento preserva corretamente a expressão?
Existe risco de perda de informação?
Existe risco de resultado matemático incorreto?
A implementação está preparada para novos membros da família?

Não exija uniformidade artificial.

Uma operação pode legitimamente tratar apenas um subtipo quando sua semântica exigir isso.

Entretanto, essa especialização precisa ser compreensível e justificável.

5. Auditoria vertical: consistência entre algoritmos

Investigue também funções com responsabilidades semelhantes ou complementares.

Compare o tratamento dos mesmos NodeTypes entre diferentes subsistemas.

Áreas especialmente importantes:

Clonagem.
Igualdade estrutural.
Hashing.
Ordenação canônica.
Substituição.
Análise de símbolos.
Análise de variáveis livres.
Traversal.
Expansão.
Simplificação.
Diferenciação.
Integração.
Avaliação simbólica.
Avaliação numérica.
Impressão.
Serialização.
Desserialização.

Identifique situações em que:

Uma função reconhece um tipo e outra função equivalente não o reconhece.
Uma operação percorre os filhos de um nó, enquanto outra ignora esses mesmos filhos.
Uma transformação preserva metadados que outra descarta.
Uma operação respeita variáveis ligadas e outra não.
Uma família recebe tratamento uniforme em determinado subsistema, mas tratamento fragmentado em outro.
A introdução de um novo NodeType deixou algoritmos relacionados desatualizados.

Investigue se a diferença é matematicamente necessária ou representa inconsistência.

6. Categorias de problemas

Classifique cada ocorrência identificada em uma das categorias abaixo.

F1 — Omissão intrafamiliar

Uma função trata determinados membros de uma família, mas ignora outros que deveriam receber tratamento equivalente.

F2 — Especialização prematura

Uma função possui responsabilidade genérica, mas foi implementada considerando apenas alguns subtipos sem justificativa suficiente.

F3 — Assimetria entre algoritmos

Algoritmos relacionados apresentam diferenças de cobertura ou comportamento sem justificativa arquitetural.

F4 — Fallback silencioso

Um NodeType não reconhecido é preservado ou ignorado sem que fique claro se esse comportamento é intencional.

F5 — Classificação incorreta

Um nó é classificado ou tratado de maneira incompatível com sua identidade e semântica.

F6 — Generalização indevida

Uma regra específica de determinado subtipo é aplicada indiscriminadamente a toda uma família.

F7 — Integração incompleta

Um NodeType possui representação e construção, mas não está integrado a operações que deveriam suportá-lo.

F8 — Duplicação inconsistente

Existem implementações semelhantes que mantêm listas diferentes de NodeTypes ou apresentam comportamentos divergentes.

F9 — Violação de invariantes estruturais

O tratamento de determinado nó ignora características importantes de seu payload, estrutura interna ou variáveis ligadas.

F10 — Especialização legítima não documentada

A diferença de comportamento parece correta, mas sua justificativa não está documentada ou não é suficientemente explícita.

7. Análise semântica obrigatória

Para cada ocorrência suspeita, investigue a natureza da operação.

Não basta identificar que um tipo está ausente.

É necessário compreender:

O que a função pretende fazer?
Qual é sua responsabilidade?
Quais são suas precondições?
Quais invariantes utiliza?
Quais estruturas internas precisa percorrer?
Quais transformações pode realizar?
Quais propriedades matemáticas pressupõe?
Quais informações precisa preservar?

Considere especialmente:

Variáveis ligadas

Verifique se o algoritmo respeita corretamente o escopo de Lambda, Integral, Sum, Product e outras estruturas que possam introduzir variáveis ligadas.

Estruturas recursivas

Verifique se a função considera corretamente os filhos dos nós e suas respectivas particularidades.

Controle de avaliação

Verifique se Hold e Inactive são preservados de acordo com sua semântica.

Domínios matemáticos

Verifique se propriedades como comutatividade, associatividade e distributividade são utilizadas apenas quando válidas.

Tipos simbólicos e aproximados

Verifique se operações que funcionam para valores exatos também tratam corretamente valores aproximados e complexos.

Estruturas condicionais

Verifique se condições, valores alternativos e casos padrão são preservados durante transformações.

8. Investigação histórica

Quando o histórico de desenvolvimento estiver disponível, utilize-o como evidência complementar.

Investigue:

Quando o NodeType foi introduzido.
Quais algoritmos foram modificados.
Quais algoritmos não foram atualizados.
Se a implementação foi originalmente especializada.
Se a especialização surgiu antes da introdução de novos membros da família.
Se existem correções anteriores relacionadas ao mesmo comportamento.
Se a documentação apresenta uma intenção diferente da implementação atual.

A investigação histórica deve ajudar a explicar a origem das inconsistências.

Não trate o histórico como prova definitiva de que determinado comportamento é correto.

9. Classificação das ocorrências

Cada ocorrência deve receber:

Categoria

Uma ou mais categorias F1 a F10.

Severidade
Crítica: risco de comportamento indefinido, corrupção estrutural ou resultados matemáticos gravemente incorretos.
Alta: falha em operação importante ou comportamento matemático incorreto em casos relevantes.
Média: cobertura incompleta ou inconsistência funcional localizada.
Baixa: especialização pouco clara, documentação ausente ou inconsistência sem impacto funcional demonstrado.
Confiança
Alta: evidências claras de comportamento incorreto.
Média: forte suspeita, mas depende de validação adicional.
Baixa: possível inconsistência que exige investigação adicional.
Estado do diagnóstico
Bug confirmado.
Bug provável.
Omissão funcional.
Especialização legítima.
Decisão arquitetural justificada.
Problema documental.
Indeterminado.

Não classifique uma ocorrência como bug confirmado apenas porque existem subtipos não tratados.

10. Relatório de cada ocorrência

Para cada problema encontrado, apresente:

Identificador único.
Categoria.
Severidade.
Confiança.
Subsistema envolvido.
Função responsável.
Família afetada.
Membros tratados.
Membros não tratados.
Descrição da inconsistência.
Justificativa semântica.
Consequência potencial.
Evidências encontradas.
Recomendação de correção.
Teste de regressão recomendado.

As evidências devem permitir localizar e compreender o problema na implementação real.

11. Matriz de cobertura

Produza uma matriz que relacione:

Famílias.
NodeTypes.
Funções.
Subsistemas.
Comportamentos implementados.

Diferencie explicitamente:

Tratado.
Preservado intencionalmente.
Não aplicável.
Não suportado.
Não implementado.
Comportamento desconhecido.

Não confunda preservação com suporte funcional.

Não considere que retornar a expressão original representa necessariamente uma implementação correta.

A matriz deve destacar assimetrias que mereçam investigação.

12. Regras de execução

Durante toda a auditoria:

Não modificar o código.
Não criar novos NodeTypes.
Não alterar a organização das famílias.
Não implementar correções automaticamente.
Não adicionar tratamentos indiscriminadamente.
Não presumir que todos os subtipos compartilham a mesma semântica.
Não considerar ausência de switch como bug automaticamente.
Não considerar fallback como comportamento correto automaticamente.
Não sugerir abstrações genéricas sem demonstrar equivalência semântica.
Não propor refatorações apenas para reduzir quantidade de código.
Investigar o fluxo completo das operações.
Considerar os testes existentes como evidências, mas não como prova de ausência de bugs.

A primeira etapa deve ser exclusivamente investigativa.

13. Priorização das correções

Ao concluir a investigação, organizar as ocorrências por prioridade.

Dar preferência a:

Problemas que produzem resultados matemáticos incorretos.
Problemas que violam invariantes estruturais.
Problemas envolvendo variáveis ligadas e captura.
Problemas de igualdade e hashing.
Problemas de traversal e substituição.
Problemas de integração entre subsistemas.
Especializações prematuras.
Problemas de documentação.

Para cada correção proposta, indicar quais outras operações podem ser afetadas.

Identificar também dependências entre correções.

14. Entregáveis

Produzir um relatório abrangente contendo:

A. Resumo executivo
Quantidade de ocorrências.
Distribuição por severidade.
Distribuição por categoria.
Famílias mais afetadas.
Subsistemas mais afetados.
Principais riscos arquiteturais.
B. Inventário de verificações

Relação das decisões de comportamento baseadas em NodeIdentity encontradas.

C. Matriz intrafamiliar

Cobertura de cada função em relação aos membros das respectivas famílias.

D. Matriz interalgoritmos

Comparação entre operações relacionadas.

E. Lista de inconsistências

Descrição detalhada de cada ocorrência suspeita.

F. Especializações justificadas

Documentação das diferenças de tratamento consideradas corretas.

G. Plano de correção

Lista priorizada de mudanças recomendadas.

H. Lacunas de testes

Identificação dos cenários necessários para comprovar as correções.

15. Critérios de conclusão

A auditoria somente estará concluída quando:

Todo o código-fonte relevante tiver sido examinado.
As verificações de identidade tiverem sido inventariadas.
Todas as famílias tiverem sido analisadas.
Os subtipos omitidos tiverem sido investigados.
As assimetrias entre algoritmos tiverem sido avaliadas.
As especializações legítimas tiverem sido identificadas.
Os bugs prováveis tiverem evidências suficientes.
As recomendações estiverem fundamentadas na semântica matemática.
As lacunas de testes estiverem documentadas.

Não considerar a quantidade de ocorrências encontradas como medida de qualidade da auditoria.

Uma auditoria de qualidade pode concluir que muitas especializações são legítimas, desde que consiga demonstrar isso.

16. Resultado esperado

O resultado final deve permitir responder, para cada diferença relevante de tratamento:

Por que este NodeType é tratado?
Por que os demais não são?
A diferença é matematicamente necessária?
É uma decisão arquitetural?
É uma limitação conhecida?
É uma implementação incompleta?
É um bug?
Qual é a consequência?
Como corrigir sem introduzir novas inconsistências?

Princípio final: nenhuma diferença relevante de tratamento entre membros de uma mesma família deve permanecer sem explicação.

O objetivo não é uniformizar artificialmente o CAS.

É garantir que suas especializações sejam deliberadas, suas omissões sejam conhecidas e seus comportamentos sejam matematicamente corretos.