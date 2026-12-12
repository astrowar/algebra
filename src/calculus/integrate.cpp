// ESQUELETO: integracao ainda nao existe; o contrato carrega status e condicoes.
#include "symmath/calculus/integrate.hpp"

namespace symmath {

const char* constant_policy_name(ConstantPolicy policy) {
  switch (policy) {
    case ConstantPolicy::NamedConstant: return "named-constant";   // GeneratedParameters -> C
    case ConstantPolicy::IndexedConstants: return "indexed";       // GeneratedParameters -> C[i]
    case ConstantPolicy::None: return "none";                      // GeneratedParameters -> None
  }
  return "?";
}

const char* antiderivative_domain_name(AntiderivativeDomain domain) {
  switch (domain) {
    case AntiderivativeDomain::Complex: return "complex";
    case AntiderivativeDomain::Real: return "real";
  }
  return "?";
}

const char* integration_status_name(IntegrationStatus status) {
  switch (status) {
    case IntegrationStatus::Unresolved: return "unresolved";
    case IntegrationStatus::Closed: return "closed";
    case IntegrationStatus::Conditional: return "conditional";
    case IntegrationStatus::ConditionalUnchecked: return "conditional-unchecked";
    case IntegrationStatus::PrincipalValueOnly: return "principal-value-only";
    case IntegrationStatus::Divergent: return "divergent";
    case IntegrationStatus::ProvenNonElementary: return "proven-non-elementary";
    case IntegrationStatus::Unevaluated: return "unevaluated";
  }
  return "?";
}

IntegrationResult integrate(const Expression&, const Expression&, const IntegrateOptions&) {
  // TODO(Algebra Engine): primeiro racionais (sempre tem forma fechada, via apart e mdc de
  // polinomios — depende da aritmetica exata de D7), depois exp-log heuristico (Risch-Norman),
  // depois tabelas e substituicoes. With ConstantPolicy::None omite a constante; com Always as
  // condicoes vem preenchidas. Nunca reportar Closed sem verificacao: usar ConditionalUnchecked.
  IntegrationResult result;
  result.failure = FailureKind::NotSupported;   // honestidade de stub
  return result;
}

IntegrationResult integrate_definite(const Expression&, const IteratedRange&, const IntegrateOptions&) {
  // TODO(Algebra Engine): primitiva + limites, detectando singularidade interior
  // (1/x em [-1, 2] diverge; so existe o valor principal de Cauchy).
  IntegrationResult result;
  result.failure = FailureKind::NotSupported;   // honestidade de stub
  return result;
}

IntegrationResult integrate_iterated(const Expression&, const std::vector<IteratedRange>&,
                                     const IntegrateOptions&) {
  // TODO(Algebra Engine): a primeira entrada do vetor eh a variavel MAIS EXTERNA; registrar
  // ordem quando a integral nao for absolutamente convergente.
  IntegrationResult result;
  result.failure = FailureKind::NotSupported;   // honestidade de stub
  return result;
}


}  // namespace symmath
