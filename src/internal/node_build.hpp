// Helpers privados de construcao de nos — extraidos de src/core/expression.cpp sem mudanca de
// comportamento (particionamento mecanico). Usados pelas fabricas de expression.cpp e pelos
// construtores de nos especiais em nodes.cpp; NAO sao API publica.
#pragma once

#include <memory>

#include "symmath/core/expression.hpp"

namespace symmath {

NodePtr adopt(std::shared_ptr<Node> node);

// Operandos nulos são entrada inválida: lançam na construção, conforme a política de falhas.
// Ausência de resultado é coisa de RETORNO (Expression()), nunca de operando.
void push_operand(const std::shared_ptr<Node>& node, const Expression& operand,
                  const char* context);

std::shared_ptr<Node> new_node(NodeType type);

// Reconstrói o nó-fonte com NOVOS operandos preservando todo o payload escalar: cópia direta
// do Node (fiel a campos futuros — nada de listas de campos espalhadas por walkers).
NodePtr rebuild_node(const Expression& source, const std::vector<Expression>& children,
                     const char* context);

}  // namespace symmath