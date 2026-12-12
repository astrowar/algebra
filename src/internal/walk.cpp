// Definicoes do percorrido por niveis — ver internal/walk.hpp.
#include "internal/walk.hpp"

#include "internal/node_build.hpp"

namespace symmath {

namespace {

bool qualifies(const LevelSpec& spec, long long depth) {
  if (depth == 0) return spec.include_self;
  if (spec.depth < 0) return true;             // -1: todos os niveis abaixo da raiz
  return depth <= spec.depth;                  // niveis 1..depth (raiz so com include_self)
}

// Reconstrucao pre-order: visita o no, depois recursa nos filhos com profundidade + 1.
Expression rebuild_levels(const Expression& node, const LevelSpec& spec, long long depth,
                          const LevelVisitor& visit) {
  if (node.is_null()) return node;
  if (qualifies(spec, depth)) {
    const std::optional<Expression> replacement = visit(node, depth);
    if (replacement && *replacement != node) return *replacement;
  }
  auto shell = clone_scalars(node);
  for (const Expression& child : node.args())
    push_operand(shell, rebuild_levels(child, spec, depth + 1, visit), "rewrite_levels");
  return Expression(adopt(std::move(shell)));
}

}  // namespace

Expression rewrite_levels(const Expression& root, const LevelSpec& spec,
                          const LevelVisitor& visit) {
  return rebuild_levels(root, spec, 0, visit);
}

// Pos-ordem: filhos reescritos antes do no atual (LeftmostInnermost). Mesma regra de
// qualificacao/retorno de rebuild_levels; substituicao no no encerra ali (filhos ja tratados).
Expression rebuild_post(const Expression& node, const LevelSpec& spec, long long depth,
                        const PostLevelVisitor& visit) {
  if (node.is_null()) return node;
  auto shell = clone_scalars(node);
  for (const Expression& child : node.args())
    push_operand(shell, rebuild_post(child, spec, depth + 1, visit), "rewrite_postorder");
  Expression rebuilt(adopt(std::move(shell)));
  if (!qualifies(spec, depth)) return rebuilt;
  const std::optional<Expression> replacement = visit(rebuilt);
  return (replacement && *replacement != rebuilt) ? *replacement : rebuilt;
}

Expression rewrite_postorder(const Expression& root, const LevelSpec& spec,
                             const PostLevelVisitor& visit) {
  return rebuild_post(root, spec, 0, visit);
}

std::vector<const Node*> linear_index(const Expression& root) {
  std::vector<const Node*> out;
  if (root.is_null()) return out;
  out.push_back(root.node().get());
  for (const Expression& child : root.args()) {
    std::vector<const Node*> sub = linear_index(child);
    out.insert(out.end(), sub.begin(), sub.end());
  }
  return out;
}

}  // namespace symmath