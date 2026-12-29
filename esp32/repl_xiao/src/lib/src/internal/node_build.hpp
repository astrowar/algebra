// Helpers privados de construcao de nos — extraidos de src/core/expression.cpp sem mudanca de
// comportamento (particionamento mecanico). Usados pelas fabricas de expression.cpp e pelos
// construtores de nos especiais em nodes.cpp; NAO sao API publica.
#pragma once

#include "symmath/core/expression.hpp"

namespace symmath {

// [INTRUSIVE-RC] Handle MUTÁVEL durante a construção (posse exclusiva, rc=1): equivalente ao
// antigo shared_ptr<Node>; NodePtr segue sendo a forma const adotada (IntrusivePtr<const Node>).
using MutableNode = IntrusivePtr<Node>;

/**
 * @details Adota um handle mutável de nó para a forma const sem recontar referências.
 * @param node Handle mutável a adotar por transferência.
 * @return Handle const do mesmo nó.
 */
NodePtr adopt(MutableNode node);

/**
 * @details Acrescenta um operando a um nó em construção, rejeitando operandos nulos.
 * @param node Nó em construção.
 * @param operand Operando a acrescentar.
 * @param context Contexto usado na mensagem de recusa.
 */
/* Builder-owned: atualiza Node::depth apos insercao direta de um filho E
 * aplica a mesma porta de profundidade/operando-nulo de push_operand. Sites
 * que usam push_operand nao precisam dele; remova-o ao migrar os sites de
 * insercao direta (src/core) para push_operand. */
void note_child_depth(MutableNode node, const Expression& child);

void push_operand(const MutableNode& node, const Expression& operand,
                  const char* context);

/**
 * @details Cria um nó mutável vazio do tipo indicado.
 * @param type Tipo do nó a criar.
 * @return Handle mutável do novo nó.
 */
MutableNode new_node(NodeIdentity type);

/**
 * @details Reconstrói um nó-fonte com novos operandos, preservando todo o seu payload escalar.
 * @param source Nó-fonte a copiar.
 * @param children Novos operandos.
 * @param context Contexto usado nas recusas de operandos.
 * @return Novo nó com os operandos indicados.
 */
NodePtr rebuild_node(const Expression& source, const std::vector<Expression>& children,
                     const char* context);

}  // namespace symmath
