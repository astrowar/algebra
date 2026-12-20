#pragma once
// conditional_rules.hpp — regras de identidade sob hypotheses (domínio, log,
// composições função∘inversa). Extraído de trig_identities.cpp: não são
// identidades trigonométricas incondicionais.
#include <optional>

#include "internal/poly_canon.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

// log(a^r) = r·log a / log(a*b...) = Σ log(fator) — exige positive nas bases.
std::optional<Expression> log_decomposition(const Expression& argument,
                                            const Assumptions& assumptions,
                                            CanonBudget& budget);
// Composições função∘inversa no ramo principal (intervalos abertos).
std::optional<Expression> inverse_composition_rule(const Expression& node,
                                                   const Assumptions& assumptions);
// Despacho sob hypotheses (log + composições), chamado por trig_id_node_rule.
std::optional<Expression> conditional_rule(const Expression& node,
                                           const Assumptions& assumptions);

}  // namespace symmath
