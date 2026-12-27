// AlgebraicNodeType — família Algebraic (docs/nodes.md §1–§2). Todos
// mapeiam NodeTypes reais do núcleo.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

namespace symmath {

enum class AlgebraicNodeType {
  Add,
  Mul,
  Pow,
  RootOf,
  Count  // sentinela: nunca instancia um nó
};

/// Identidade (família Algebraic + subtipo) de um subtipo da família Algebraic.
constexpr NodeIdentity identity_of(AlgebraicNodeType subtype) {
  return NodeIdentity{NodeFamily::Algebraic, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
