// QuantumNodeType — família Quantum (docs/nodes.md §1–§2, §6).
//
// RESERVADO integralmente (prioridade média): nenhum tipo quântico é
// representado hoje. O enum existe para a família evoluir independentemente
// sem tocar o núcleo; node_type_of() devolve nullopt para todos.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

#include <optional>

namespace symmath {

enum class QuantumNodeType {
  Commutator,
  AntiCommutator,
  Adjoint,
  TensorProduct,
  Count  // sentinela: nunca instancia um nó
};

/// Identidade (família Quantum + subtipo) de um subtipo da família Quantum.
constexpr NodeIdentity identity_of(QuantumNodeType subtype) {
  return NodeIdentity{NodeFamily::Quantum, static_cast<std::uint16_t>(subtype)};
}

/// Versao sem-trap de identity_of: a familia inteira e reservada, logo
/// nenhum subtipo e construtivel — devolve sempre nullopt (Count e
/// valores fora do enumerador inclusive). identity_of segue existindo
/// para nomear identidades reservadas; use esta forma quando a presenca
/// de um valor deve significar "construtivel".
constexpr std::optional<NodeIdentity> try_identity_of(QuantumNodeType subtype) {
  (void)subtype;
  return std::nullopt;
}

}  // namespace symmath
