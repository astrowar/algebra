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

// TODO(Rule Engine): os motores (transform, rewrite) devem reportar qual limite
// interrompeu a busca em vez de apenas devolver a expressao de entrada.

}  // namespace symmath
