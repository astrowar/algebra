#pragma once
// rat_z.hpp — frações canônicas sobre CanonPoly com chaves de átomo próprias
// (esquema de chaves preserva ordem de fatores; CanonRatForm é o dono da
// normalização polinomial geral — RatZ NÃO migra por decisão registrada).
// Extraído de trig_identities.cpp; usado por exp_rules e pelo motor de
// equivalência (trig_id_equal/collapse_terms).
#include <optional>
#include <string>

#include "internal/poly_canon.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

using MonoZ = MonoKey;
using PolyZ = CanonPoly;

PolyZ poly_one();

struct RatZ {
  PolyZ numerator{};
  PolyZ denominator{poly_one()};
};

std::optional<RatZ> rat_of(const Expression& expr, CanonBudget& budget);
bool rational_difference_zero(const RatZ& lhs, const RatZ& rhs, CanonBudget& budget);

}  // namespace symmath
