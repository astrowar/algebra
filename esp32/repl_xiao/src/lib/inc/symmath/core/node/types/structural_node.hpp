// StructuralNodeType — família Structural (docs/nodes.md §1–§2). Ambos
// mapeiam NodeTypes reais do núcleo.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

#include <optional>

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

/// Versao sem-trap de identity_of: devolve a identidade apenas para
/// subtipos reais. Count (sentinela) e valores fora do enumerador
/// devolvem nullopt em vez de fabricar uma identidade invalida.
/// identity_of permanece inalterado (unchecked) para compatibilidade.
constexpr std::optional<NodeIdentity> try_identity_of(StructuralNodeType subtype) {
  if (static_cast<std::uint16_t>(subtype) >=
      static_cast<std::uint16_t>(StructuralNodeType::Count))
    return std::nullopt;
  return NodeIdentity{NodeFamily::Structural, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
