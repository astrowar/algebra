#pragma once
// square_collapse.hpp — colapso de pares de quadrados: sin²+cos²=1,
// sinh²−cosh²=−1 (coeficientes unitários). Extraído de trig_identities.cpp;
// usado pelo despachante de candidatas do simplify.
#include <optional>
#include <vector>

#include "internal/poly_canon.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Colapsa pares sin²/cos² e sinh²/cosh² em um vetor de termos, preservando a ordem dos demais.
 * @return Novo vetor de termos, ou std::nullopt se nenhum par colapsou.
 */
std::optional<std::vector<Expression>> collapse_terms(std::vector<Expression> terms,
                                                      CanonBudget& budget);

}  // namespace symmath
