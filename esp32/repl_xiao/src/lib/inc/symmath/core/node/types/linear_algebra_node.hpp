// LinearAlgebraNodeType — família LinearAlgebra (docs/nodes.md §1–§2, §6).
//
// Matrix é nó real (matrix_node, linalg/matrix.hpp). Determinant/Transpose/
// Inverse/Trace permanecem funções aplicadas a matrizes, como o documento
// recomenda. Tensor segue RESERVADO (candidato futuro).
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

#include <optional>

namespace symmath {

enum class LinearAlgebraNodeType {
  Matrix,  // matrix_node (linalg/matrix.hpp)
  Tensor,  // RESERVADO: candidato futuro
  Count  // sentinela: nunca instancia um nó
};

/// Identidade (família LinearAlgebra + subtipo) de um subtipo da família LinearAlgebra.
constexpr NodeIdentity identity_of(LinearAlgebraNodeType subtype) {
  return NodeIdentity{NodeFamily::LinearAlgebra, static_cast<std::uint16_t>(subtype)};
}

/// Versao sem-trap de identity_of: devolve a identidade apenas para
/// subtipos construtiveis. Count, valores fora do enumerador e o
/// subtipo reservado Tensor devolvem nullopt em vez de fabricar
/// uma identidade invalida/reservada. identity_of permanece inalterado
/// para quem precisa nomear a identidade reservada.
constexpr std::optional<NodeIdentity> try_identity_of(LinearAlgebraNodeType subtype) {
  if (static_cast<std::uint16_t>(subtype) >=
      static_cast<std::uint16_t>(LinearAlgebraNodeType::Count))
    return std::nullopt;
  if (subtype == LinearAlgebraNodeType::Tensor) return std::nullopt;
  return NodeIdentity{NodeFamily::LinearAlgebra, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath
