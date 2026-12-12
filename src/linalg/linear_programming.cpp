#include "symmath/linalg/linear_programming.hpp"

namespace symmath {

const char* constraint_sense_name(ConstraintSense sense) {
  switch (sense) {
    case ConstraintSense::AtLeast: return "at-least";
    case ConstraintSense::Equal: return "equal";
    case ConstraintSense::AtMost: return "at-most";
  }
  return "?";
}

const char* lp_status_name(LpStatus status) {
  switch (status) {
    case LpStatus::Optimal: return "optimal";
    case LpStatus::Infeasible: return "infeasible";
    case LpStatus::Unbounded: return "unbounded";
    case LpStatus::Unknown: return "unknown";
  }
  return "?";
}

LpResult linear_programming(const LinearProgram&, const LinalgOptions&) { return LpResult{}; }

}  // namespace symmath
