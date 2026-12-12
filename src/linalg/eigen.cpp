#include "symmath/linalg/eigen.hpp"

namespace symmath {

EigenResult eigensystem(const Matrix&, ClosedFormPolicy) { return EigenResult{}; }

Expression characteristic_polynomial(const Matrix&, const Expression&) { return Expression(); }

}  // namespace symmath
