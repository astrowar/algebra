Arquitetura de NodeType e NodeProperties

Documento: NODE_TYPE_ARCHITECTURE.md
Status: Proposta arquitetural
Escopo: Núcleo simbólico do CAS
Linguagem: C++
Objetivo: Reduzir complexidade, eliminar classificações duplicadas e estabelecer uma arquitetura consistente para os nós simbólicos.

1. Objetivo

Este documento estabelece uma proposta de reorganização da arquitetura dos nós simbólicos do CAS, separando duas responsabilidades fundamentais:

NodeType: identifica a estrutura matemática de uma expressão.
NodeProperties: descreve características intrínsecas dessa estrutura.

A proposta busca evitar a proliferação desnecessária de tipos, reduzir a quantidade de condicionais espalhadas pelo código e facilitar a manutenção dos algoritmos simbólicos.

O objetivo não é aumentar indiscriminadamente a quantidade de NodeTypes, mas estabelecer uma estrutura suficientemente expressiva para suportar operações matemáticas complexas.

1.1 Problemas identificados

A arquitetura atual pode apresentar os seguintes problemas:

Diversos algoritmos implementam classificações semelhantes de NodeType.
Novos tipos exigem alterações em múltiplos arquivos.
Algumas características matemáticas são verificadas repetidamente.
Funções diferentes podem implementar comportamentos estruturais semelhantes.
A inclusão de novos nós pode aumentar significativamente a complexidade dos switch.
Não existe necessariamente uma separação clara entre identidade estrutural e propriedades matemáticas.

Um exemplo é:

cpp
bool walks_into(const Expression& node) {
    switch (node.type()) {
        case NodeType::Add:
        case NodeType::Mul:
        case NodeType::Pow:
        case NodeType::Complex:
        case NodeType::Fn:
        case NodeType::List:
            return true;

        default:
            return false;
    }
}


Essa implementação pode ser perfeitamente válida para determinada operação.

Entretanto, se outras funções implementarem classificações semelhantes, começam a surgir duplicações e inconsistências.

A proposta é separar as informações estruturais das decisões específicas de cada algoritmo.

2. Arquitetura proposta

A arquitetura terá duas camadas principais.

text
                Expression
                    |
                    v
                 NodeType
                    |
                    v
              NodeProperties
                    |
          +---------+---------+
          |         |         |
       Simplify   Expand   Evaluate
          |         |         |
          +---------+---------+
                    |
             Operation Logic

2.1 Primeira camada: NodeType

Responsável exclusivamente por identificar o tipo estrutural do nó.

Exemplos:

Rational
Symbol
Constant
Add
Mul
Pow
Fn
Lambda
Apply
Hold
List
Derivative
Extended
Piecewise
Inactive
RootOf
Complex
Numeric

O NodeType não deve tentar descrever todos os comportamentos possíveis do nó.

Por exemplo, Hold continua sendo um tipo estrutural, independentemente de como expansão, substituição ou avaliação interagem com ele.

2.2 Segunda camada: NodeProperties

Responsável por descrever características intrínsecas dos tipos de nós.

Exemplos:

Comutatividade.
Associatividade.
Existência de filhos.
Existência de variáveis ligadas.
Presença de argumentos.
Natureza numérica.

Essas propriedades devem ser estáveis e independentes de uma operação específica.

3. NodeType

A proposta inicial é preservar os 18 tipos existentes.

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
    Numeric,

    Count
};

3.1 Regras para criação de novos NodeTypes

Um novo NodeType somente deve ser criado quando existir uma diferença estrutural ou semântica suficientemente importante.

Antes de criar um tipo, responder:

O conceito possui estrutura matemática própria?
Necessita de representação interna diferente?
Possui regras fundamentais que não podem ser expressas adequadamente pelos tipos existentes?
Sua criação simplifica a arquitetura?
O ganho de expressividade compensa o custo de manutenção?

Se a resposta for negativa, deve-se preferir representar o conceito utilizando estruturas existentes.

3.2 Tipos que podem ser acrescentados futuramente

Somente após auditoria da arquitetura existente, considerar:

NodeType	Finalidade
Integral	Integral simbólica
Limit	Limites
Sum	Somatório indexado
Product	Produtório indexado
Series	Séries simbólicas
Matrix	Matrizes
Tensor	Tensores
Relation	Relações matemáticas
Boolean	Valores lógicos
LogicalOp	Operações lógicas
SpecialFunction	Funções especiais

Esses tipos não são obrigatórios nesta etapa.

A decisão deve ser baseada nas necessidades reais do motor simbólico.

4. NodeProperties
4.1 Definição

Criar um conjunto de propriedades estruturais utilizando flags.

cpp
#include <cstdint>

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


Implementar operadores para manipulação das propriedades:

cpp
constexpr NodeProperty operator|(
    NodeProperty lhs,
    NodeProperty rhs
) {
    return static_cast<NodeProperty>(
        static_cast<std::uint32_t>(lhs) |
        static_cast<std::uint32_t>(rhs)
    );
}

constexpr NodeProperty operator&(
    NodeProperty lhs,
    NodeProperty rhs
) {
    return static_cast<NodeProperty>(
        static_cast<std::uint32_t>(lhs) &
        static_cast<std::uint32_t>(rhs)
    );
}

4.2 Consulta de propriedades

Disponibilizar uma interface central:

cpp
bool hasProperty(
    NodeType type,
    NodeProperty property
);


Exemplos:

cpp
hasProperty(
    NodeType::Add,
    NodeProperty::Commutative
);

hasProperty(
    NodeType::Lambda,
    NodeProperty::HasBoundVars
);

hasProperty(
    NodeType::Hold,
    NodeProperty::HoldsArguments
);


A implementação deve utilizar uma tabela centralizada de propriedades.

4.3 Tabela de propriedades

Exemplo conceitual:

NodeType	Commutative	Associative	HasChildren	HasBoundVars
Rational	Sim	Não	Não	Não
Symbol	Depende do domínio	Não	Não	Não
Constant	Sim	Não	Não	Não
Add	Sim	Sim	Sim	Não
Mul	Depende dos operandos	Sim	Sim	Não
Pow	Depende	Não	Sim	Não
Fn	Depende da função	Não	Sim	Não
Lambda	Não aplicável	Não	Sim	Sim
Apply	Depende do operador	Não	Sim	Não
Hold	Depende do conteúdo	Não	Sim	Não
List	Não aplicável	Não	Sim	Não
Derivative	Depende da expressão	Não	Sim	Pode ter
Extended	Depende do valor	Não	Não	Não
Piecewise	Não aplicável	Não	Sim	Não
Inactive	Depende da expressão	Não	Sim	Não
RootOf	Depende da raiz	Não	Sim	Não
Complex	Sim	Não	Sim	Não
Numeric	Sim	Não	Não	Não

Importante: a tabela é conceitual. Não se deve atribuir propriedades automaticamente sem verificar a semântica matemática do tipo.

Por exemplo, Mul não é necessariamente comutativo quando representa operadores quânticos.

Da mesma forma, Symbol não possui comutatividade intrínseca: ela depende do domínio e da interpretação do símbolo.

Se o CAS permitir produtos comutativos e não comutativos, essa informação deverá estar disponível na representação dos operandos ou do produto.

5. O que NÃO deve ser colocado em NodeProperties

Uma distinção fundamental:

Nem todas as características do comportamento de um nó são propriedades intrínsecas.

Por exemplo:

cpp
bool walks_into(const Expression& node);


Não deve ser substituída automaticamente por:

cpp
hasProperty(
    node.type(),
    NodeProperty::Traversable
);


Isso seria um erro arquitetural.

O motivo é que o comportamento depende da operação.

Um nó pode ser percorrido durante substituição, mas não durante avaliação.

Exemplos:

NodeType	Expand	Differentiate	Substitute	Evaluate
Add	Percorre	Percorre	Percorre	Percorre
Mul	Percorre	Percorre	Percorre	Percorre
Pow	Percorre	Percorre	Percorre	Percorre
Hold	Preserva	Depende	Política específica	Preserva
Lambda	Preserva estrutura	Depende	Respeita escopo	Não executa
Inactive	Não ativa	Preserva	Pode percorrer	Não executa
Apply	Percorre	Percorre	Percorre	Depende

Esses comportamentos devem continuar pertencendo aos algoritmos correspondentes.

6. Responsabilidade dos algoritmos

Cada subsistema deve controlar suas próprias regras.

Exemplos:

cpp
Expression simplify(const Expression& expr);

Expression expand(const Expression& expr);

Expression differentiate(
    const Expression& expr,
    const Symbol& variable
);

Expression substitute(
    const Expression& expr,
    const Symbol& variable,
    const Expression& replacement
);

Expression evaluate(const Expression& expr);


Cada algoritmo pode consultar NodeProperties quando precisar de informações estruturais.

Entretanto, suas regras específicas devem permanecer independentes.

6.1 Exemplo: expansão
cpp
Expression expand(const Expression& expr) {

    switch (expr.type()) {

        case NodeType::Rational:
        case NodeType::Symbol:
        case NodeType::Constant:
        case NodeType::Numeric:
        case NodeType::Extended:
            return expr;

        case NodeType::Add:
            return expandAdd(expr);

        case NodeType::Mul:
            return expandMul(expr);

        case NodeType::Pow:
            return expandPow(expr);

        case NodeType::Hold:
        case NodeType::Inactive:
        case NodeType::Lambda:
            return expr;

        case NodeType::Complex:
            return expandComplex(expr);

        case NodeType::Fn:
            return expandFunction(expr);

        case NodeType::List:
            return expandList(expr);

        case NodeType::Apply:
            return expandApply(expr);

        case NodeType::Derivative:
            return expandDerivative(expr);

        case NodeType::Piecewise:
            return expandPiecewise(expr);

        case NodeType::RootOf:
            return expr;

        case NodeType::Count:
            break;
    }

    throw std::logic_error("Unhandled NodeType in expand");
}


O exemplo é ilustrativo: cada caso deve receber uma decisão matemática explícita.

O objetivo não é eliminar todos os switch, mas evitar que a mesma informação estrutural seja reinventada em diferentes lugares.

7. Tratamento especial de Hold, Inactive e Lambda

Esses três tipos merecem atenção especial.

7.1 Hold

Representa uma expressão cujos argumentos devem ser preservados de acordo com as regras de avaliação.

Não significa necessariamente que seus filhos não possam ser inspecionados.

O comportamento deve ser definido individualmente para:

Avaliação.
Substituição.
Expansão.
Impressão.
Serialização.
7.2 Inactive

Representa uma expressão cuja função não deve ser executada automaticamente.

É importante distinguir:

Inspecionar a expressão interna.
Transformar a expressão interna.
Ativar a expressão.

Essas operações não são equivalentes.

7.3 Lambda

Representa uma função anônima com variáveis ligadas.

A substituição deve respeitar o escopo.

Por exemplo:

λ(x,y)→x+y

Uma substituição de variáveis não pode capturar acidentalmente uma variável ligada.

Portanto, operações sobre Lambda precisam considerar:

Escopo.
Variáveis livres.
Variáveis ligadas.
Renomeação alfa.
Captura de variáveis.

Não basta simplesmente percorrer todos os filhos.

8. Centralização das propriedades

Criar um arquivo dedicado:

text
core/
    node_type.hpp
    node_properties.hpp
    node_properties.cpp


O arquivo node_properties.hpp deve fornecer a interface pública.

A implementação deve manter uma tabela centralizada.

Exemplo:

cpp
struct NodePropertyInfo {
    NodeType type;
    NodeProperty properties;
};


Uma alternativa é utilizar um array indexado:

cpp
constexpr std::size_t NODE_TYPE_COUNT =
    static_cast<std::size_t>(NodeType::Count);

constexpr std::array<NodeProperty, NODE_TYPE_COUNT>
NODE_PROPERTIES = {
    // Uma entrada para cada NodeType.
};


A tabela deve possuir exatamente uma entrada por tipo.

Adicionar um novo NodeType deve exigir uma atualização explícita da tabela.

É recomendável validar isso por static_assert e testes unitários.

9. Exaustividade dos switch

Todos os algoritmos que utilizam NodeType devem ser compilados com warnings rigorosos.

GCC e Clang:

bash
-Wall
-Wextra
-Wswitch
-Wswitch-enum
-Werror=switch
-Werror=switch-enum


Não utilizar default indiscriminadamente em switches que precisam ser exaustivos.

O objetivo é permitir que a inclusão de um novo NodeType gere alertas nos algoritmos que ainda não foram atualizados.

O tratamento de NodeType::Count deve ser explícito.

10. Auditoria dos algoritmos existentes

Antes de implementar a nova arquitetura, realizar um levantamento dos seguintes subsistemas:

Subsistema	Auditoria necessária
Simplify	Tratamento de todos os tipos
Expand	Regras de traversal
Differentiate	Regras de derivação
Integrate	Suporte simbólico
Evaluate	Avaliação e preservação
Substitute	Substituição e escopo
Compare	Comparação estrutural
Hash	Consistência de hashing
Clone	Preservação de estrutura
Serialize	Serialização
Deserialize	Desserialização
Print	Representação textual
Numeric evaluation	Avaliação aproximada

Para cada algoritmo, identificar:

Quais tipos são suportados.
Quais tipos são preservados.
Quais tipos são transformados.
Quais tipos não são suportados.
Quais tipos provocam exceções.
Se existem implementações duplicadas.

Não assumir que todos os tipos precisam receber a mesma operação.

Uma operação pode legitimamente preservar um tipo sem transformá-lo.

11. Testes unitários obrigatórios
11.1 Testes de propriedades
cpp
TEST(NodeProperties, AddIsAssociative) {
    EXPECT_TRUE(
        hasProperty(
            NodeType::Add,
            NodeProperty::Associative
        )
    );
}

11.2 Testes de propriedades inexistentes
cpp
TEST(NodeProperties, SymbolHasNoChildren) {
    EXPECT_FALSE(
        hasProperty(
            NodeType::Symbol,
            NodeProperty::HasChildren
        )
    );
}

11.3 Testes de consistência

Todos os tipos devem possuir uma entrada válida na tabela de propriedades.

cpp
TEST(NodeProperties, AllNodeTypesAreRegistered) {

    for (std::size_t i = 0;
         i < NODE_TYPE_COUNT;
         ++i) {

        const auto type = static_cast<NodeType>(i);

        EXPECT_NO_THROW(
            getNodeProperties(type)
        );
    }
}

11.4 Testes comportamentais

Testar individualmente:

Hold não deve ser avaliado indevidamente.
Inactive não deve executar sua função automaticamente.
Lambda deve preservar seu escopo.
Apply deve respeitar a semântica da aplicação.
Derivative deve preservar as variáveis e ordens de derivação.
Piecewise deve respeitar as condições.
Complex deve preservar suas componentes.
12. Critérios para aprovação da reorganização

A reorganização somente deve ser considerada concluída quando:

Os 18 NodeTypes existentes continuam funcionando.
Todas as propriedades possuem definições consistentes.
Não existem propriedades contraditórias.
Os algoritmos não dependem de propriedades inadequadas.
Os switches relevantes são exaustivos.
Hold mantém seu comportamento.
Inactive mantém seu comportamento.
Lambda respeita o escopo.
Os testes existentes continuam passando.
Os novos testes passam.
Não foram introduzidas regressões matemáticas.
Não existem duplicações desnecessárias de lógica.
13. Plano de implementação

A implementação deve ser incremental.

Fase 1 — Inventário
Localizar todos os switches sobre NodeType.
Identificar classificações duplicadas.
Mapear os comportamentos de cada tipo.
Documentar as diferenças entre operações.

Não alterar o comportamento do CAS nesta fase.

Fase 2 — Implementação de NodeProperties
Criar node_properties.hpp.
Criar node_properties.cpp.
Implementar a tabela centralizada.
Implementar hasProperty().
Criar testes unitários.
Fase 3 — Migração controlada
Migrar classificações estruturais duplicadas.
Preservar políticas específicas de cada algoritmo.
Evitar alterações simultâneas na semântica matemática.
Executar os testes após cada migração.
Fase 4 — Auditoria de regressão

Executar:

Testes unitários.
Testes de integração.
Workflows científicos.
Testes de equivalência simbólica.
Testes de serialização.
Testes de consistência entre algoritmos.
Fase 5 — Extensão futura

Somente depois da reorganização, avaliar a inclusão de:

Integral.
Limit.
Sum.
Product.
Series.
Matrix.
Tensor.
Relation.
Boolean.
LogicalOp.

A inclusão deve ocorrer conforme as necessidades concretas do motor.

14. Decisões arquiteturais finais

A arquitetura deverá seguir estas regras:

Regra 1: NodeType identifica a estrutura matemática.

Regra 2: NodeProperties descreve características intrínsecas e estáveis.

Regra 3: Comportamentos específicos de algoritmos permanecem nos próprios algoritmos.

Regra 4: Não criar NodeTypes apenas para representar operações matemáticas que podem ser expressas adequadamente por estruturas existentes.

Regra 5: Não transformar políticas de traversal em propriedades globais.

Regra 6: Não assumir comutatividade apenas pelo tipo do nó quando ela depende dos operandos ou do domínio.

Regra 7: Preservar a semântica de Hold, Inactive e Lambda.

Regra 8: Todo novo NodeType deve possuir cobertura explícita nos subsistemas relevantes.

Regra 9: Toda alteração arquitetural deve preservar os resultados matemáticos dos workflows existentes.

15. Resultado esperado

Ao final da reorganização, espera-se obter:

Menos classificações duplicadas.
Menos condicionais espalhadas.
Maior consistência entre subsistemas.
Menor custo de inclusão de novos tipos.
Melhor previsibilidade dos algoritmos.
Maior facilidade de auditoria.
Melhor capacidade de detectar regressões.

O princípio central desta arquitetura é:

A estrutura matemática pertence ao NodeType. As características intrínsecas pertencem ao NodeProperties. As decisões operacionais pertencem aos algoritmos.

Essa separação deve permitir que o CAS cresça em expressividade matemática sem transformar cada nova funcionalidade em uma expansão descontrolada da complexidade interna.
---

## Status de implementação (migração executada)

Camadas 1–5 implementadas sobre o `NodeType` de armazenamento, que permanece
como chave interna de `Node` (uniforme, §8) — `NodeIdentity` é derivada e
validada, não um segundo armazenamento:

- `include/symmath/core/node/node_family.hpp` — `NodeFamily` (10 famílias + sentinela `Count`).
- `include/symmath/core/node/types/*_node.hpp` — um enum append-only por família
  (com `Count`), com fábrica `identity_of(subtipo)`.
- `include/symmath/core/node/node_identity.hpp` + `src/core/node/node_identity.cpp` —
  `identity_of(NodeType)` / `node_type_of(NodeIdentity)` por tabela única,
  `identity_of(Expression)`, nomes (`calculus.derivative`, ...) e hash de
  `NodeIdentity`. Conversão reversa valida família/subtipo e recusa reservados:
  nenhum `static_cast` identifica tipo sem validar a família.
- `include/symmath/core/node/node_properties.hpp` + `src/core/node/node_properties.cpp` —
  `NodeProperties` re-chaveada por `NodeIdentity` (sobrecargas por `NodeType`
  delegam a `identity_of`). Flags decididas preservadas; reservados/inválidos
  têm `NodeProperty::None`.
- `tests/core_node_identity_test.cpp` (família `contract_core`): round-trip dos
  18 tipos reais, reservados, nomes, hash e propriedades.

Checklist §7: hashing/igualdade/ordem/serialização/impressão/clonagem/
traversal/substituição/simplificação seguem sobre `NodeType` inalterado —
inalterados de propósito nesta etapa; só despacho novo usa `NodeIdentity`.

Etapa seguinte (fora desta migração): promover os subtipos RESERVADOS a nós
reais — `Calculus::{Integral,Limit,Sum,Product,Series}`,
`LinearAlgebra::{Matrix,Tensor}`, `Logic::{Boolean,Relation,LogicalOp}`,
`Quantum::*` e `Numeric::SpecialFunction` — cada um exigindo reescrita dos
algoritmos que hoje os codificam em `FnKind` (`Sum`/`Product`/`Ev*`,
`IndefiniteIntegral`, `Matrix(...)` custom, `limit()`/`series()` como
operações). A tabela de identidade/propriedades é o ponto único a estender.

---

## Migração executada (NodeType removido)

O plano original desta seção previa uma camada aditiva. A migração foi
executada na forma completa, quebrando a API:

- `Node::type` é `NodeIdentity` (família + subtipo `std::uint16_t`). O enum
  plano `NodeType` foi removido de `core/expression.hpp`; `Expression::type()`
  devolve `NodeIdentity` e `Expression::family()` a família.
- Enums por família em `include/symmath/core/node/types/*_node.hpp`
  (append-only, com sentinela `Count`), `NodeFamily` em `node_family.hpp`,
  predicados `is_kind`/`is_any_of` e famílias em `expression.hpp`.
- `NodeProperties` chaveada por `NodeIdentity` (`core/node/node_properties.*`).
- Promoção dos 9 tipos priorizados (§6): `Calculus::{Integral, Limit, Sum,
  Product, Series}`, `LinearAlgebra::Matrix`, `Logic::{Boolean, Relation,
  LogicalOp}` — fábricas `integral_term`, `make_sum`, `make_product`,
  `series_term`, `matrix_node`, `cond_*`, `boolean_literal` em
  `core/expression.hpp`. `FnKind::Ev*`, `Sum`, `Product` e
  `IndefiniteIntegral` foram removidos; relações/lógicos agora vivem no
  payload `RelationKind` do nó. Matrizes saíram de `Matrix(...)` custom para
  `LinearAlgebra::Matrix` (linhas `List`).
- `node_type_name`/`node_category(NodeType)` removidos; nomes via
  `node_subtype_name`/`node_identity_name` (`core/node/node_identity.*`).
- Restam reservados apenas: `Numeric::SpecialFunction` (vive em `FnKind`),
  `LinearAlgebra::Tensor` e a família `Quantum` inteira — sem construtores.

Validação: build `-j10` limpo e `ctest -j10` 45/45.
