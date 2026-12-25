#pragma once
// complex_rules.hpp — candidatas de simplify para nós Complex (extraídas de
// candidate_impl em trig_identities.cpp: as regras não são trigonométricas).
//
// Complex é nó de primeira classe (re, im), NÃO Add com Constant(i) — o format só
// renderiza como soma. Sem estas regras, escalar×Complex e Add(Complex, Racional)
// não dobram (medido em solve([x*y==1,x+y==1],[x,y]) via Groebner).
#include <optional>

#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Devolve uma candidata dobrada para um nó Complex, quando a forma permite.
 * @param base Nó Complex, Mul ou Add a avaliar.
 * @return Candidata dobrada componente a componente, ou std::nullopt fora das formas com um ou dois Complex e demais fatores racionais.
 */
std::optional<Expression> complex_candidate(const Expression& base);

}  // namespace symmath
