// [FACADE — dono canônico de número operável] ver docs/api_map.md + docs/numeric_architecture_adaptation.md.
// Guarda-chuva público: a CLASSE NumericValue vive em numeric_facade.hpp (sem dependência da AST —
// o Node a guarda na união desde [F6]); este header acrescenta as BORDAS AST↔facade.
#pragma once

#include "symmath/core/numeric_facade.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

/* [F1/ROLLOUT] Borda AST↔facade nas DUAS direções, com recusa NOMEADA em cada ausência:
 *   * Expressão → facade: só nós Racional (dentro de long long) e Numeric entram; símbolo,
 *     constante (pi/e/i), estendido e qualquer forma composta são RECUSADOS com motivo —
 *     coerente com numv(pi) recusar hoje: constante simbólica NÃO dobra em número sem prova;
 *   * facade → Expressão: Integer/Rational voltam por number()/rational() (exatos); MachineReal
 *     volta rotulado ~ via approximate() (D29); racional fora de long long é recusa nomeada,
 *     jamais truncamento. */
enum class NumericRefusal {
  Accepted,
  NaoNumerico,          // símbolo/forma composta/constante simbólica — não é literal numérico
  ForaDeLongLong,       // magnitude exata além do contrato nativo da facade
  Estendido             // ±∞/indeterminado: nunca disfarcado em double (§6 da spec)
};

/**
 * @details Retorna o nome diagnóstico de uma NumericRefusal.
 * @param refusal Motivo consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* numeric_refusal_name(NumericRefusal refusal);

struct NumericFromExpression {
  std::optional<NumericValue> value;
  NumericRefusal refusal = NumericRefusal::NaoNumerico;
};

/**
 * @details Converte uma expressão numérica para a facade, com recusa nomeada.
 * @param expression Expressão examinada.
 * @return Valor quando é Rational em alcance ou Numeric; motivo nomeado caso contrário.
 */
SYMMATH_API NumericFromExpression numeric_from_expression(const Expression& expression);

/**
 * @details Converte um valor da facade de volta para expressão.
 * @param value Valor da facade.
 * @return Expressão exata ou aproximada; nullopt quando o exato não cabe em long long.
 */
SYMMATH_API std::optional<Expression> expression_from_numeric(const NumericValue& value);

}  // namespace symmath