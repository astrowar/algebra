// LogicNodeType — família Logic (docs/nodes.md §1–§2, §6).
//
// Nós reais: Relation/LogicalOp via cond_* e Boolean via boolean_literal
// (core/expression.hpp); payload RelationKind no nó.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

#include <optional>

namespace symmath {

enum class LogicNodeType {
  Boolean,    // boolean_literal
  Relation,   // cond_equal/cond_less/... (payload RelationKind)
  LogicalOp,  // cond_and/cond_or/cond_not
  Count  // sentinela: nunca instancia um nó
};

/// Identidade (família Logic + subtipo) de um subtipo da família Logic.
constexpr NodeIdentity identity_of(LogicNodeType subtype) {
  return NodeIdentity{NodeFamily::Logic, static_cast<std::uint16_t>(subtype)};
}

/// Versao sem-trap de identity_of: devolve a identidade apenas para
/// subtipos reais. Count (sentinela) e valores fora do enumerador
/// devolvem nullopt em vez de fabricar uma identidade invalida.
/// identity_of permanece inalterado (unchecked) para compatibilidade.
constexpr std::optional<NodeIdentity> try_identity_of(LogicNodeType subtype) {
  if (static_cast<std::uint16_t>(subtype) >=
      static_cast<std::uint16_t>(LogicNodeType::Count))
    return std::nullopt;
  return NodeIdentity{NodeFamily::Logic, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
