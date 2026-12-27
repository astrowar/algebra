// StructuralNodeType — família Structural (docs/nodes.md §1–§2). Ambos
// mapeiam NodeTypes reais do núcleo.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

namespace symmath {

enum class StructuralNodeType {
  List,
  Piecewise,
  Count  // sentinela: nunca instancia um nó
};

/// Identidade (família Structural + subtipo) de um subtipo da família Structural.
constexpr NodeIdentity identity_of(StructuralNodeType subtype) {
  return NodeIdentity{NodeFamily::Structural, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
