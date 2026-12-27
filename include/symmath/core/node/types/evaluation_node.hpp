// EvaluationNodeType — família Evaluation (docs/nodes.md §1–§2). Todos
// mapeiam NodeTypes reais do núcleo.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

namespace symmath {

enum class EvaluationNodeType {
  Hold,
  Inactive,
  Count  // sentinela: nunca instancia um nó
};

/// Identidade (família Evaluation + subtipo) de um subtipo da família Evaluation.
constexpr NodeIdentity identity_of(EvaluationNodeType subtype) {
  return NodeIdentity{NodeFamily::Evaluation, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
