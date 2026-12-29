// EvaluationNodeType — família Evaluation (docs/nodes.md §1–§2). Todos
// mapeiam NodeTypes reais do núcleo.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

#include <optional>

namespace symmath {

enum class EvaluationNodeType {
  Hold,
  Inactive,
  Count  // sentinela: nunca instancia um nó
};

/// Identidade (família Evaluation + subtipo) de um subtipo da família Evaluation.
constexpr NodeIdentity identity_of(EvaluationNodeType subtype) {
  return NodeIdentity{NodeFamily::Evaluation, static_cast<std::uint16_t>(subtype)};
}

/// Versao sem-trap de identity_of: devolve a identidade apenas para
/// subtipos reais. Count (sentinela) e valores fora do enumerador
/// devolvem nullopt em vez de fabricar uma identidade invalida.
/// identity_of permanece inalterado (unchecked) para compatibilidade.
constexpr std::optional<NodeIdentity> try_identity_of(EvaluationNodeType subtype) {
  if (static_cast<std::uint16_t>(subtype) >=
      static_cast<std::uint16_t>(EvaluationNodeType::Count))
    return std::nullopt;
  return NodeIdentity{NodeFamily::Evaluation, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
