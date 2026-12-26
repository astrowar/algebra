// Camada de consulta sobre NodeIdentity (docs/nodes.md §3, §8).
//
// Node::type já é NodeIdentity: esta camada não converte mais de NodeIdentity
// (removido). Ela expõe nomes, contagens e projeções família/subtipo para
// despacho e diagnóstico. A validação de faixa vive aqui (node_identity_count),
// nunca em static_cast presumido.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"

#include <cstddef>
#include <string>
#include <string_view>

namespace symmath {

/**
 * @details Retorna a família do nó de uma expressão.
 * @param expression Expressão consultada.
 * @return Família do nó.
 * @note Expressão nula recusa via trap (mesmo contrato de Expression::type()).
 */
SYMMATH_API NodeFamily family_of(const Expression& expression);

/**
 * @details Retorna a quantidade de enumeradores da família, incluindo a
 *          sentinela Count do enum da família.
 * @param family Família consultada.
 * @return Quantidade de enumeradores; 0 para família fora do enum.
 */
SYMMATH_API std::size_t node_identity_count(NodeFamily family);

/**
 * @details Retorna o nome diagnóstico de uma família.
 * @param family Família consultada.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* node_family_name(NodeFamily family);

/**
 * @details Retorna o nome diagnóstico do subtipo de uma identidade.
 * @param identity Identidade consultada.
 * @return Literal ASCII; "?" para família/subtipo fora do enum.
 */
SYMMATH_API std::string_view node_subtype_name(NodeIdentity identity);

/**
 * @details Retorna o nome diagnóstico composto "familia.subtipo".
 * @param identity Identidade consultada.
 * @return "familia.subtipo"; "?" para identidade inválida.
 */
SYMMATH_API std::string node_identity_name(NodeIdentity identity);

}  // namespace symmath
