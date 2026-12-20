#pragma once
// exp_rules.hpp — produto/potência de exp: e^u·e^v = e^(u+v) e (e^u)^r = e^(u·r),
// válidas em todo C (incondicionais). Extraído de trig_identities.cpp.
#include <optional>

#include "internal/poly_canon.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

std::optional<Expression> exp_product_rule(const Expression& node, CanonBudget& budget);
std::optional<Expression> exp_power_rule(const Expression& node,
                                         const Assumptions& assumptions, CanonBudget& budget);

}  // namespace symmath
