// Helpers privados de construcao de nos — extraidos de src/core/expression.cpp sem mudanca de
// comportamento (particionamento mecanico). Usados pelas fabricas de expression.cpp e pelos
// construtores de nos especiais em nodes.cpp; NAO sao API publica.
#pragma once

#include "symmath/core/expression.hpp"

namespace symmath {

// [INTRUSIVE-RC] Handle MUTÁVEL durante a construção (posse exclusiva, rc=1): equivalente ao
// antigo shared_ptr<Node>; NodePtr segue sendo a forma const adotada (IntrusivePtr<const Node>).
using MutableNode = IntrusivePtr<Node>;

NodePtr adopt(MutableNode node);

// Operandos nulos são entrada inválida: lançam na construção, conforme a política de falhas.
// Ausência de resultado é coisa de RETORNO (Expression()), nunca de operando.
void push_operand(const MutableNode& node, const Expression& operand,
                  const char* context);

MutableNode new_node(NodeType type);

// Reconstrói o nó-fonte com NOVOS operandos preservando todo o payload escalar: cópia direta
// do Node (fiel a campos futuros — nada de listas de campos espalhadas por walkers).
NodePtr rebuild_node(const Expression& source, const std::vector<Expression>& children,
                     const char* context);

}  // namespace symmath