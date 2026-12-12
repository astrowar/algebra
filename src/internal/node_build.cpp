// Definicoes dos helpers privados de construcao — ver internal/node_build.hpp.
#include "internal/node_build.hpp"

#include "symmath/core/trap.hpp"

#include <string>
#include <utility>

namespace symmath {

NodePtr adopt(std::shared_ptr<Node> node) { return NodePtr(std::move(node)); }

void push_operand(const std::shared_ptr<Node>& node, const Expression& operand,
                  const char* context) {
  if (operand.is_null())
    reject(std::string("construção inválida: operando nulo em ") + context);
  node->args.push_back(operand.node());
}

std::shared_ptr<Node> new_node(NodeType type) {
  auto node = std::make_shared<Node>();
  node->type = type;
  return node;
}

NodePtr rebuild_node(const Expression& source, const std::vector<Expression>& children,
                     const char* context) {
  auto node = std::make_shared<Node>(*source.node());
  node->args.clear();
  for (const Expression& child : children) push_operand(node, child, context);
  return node;
}

}  // namespace symmath