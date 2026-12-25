#pragma once
// simplify_candidate.hpp — despachante de candidatas do simplify: recursão
// bottom-up + despacho ordenado por família de regra (complex, exp, power,
// valores especiais, re-expansão, colapso de quadrados). Extraído de
// trig_identities.cpp; o nome trig_id_candidate é mantido (entry point).
#include <optional>

#include "internal/poly_canon.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Devolve a candidata menor para simplificação de uma expressão, ou std::nullopt quando nenhuma regra redutora se aplica.
 * @param expression Expressão a avaliar.
 * @param budget Orçamento consumido pela recursão e pelas regras.
 */
std::optional<Expression> trig_id_candidate(const Expression& expression, CanonBudget& budget);

}  // namespace symmath
