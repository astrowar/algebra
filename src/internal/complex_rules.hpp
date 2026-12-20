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

// Devolve a candidata quando `base` é Mul com um único Complex e só fatores
// Racionais (escalar dobra componente a componente), ou Add só de Complex +
// Racionais (funde componente a componente). std::nullopt fora dessas formas.
std::optional<Expression> complex_candidate(const Expression& base);

}  // namespace symmath
