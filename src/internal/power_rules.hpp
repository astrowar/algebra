#pragma once
// power_rules.hpp — regras de potência/unidade imaginária: 1^r -> 1 e i^n cíclico
// (Pow(i, inteiro) e produtos com fatores i). Extraído de candidate_impl em
// trig_identities.cpp (não são identidades trigonométricas).
#include <optional>

#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Devolve uma candidata para potências de 1, de i ou produtos com fatores i.
 * @param base Nó Pow ou Mul a avaliar.
 * @return Candidata dobrada, ou std::nullopt fora dessas formas.
 */
std::optional<Expression> power_candidate(const Expression& base);

}  // namespace symmath
