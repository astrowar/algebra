// ESQUELETO: limites de recursos com diagnostica enumerada.
//
// [MEM-BUDGET/R4] default_limits() agora Le um estado global mutavel sem lock (contrato
// single-thread 902a475); set_default_limits troca o conjunto inteiro por copia. O default
// ligado e kDefaultMemoryBudgetBytes (256 KB); 0 em qualquer teto = ilimitado documentado.
#include "symmath/engine/limits.hpp"
#include "engine/limits_detail.hpp"

#include <utility>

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
    case LimitExceeded::TimeBudget: return "time-budget";
  }
  return "?";
}

ResourceLimits default_limits() { return g_default_limits; }

void set_default_limits(const ResourceLimits& limits) { g_default_limits = limits; }

// S-10: RAII sobre o fallback global legado. Restaura exatamente o valor
// vigente antes da construção (não o default de fábrica), para que um
// cenário aninhado devolva o mundo como o encontrou.
LimitsScope::LimitsScope(ResourceLimits limits) : saved_(g_default_limits) {
  g_default_limits = std::move(limits);
}

LimitsScope::~LimitsScope() { g_default_limits = saved_; }

// ATENDIDO na fase runtime — transform (rules.cpp) reporta StopReason +
// FailureKind::ResourceLimit quando um teto interrompe a busca; rewrite (definitions.cpp)
// faz o mesmo via RewriteOutcome::failure.


// --- métodos extraídos do header (declarações ficam no .hpp) ---

// REVIEW(defect)[CONFIRMED]: ResourceLimits{max_nodes=0} -> exceeds() is true for any non-empty form,
// so replace_all/fixed_point trap instead of treating 0 as the explicit disable used by
// TransformOptions/RewriteOptions and by the >0 guards on iterations/memory/time; expected max_nodes==0 to disable.
SYMMATH_API bool ResourceLimits::exceeds(std::size_t nodes) const { return nodes > max_nodes; }

SYMMATH_API bool ResourceLimits::exceeds_memory(std::size_t estimated_bytes) const {
    return memory_budget_bytes != 0 && estimated_bytes > memory_budget_bytes;
  }

SYMMATH_API bool ResourceLimits::exceeds_memory_estimate(std::size_t footprint_bytes) const {
    return exceeds_memory(footprint_bytes * kFootprintSafetyFactor);
  }

SYMMATH_API bool ResourceLimits::exceeds_recursion_depth(std::size_t depth) const {
  return recursion_depth > 0 && static_cast<long long>(depth) > recursion_depth;
}

SYMMATH_API bool ResourceLimits::exceeds_time_budget(std::chrono::steady_clock::duration elapsed) const {
  return time_budget.count() > 0 && elapsed > std::chrono::steady_clock::duration(time_budget);
}

// S-10: leitura única de `recursion_depth`/`time_budget` (antes declarados e
// nunca lidos). Precedência documentada no header: o primeiro teto violado
// vence, para que uma recusa nomeie uma única causa.
SYMMATH_API LimitExceeded ResourceLimits::check(
    std::size_t depth, long long iterations_used, std::size_t nodes, std::size_t footprint_bytes,
    std::chrono::steady_clock::duration elapsed) const {
  if (exceeds_recursion_depth(depth)) return LimitExceeded::RecursionDepth;
  if (iterations > 0 && iterations_used > iterations) return LimitExceeded::Iterations;
  if (exceeds(nodes)) return LimitExceeded::NodeBudget;
  if (exceeds_memory_estimate(footprint_bytes)) return LimitExceeded::MemoryBudget;
  if (exceeds_time_budget(elapsed)) return LimitExceeded::TimeBudget;
  return LimitExceeded::None;
}

// --- funções inline extraídas do header (declarações ficam no .hpp) ---
bool over_memory_estimate(const Expression& form, std::size_t memory_budget_bytes) {
  // Mesma cobrança dos métodos: o predicado livre delega ao método, em vez de
  // reimplementar o fator de segurança (três predicados -> um).
  ResourceLimits limits;
  limits.memory_budget_bytes = memory_budget_bytes;
  return limits.exceeds_memory_estimate(estimate_footprint(form));
}

}  // namespace symmath
