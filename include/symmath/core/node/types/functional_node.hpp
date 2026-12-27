// FunctionalNodeType — família Functional (docs/nodes.md §1–§2). Todos
// mapeiam NodeTypes reais do núcleo.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

namespace symmath {

enum class FunctionalNodeType {
  Fn,
  Lambda,
  Apply,
  Count  // sentinela: nunca instancia um nó
};

/// Identidade (família Functional + subtipo) de um subtipo da família Functional.
constexpr NodeIdentity identity_of(FunctionalNodeType subtype) {
  return NodeIdentity{NodeFamily::Functional, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
