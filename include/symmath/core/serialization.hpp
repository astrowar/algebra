// Serialização estrutural validada (docs/nodes_passo2.md §12).
//
// Formato texto próprio, prefixado e baseado em nomes estáveis de
// NodeDescriptor ("familia.subtipo"), nunca em valores numéricos de enums —
// um novo enumerador não invalida documentos antigos. Cada nó serializa
// como `nome [payload] (filhos...)`; payloads discriminantes (valor,
// espécie, RelationKind, booleano, identidade de Fn) viajam explicitamente.
// Desserializar valida identidade (construtível), payload e invariantes
// antes de publicar; entrada corrompida devolve nullopt, nunca trap.
//
// [§42 S-04/T-08] `deserialize_report()` é a face rica deste limite:
// carrega `value` (std::optional<Expression>), `refusal` tipado
// (DeserializationRefusal) e o `FailureKind` correspondente, sob um
// orçamento de profundidade explícito. `deserialize_expression()` é a
// projeção legada sobre ela (só o `.value`) — comportamento inalterado.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

#include <cstddef>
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

// Motivos de recusa de deserialize_report(). APPEND-ONLY: os ordinais
// 0..4 são estáveis; novos motivos só entram no fim.
//   None          — decodificação concluída (value presente).
//   DepthBudget   — aninhamento acima do orçamento de profundidade efetivo.
//   UnknownIdentity — família/subtipo desconhecidos, ou identidade conhecida
//                    mas não construtível (reservada: Quantum, Tensor,
//                    SpecialFunction) — nunca é fabricada.
//   BadPayload    — payload ausente/incompatível, token truncado, lixo
//                    trailing ou qualquer outro defeito de forma textual.
//   Arity         — estrutura de filhos inválida: '(' ausente, lista
//                    não fechada, filho nulo, ou invariante de aridade
//                    violada após a construção.
enum class DeserializationRefusal {
  None,
  DepthBudget,
  UnknownIdentity,
  BadPayload,
  Arity
};

/**
 * @details Retorna o nome diagnóstico de um DeserializationRefusal.
 * @param refusal Motivo consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* deserialization_refusal_name(DeserializationRefusal refusal);

/**
 * @details Mapeia um DeserializationRefusal para o FailureKind canônico.
 * @param refusal Motivo consultado.
 * @return FailureKind correspondente: None -> None; DepthBudget ->
 *         BudgetExhausted; UnknownIdentity/BadPayload/Arity -> InvalidArgument.
 */
SYMMATH_API FailureKind deserialization_refusal_failure_kind(DeserializationRefusal refusal);

// Orçamento de deserialize_report(). `max_depth` é o teto de aninhamento
// (níveis de parse_node, mesmo critério histórico `depth > teto`).
// 0 (padrão) usa o teto auditado de construção da AST
// (internal::stack_budget_max_depth()). Um valor positivo só pode
// APERTAR o teto: o efetivo é min(max_depth, teto auditado) — um
// orçamento maior nunca afrouxa a proteção de pilha; `budget_used` no
// resultado reporta o teto que de fato se aplicou.
struct DeserializeBudget {
  std::size_t max_depth = 0;
};

// Resultado rico de deserialize_report() (S-04/T-08). Invariante:
// value presente <=> refusal == None <=> failure == None <=> reason ==
// nullptr. Em recusa, value é std::nullopt e refusal/reason nomeiam o
// motivo — a ausência anônima do optional legado não se perde aqui,
// ela é classificada. `budget` ecoa o orçamento efetivo aplicado.
struct DeserializeResult {
  std::optional<Expression> value;
  DeserializationRefusal refusal = DeserializationRefusal::None;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  DeserializeBudget budget;  // orçamento efetivo (após resolver 0 / min())
  /**
   * @details Testa se a decodificação foi aceita.
   * @return true quando value está presente e refusal é None.
   */
  bool accepted() const { return refusal == DeserializationRefusal::None && value.has_value(); }
  /**
   * @details Testa se a decodificação foi recusada.
   * @return true quando refusal não é None.
   */
  bool refused() const { return refusal != DeserializationRefusal::None; }
};

/**
 * @details Desserializa texto produzido por serialize_expression, com
 *          recusa tipada e orçamento de profundidade explícito.
 * @param text Texto a decodificar.
 * @param budget Orçamento de aninhamento; 0 usa o teto auditado da AST.
 * @return DeserializeResult com a expressão reconstruída, ou motivo
 *         nomeado (refusal + FailureKind + reason) quando identidade,
 *         payload ou aridade estão ausentes, desconhecidos ou
 *         incompatíveis. Nunca trap.
 */
SYMMATH_API DeserializeResult deserialize_report(std::string_view text,
                                                  DeserializeBudget budget = DeserializeBudget{});

/**
 * @details Desserializa texto produzido por serialize_expression.
 * @param text Texto a decodificar.
 * @return Expressão reconstruída, ou nullopt quando identidade/payload/
 *         aridade estão ausentes, desconhecidos ou incompatíveis.
 * @note Projeção legada de deserialize_report(): devolve só o `.value`;
 *       para o motivo da recusa e o orçamento, use deserialize_report().
 */
SYMMATH_API std::optional<Expression> deserialize_expression(std::string_view text);

}  // namespace symmath
