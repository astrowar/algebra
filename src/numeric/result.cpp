// result.cpp — pontes witness→NumericalResult (transporte puro; ver header para arbitragens).
#include "symmath/numeric/result.hpp"

#include "symmath/numeric/integrate.hpp"
#include "symmath/numeric/optimize.hpp"
#include "symmath/numeric/roots.hpp"
#include "symmath/numeric/sum.hpp"

namespace symmath {

const char* numerical_method_name(NumericalMethod method) {
  switch (method) {
    case NumericalMethod::Unspecified: return "unspecified";
    case NumericalMethod::Bisection: return "bisection";
    case NumericalMethod::Newton: return "newton";
    case NumericalMethod::AdaptiveQuadrature: return "adaptive-quadrature";
    case NumericalMethod::MultistepPECE: return "multistep-pece";
    case NumericalMethod::RungeKuttaDormandPrince: return "runge-kutta-dormand-prince";
    case NumericalMethod::PatternSearch: return "pattern-search";
    case NumericalMethod::WynnEpsilon: return "wynn-epsilon";
    case NumericalMethod::LinearInterpolation: return "linear-interpolation";
  }
  return "?";
}

// Qualificação explícita: o membro trusted_value() ESCONDE a função livre de mesmo nome na
// resolução de nomes — sem ::symmath:: a chamada recursaria sobre si mesma.
std::optional<Rational> NumericalResult::trusted_value() const {
  return value.has_value() ? ::symmath::trusted_value(*value) : std::nullopt;
}

namespace {

/**
 * @details Converte um componente de aproximação no contrato unificado.
 * @return NumericalResult com o componente quando confiável, sem resíduo fabricado.
 * @note precision_digits permanece 0, pois os dígitos não são recuperáveis do witness-fonte.
 */
NumericalResult bridge_component(const Approximation& component, NumericStatus status,
                                 FailureKind failure, long long iterations,
                                 NumericalMethod method) {
  NumericalResult result;
  // Um componente sem rastreio confiável NÃO vira valor publicado: ausência tipada.
  if (component.trustworthy()) result.value = component;
  result.residual.reset();               // ponte nunca fabrica resíduo (§11.1 opcional genuíno)
  result.precision_digits = 0;           // dígitos não são recuperáveis do witness-fonte
  result.iterations = iterations;
  result.method = method;
  result.status = status;
  result.failure = failure;
  return result;

}

}  // namespace

std::vector<NumericalResult> results_from_find_root(const FindRootResult& witness) {
  std::vector<NumericalResult> results;
  results.reserve(witness.point.size());
  for (const ComplexApproximation& component : witness.point) {
    // Uma entrada por componente (re e im), na ordem do witness — a RAIZ completa é o conjunto,
    // que continua sendo FindRootResult.point; aqui cada parcela ganha seu próprio rastreio.
    results.push_back(bridge_component(component.re, witness.status, witness.failure,
                                       witness.iterations, NumericalMethod::Unspecified));
    results.push_back(bridge_component(component.im, witness.status, witness.failure,
                                       witness.iterations, NumericalMethod::Unspecified));
  }
  return results;
}

std::vector<NumericalResult> results_from_roots(const RootsResult& witness) {
  std::vector<NumericalResult> results;
  if (witness.roots.empty()) return results;   // ausência honesta: lista vazia, nunca zero mágico
  const ComplexApproximation& first = witness.roots.front();
  results.push_back(bridge_component(first.re, witness.status, witness.failure, 0,
                                     NumericalMethod::Unspecified));
  results.push_back(bridge_component(first.im, witness.status, witness.failure, 0,
                                     NumericalMethod::Unspecified));
  return results;
}

std::vector<NumericalResult> results_from_roots_all(const RootsResult& witness) {
  std::vector<NumericalResult> results;
  results.reserve(witness.roots.size() * 2);
  // TODAS as raízes, na ordem do witness — mesma convenção re-then-im por componente de
  // results_from_find_root/results_from_roots, mas sem o corte na primeira entrada.
  // RootsResult sem raízes devolve lista vazia: ausência honesta, nunca zero mágico.
  for (const ComplexApproximation& root : witness.roots) {
    results.push_back(bridge_component(root.re, witness.status, witness.failure, 0,
                                       NumericalMethod::Unspecified));
    results.push_back(bridge_component(root.im, witness.status, witness.failure, 0,
                                       NumericalMethod::Unspecified));
  }
  return results;
}

// ===== ROLLOUT: restantes faces do módulo converge para o MESMO contrato ======================

NumericalResult result_from_n_integration(const NIntegrationResult& witness) {
  NumericalResult result;
  if (witness.value.trustworthy()) result.value = witness.value;
  result.precision_digits = 0;
  result.iterations = witness.evaluations;   // avaliações são o custo contabilizado da face
  result.method = NumericalMethod::AdaptiveQuadrature;
  result.status = witness.status;
  result.failure = witness.failure;
  result.warnings = witness.warnings;        // avisos viajam como DADOS, sem reinterpretação
  return result;
}

NumericalResult result_from_optimization(const OptimizationResult& witness) {
  NumericalResult result;
  if (witness.value.trustworthy()) result.value = witness.value;
  result.method = NumericalMethod::PatternSearch;
  result.status = witness.status;
  result.failure = witness.failure;
  result.warnings = witness.warnings;   // ConvergenceNotVerified viaja como DADO (não se perde)
  return result;
}

NumericalResult result_from_n_sum(const NSumResult& witness) {
  NumericalResult result;
  if (witness.value.trustworthy()) result.value = witness.value;
  // convergence_verified=false vira aviso DADO — a ausência de prova NÃO é silêncio (§princípio 4).
  if (!witness.convergence_verified)
    result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  // Método EFETIVO do witness (não presunção): só WynnEpsilon é rotulado assim;
  // Direct/EulerMaclaurin/AlternatingSigns/Auto → Unspecified (sem rótulo paralelo).
  result.method = witness.method_used == SumMethod::WynnEpsilon ? NumericalMethod::WynnEpsilon
                                                                : NumericalMethod::Unspecified;
  result.status = witness.status;
  result.failure = witness.failure;
  result.warnings.insert(result.warnings.end(), witness.warnings.begin(), witness.warnings.end());
  return result;
}

std::vector<NumericalResult> results_from_complex(const ComplexApproximation& witness,
                                                  NumericStatus status, FailureKind failure) {
  std::vector<NumericalResult> results;
  results.push_back(bridge_component(witness.re, status, failure, 0, NumericalMethod::Unspecified));
  results.push_back(bridge_component(witness.im, status, failure, 0, NumericalMethod::Unspecified));
  return results;
}

NumericalResult result_from_approximation(const Approximation& value, NumericStatus status,
                                          FailureKind failure) {
  NumericalResult result;
  if (value.trustworthy()) result.value = value;
  result.status = status;
  result.failure = failure;
  return result;
}

}  // namespace symmath