// ESQUELETO: limites ainda nao existem.
#include "symmath/calculus/limit.hpp"

namespace symmath {

const char* limit_direction_name(LimitDirection direction) {
  switch (direction) {
    case LimitDirection::TwoSided: return "two-sided";
    case LimitDirection::FromAbove: return "from-above";
    case LimitDirection::FromBelow: return "from-below";
    case LimitDirection::PositiveInfinity: return "positive-infinity";
    case LimitDirection::NegativeInfinity: return "negative-infinity";
  }
  return "?";
}

Expression limit(const Expression& expression, const LimitTarget&) { return expression; }

Expression limit(const Expression& expression, const LimitTarget&, const Assumptions&) {
  return expression;
}

// TODO(Algebra Engine): calculo de limites com direcao e hipoteses compartilhadas;
// casos sem valor unico devem devolver ausencia em vez de um numero arbitrario.

}  // namespace symmath
