// Registro central de introspeção de nós (docs/nodes_passo2.md §4).
//
// Um único lugar para identidade + nome canônico + propriedades + reserva de
// cada NodeIdentity. Descritores NÃO carregam regras de algoritmo
// (diferenciação/integração/expansão/substituição/avaliação): essas políticas
// pertencem aos subsistemas. O registro é derivado dos enums de família
// existentes + node_identity_name/getNodeProperties — sem segunda tabela de
// nomes/propriedades para divergir.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/node/node_properties.hpp"

#include <string_view>
#include <vector>

namespace symmath {

struct NodeDescriptor {
  NodeIdentity identity;      // família + subtipo (identidade completa)
  std::string_view name;      // nome canônico estável "familia.subtipo"
  NodeProperty properties;    // tabela central de NodeProperties
  bool reserved = false;      // conhecido/nomeado, sem construtor real
};

/**
 * @details Consulta o descritor de uma identidade.
 * @param identity Identidade consultada.
 * @return Ponteiro para o descritor quando a identidade é válida (inclui
 *         reservados); nullptr para família/subtipo fora do enum.
 */
SYMMATH_API const NodeDescriptor* describe(NodeIdentity identity);

/**
 * @details Lista todos os descritores registrados, em ordem de família/subtipo.
 * @return Ponteiros para os descritores estáticos, sem duplicatas.
 */
SYMMATH_API std::vector<const NodeDescriptor*> all_node_descriptors();

/**
 * @details Verifica apenas invariantes UNIVERSAIS de propriedades (docs/nodes_passo2.md §5.5):
 *          reservados/inválidos têm None; Numeric/HoldsArguments/HasBoundVars/HasChildren
 *          e Commutative/Associative respeitam as fronteiras estruturais fixas.
 *          Não codifica exigências contextuais (ex.: avaliabilidade por instância).
 * @param identity Identidade consultada.
 * @param properties Propriedades a verificar.
 * @return true quando as propriedades respeitam as invariantes universais.
 */
SYMMATH_API bool is_valid_properties(NodeIdentity identity, NodeProperty properties);

}  // namespace symmath
