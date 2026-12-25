// Definicoes do percorrido por niveis — ver internal/walk.hpp.
#include "internal/walk.hpp"

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"

namespace symmath {

namespace {

/**
 * @details Testa se uma profundidade qualifica sob o LevelSpec (cumulativo 1..depth; raiz só com include_self).
 * @return Verdadeiro quando a profundidade está no intervalo do spec.
 */
bool qualifies(const LevelSpec& spec, long long depth) {
  if (depth == 0) return spec.include_self;
  if (spec.depth < 0) return true;             // -1: todos os niveis abaixo da raiz
  return depth <= spec.depth;                  // niveis 1..depth (raiz so com include_self)
}

/**
 * @details Reconstrói a árvore em pré-ordem, visitando o nó antes dos filhos e parando a ramificação quando uma substituição ocorre.
 * @param depth Profundidade do nó atual (raiz = 0).
 * @return Nó reescrito e filhos reconstruídos.
 */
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

/**
 * @details Reescreve os nós que qualificam sob o LevelSpec em pré-ordem, reconstruindo a árvore.
 * @param spec Especificação de níveis (profundidade e inclusão da raiz).
 * @param visit Chamável aplicado a cada nó qualificado; std::nullopt mantém o nó original.
 * @return Árvore reescrita (nova, mesmo conteúdo quando nada qualifica).
 */
Expression rewrite_levels(const Expression& root, const LevelSpec& spec,
                          const LevelVisitor& visit) {
  return rebuild_levels(root, spec, 0, visit);
}

/**
 * @details Reconstrói a árvore em pós-ordem, reescrevendo os filhos antes de visitar o nó atual.
 * @param depth Profundidade do nó atual (raiz = 0).
 * @return Nó reescrito com filhos já tratados.
 */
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

/**
 * @details Reescreve os nós que qualificam sob o LevelSpec em pós-ordem, filhos antes do nó atual.
 * @param spec Especificação de níveis (profundidade e inclusão da raiz).
 * @param visit Chamável aplicado a cada nó qualificado; std::nullopt mantém o nó original.
 * @return Árvore reescrita (nova, mesmo conteúdo quando nada qualifica).
 */
Expression rewrite_postorder(const Expression& root, const LevelSpec& spec,
                             const PostLevelVisitor& visit) {
  return rebuild_post(root, spec, 0, visit);
}

/**
 * @details Lista os ponteiros de nós da árvore em ordem pré-ordem.
 * @return Índices lineares dos nós, raiz primeiro, filhos em ordem de aparecimento.
 */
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

/**
 * @details Testa se uma forma já aparece numa lista de formas por igualdade estrutural.
 * @return Verdadeiro quando algum elemento é igual a `form`.
 */
bool form_seen(const std::vector<Expression>& seen, const Expression& form) {
  return std::any_of(seen.begin(), seen.end(),
                     [&](const Expression& known) { return known == form; });
}

}  // namespace symmath
