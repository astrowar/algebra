// ESQUELETO: integracao ainda nao existe; o contrato ja carrega condicoes e status.
#include "symmath/calculus/integrate.hpp"

namespace symmath {

const char* integration_outcome_status_name(IntegrationOutcomeStatus status) {
  switch (status) {
    case IntegrationOutcomeStatus::Unresolved: return "unresolved";
    case IntegrationOutcomeStatus::Converged: return "converged";
    case IntegrationOutcomeStatus::Conditional: return "conditional";
    case IntegrationOutcomeStatus::PrincipalValueOnly: return "principal-value-only";
    case IntegrationOutcomeStatus::Divergent: return "divergent";
  }
  return "?";
}

IntegralResult integrate(const Expression&, const Expression&, const IntegralOptions&) {
  // TODO(Algebra Engine): tabelas + reducoes (partes, substituicao, fracoes parciais).
  // Com generate_conditions, devolver Conditional em vez de um resultado incondicional
  // quando a validade depender de parametros; divergencia deve vir como Divergent, nao como
  // expressao nula silenciosa.
  return {};
}

IntegralResult integrate_definite(const Expression&, const Expression&, const Expression&,
                                  const Expression&, const IntegralOptions&) {
  // TODO(Algebra Engine): avaliar nos limites respeitando singularidades internas;
  // principal_value troca o criterio de convergencia exigido do resultado.
  return {};
}

IntegralResult integrate_over(const Expression&, const std::vector<IntegrationBound>&,
                              const IntegralOptions&) {
  // TODO(Algebra Engine): percorrer os limites externos para dentro; registrar ordem
  // quando a integral nao for absolutamente convergente.
  return {};
}

}  // namespace symmath
