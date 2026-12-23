// Definicoes do percorrido por niveis — ver internal/walk.hpp.
#include "internal/walk.hpp"

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"

namespace symmath {

namespace {

// Qualificação CUMULATIVA dos níveis (1..depth; raiz só com include_self) — porém atenção: a
// aplicação NÃO é a semântica wolframiana de Apply[f, expr, {n}] em cadeias. A autoridade é o
// early-return logo abaixo (rebuild_levels: "se replacement retorna, NÃO desce", walk.cpp l.~24):
// o primeiro nó qualifying trocado ENCERRA aquela ramificação, então ancestrais trocados ENGOLEM
// descendentes e, em cadeias, at_depth(k>=1) COLAPSA no comportamento de first_level/first-hit
// (medição pinada: tests/engine_rewriting_test.cpp, cenário ANCESTRAL-BLOCK).
// Para atingir um nível profundo isoladamente use replace_part (índice linear pré-order).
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
  std::vector<Expression> children;
  for (std::size_t i = 0; i < ast_arg_count(node); ++i)
    children.push_back(rebuild_levels(ast_arg_at(node, i), spec, depth + 1, visit));
  return Expression(rebuild_node(node, children, "rewrite_levels"));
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
  std::vector<Expression> children;
  for (std::size_t i = 0; i < ast_arg_count(node); ++i)
    children.push_back(rebuild_post(ast_arg_at(node, i), spec, depth + 1, visit));
  Expression rebuilt(rebuild_node(node, children, "rewrite_postorder"));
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
  for (std::size_t i = 0; i < ast_arg_count(root); ++i) {
    std::vector<const Node*> sub = linear_index(ast_arg_at(root, i));
    out.insert(out.end(), sub.begin(), sub.end());
  }
  return out;
}


// --- corpos inline extraídos do header (declarações ficam no .hpp) ---

bool form_seen(const std::vector<Expression>& seen, const Expression& form) {
  return std::any_of(seen.begin(), seen.end(),
                     [&](const Expression& known) { return known == form; });
}

}  // namespace symmath