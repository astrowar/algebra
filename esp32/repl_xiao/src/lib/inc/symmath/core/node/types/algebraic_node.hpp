// AlgebraicNodeType — família Algebraic (docs/nodes.md §1–§2). Todos
// mapeiam NodeTypes reais do núcleo.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

#include <optional>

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

/// Versao sem-trap de identity_of: devolve a identidade apenas para
/// subtipos reais. Count (sentinela) e valores fora do enumerador
/// devolvem nullopt em vez de fabricar uma identidade invalida.
/// identity_of permanece inalterado (unchecked) para compatibilidade.
constexpr std::optional<NodeIdentity> try_identity_of(AlgebraicNodeType subtype) {
  if (static_cast<std::uint16_t>(subtype) >=
      static_cast<std::uint16_t>(AlgebraicNodeType::Count))
    return std::nullopt;
  return NodeIdentity{NodeFamily::Algebraic, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
