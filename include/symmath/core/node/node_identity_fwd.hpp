// NodeIdentity — identidade universal composta (docs/nodes.md §3).
//
// Declaração mínima (struct + igualdade/hash) para os headers de família;
// a conversão validada NodeIdentity <-> NodeIdentity vive em node_identity.hpp
// (inclui expression.hpp e, por isso, não pode ser incluída pelos tipos).
#pragma once
#include "symmath/core/node/node_family.hpp"

#include <cstdint>
#include <functional>

namespace symmath {

struct NodeIdentity {
  NodeFamily family = NodeFamily::Numeric;
  std::uint16_t subtype = 0;

  /// Igualdade por família e subtipo (a identidade completa, nunca só o ordinal).
  constexpr bool operator==(const NodeIdentity& other) const = default;
  // Ordem total canonica: familia primeiro, depois subtipo — nunca o subtipo sozinho.
  constexpr auto operator<=>(const NodeIdentity& other) const = default;
};

}  // namespace symmath

namespace std {

template <>
struct hash<symmath::NodeIdentity> {
  std::size_t operator()(const symmath::NodeIdentity& identity) const noexcept {
    // Família e subtipo em faixas disjuntas: sem colisão estrutural entre
    // famílias distintas com o mesmo ordinal de subtipo.
    return std::hash<std::uint32_t>{}((static_cast<std::uint32_t>(identity.family) << 16u) |
                                      static_cast<std::uint32_t>(identity.subtype));
  }
};

}  // namespace std
