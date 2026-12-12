// Implementação dos tipos comuns do eixo numérico. Ver include/symmath/numeric/value.hpp.
#include "symmath/numeric/value.hpp"

namespace symmath {

const char* bound_kind_name(BoundKind kind) {
  switch (kind) {
    case BoundKind::Rigorous: return "rigorous";
    case BoundKind::Estimated: return "estimated";
    case BoundKind::Unknown: return "unknown";
  }
  return "?";
}

const char* numeric_status_name(NumericStatus status) {
  switch (status) {
    case NumericStatus::Converged: return "converged";
    case NumericStatus::GoalNotReached: return "goal-not-reached";
    case NumericStatus::EvaluationLimit: return "evaluation-limit";
    case NumericStatus::RecursionLimit: return "recursion-limit";
    case NumericStatus::NonIntegrableSingularity: return "non-integrable-singularity";
    case NumericStatus::StepTooSmall: return "step-too-small";
    case NumericStatus::Diverged: return "diverged";
    case NumericStatus::NotConverged: return "not-converged";
  }
  return "?";
}

const char* numeric_warning_name(NumericWarning warning) {
  switch (warning) {
    case NumericWarning::InteriorSingularity: return "interior-singularity";
    case NumericWarning::GoalAboveWorkingPrecision: return "goal-above-working-precision";
    case NumericWarning::ConvergenceNotVerified: return "convergence-not-verified";
    case NumericWarning::ExtrapolationUsed: return "extrapolation-used";
    case NumericWarning::SlowConvergence: return "slow-convergence";
  }
  return "?";
}

Approximation n_value(const Expression&, long long, const Assumptions&) {
  // Política de stubs: nada de número sem origem. O chamador vê Unknown e decide.
  return Approximation{};
}

}  // namespace symmath
