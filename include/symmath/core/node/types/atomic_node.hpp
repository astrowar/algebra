// AtomicNodeType — família Atomic (docs/nodes.md §1–§2). Ambos mapeiam
// NodeTypes reais do núcleo.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

namespace symmath {

enum class AtomicNodeType {
  Symbol,
  Constant,
  Count  // sentinela: nunca instancia um nó
};

/// Identidade (família Atomic + subtipo) de um subtipo da família Atomic.
constexpr NodeIdentity identity_of(AtomicNodeType subtype) {
  return NodeIdentity{NodeFamily::Atomic, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
