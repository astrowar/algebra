Vou estruturar um plano de engenharia para a próxima etapa do CAS, considerando que a migração de NodeType para NodeIdentity já foi concluída.

> Registro unificado de pendências: `docs/PENDENCIAS.md` (T-03…T-08, Q-01…Q-03, Q-09, D-19, D-20). Checklist §20 marcado em 2026-12-26: 17 `[x]`, 6 `[ ]` parciais.

Minha recomendação é tratar essa etapa como uma auditoria de integridade arquitetural e consistência matemática, antes de expandir novamente o conjunto de nós.

O documento abaixo está organizado como um plano executável, com fases, entregáveis, testes, critérios de aceitação e prioridades.

CAS_ARCHITECTURE_AUDIT_PLAN.md — Plano de Auditoria e Consolidação da Arquitetura de Nós

CAS Architecture Audit Plan

Plano de Auditoria, Consolidação e Validação da Arquitetura de Nós

Status: Em execução (17 de 23 critérios §20 fechados; ver `docs/PENDENCIAS.md` T-03…T-08, Q-01…Q-03, Q-09, D-19, D-20)
Prioridade: Alta
Escopo: Core simbólico, identidade dos nós, payloads, algoritmos e infraestrutura de expressões.
Objetivo principal: Garantir que a arquitetura baseada em NodeIdentity seja consistente, segura, extensível e matematicamente correta.

1. Contexto

O CAS passou por uma migração arquitetural significativa.

A antiga enumeração plana:

cpp

enum class NodeType {
    Rational,
    Symbol,
    Constant,
    Add,
    Mul,
    Pow,
    Fn,
    Lambda,
    Apply,
    Hold,
    List,
    Derivative,
    Extended,
    Piecewise,
    Inactive,
    RootOf,
    Complex,
    Numeric
};


Foi substituída por uma identidade composta:

cpp

struct NodeIdentity {
    NodeFamily family;
    std::uint16_t subtype;
};


Os tipos foram organizados em dez famílias:

1. Numeric
2. Atomic
3. Algebraic
4. Functional
5. Evaluation
6. Structural
7. Calculus
8. LinearAlgebra
9. Logic
10. Quantum

Também foram introduzidos novos nós reais:

- Calculus::Integral
- Calculus::Sum
- Calculus::Product
- Calculus::Series
- LinearAlgebra::Matrix
- Logic::Boolean
- Logic::Relation
- Logic::LogicalOp

A união de payloads foi encapsulada em accessors validados.

Também foram corrigidos problemas relacionados à comparação de expressões e ao tratamento de variáveis ligadas em Lambda.

Essa etapa estabelece uma nova arquitetura, mas ainda é necessário verificar sua consistência em todos os subsistemas do CAS.

2. Objetivos da próxima etapa

A próxima etapa não deve priorizar a adição de novos NodeTypes.

Deve priorizar:

1. Integridade das identidades.
2. Segurança dos payloads.
3. Consistência das propriedades.
4. Exaustividade dos algoritmos.
5. Correção matemática.
6. Consistência de hashing e igualdade.
7. Serialização e desserialização.
8. Tratamento correto de variáveis ligadas.
9. Eliminação de código duplicado.
10. Cobertura automatizada da arquitetura.

2.1 Princípio central

Cada NodeIdentity deve possuir uma representação válida, um payload coerente e um comportamento explicitamente definido nos subsistemas que interagem com ele.

Não é obrigatório que todos os algoritmos implementem todos os tipos.

Entretanto, cada algoritmo deve definir explicitamente o que faz com cada tipo relevante.

As possibilidades são:

- Suportado.
- Preservado sem transformação.
- Transformado por uma regra específica.
- Não aplicável.
- Não implementado.
- Rejeitado explicitamente.

A ausência de um tratamento não deve ser confundida com suporte.

3. Fase 1 — Auditoria da identidade dos nós

Prioridade: Crítica

Antes de investigar os algoritmos matemáticos, garantir que a identificação dos nós seja confiável.

3.1 Validação de NodeFamily

Verificar todas as dez famílias.

Cada família deve possuir:

- Enum próprio.
- Sentinela Count.
- Função de validação.
- Conversão para nome textual.
- Registro dos subtipos válidos.

Exemplo:

cpp

enum class NodeFamily {
    Numeric,
    Atomic,
    Algebraic,
    Functional,
    Evaluation,
    Structural,
    Calculus,
    LinearAlgebra,
    Logic,
    Quantum,
    Count
};


Criar:

cpp

bool is_valid_family(NodeFamily family);


Critérios:

- Famílias válidas são reconhecidas.
- Count não é aceito como família de um nó.
- Valores fora do intervalo são rejeitados.
- Nenhuma família possui identificação ambígua.

3.2 Validação de subtipos

Cada família deve possuir uma validação específica.

Exemplo:

cpp

bool is_valid_subtype(NodeFamily family,
                      std::uint16_t subtype);


A validação precisa verificar se o subtipo realmente existe na família.

Não basta verificar se o número é menor que Count.

Por exemplo:

cpp

NodeIdentity invalid {
    NodeFamily::Calculus,
    65535
};


Essa identidade deve ser rejeitada.

Também é necessário impedir identidades que utilizem subtipos reservados ou inexistentes.

3.3 Integridade de NodeIdentity

Implementar:

cpp

bool is_valid(NodeIdentity identity);


A função deve verificar:

1. Família válida.
2. Subtipo válido para a família.
3. Ausência de valores reservados.
4. Compatibilidade com o registro central.

Criar testes para:

- Todas as identidades válidas.
- Família inválida.
- Subtipo inválido.
- Família com Count.
- Subtipo com Count.
- Valores extremos.
- Identidades reservadas.

3.4 Igualdade e ordenação

Verificar:

cpp

constexpr bool operator==(
    const NodeIdentity&,
    const NodeIdentity&
) = default;


A igualdade deve considerar:

- Família.
- Subtipo.

Nunca comparar somente o subtipo.

Duas famílias podem possuir subtipos numericamente iguais.

Também verificar se a ordenação canônica utiliza a identidade completa.

4. Fase 2 — Registro central de NodeDescriptors

Prioridade: Alta

Criar uma infraestrutura de introspecção dos nós.

A proposta é evitar que informações como nomes, propriedades e identificação sejam mantidas em múltiplos lugares.

4.1 Estrutura sugerida

cpp

struct NodeDescriptor {
    NodeIdentity identity;
    std::string_view name;
    NodeProperty properties;
};


Interface:

cpp

const NodeDescriptor& describe(NodeIdentity id);


Exemplos:

cpp

describe({
    NodeFamily::Calculus,
    static_cast<std::uint16_t>(
        CalculusNodeType::Derivative
    )
});


Resultado esperado:

text

calculus.derivative


Outros exemplos:

text

numeric.rational
numeric.complex
algebraic.add
algebraic.mul
functional.lambda
evaluation.hold
structural.piecewise
calculus.integral
linear_algebra.matrix
logic.relation
logic.logical_op


4.2 Responsabilidades do descriptor

O descriptor deve fornecer:

- Identidade.
- Nome canônico.
- Propriedades intrínsecas.
- Informações básicas de classificação.

Não deve conter:

- Regras de diferenciação.
- Regras de integração.
- Regras de expansão.
- Políticas de substituição.
- Funções de avaliação.

Essas responsabilidades pertencem aos algoritmos.

4.3 Testes

Criar testes garantindo:

- Todas as identidades possuem descriptor.
- Nenhum nome está vazio.
- Nenhum nome está duplicado.
- Nenhuma identidade está duplicada.
- Os nomes são estáveis.
- Identidades inválidas são rejeitadas.

5. Fase 3 — Auditoria de NodeProperties

Prioridade: Alta

A tabela de propriedades deve ser revisada matematicamente.

As propriedades não podem ser atribuídas apenas por conveniência de implementação.

5.1 Propriedades existentes

Revisar:

cpp

enum class NodeProperty : std::uint32_t {
    None           = 0,
    Commutative    = 1u << 0,
    Associative    = 1u << 1,
    HasChildren    = 1u << 2,
    HasBoundVars   = 1u << 3,
    HoldsArguments = 1u << 4,
    Numeric        = 1u << 5,
    Evaluatable    = 1u << 6
};


Para cada propriedade, documentar:

- Significado.
- Aplicabilidade.
- Restrições.
- Exemplos.
- Casos em que não pode ser utilizada.

5.2 Atenção à comutatividade

Não presumir que:

cpp

NodeType::Mul


significa necessariamente multiplicação comutativa.

Em um CAS que suporta operadores quânticos, isso seria incorreto.

A comutatividade pode depender:

- Do domínio.
- Dos operandos.
- Da natureza dos operadores.
- Da estrutura algébrica utilizada.

Portanto, Commutative somente deve representar uma propriedade garantida para aquela instância ou contexto.

Se depender dos operandos, a consulta deve considerar a expressão completa.

5.3 Atenção à associatividade

O mesmo cuidado vale para associatividade.

A associação de operações não pode ser inferida simplesmente pelo nome do nó.

5.4 Propriedades estruturais

Verificar:

- HasChildren.
- HasBoundVars.
- HoldsArguments.

Em particular:

HasChildren deve ser consistente com a estrutura real do payload.

HasBoundVars deve refletir a presença de variáveis ligadas.

HoldsArguments deve representar a semântica de preservação de avaliação, não uma proibição universal de inspeção dos filhos.

5.5 Testes de consistência

Criar testes para todas as identidades registradas.

Exemplo:

cpp

TEST(NodeProperties, AllIdentitiesHaveValidProperties) {
    for (const auto& descriptor : all_node_descriptors()) {
        EXPECT_TRUE(is_valid(descriptor.identity));
        EXPECT_TRUE(is_valid_properties(
            descriptor.identity,
            descriptor.properties
        ));
    }
}


A função is_valid_properties deve verificar apenas invariantes realmente universais.

Não criar regras artificiais que impeçam propriedades contextuais.

6. Fase 4 — Auditoria da união de payloads

Prioridade: Crítica

A união de payloads foi encapsulada por accessors validados.

Essa é uma mudança importante e merece uma auditoria independente.

6.1 Objetivo

Garantir que nenhum algoritmo consiga acessar acidentalmente um membro inativo da união.

6.2 Inventário de accessors

Documentar todos os accessors existentes.

Exemplos:

cpp

numeric_value_ref()
fn_payload_ref()
relation_ref()
boolean_value_ref()


Criar uma tabela:

Accessor | Identidade permitida | Payload
numeric_value_ref | Numeric apropriados | NumericValue
fn_payload_ref | Functional::Fn | FunctionPayload
relation_ref | Logic::Relation | RelationPayload
boolean_value_ref | Logic::Boolean | BooleanPayload

A tabela deve refletir os tipos reais da implementação.

6.3 Verificações

- Todos os accessors validam a identidade.
- Não existem acessos diretos externos à união.
- Os construtores ativam corretamente os membros.
- Os destruidores destroem o membro ativo.
- Copy constructor preserva a identidade.
- Move constructor preserva a identidade.
- Copy assignment não causa lifetime inválido.
- Move assignment não causa lifetime inválido.
- Destruição de expressões parcialmente construídas é segura.

6.4 Sanitizers

Executar os testes com:

bash

-fsanitize=address,undefined
-fno-omit-frame-pointer


Também executar:

bash

-fsanitize=leak


quando suportado pelo ambiente.

Esses testes ajudam a encontrar problemas de memória e comportamento indefinido.

Observação: sanitizers não comprovam, isoladamente, que todas as regras de lifetime da união estão corretas.

A implementação deve ser revisada conforme as regras de objetos e membros ativos do C++.

7. Fase 5 — Auditoria de igualdade, hashing e ordenação

Prioridade: Crítica

Essa é uma das áreas mais importantes de um CAS.

Expressões matematicamente iguais podem ter representações estruturais diferentes.

O CAS precisa distinguir:

1. Igualdade estrutural.
2. Equivalência matemática.
3. Igualdade após canonicalização.

Esses conceitos não devem ser confundidos.

7.1 Igualdade estrutural

Verificar:

cpp

bool expr_equal(
    const Expression& a,
    const Expression& b
);


A comparação deve considerar:

- NodeIdentity.
- Payload ativo.
- Quantidade de filhos.
- Ordem dos filhos quando relevante.
- Variáveis ligadas.
- Metadados matemáticos necessários.

7.2 Hashing

Garantir:

cpp

expr_equal(a, b) => hash(a) == hash(b)


Testar todas as famílias.

Especial atenção a:

- Complex.
- Numeric.
- Extended.
- Piecewise.
- RootOf.
- Derivative.
- Integral.
- Sum.
- Product.
- Matrix.
- Relation.
- LogicalOp.

7.3 Ordenação canônica

Verificar se o comparador estrutural possui comportamento consistente.

Propriedades esperadas:

- Reflexividade apropriada para equivalência.
- Antissimetria da ordem.
- Transitividade.
- Determinismo.
- Independência do endereço de memória.

7.4 Testes baseados em propriedades

Gerar expressões aleatórias válidas e testar:

cpp

if (expr_equal(a, b)) {
    EXPECT_EQ(hash(a), hash(b));
}


Também testar:

cpp

EXPECT_TRUE(expr_equal(a, a));
EXPECT_TRUE(expr_equal(a, b) == expr_equal(b, a));


A geração aleatória deve respeitar as invariantes dos payloads.

8. Fase 6 — Auditoria dos algoritmos simbólicos

Prioridade: Crítica

Esta fase deve produzir um inventário completo do suporte dos algoritmos.

Não assumir que a existência de um NodeType significa que ele é suportado pelo CAS inteiro.

8.1 Algoritmos a auditar

Subsistema | O que verificar
Simplify | Regras de simplificação
Expand | Expansão recursiva
Differentiate | Regras de derivação
Integrate | Regras de integração
Substitute | Substituição
Evaluate | Avaliação
Numeric evaluation | Avaliação aproximada
Compare | Comparação
Hash | Hash estrutural
Clone | Cópia e clonagem
Print | Impressão
Serialize | Serialização
Deserialize | Desserialização
Free symbols | Análise de símbolos
Traversal | Percurso da árvore

8.2 Criar uma matriz de cobertura

Sugestão:

NodeIdentity | Simplify | Expand | Diff | Integrate | Substitute | Evaluate
Rational | Sim | Preserva | Sim | Sim | Sim | Sim
Symbol | Sim | Preserva | Sim | Sim | Sim | Sim
Add | Sim | Sim | Sim | Sim | Sim | Sim
Mul | Sim | Sim | Sim | Sim | Sim | Sim
Pow | Sim | Sim | Sim | Sim | Sim | Sim
Lambda | Especial | Especial | Especial | Especial | Escopo | Não executa
Hold | Preserva | Preserva | Política | Política | Política | Preserva
Inactive | Preserva | Preserva | Política | Política | Política | Não ativa
Integral | Sim | Política | Especial | Especial | Sim | Especial
Sum | Sim | Política | Especial | Especial | Sim | Especial
Product | Sim | Política | Especial | Especial | Sim | Especial
Series | Sim | Especial | Sim | Política | Sim | Especial
Matrix | Sim | Sim | Sim | Política | Sim | Sim
Relation | Especial | Especial | Política | Não aplicável | Sim | Especial
Boolean | Sim | Não aplicável | Não aplicável | Não aplicável | Sim | Sim
LogicalOp | Especial | Não aplicável | Não aplicável | Não aplicável | Sim | Especial

A tabela é um ponto de partida.

O comportamento real deve ser documentado de acordo com a semântica implementada.

Utilizar estados mais precisos:

- Implemented.
- Preserved.
- NotApplicable.
- Unsupported.
- ExplicitlyRejected.

Isso evita classificar uma operação que simplesmente retorna a expressão original como se estivesse implementada matematicamente.

8.3 Exaustividade dos switches

Compilar com:

bash

-Wall
-Wextra
-Wswitch
-Wswitch-enum
-Werror=switch
-Werror=switch-enum


Evitar default em switches que devem ser exaustivos.

Um novo subtipo deve produzir alertas nos pontos de despacho que precisam conhecê-lo.

A exaustividade deve ser verificada por família e subtipo.

9. Fase 7 — Auditoria de traversal

Prioridade: Crítica

Essa fase merece atenção especial porque muitos algoritmos dependem de traversal.

9.1 Separar três conceitos

Não confundir:

cpp

bool has_children(const Expression&);


cpp

bool can_inspect_children(
    const Expression&,
    Operation
);


cpp

bool can_transform_children(
    const Expression&,
    Operation
);


São perguntas diferentes.

Um nó pode possuir filhos e permitir inspeção, mas não permitir transformação durante determinada operação.

9.2 Auditar nós especiais

Hold

Verificar:

- Preservação da expressão interna.
- Substituição.
- Impressão.
- Serialização.
- Avaliação.
- Expansão.

Inactive

Verificar:

- Preservação da função.
- Inspeção dos argumentos.
- Substituição.
- Ativação explícita.
- Ausência de avaliação acidental.

Lambda

Verificar:

- Variáveis livres.
- Variáveis ligadas.
- Captura de variáveis.
- Renomeação alfa.
- Substituição.
- Diferenciação.
- Aplicação.

Piecewise

Verificar:

- Traversal dos valores.
- Traversal das condições.
- Preservação da ordem dos casos.
- Avaliação condicional.
- Tratamento do caso padrão.

Apply

Verificar:

- Traversal do operador.
- Traversal dos argumentos.
- Aplicação de Lambda.
- Aplicação de funções conhecidas.
- Resolução de aplicações simbólicas.

9.3 Eliminar duplicações

Localizar implementações independentes de:

- Iteração sobre filhos.
- Reconstrução de nós.
- Preservação de metadados.
- Verificação de variáveis livres.
- Substituição recursiva.

Criar infraestrutura compartilhada somente quando as semânticas forem realmente equivalentes.

Não criar um traversal universal que ignore as particularidades de cada algoritmo.

10. Fase 8 — Auditoria de variáveis ligadas

Prioridade: Crítica

A correção de substitute, mentions_symbol e has_free_symbol é um bom começo.

Agora é necessário verificar todas as operações que interagem com escopo.

10.1 Operações afetadas

- Substitute.
- Differentiation.
- Simplification.
- Lambda application.
- Free-symbol analysis.
- Serialization.
- Equality.
- Hashing.

10.2 Testes de captura

Exemplo:

\lambda(x).x+y

Substituir:

y\rightarrow x

O resultado precisa evitar a captura da variável livre introduzida.

Uma representação possível:

\lambda(z).z+x

onde z é uma variável renomeada para preservar a semântica.

10.3 Alpha-equivalence

Avaliar a necessidade de uma função:

cpp

bool alpha_equivalent(
    const Expression& a,
    const Expression& b
);


Exemplo:

\lambda(x).x

e

\lambda(y).y

São equivalentes por renomeação de variável ligada, embora possam não ser estruturalmente idênticas em uma representação que preserve nomes.

É importante decidir se expr_equal representa igualdade estrutural ou se também incorpora equivalência alfa.

Minha recomendação é manter os conceitos separados.

11. Fase 9 — Auditoria dos novos nós matemáticos

Prioridade: Alta

Os novos nós precisam de testes específicos.

11.1 Calculus::Integral

Verificar:

- Integral definida.
- Integral indefinida.
- Variável de integração.
- Limites.
- Diferencial.
- Substituição.
- Diferenciação de integrais.
- Serialização.
- Impressão.

Exemplos:

\int x^2\,dx

\int_0^1 x^2\,dx

Não assumir que integral definida e indefinida possuem exatamente as mesmas necessidades de representação.

11.2 Calculus::Sum

Verificar:

- Índice.
- Limite inferior.
- Limite superior.
- Corpo da soma.
- Variáveis ligadas.
- Substituição.
- Avaliação de limites finitos.
- Simplificação.

Exemplo:

\sum_{k=1}^{n}k

Testar especialmente a distinção entre o índice ligado e símbolos livres no corpo.

11.3 Calculus::Product

Seguir as mesmas verificações de Sum, considerando as regras próprias de produtórios.

Exemplo:

\prod_{k=1}^{n}k

11.4 Calculus::Series

Verificar:

- Variável de expansão.
- Ponto de expansão.
- Ordem.
- Coeficientes.
- Termo residual.
- Representação truncada.
- Operações sobre séries.

11.5 LinearAlgebra::Matrix

Verificar:

- Quantidade de linhas.
- Quantidade de colunas.
- Dimensões.
- Matriz vazia.
- Linhas com comprimentos diferentes.
- Indexação.
- Igualdade.
- Hashing.
- Impressão.
- Serialização.

A utilização de List para representar linhas exige invariantes claras.

Uma matriz não deve aceitar silenciosamente linhas com dimensões incompatíveis.

11.6 Logic::Boolean

Verificar:

- True.
- False.
- Construção.
- Igualdade.
- Hashing.
- Avaliação.
- Serialização.

11.7 Logic::Relation

Verificar:

- Igualdade.
- Desigualdade.
- Menor.
- Menor ou igual.
- Maior.
- Maior ou igual.

A espécie da relação deve permanecer corretamente armazenada no payload.

É fundamental distinguir:

x=2

de:

x\equiv 2

Uma relação simbólica não deve ser confundida com uma igualdade já comprovada.

11.8 Logic::LogicalOp

Verificar:

- AND.
- OR.
- NOT.
- Avaliação booleana.
- Simplificação lógica.
- Operandos simbólicos.
- Curto-circuito, quando aplicável.

Também verificar a distinção entre lógica clássica e condições ainda não resolvidas pelo CAS.

12. Fase 10 — Serialização e compatibilidade

Prioridade: Alta

A migração de identidade altera a representação dos nós.

Portanto, a serialização precisa ser revisada.

12.1 Identidade serializada

Armazenar explicitamente:

- Família.
- Subtipo.
- Payload correspondente.

Exemplo conceitual:

json

{
  "family": "calculus",
  "subtype": "integral",
  "payload": {}
}


Preferir nomes estáveis em formatos persistentes.

Não depender exclusivamente dos valores numéricos dos enums.

12.2 Testes de round-trip

Para cada família:

cpp

auto encoded = serialize(expr);
auto decoded = deserialize(encoded);

EXPECT_TRUE(expr_equal(expr, decoded));


12.3 Compatibilidade

Se existirem documentos produzidos pela versão anterior:

- Implementar migração do formato antigo.
- Preservar as identidades conhecidas.
- Tratar tipos desconhecidos explicitamente.
- Evitar interpretar uma identidade inválida como outro tipo.

12.4 Testes de corrupção

Testar:

- Família desconhecida.
- Subtipo desconhecido.
- Payload ausente.
- Payload incompatível.
- Dados truncados.
- Dimensões inválidas.
- Referências inválidas.

13. Fase 11 — Auditoria de duplicação e complexidade

Prioridade: Média/Alta

Depois de garantir a integridade estrutural, investigar duplicações.

13.1 Análise de funções

Utilizar Lizard para localizar:

- Funções grandes.
- Complexidade ciclomática elevada.
- Muitos parâmetros.
- Funções com responsabilidades múltiplas.

Comando:

bash

lizard src/ include/ -L 50 -C 15


13.2 Duplicação textual

Utilizar jscpd:

bash

jscpd src/ include/ \
    --min-lines 8 \
    --min-tokens 50


13.3 Duplicação semântica

Investigar principalmente:

- Traversal.
- Reconstrução de expressões.
- Comparação estrutural.
- Hashing.
- Substituição.
- Avaliação numérica.
- Tratamento de argumentos.

Uma duplicação semântica pode existir mesmo quando os códigos são textualmente diferentes.

13.4 Critério de refatoração

Não extrair uma função compartilhada apenas porque duas implementações parecem semelhantes.

Antes de compartilhar código, verificar:

1. As invariantes são iguais?
2. As regras matemáticas são iguais?
3. O comportamento de erro é igual?
4. A política de traversal é igual?
5. As condições de avaliação são iguais?

Se forem diferentes, manter implementações especializadas pode ser a decisão correta.

14. Fase 12 — Testes baseados em propriedades e fuzzing

Prioridade: Alta

Testes tradicionais verificam casos conhecidos.

Testes baseados em propriedades podem encontrar combinações que não foram antecipadas.

14.1 Geração de expressões

Criar um gerador de expressões válidas, respeitando:

- Identidade.
- Payload.
- Quantidade de filhos.
- Tipos de argumentos.
- Variáveis ligadas.
- Dimensões matriciais.

14.2 Propriedades estruturais

Verificar:

cpp

clone(expr) == expr


cpp

deserialize(serialize(expr)) == expr


cpp

hash(expr) == hash(clone(expr))


14.3 Propriedades matemáticas

Exemplos:

Substituição

Substituir um símbolo inexistente não deve alterar a expressão.

Diferenciação

\frac{d}{dx}(a+b)
=
\frac{da}{dx}+\frac{db}{dx}

Expansão

a(b+c)=ab+ac

Matrizes

Verificar compatibilidade dimensional de operações matriciais.

Lógica

\operatorname{AND}(true,x)=x

Essas propriedades devem ser testadas respeitando as hipóteses matemáticas necessárias.

Não utilizar identidades válidas apenas em domínios específicos como se fossem universais.

14.4 Fuzzing

Fazer fuzzing principalmente em:

- Deserialize.
- Node construction.
- Payload accessors.
- Expression cloning.
- Serialization.
- Hashing.
- Comparison.
- Recursive traversal.

O objetivo é encontrar estados inválidos, erros de memória e falhas de consistência.

15. Fase 13 — Workflows científicos de regressão

Prioridade: Alta

Depois dos testes unitários, criar workflows completos.

A intenção é verificar a interação entre diferentes subsistemas.

15.1 Álgebra simbólica

Testar:

- Expansão.
- Fatoração.
- Simplificação.
- Potências.
- Expressões racionais.
- Expressões complexas.

15.2 Cálculo diferencial

Testar:

- Derivadas simples.
- Regra do produto.
- Regra da cadeia.
- Derivadas de funções compostas.
- Derivadas de integrais.
- Derivadas de somatórios.

15.3 Cálculo integral

Testar:

- Integrais polinomiais.
- Integrais trigonométricas.
- Integrais exponenciais.
- Integrais definidas.
- Integrais indefinidas.
- Substituições.

15.4 Álgebra linear

Testar:

- Construção de matrizes.
- Soma.
- Multiplicação.
- Determinantes.
- Transposta.
- Inversa.
- Traço.
- Matrizes simbólicas.

15.5 Lógica simbólica

Testar:

- Relações.
- Condições.
- Operadores lógicos.
- Avaliação de condições.
- Piecewise.
- Simplificação de expressões condicionais.

15.6 Álgebra complexa

Testar:

- Conjugação.
- Parte real.
- Parte imaginária.
- Produtos complexos.
- Potências.
- Raízes.
- Simplificação.

16. Fase 14 — Documentação arquitetural

Prioridade: Média

Atualizar a documentação para refletir a arquitetura real.

Arquivos recomendados:

text

docs/
    architecture/
        node_identity.md
        node_families.md
        node_properties.md
        payload_lifetime.md
        expression_equality.md
        traversal_semantics.md
        bound_variables.md
        serialization.md
        algorithm_support_matrix.md


16.1 node_identity.md

Documentar:

- NodeFamily.
- Enums específicos.
- NodeIdentity.
- Validação.
- Convenções de nomes.
- Regras de compatibilidade.

16.2 node_properties.md

Documentar cada propriedade e seus limites semânticos.

16.3 payload_lifetime.md

Documentar:

- União.
- Membro ativo.
- Construção.
- Destruição.
- Copy.
- Move.
- Accessors.

16.4 traversal_semantics.md

Documentar a diferença entre:

- Possuir filhos.
- Inspecionar filhos.
- Transformar filhos.
- Avaliar filhos.

16.5 algorithm_support_matrix.md

Manter uma matriz atualizada do suporte de cada algoritmo.

17. Fase 15 — CI e proteção contra regressões

Prioridade: Alta

A auditoria não deve ser executada apenas manualmente.

Integrar as verificações ao pipeline de CI.

17.1 Compilação

Habilitar warnings rigorosos:

bash

-Wall
-Wextra
-Wpedantic
-Wswitch
-Wswitch-enum


17.2 Testes

Executar:

- Unit tests.
- Integration tests.
- Property tests.
- Regression tests.

17.3 Sanitizers

Executar configurações específicas para:

- AddressSanitizer.
- UndefinedBehaviorSanitizer.
- LeakSanitizer, quando disponível.

17.4 Auditoria de identidades

Adicionar um teste que falhe quando:

- Uma família não estiver registrada.
- Um subtipo não tiver nome.
- Uma identidade estiver duplicada.
- Uma propriedade estiver ausente.
- Uma identidade inválida for aceita.

17.5 Auditoria de suporte

O CI deve verificar que todos os subsistemas com despacho por NodeIdentity possuem uma declaração explícita de comportamento para os tipos relevantes.

Não exigir que toda operação implemente toda família.

Exigir que a ausência de suporte seja explícita.

18. Fase 16 — Expansão futura

Prioridade: Baixa nesta etapa

Somente após a conclusão da auditoria, avaliar novos nós.

18.1 Numeric

Possíveis expansões:

- SpecialFunction.
- Interval.
- AlgebraicNumber.

Antes de adicionar, avaliar se o conceito necessita de representação própria.

18.2 Calculus

Possíveis expansões:

- PartialDerivative.
- MultipleIntegral.
- AsymptoticSeries.

Avaliar também se podem ser representados pelas estruturas existentes.

18.3 LinearAlgebra

Possíveis expansões:

- Tensor.
- Vector, caso não seja adequadamente representado por Matrix.
- SparseMatrix, caso a representação exija semântica própria.

18.4 Quantum

A família já está reservada.

Possíveis nós futuros:

- Commutator.
- AntiCommutator.
- Adjoint.
- TensorProduct.
- Bra.
- Ket.

A implementação deve ocorrer somente quando houver suporte consistente à álgebra não comutativa.

Não criar esses nós apenas para preencher a família.

19. Ordem recomendada de execução

A sequência abaixo minimiza o risco de misturar problemas arquiteturais com alterações matemáticas.

Ordem | Fase | Prioridade
1 | Integridade de NodeIdentity | Crítica
2 | NodeDescriptors | Alta
3 | Auditoria de NodeProperties | Alta
4 | União de payloads | Crítica
5 | Equality, hashing e ordenação | Crítica
6 | Auditoria dos algoritmos | Crítica
7 | Traversal | Crítica
8 | Variáveis ligadas | Crítica
9 | Novos nós matemáticos | Alta
10 | Serialização | Alta
11 | Duplicação e complexidade | Média/Alta
12 | Property testing e fuzzing | Alta
13 | Workflows científicos | Alta
14 | Documentação | Média
15 | CI | Alta
16 | Expansão futura | Baixa

20. Critérios de conclusão

A etapa será considerada concluída quando:

Identidade

- [x]Todas as famílias possuem validação.
- [x]Todos os subtipos são validados.
- [x]Nenhuma identidade inválida é aceita.
- [x]Os nomes são únicos e estáveis.

Propriedades

- [x]Todos os descritores estão registrados.
- [x]As propriedades possuem semântica documentada.
- [x]Não existem classificações contraditórias.

Payload

- [x]Todos os accessors validam identidade.
- [x]Não existem acessos externos diretos à união.
- [ ]Copy e move foram testados. (parcial — exercido implicitamente, sem teste dedicado por tipo de payload)
- [ ]Sanitizers passam. (parcial — ASan/UBSan limpos em runs pontuais, sem gate persistente/CI)

Algoritmos

- [x]Os switches relevantes são exaustivos.
- [x]O suporte está documentado.
- [x]Os nós especiais preservam suas semânticas.
- [ ]Não existem caminhos silenciosamente não suportados. (parcial — recusas nomeadas existem; auditoria §17.5 de suporte não automatizada)

Consistência

- [x]Equality e hashing são consistentes.
- [x]Ordenação é determinística.
- [x]Serialization possui round-trip.
- [x]Variáveis ligadas são preservadas corretamente.

Matemática

- [x]Os novos nós possuem testes próprios.
- [ ]Os workflows científicos passam. (parcial — ctest 45/45, sem suíte de workflows por área (§15))
- [ ]Não existem regressões conhecidas. (parcial — ctest 45/45 no worktree sujo; re-rodar após commit)
- [ ]As hipóteses matemáticas das simplificações estão documentadas. (parcial — sem documentação consolidada por regra)

21. Resultado esperado

Ao concluir este plano, o CAS deverá possuir uma arquitetura na qual:

1. A identidade de cada nó é validada.
2. As famílias são independentes e extensíveis.
3. Os payloads possuem acesso seguro.
4. As propriedades estruturais são centralizadas.
5. Os algoritmos possuem comportamento explicitamente definido.
6. As operações respeitam escopo e variáveis ligadas.
7. A igualdade estrutural é consistente.
8. Hashing e serialização são confiáveis.
9. A duplicação de código é controlada.
10. Novos nós podem ser adicionados sem comprometer os subsistemas existentes.

Decisão arquitetural final

Durante esta etapa, não priorizar a quantidade de NodeTypes.

Priorizar a qualidade da integração entre os NodeTypes existentes.

A arquitetura deve permitir crescimento sem exigir que cada novo tipo provoque alterações indiscriminadas em todos os subsistemas.

O critério de maturidade do CAS não é quantos tipos matemáticos ele consegue representar, mas quantas operações consegue executar corretamente sobre cada tipo que representa.

Minha recomendação adicional

Eu acrescentaria uma exigência ao plano: cada NodeIdentity deve ter um perfil de suporte verificável automaticamente.

Por exemplo:

text

calculus.integral
    construction:       PASS
    validation:         PASS
    equality:           PASS
    hashing:            PASS
    cloning:            PASS
    printing:           PASS
    serialization:      PASS
    substitution:       PASS
    differentiation:    PARTIAL
    integration:        PARTIAL
    numeric_eval:       UNSUPPORTED


Isso pode virar um relatório gerado pelo CI.

É particularmente útil porque impede uma situação comum em CAS: um nó parece implementado porque tem construtor, impressão e serialização, mas não funciona corretamente quando entra em contato com os outros subsistemas.

Eu faria dessa auditoria o próximo grande marco de desenvolvimento, antes de implementar Tensor ou os nós quânticos.