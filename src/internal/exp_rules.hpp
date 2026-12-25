#pragma once
// exp_rules.hpp — produto/potência de exp: e^u·e^v = e^(u+v) e (e^u)^r = e^(u·r),
// válidas em todo C (incondicionais). Extraído de trig_identities.cpp.
#include <optional>

#include "internal/poly_canon.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Funde todos os fatores exponenciais de um produto em uma única exponencial.
 * @param node Nó Mul a avaliar.
 * @param budget Orçamento consumido pela fusão.
 * @return Produto com os expoentes somados, ou std::nullopt quando há menos de dois fatores exp ou o orçamento se esgota.
 */
std::optional<Expression> exp_product_rule(const Expression& node, CanonBudget& budget);
/**
 * @details Reescreve (e^t)^r como e^(r·t) quando a forma e as hipóteses permitem.
 * @param node Nó Pow a avaliar.
 * @param assumptions Hipóteses de realidade de t, exigidas para expoente não inteiro.
 * @param budget Orçamento consumido pela reescrita.
 * @return Exponencial reescrita, ou std::nullopt fora da forma ou sem a hipótese necessária.
 */
std::optional<Expression> exp_power_rule(const Expression& node,
                                         const Assumptions& assumptions, CanonBudget& budget);

}  // namespace symmath
