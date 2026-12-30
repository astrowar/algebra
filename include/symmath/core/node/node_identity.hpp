// Camada de consulta sobre NodeIdentity (docs/nodes.md §3, §8).
//
// Node::type já é NodeIdentity: esta camada não converte mais de NodeIdentity
// (removido). Ela expõe nomes, contagens e projeções família/subtipo para
// despacho e diagnóstico. A validação de faixa vive aqui (node_identity_count),
// nunca em static_cast presumido.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression&
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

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

/**
 * @details Valida uma família: deve ser uma das dez famílias reais, nunca a
 *          sentinela Count nem um valor fora do enumerador (docs/nodes_passo2.md §3.1).
 * @param family Família consultada.
 * @return true apenas para uma família real.
 */
SYMMATH_API bool is_valid_family(NodeFamily family);

/**
 * @details Valida um subtipo dentro da sua família: deve ser um enumerador real
 *          da família (subtipo < Count da família), nunca a sentinela Count nem
 *          um valor extremo fora do enum (docs/nodes_passo2.md §3.2).
 * @param family Família do subtipo.
 * @param subtype Subtipo consultado.
 * @return true apenas para um subtipo real da família.
 */
SYMMATH_API bool is_valid_subtype(NodeFamily family, std::uint16_t subtype);

/**
 * @details Valida uma identidade completa: família válida e subtipo válido para
 *          ela (docs/nodes_passo2.md §3.3). Reservados (Quantum, Tensor,
 *          SpecialFunction) são identidades VÁLIDAS mas não construtíveis —
 *          ver is_constructible_identity.
 * @param identity Identidade consultada.
 * @return true apenas para família+subtipo reais.
 */
SYMMATH_API bool is_valid(NodeIdentity identity);

/**
 * @details Indica identidade reservada: conhecida e nomeada, mas sem construtor
 *          real (Quantum inteira, LinearAlgebra::Tensor, Numeric::SpecialFunction).
 * @param identity Identidade consultada.
 * @return true apenas para subtipos reservados de famílias válidas.
 */
SYMMATH_API bool is_reserved_identity(NodeIdentity identity);

/**
 * @details Indica identidade construtível: válida e não reservada.
 * @param identity Identidade consultada.
 * @return true apenas para identidades com construtor real.
 */
SYMMATH_API bool is_constructible_identity(NodeIdentity identity);

}  // namespace symmath
