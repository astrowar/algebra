// inequality_detail.hpp — declarações internas do módulo de inequalities.
// is_valid_constraint só é consumido por analysis.cpp/transformations.cpp;
// fora do header público (superfície de usuário = inequality.hpp).
#pragma once

#include "symmath/inequalities/inequality.hpp"

namespace symmath {

// Indica se uma constraint tem ambos os lados presentes. Não verifica sinal
// nem ordem matemática.
bool is_valid_constraint(const InequalityConstraint& constraint);

}  // namespace symmath
