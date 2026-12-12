// ESQUELETO: nenhum resolver existe; o contrato ja separa generico de completo.
#include "symmath/solver/solve.hpp"

namespace symmath {

const char* solve_domain_name(SolveDomain domain) {
  switch (domain) {
    case SolveDomain::Complex: return "complex";
    case SolveDomain::Real: return "real";
    case SolveDomain::Integer: return "integer";
  }
  return "?";
}

const char* solve_status_name(SolveStatus status) {
  switch (status) {
    case SolveStatus::Complete: return "complete";
    case SolveStatus::Generic: return "generic";
    case SolveStatus::BranchLimited: return "branch-limited";
    case SolveStatus::Unknown: return "unknown";
  }
  return "?";
}

const char* closed_form_policy_name(ClosedFormPolicy policy) {
  switch (policy) {
    case ClosedFormPolicy::Radicals: return "radicals";
    case ClosedFormPolicy::RootObjects: return "root-objects";
  }
  return "?";
}

SolutionSet solve(const std::vector<Expression>&, const std::vector<Expression>&,
                  const Assumptions&, const SolveOptions&) {
  // TODO(Solver): passo 1 = linear exato (eliminacao gaussiana sobre racionais — depende de
  // D7); passo 2 = polinomial univariada (factor + raizes racionais + formulas ate grau 4 +
  // root_of acima disso); passo 3 = sistemas polinomiais (resultantes/Gröbner); passo 4 =
  // transcendentais com condicoes de ramo (BranchLimited).
  SolutionSet result;
  result.failure = FailureKind::NotSupported;   // Política de stubs: nada de "sem solução" ambíguo — o motivo é explícito.
  return result;
}

std::vector<std::vector<Expression>> solve_values(const std::vector<Expression>&,
                                                  const std::vector<Expression>&,
                                                  const Assumptions&, const SolveOptions&) {
  // Projeção de solve(): devolve lista vazia enquanto não há solver.
  return {};
}

ReductionResult reduce_equations(const std::vector<Expression>&, const std::vector<Expression>&,
                                 const Assumptions&, const SolveOptions&) {
  // Devolve combinação lógica (cond_and/cond_or/cond_not/cond_equal) em vez de lista.
  ReductionResult result;
  result.failure = FailureKind::NotSupported;   // honestidade de stub
  return result;
}

std::optional<std::vector<Replacement>> find_instance(const std::vector<Expression>&,
                                                     const std::vector<Expression>&,
                                                     const Assumptions&, const SolveOptions&) {
  return std::nullopt;
}

}  // namespace symmath
