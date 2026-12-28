// AtomicNodeType — família Atomic (docs/nodes.md §1–§2). Ambos mapeiam
// NodeTypes reais do núcleo.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

#include <optional>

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

/// Versao sem-trap de identity_of: devolve a identidade apenas para
/// subtipos reais. Count (sentinela) e valores fora do enumerador
/// devolvem nullopt em vez de fabricar uma identidade invalida.
/// identity_of permanece inalterado (unchecked) para compatibilidade.
constexpr std::optional<NodeIdentity> try_identity_of(AtomicNodeType subtype) {
  if (static_cast<std::uint16_t>(subtype) >=
      static_cast<std::uint16_t>(AtomicNodeType::Count))
    return std::nullopt;
  return NodeIdentity{NodeFamily::Atomic, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
