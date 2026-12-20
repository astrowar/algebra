#pragma once
// special_values.hpp — valores especiais exatos de Fn (sin(0), exp(0), π, inversas,
// ±infinito): candidatas REDUTORAS de simplify e de trig_id_node_rule.
// Extraído de trig_identities.cpp (não são identidades trigonométricas em geral).
#include <optional>

#include "symmath/core/expression.hpp"

namespace symmath {

std::optional<Expression> special_value_rule(const Expression& node);
std::optional<Expression> pi_special_value_rule(const Expression& node);
std::optional<Expression> inverse_value_rule(const Expression& node);
std::optional<Expression> extended_value_rule(const Expression& node);
std::optional<Expression> inverse_rule(const Expression& node);

}  // namespace symmath
