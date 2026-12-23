// ESQUELETO: limites de recursos com diagnostica enumerada.
//
// [MEM-BUDGET/R4] default_limits() agora Le um estado global mutavel sem lock (contrato
// single-thread 902a475); set_default_limits troca o conjunto inteiro por copia. O default
// ligado e kDefaultMemoryBudgetBytes (256 KB); 0 em qualquer teto = ilimitado documentado.
#include "symmath/engine/limits.hpp"

namespace symmath {

namespace {
ResourceLimits g_default_limits{};  // valor unico do contrato single-thread (sem mutex)
}  // namespace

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

ResourceLimits default_limits() { return g_default_limits; }

void set_default_limits(const ResourceLimits& limits) { g_default_limits = limits; }

// ATENDIDO na fase runtime — transform (rules.cpp) reporta StopReason +
// FailureKind::ResourceLimit quando um teto interrompe a busca; rewrite (definitions.cpp)
// faz o mesmo via RewriteOutcome::failure.


// --- métodos extraídos do header (declarações ficam no .hpp) ---

SYMMATH_API bool ResourceLimits::exceeds(std::size_t nodes) const { return nodes > max_nodes; }

SYMMATH_API bool ResourceLimits::exceeds_memory(std::size_t estimated_bytes) const {
    return memory_budget_bytes != 0 && estimated_bytes > memory_budget_bytes;
  }

SYMMATH_API bool ResourceLimits::exceeds_memory_estimate(std::size_t footprint_bytes) const {
    return exceeds_memory(footprint_bytes * kFootprintSafetyFactor);
  }

// --- funções inline extraídas do header (declarações ficam no .hpp) ---
bool over_memory_estimate(const Expression& form, std::size_t memory_budget_bytes) {
  return memory_budget_bytes != 0 &&
         estimate_footprint(form) * kFootprintSafetyFactor > memory_budget_bytes;
}

}  // namespace symmath
