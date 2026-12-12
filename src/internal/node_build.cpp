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

std::shared_ptr<Node> clone_scalars(const Expression& source) {
  auto shell = new_node(source.type());
  const NodePtr& src = source.node();
  shell->rational = src->rational;
  shell->symbol_id = src->symbol_id;
  shell->fn = src->fn;
  shell->fn_identity = src->fn_identity;
  shell->extended = src->extended;
  shell->numeric_payload = src->numeric_payload;
  return shell;
}

}  // namespace symmath