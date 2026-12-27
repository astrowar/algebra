// Propriedades intrínsecas por identidade de nó — segunda camada da
// arquitetura de nós (docs/nodes.md §5). NodeIdentity identifica a estrutura
// matemática; NodeProperty descreve características estáveis dela. Políticas
// de traversal de cada algoritmo (simplify/expand/differentiate/substitute/
// evaluate) NÃO vivem aqui: dependem da operação, não do tipo.
//
// A chave é NodeIdentity (família + subtipo). Subtipos reservados (sem
// construtor real — Quantum, Numeric::SpecialFunction) têm
// NodeProperty::None: nenhuma propriedade presumida.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/node/node_identity.hpp"

#include <cstdint>

namespace symmath {

// Flags intrínsecas e estáveis por identidade. "Depende dos operandos/domínio"
// vira AUSÊNCIA de flag — nunca atribuição presumida (docs/nodes.md §5):
// só Add é Commutative (Mul depende dos operandos: operadores não
// comutativos). Evaluatable: uma passada de avaliação pode inspecionar o
// payload/filhos do nó. Hold (segura argumentos), Inactive (nunca executado)
// e Lambda (definição, não valor) ficam fora; as decisões de traversal de
// cada algoritmo seguem próprias.
enum class NodeProperty : std::uint32_t {
  None = 0,
  Commutative = 1u << 0,
  Associative = 1u << 1,
  HasChildren = 1u << 2,
  HasBoundVars = 1u << 3,
  HoldsArguments = 1u << 4,
  Numeric = 1u << 5,
  Evaluatable = 1u << 6,
};

constexpr NodeProperty operator|(NodeProperty lhs, NodeProperty rhs) {
  return static_cast<NodeProperty>(static_cast<std::uint32_t>(lhs) |
                                   static_cast<std::uint32_t>(rhs));
}

/// Intersecção (AND) de dois conjuntos de propriedades de nó.
constexpr NodeProperty operator&(NodeProperty lhs, NodeProperty rhs) {
  return static_cast<NodeProperty>(static_cast<std::uint32_t>(lhs) &
                                   static_cast<std::uint32_t>(rhs));
}

/**
 * @details Retorna o conjunto de propriedades de uma identidade na tabela
 *          central.
 * @param identity Identidade consultada.
 * @return Flags combinadas; NodeProperty::None para identidade inválida,
 *         reservada ou fora do enum.
 */
SYMMATH_API NodeProperty getNodeProperties(NodeIdentity identity);

/**
 * @details Testa se uma identidade possui uma propriedade intrínseca.
 * @param identity Identidade consultada.
 * @param property Propriedade consultada.
 * @return true apenas quando a flag está presente na tabela central.
 * @note hasProperty(id, NodeProperty::None) é sempre false.
 */
SYMMATH_API bool hasProperty(NodeIdentity identity, NodeProperty property);

}  // namespace symmath
