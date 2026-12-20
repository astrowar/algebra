// Percorrido por niveis compartilhado pela engine — unidade privada (nao e API publica).
//
// Regra unica de "onde aplicar" (LevelSpec) para replace_all, replace_at_levels, apply_at_levels,
// map/apply em composition e o motor de transform: cada modulo tinha a sua nocao de nivel; agora
// a traversal vive aqui uma vez, com reconstrucao da AST sem aliasing. Consumidores:
// engine-rewriting (patterns.cpp) e engine-runtime (composition/traversal/rules), ambos via
// include deste header — nenhuma duplicacao de walker entre os dois modulos.
#pragma once

#include <functional>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#include "internal/node_build.hpp"  // rebuild_node (cópia fiel + depth-guard)
#include "symmath/core/expression.hpp"
#include "symmath/engine/traversal.hpp"

namespace symmath {

// Callback sobre cada no candidato (pre-order): recebe o no e sua profundidade (raiz = 0) e
// devolve a substituicao desejada, ou nullopt para manter o no original. O retorno nunca eh
// observado em lugar do arvore original: a funcao e pura e devolve uma arvore nova.
using LevelVisitor =
    std::function<std::optional<Expression>(const Expression&, long long depth)>;

// Reescreve os nos qualifying sob o LevelSpec e reconstrui a arvore. Sem qualificacoes, o
// resultado e estruturalmente igual a entrada (arvore NOVA, mesmo conteudo).
Expression rewrite_levels(const Expression& root, const LevelSpec& spec,
                          const LevelVisitor& visit);

// Variante POS-ORDER (adicao minima da fase engine-runtime): reescreve primeiro os filhos
// (niveis mais fundos) e so entao visita o no atual. Consumidor: EvaluationStrategy::
// LeftmostInnermost em definitions.cpp. A semantica de qualificacao e de retorno eh a mesma
// de rewrite_levels; o depth nao e exposto ao visit porque pos-ordem so interessa o proprio no.
using PostLevelVisitor = std::function<std::optional<Expression>(const Expression&)>;
Expression rewrite_postorder(const Expression& root, const LevelSpec& spec,
                             const PostLevelVisitor& visit);

// --- Walker pós-ordem genérico (dona única do padrão children -> rebuild -> node-rule) ---
// Antes: 5 trees em algebra/trigonometric.cpp, replace_deep em algebra/structural.cpp e
// vários walkers manuais repetiam esse laço (ver docs/audit_duplicidade_unificacao.md, F4).
// Semântica: filhos primeiro; reconstrói SÓ se algum filho mudou (rebuild_node, com depth-guard);
// on_node(base, ctx) pode devolver substituição (igualdade estrutural mantém a base).
// on_pre, quando presente, vê o nó CRU antes de descer: substituição diferente encerra a
// ramificação sem visitar filhos (ex.: casamento de replace_deep, half_angle_power).
// Ctx é estado mutável do chamador (ex.: Assumptions); a sobrecarga sem ctx usa um dummy.
namespace detail {

template <typename Ctx, typename NodeRule, typename PreRule>
Expression walk_postorder_impl(const Expression& root, Ctx& ctx, NodeRule& on_node,
                               PreRule& on_pre) {
  auto visit = [&](auto&& self, const Expression& node) -> Expression {
    if (node.is_null()) return node;
    if constexpr (!std::is_same_v<std::decay_t<PreRule>, std::nullptr_t>) {
      if (auto pre = on_pre(node, ctx); pre && *pre != node) return *pre;
    }
    std::vector<Expression> children;
    bool changed = false;
    for (const Expression& child : node.args()) {
      Expression next = self(self, child);
      changed = changed || next != child;
      children.push_back(std::move(next));
    }
    const Expression base =
        changed ? Expression(rebuild_node(node, children, "walk_postorder")) : node;
    if (auto replacement = on_node(base, ctx); replacement && *replacement != base)
      return *replacement;
    return base;
  };
  return visit(visit, root);
}

}  // namespace detail

template <typename Ctx, typename NodeRule, typename PreRule = std::nullptr_t>
Expression walk_postorder(const Expression& root, Ctx& ctx, NodeRule&& on_node,
                          PreRule&& on_pre = nullptr) {
  return detail::walk_postorder_impl(root, ctx, on_node, on_pre);
}

template <typename NodeRule, typename PreRule = std::nullptr_t>
Expression walk_postorder(const Expression& root, NodeRule&& on_node,
                          PreRule&& on_pre = nullptr) {
  int dummy = 0;
  return walk_postorder(root, dummy, std::forward<NodeRule>(on_node),
                        std::forward<PreRule>(on_pre));
}

//Indices lineares dos nos na ordem de percorrido (pre-order) — base de ReplacePart.
std::vector<const Node*> linear_index(const Expression& root);

}  // namespace symmath