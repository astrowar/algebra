// ESQUELETO: integracao ainda nao existe; o contrato segue a pagina de referencia.
#include "symmath/calculus/integrate.hpp"

namespace symmath {

const char* condition_policy_name(ConditionPolicy policy) {
  switch (policy) {
    case ConditionPolicy::Automatic: return "automatic";
    case ConditionPolicy::Always: return "always";
    case ConditionPolicy::Never: return "never";
  }
  return "?";
}

const char* constant_policy_name(ConstantPolicy policy) {
  switch (policy) {
    case ConstantPolicy::NamedConstant: return "named-constant";   // GeneratedParameters -> C
    case ConstantPolicy::IndexedConstants: return "indexed";       // GeneratedParameters -> C[i]
    case ConstantPolicy::None: return "none";                      // GeneratedParameters -> None
  }
  return "?";
}

const char* integration_outcome_status_name(IntegrationOutcomeStatus status) {
  switch (status) {
    case IntegrationOutcomeStatus::Unresolved: return "unresolved";
    case IntegrationOutcomeStatus::Converged: return "converged";
    case IntegrationOutcomeStatus::Conditional: return "conditional";
    case IntegrationOutcomeStatus::ConditionalUnchecked: return "conditional-unchecked";
    case IntegrationOutcomeStatus::PrincipalValueOnly: return "principal-value-only";
    case IntegrationOutcomeStatus::Divergent: return "divergent";
  }
  return "?";
}

IntegralResult integrate(const Expression&, const Expression&, const IntegralOptions&) {
  // TODO(Algebra Engine): tabelas + reducoes (partes, substituicao, fracoes parciais).
  // With ConstantPolicy::None a constante livre e omitida; com Always as condicoes devem
  // vir preenchidas, e nunca se deve reportar Converged sem verificacao — nesse caso usar
  // ConditionalUnchecked, que e exatamente o hazard documentado na pagina.
  return {};
}

IntegralResult integrate_definite(const Expression&, const Expression&, const Expression&,
                                  const Expression&, const IntegralOptions&) {
  // TODO(Algebra Engine): avaliar nos limites respeitando singularidades internas;
  // PrincipalValue troca o criterio de convergencia exigido do resultado.
  return {};
}

IntegralResult integrate_over(const Expression&, const std::vector<IntegrationBound>&,
                              const IntegralOptions&) {
  // TODO(Algebra Engine): percorrer os limites externos para dentro; registrar ordem quando
  // a integral nao for absolutamente convergente. Formas por pertenca a regiao
  // ({x,y} in Rectangle[...]) ficam para depois dos domínios geométricos.
  return {};
}

}  // namespace symmath
