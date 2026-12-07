# Plano de implementação de integração simbólica no CAS

## 1. Base e objetivo

Planejamento baseado nos arquivos API.md e ARCHITECTURE.md fornecidos em 21/10/2026; escrito antes de qualquer código existir. As etapas 1–3 estão hoje implementadas e testadas (ver o status em §13); o que aqui é proposto como novo pode já ter código — conferir `API.md`.

Implementar primeiro integração indefinida univariada sobre expressões reais exatas. Outras variáveis são parâmetros constantes em relação à variável de integração. O resultado representa uma primitiva local em intervalos abertos onde as condições declaradas valem. Não prometer uma primitiva global através de singularidades.

Não incluir inicialmente integração numérica, integrais definidas, valores principais, distribuições, funções especiais, números complexos ou algoritmo de Risch completo. E-graphs não são requisito para começar.

## 2. Infraestrutura existente e lacunas

| Componente documentado | Reutilização | Trabalho necessário |
| --- | --- | --- |
| Expr/UExpr move-only e clone | Representar integrandos e primitivas | Definir ownership de resultado e resíduos |
| free_variables | Detectar independência da variável | Tratar pi/e conforme semântica existente, sem convertê-los em double |
| derivative | Gerar derivadas de candidatos | Auditar abs, potências, singularidades e simplificação automática |
| simplify/canonicalize | Preparar e reduzir candidatos | Perfil auditado que não apague restrições |
| matching estrutural | Reconhecer padrões locais | Reconhecedores especializados de produtos, sem alterar match |
| Extração polinomial exata | Integração termo a termo | Adaptador univariado e reconstrução de Expr |
| Extração racional | Reconhecer funções racionais | Divisão polinomial, GCD, decomposição e redução de Hermite |
| Contexto/domínio | Hipóteses e condições | Representar região de validade e obrigações de diferenciabilidade |
| Orçamento e traces | Limitar trabalho e explicar resultado | Adaptar para integração sem depender do pipeline de igualdade |
| Certificados de igualdade | Validação auxiliar | Não confundir Equal com certificado independentemente verificado |

A API atual de expand distribui produtos, mas não expande potências de somas; o integrador deve usar extração polinomial ou uma expansão limitada explícita. Numerator/denominator estruturais não substituem Together ou uma normalização racional.

## 3. Contrato matemático

Para uma resposta completa F, exigir dF/dx = f em cada intervalo aberto da região declarada R, com parâmetros fixos admissíveis. R deve estar contida no domínio original de f e em uma região onde F é diferenciável. Não aceitar R vazia como sucesso.

Uma resposta pode ser condicional: devolver F com condições explícitas, sem afirmar que cobriu os demais parâmetros ou pontos. Distinguir a validade da resposta da cobertura do domínio original. Uma condição suficiente pode ser mais restritiva que o necessário, mas essa limitação deve ser visível.

Não adicionar uma variável literal C à árvore: a API retorna um representante da família de primitivas. A interface pode apresentar “+ C”, indicando uma constante por componente conexa; em problemas paramétricos, a constante pode depender dos outros parâmetros.

Exemplo essencial: integral de 1/x é log(abs(x)), válida para x != 0. Log(x) sozinho exige x > 0 e não cobre o ramo negativo. Primitivas em lados distintos do zero podem ter constantes diferentes.

Não tratar falha da busca como prova de inexistência de primitiva elementar. exp(x^2), por exemplo, fica não resolvida no primeiro escopo; o integrador heurístico não deve emitir NonElementary.

## 4. API e resultado

Assinatura conceitual: integrate(const Expr& integrand, std::string_view variable, const IntegrationContext& context, const IntegrationOptions& options) -> IntegrationResult. A entrada é emprestada e não é modificada; expressões retornadas são possuídas pelo resultado.

Separar os eixos do resultado:

- Completion: Complete, Partial, Unevaluated.
- StopReason: Finished, UnsupportedExpression, UnsupportedSemantics, ResourceLimit, ArithmeticOverflow, InvalidContext, ValidationInconclusive.
- Validation: RuleChecked, DerivativeChecked, Unverified; regras checadas podem produzir resposta válida mesmo quando o equality engine é incompleto.
- Coverage: OriginalDomainCovered, ConditionalRegion, Unresolved; não inferir cobertura apenas por igualdade de derivadas.

Campos propostos: primitive (UExpr, opcional), residual_terms (cada termo possui Expr, variável e condições), validity_conditions, coverage, completion, stop_reason, validation, usage, diagnostics e passos opcionais.

Para resposta parcial P com resíduos r_i, o significado é f = dP/dx + soma(r_i) na região declarada; a integral ainda contém as integrais dos resíduos. Para falha completa, preservar o integrando original como resíduo. Commit somente de etapas completas e justificadas.

Não reutilizar Apply("integral", ...) como se integral fosse função comum: integral é um binder. Na primeira versão, resíduos ficam em um tipo próprio fora de Expr. Um futuro nó Integral exigirá regras de variáveis livres, substituição sem captura, impressão, parser e derivação.

Sem coerção de Real para Rational. A primeira versão recusa folhas Real, preservando a consulta. Constantes matemáticas simbólicas podem atuar como coeficientes se reconhecidas pelo sistema; isso não autoriza avaliação aproximada para provar uma identidade.

## 5. Pipeline e ordem de despacho

1. Validar variável, contexto, semântica, tamanho e profundidade antes de clone/recursão/impressão.
2. Extrair restrições da entrada original; preservar também obrigações de funções não resolvidas.
3. Detectar constantes em x e decompor linearmente Add/Sub/Neg.
4. Integrar polinômios e potências suportadas.
5. Aplicar tabela elementar com argumentos afins.
6. Procurar derivada interna proporcional: f'(x) H(f(x)).
7. Usar backend racional quando disponível.
8. Tentar redução trigonométrica limitada e integração por partes controlada.
9. Reduzir a saída com regras auditadas e validar os passos ou a derivada.
10. Devolver resposta completa, parcial ou consulta não resolvida com motivo explícito.

Uma variável ausente do integrando é caso normal: integrar y em x produz x*y. Uma expressão independente de x ainda pode ter domínio em seus parâmetros: integrar 1/y em x produz x/y sob y != 0.

## 6. Regras iniciais e pré-condições

| Integrando | Primitiva proposta | Condições |
| --- | --- | --- |
| k independente de x | k*x | Preservar domínio de k |
| x^n, n inteiro >= 0 | x^(n+1)/(n+1) | Aritmética exata com overflow verificado |
| x^n, n inteiro <= -2 | x^(n+1)/(n+1) | x != 0 |
| 1/x | log(abs(x)) | x != 0 |
| (a*x+b)^n, n inteiro != -1 | (a*x+b)^(n+1)/(a*(n+1)) | a != 0; preservar domínio original |
| 1/(a*x+b) | log(abs(a*x+b))/a | a != 0 e a*x+b != 0 |
| exp(a*x+b) | exp(a*x+b)/a | a != 0 |
| sin(a*x+b) | -cos(a*x+b)/a | a != 0 |
| cos(a*x+b) | sin(a*x+b)/a | a != 0 |
| 1/(1+x^2) | atan(x) | x real |
| log(x) | x*log(x)-x | x > 0 |

Começar com a e b racionais literais. Depois aceitar parâmetros simbólicos quando independência e a != 0 forem demonstradas ou devolvidas como condição. Se a = 0, usar a regra de constante; sem decisão sobre a, não dividir silenciosamente por ele. Retornar região condicional ou adiar até existir suporte a casos.

Potências racionais não inteiras ficam para extensão própria: definir semântica de raízes reais, domínio e diferenciabilidade. Começar com base positiva; não aplicar regras de potências complexas implicitamente. Não generalizar a expoente simbólico sem separar n = -1.

## 7. Substituição por reconhecimento de derivada interna

Primeira versão: reconhecer g'(x)*H(g(x)) e múltiplos exatos independentes de x. Exemplos: 2*x*cos(x^2) -> sin(x^2); 2*x/(1+x^2) -> log(1+x^2); 3*x^2*exp(x^3) -> exp(x^3).

Extrair fatores de produtos em uma visão temporária, sem AC-matching geral. Procurar subexpressões candidatas g, derivar cópias com orçamento e verificar a proporcionalidade algebricamente; não confiar só em hashes ou em uma amostra numérica.

Não usar divisão formal f/g' para provar proporcionalidade sem controlar zeros de g'. A identidade de fatoração deve ser demonstrada sem introduzir exclusões artificiais. Para a composição direta, g não precisa ser invertível nem g' ser não nula em todo ponto.

Evitar uma substituição global por símbolo de usuário: usar identificadores internos frescos se for necessário reificar a nova variável. Substituição com solução inversa e escolha de ramos fica para etapa futura.

## 8. Backend racional

Escopo inicial: Q(x), uma variável com coeficientes racionais exatos. Polinômios multivariados existentes ajudam na extração, mas não fornecem automaticamente um corpo de coeficientes Q(y,z).

Implementar em sequência: vetor/mapa univariado; normalização; derivada polinomial; divisão com resto; GCD; decomposição square-free; frações parciais suportadas; redução racional de Hermite conforme ampliação do escopo.

Aceitar primeiro denominadores lineares, seus fatores repetidos e quadráticos irreduzíveis simples. A raiz racional encontra somente certos fatores e não constitui fatoração geral. Para quadráticos, respeitar o sinal do discriminante e os coeficientes: saídas podem envolver log, atan e sqrt exata simbólica.

Exemplos: 1/(x*(x+1)) -> log(abs(x))-log(abs(x+1)); 1/(x+1)^2 -> -1/(x+1); x/(x^2+1) -> log(x^2+1)/2. Preservar polos do integrando original mesmo se cancelados na preparação.

Fatoração completa não precisa bloquear o MVP polinomial/elementar. Um backend racional incompleto deve informar UnsupportedExpression para os casos fora do fragmento, sem alegar ausência de primitiva.

## 9. Integração por partes e trigonometria

Começar por famílias com medida de progresso demonstrável: polinômio vezes exp(a*x+b), sin(a*x+b) ou cos(a*x+b), com grau decrescente. log(x) e x^n*log(x), n inteiro >= 0, podem usar regras dedicadas.

Exemplo: x*exp(x) -> (x-1)*exp(x). Não aplicar integração por partes genericamente até obter ciclos entre integrais equivalentes. Famílias cíclicas, como exp(x)*sin(x), exigem um tratamento específico por sistema linear e ficam para extensão.

Trigonometria: implementar regras de potências e produto-para-soma necessárias ao integrador; a tabela atual de trig_expand/trig_reduce é limitada e sua validade de domínio deve ser auditada. sin(x)^2 -> x/2-sin(2*x)/4 é um teste próprio; não presumir que a tabela atual já faça essa conversão.

## 10. Validação e confiança

Validar por duas rotas: checker de regra com pré-condições e recomposição dos filhos; ou derivada do candidato mais prova exata contra o integrando original na região declarada. O gerador de candidatos não deve poder marcar a si próprio como verificado.

A derivada pública chama simplify: auditar esse caminho antes de usá-lo como base confiável. Pode ser necessário derivative_raw ou derivative_checked com obrigações de domínio e diferenciabilidade.

log(abs(x)) é bloqueador importante: a regra de abs deve funcionar para x != 0, inclusive x < 0. Igualdade apenas no domínio comum não prova que F cobre o domínio pedido ou é diferenciável nele. Amostragem numérica é diagnóstico, nunca prova.

Se check_equality retorna Unknown, isso não refuta a primitiva. Se retorna Equal com evidência ElementaryRewrite cujo checker ainda é Unsupported, não registrar certificado independente Verified. Manter separados “identidade checada pelo motor”, “regra checada” e “certificado independente”.

## 11. Limites, cache e organização

Um orçamento por requisição inclui recursão, regras tentadas, candidatos, nós gerados, trabalho polinomial e validação. Preservar uma reserva de validação ou usar um orçamento total com subcotas explícitas; não resetar limites em cada chamada recursiva.

Cache por estrutura do integrando, variável, contexto, semântica e configuração de regras; comparar estruturas em colisões. Não armazenar falha por orçamento como impossibilidade matemática. Estados ativos detectam ciclos; tentativas interrompidas não alteram o melhor resultado confirmado.

Adicionar include/algebra/integration/ e src/integration/, seguindo o layout atual. Componentes sugeridos: integration_types, integration_context, integration_rules, integration_polynomial, integration_substitution, integration_rational, integration_parts, integration_validate e integration_driver; umbrella pública algebra/integration.hpp. Respeitar headers de até 200 linhas e corpos em .cpp.

O núcleo básico não chama o pipeline de igualdade. Um adaptador opcional de validação usa Part II; regras com checker próprio permitem manter uma API básica independente. Se usar a extração polinomial interna, documentar a exceção de dependência, como já ocorre em systems.

## 12. Matriz inicial de aceitação

Primitivas abaixo omitem + C; comparar derivadas e condições, não só forma impressa. Cada linha deve virar um ou mais testes por ID.

| ID | Integrando em x | Resultado ou comportamento |
| --- | --- | --- |
| IN-01 | 0 | 0 |
| IN-02 | 7 | 7*x |
| IN-03 | y | y*x |
| IN-04 | x | x^2/2 |
| IN-05 | x^3 | x^4/4 |
| IN-06 | 3*x^2-2*x+5 | x^3-x^2+5*x |
| IN-07 | (x+1)^3 | Extração polinomial ou regra afim, sem depender de expand de potências |
| IN-08 | 1/x | log(abs(x)); x != 0, ambos os ramos |
| IN-09 | x^(-2) | -1/x; x != 0 |
| IN-10 | 1/(2*x+3) | log(abs(2*x+3))/2 |
| IN-11 | exp(3*x+1) | exp(3*x+1)/3 |
| IN-12 | sin(2*x) | -cos(2*x)/2 |
| IN-13 | cos(2*x) | sin(2*x)/2 |
| IN-14 | 1/(1+x^2) | atan(x) |
| IN-15 | log(x) | x*log(x)-x; x > 0 |
| IN-16 | 2*x*cos(x^2) | sin(x^2) |
| IN-17 | 3*x^2*exp(x^3) | exp(x^3) |
| IN-18 | 2*x/(1+x^2) | log(1+x^2), sem excluir x = 0 |
| IN-19 | x*exp(x) | (x-1)*exp(x) |
| IN-20 | x*sin(x) | sin(x)-x*cos(x) |
| IN-21 | sin(x)^2 | x/2-sin(2*x)/4 |
| IN-22 | 1/(x*(x+1)) | log(abs(x))-log(abs(x+1)); conservar polos |
| IN-23 | 1/(x+1)^2 | -1/(x+1); x != -1 |
| IN-24 | x/(x^2+1) | log(x^2+1)/2 |
| IN-25 | 1/y | x/y; y != 0 |
| IN-26 | exp(a*x) | Sob a != 0: exp(a*x)/a; para a = 0: x |
| IN-27 | x^n, n simbólico | Não dividir por n+1 sem tratar n = -1 |
| IN-28 | sqrt(x) | Na etapa de potências racionais: 2*x^(3/2)/3 para x > 0; cobertura da fronteira separada |
| IN-29 | abs(x) | Adiar ou responder sob sinal conhecido; não aplicar derivada em zero sem análise |
| IN-30 | exp(x^2) | Unevaluated no MVP; não declarar NonElementary |
| IN-31 | f(x), função desconhecida | Unevaluated com motivo |
| IN-32 | x+f(x) | Partial: x^2/2 e resíduo f(x) |
| IN-33 | 0.5*x | UnsupportedSemantics inicial, sem racionalização implícita |
| IN-34 | (x^2-1)/(x-1) | Primitiva polinomial possível, mantendo exclusão x = 1 |
| IN-35 | contexto contraditório | InvalidContext, nunca Complete por vacuidade |
| IN-36 | limite zero em consulta não trivial | ResourceLimit e consulta preservada |
| IN-37 | limite durante um filho da soma | Resultado parcial coerente, sem duplicar ou perder termos |
| IN-38 | árvore profunda | Parar no preflight antes de recursão insegura |
| IN-39 | overflow em n+1 ou coeficientes | ArithmeticOverflow; nenhuma primitiva corrompida |
| IN-40 | permutar fatores de IN-16 | Mesmo resultado matemático e condições |
| IN-41 | candidato incorreto injetado | Checker rejeita |
| IN-42 | condições removidas de candidato | Checker rejeita ou limita cobertura explicitamente |
| IN-43 | trace ligado/desligado | Mesmos resultados e status |
| IN-44 | variável de integração y em x^2 | x^2*y |
| IN-45 | entrada consultada após integrar | Árvore original intacta |
| IN-46 | falha cacheada por limite baixo e repetição com limite maior | Nova tentativa permitida |
| IN-47 | validação retorna Unknown | Não promover a DerivativeChecked |
| IN-48 | nome de parâmetro igual ao temporário pretendido | Sem captura ou colisão |

Testes metamórficos: linearidade com condições; multiplicação por constante independente; renomeação de variável; derivar primitivas conhecidas e reintegrar comparando derivadas, pois primitivas podem diferir por constantes. Usar formas esperadas independentes para não compartilhar cegamente os bugs do gerador e do diferenciador.

## 13. Etapas e critérios de entrega

1. Contratos e auditoria: resultado, condições, constantes, Real, log(abs), derivative e overflow; definir testes negativos antes das regras.
2. MVP polinomial: constantes, linearidade, inteiros não negativos, ownership e limites; IN-01…IN-07 e robustez.
3. Elementar: potências negativas, tabela afim literal e log absoluto; IN-08…IN-15.
4. Substituição limitada: fatores e proporcionalidade; IN-16…IN-18, sem hipóteses artificiais g' != 0.
5. Famílias por partes e trigonometria: IN-19…IN-21, com progresso explícito.
6. Racionais: infraestrutura polinomial e fragmentos suportados; IN-22…IN-24 e polos.
7. Parâmetros e condições avançadas: casos degenerados, cobertura e possíveis resultados por casos.
8. Verificação independente e regressões: adulteração de regras/condições, suites existentes, ASan/UBSan e budgets.
9. Extensões: potências racionais mais gerais, funções especiais e algoritmos de maior cobertura.

Cada etapa termina com testes executados, documentação da API e fronteira explícita de suporte. Não exigir todos os 48 casos no MVP: a matriz indica entregas por fase.

> **Status (2026-06-11, sondagem + IN-46):** as etapas 1–8 estão
> implementadas; a etapa 9 (extensões) segue aberta. O driver
> `integrate()` está em `src/integration/integrate.cpp` (demais passos em
> `src/integration/integration_*.cpp`, tipos em
> `include/algebra/integration/integration_types.hpp`).
>
> - **Etapa 4 (substituição):** `integration_subst*.cpp` — IN-16
>   (`2x·cos(x²)`), IN-17 (`3x²·exp(x³)`), IN-18 (`2x/(1+x²)`) verificados;
>   `try_quotient_sub` / `try_product_sub` / `try_generalized_sub`.
> - **Etapa 5 (por partes + trig):** `integration_parts.cpp` (famílias P 7.1–7.4),
>   `integration_trig*.cpp` — IN-19 (`x·eˣ`), IN-20 (`x·sin x`), IN-21
>   (`sin²x`) verificados; família trig 100% (commit 96a0053).
> - **Etapa 6 (racional):** `integration_rational.cpp` (Gate 3, frações
>   parciais) — IN-22/23/24 verificados; tabela padrão 113/116 (97,4%).
> - **Etapa 7 (parâmetros):** `integration_param_affine/quad.cpp` (Gate 6) —
>   IN-25 (`1/y` em `x`), IN-27 (`x^n` com condições `n != -1`), IN-28
>   (`sqrt(x)`) verificados; IN-26 parcial (sem caso `a = 0` explícito);
>   IN-29 (`abs(x)`) adiado conforme o plano.
> - **Etapa 8 (verificação/regressões):** toda primitiva `Complete` é
>   re-derivada e confrontada com o integrando via motor de igualdade
>   (`DerivativeChecked`); suites adversariais 64/64 (Grupos A–H) e
>   100-casos; ASan/UBSan verdes (IN-46 corrigiu um segfault em kernels
>   não registrados: `sec`/`csc`/`cot` — `derivative()` devolve `nullptr`
>   e os matchers agora degradam para `Unevaluated` honesto).
> - **Etapa 9 (parcial — 2026-06-11):** registradas `sec`/`csc`/`cot` na
>   derivada (`sec' = sec·tan`, `csc' = −csc·cot`, `cot' = −1/sin²`) e na
>   avaliação numérica (com guardas de domínio), o que destrava as integrais
>   `sec²`, `sec·tan`, `csc²`, `csc·cot` (argumento escalado `kx` incluso) e
>   as primitivas `asin(x)`/`acos(x)` por partes fechadas
>   (`∫asin = x·asin(x) + √(1−x²)`). Testes: derivada (5 casos) e IN-47…IN-48b
>   com validação por não-refutação da derivada.
>   A substituição de Euler (`1/(√x+1)`) foi fechada em 2026-06-11:
>   `try_euler_sub()` em `src/integration/integration_radical.cpp` —
>   integrais racionais em `x` e `√x` viram racionais em `u` via
>   `x = u²`, `√x = u`, `dx = 2u·du` (`integrate_rational` termina), e
>   `u = √x` volta; condições de polo reescritas para `√x`, região
>   `x > 0` (IN-49/49b/49c/49d).
> - **Correção de fabricação IN-50 (2026-06-11):** a família radical
>   (`try_radical`) casava `{const, x²}` em qualquer ordem e mandava tanto
>   `c²−x²` (asin) quanto `x²−c²` para o ramo asin — fabricava
>   `asin(x/2)` para `1/(x²−4)` (domínios disjuntos; a derivada é
>   `1/√(4−x²)`, **NotEqual**). Novo `classify_quad()` distingue
>   `c²−x²` / `x²−c²` / `x²+c²` pela **ordem dos operandos** do Sub:
>   `1/√(x²−c²) → acosh(x/c)`, `√(x²−1) → (x·√(x²−1)−acosh(x))/2`,
>   `x²/√(x²−1) → (x·√(x²−1)+acosh(x))/2`; a ordem `1−x²` em
>   `1/(x·√(·))` passa a recusar honestamente (o `acos(1/x)` era inválido
>   lá). Testes IN-50…IN-50g. **Achado de oráculo:** o motor de igualdade é
>   inespecífico nessas identidades radiciais — `CommonDomain` devolve
>   `Unknown` quando os domínios são disjuntos (mascara a fabricação) e
>   `SameDomain` dá **NotEqual falso** na primitiva correta (amostra
>   `x=±1`, onde a derivada tem `1/√0`). Por isso os IN-50 usam um oráculo
>   **numérico** (deriva a primitiva e compara com o integrando num ponto
>   seguro do domínio), independente do motor. **Ainda abertas:** `1/(x⁴+1)`
>   (denominador quártico irredutível em ℚ), `x³·e^(x²)` (substituição +
>   partes aninhadas), `abs(x)` (IN-29, adiado por design), caso `a=0` em
>   `exp(a*x)` (IN-26). Todas retornam `Unevaluated` com motivo — nunca
>   falha nem primitiva fabricada. A regressão do segfault de kernel não
>   registrado (IN-46) agora usa `gamma`/`zeta`.
>
> Os eixos do resultado (Completion / StopReason / Validation / Coverage)
> são independentes; uma falha de busca é `Unevaluated` com motivo
> (`UnsupportedExpression`), nunca `NonElementary`. A validação diferencia
> `RuleChecked` de `DerivativeChecked`: `Unknown` nunca refuta a regra.
> Testes: `tests/integration_tests.cpp` (IN-01…IN-15, IN-30…IN-36, IN-44…IN-46).

## 14. Integrais definidas: projeto posterior

Não implementar apenas F(b)-F(a). Exigir análise do intervalo inteiro, continuidade ou hipóteses adequadas, singularidades internas, limites laterais nas integrais impróprias e convergência. Separar integral usual, imprópria e valor principal.

Testes futuros: integral de x entre 0 e 1 = 1/2; de 1/x entre -1 e 1 não existe como integral imprópria usual, embora o valor principal seja 0; de 1/x^2 entre -1 e 1 diverge; de 1/sqrt(x) entre 0 e 1 converge para 2 via limite. Uma primitiva local não decide esses casos sozinha.

## 15. Referências

- API.md e ARCHITECTURE.md anexados: contratos atuais do projeto, não código executado.
- SymPy, documentação oficial de integração: https://docs.sympy.org/latest/modules/integrals/integrals.html — referência para a separação entre métodos manuais, integração racional e algoritmos de maior abrangência; não é uma dependência obrigatória.

Este plano propõe uma implementação incremental própria. A prioridade é produzir primitivas válidas com condições e falhas honestas antes de ampliar a cobertura.
