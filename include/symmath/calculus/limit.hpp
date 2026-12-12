// Limites — ESQUELETO (superficie de Limit do tutorial Calculus).
//
// Limites dependem de direcao e de hipoteses: Limit[1/x, x -> 0] nao tem valor unico sem
// saber o lado. Por isso o alvo do limite e um valor tipado (LimitTarget), nao uma lista
// de argumentos soltos.
#pragma once

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

enum class LimitDirection { TwoSided, FromAbove, FromBelow, PositiveInfinity, NegativeInfinity };

const char* limit_direction_name(LimitDirection direction);   // diagnostico

struct LimitTarget {
  Expression variable;
  Expression point;                          // Expression() para limites em infinito
  LimitDirection direction = LimitDirection::TwoSided;
};

inline LimitTarget limit_to(const Expression& variable, const Expression& point) {
  return LimitTarget{variable, point, LimitDirection::TwoSided};
}

Expression limit(const Expression& expression, const LimitTarget& target);
Expression limit(const Expression& expression, const LimitTarget& target,
                 const Assumptions& assumptions);

}  // namespace symmath
