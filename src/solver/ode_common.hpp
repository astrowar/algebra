// ode_common.hpp — helpers compartilhados pelas famílias de EDO exatas
// (src/solver/ode_exact.cpp e src/solver/ode_families.cpp).
//
// NAO e API publica. Antes estes dois helpers viviam como cópias idênticas
// nos dois TUs; a especialização por família deve viver nos chamadores, não
// em duplicatas do esqueleto comum.
#pragma once

#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"

namespace symmath {

// Derivada n-ésima iterada de `expression` em relação a `variable`.
inline Expression nth_derivative(const Expression& expression, const Expression& variable,
                                 long long order) {
  Expression current = expression;
  for (long long k = 0; k < order; ++k) current = differentiate(current, variable);
  return current;
}

// Um passo de integração "aceito": resolvido e com forma fechada ou condicional.
inline bool integrable_step(const IntegrationResult& step) {
  return step.resolved() &&
         (step.status == IntegrationStatus::Closed || step.status == IntegrationStatus::Conditional);
}

}  // namespace symmath
