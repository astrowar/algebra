// ESQUELETO: limites de recursos com diagnostica enumerada.
#include "symmath/engine/limits.hpp"

namespace symmath {

const char* limit_exceeded_name(LimitExceeded reason) {
  switch (reason) {
    case LimitExceeded::None: return "none";
    case LimitExceeded::RecursionDepth: return "recursion-depth";
    case LimitExceeded::Iterations: return "iterations";
    case LimitExceeded::NodeBudget: return "node-budget";
    case LimitExceeded::MemoryBudget: return "memory-budget";
  }
  return "?";
}

ResourceLimits default_limits() { return ResourceLimits{}; }

// TODO(Rule Engine): ATENDIDO na fase runtime — transform (rules.cpp) reporta StopReason +
// FailureKind::ResourceLimit quando um teto interrompe a busca; rewrite (definitions.cpp)
// faz o mesmo via RewriteOutcome::failure.

}  // namespace symmath
