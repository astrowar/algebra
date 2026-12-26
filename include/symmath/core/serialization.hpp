// Serialização estrutural validada (docs/nodes_passo2.md §12).
//
// Formato texto próprio, prefixado e baseado em nomes estáveis de
// NodeDescriptor ("familia.subtipo"), nunca em valores numéricos de enums —
// um novo enumerador não invalida documentos antigos. Cada nó serializa
// como `nome [payload] (filhos...)`; payloads discriminantes (valor,
// espécie, RelationKind, booleano, identidade de Fn) viajam explicitamente.
// Desserializar valida identidade (construtível), payload e invariantes
// antes de publicar; entrada corrompida devolve nullopt, nunca trap.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace symmath {

/**
 * @details Serializa uma expressão para o formato estrutural da biblioteca.
 * @param expression Expressão a serializar; expressão nula vira "null".
 * @return Texto estrutural determinístico (round-trip via deserialize_expression).
 */
SYMMATH_API std::string serialize_expression(const Expression& expression);

/**
 * @details Desserializa texto produzido por serialize_expression.
 * @param text Texto a decodificar.
 * @return Expressão reconstruída, ou nullopt quando identidade/payload/
 *         aridade estão ausentes, desconhecidos ou incompatíveis.
 */
SYMMATH_API std::optional<Expression> deserialize_expression(std::string_view text);

}  // namespace symmath
