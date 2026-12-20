#pragma once
// power_rules.hpp — regras de potência/unidade imaginária: 1^r -> 1 e i^n cíclico
// (Pow(i, inteiro) e produtos com fatores i). Extraído de candidate_impl em
// trig_identities.cpp (não são identidades trigonométricas).
#include <optional>

#include "symmath/core/expression.hpp"

namespace symmath {

// Devolve a candidata quando `base` é Pow(i, inteiro), 1^r, ou Mul com 2+ fatores i.
// std::nullopt fora dessas formas (incluindo Mul com um único i: reconstruir não muda).
std::optional<Expression> power_candidate(const Expression& base);

}  // namespace symmath
