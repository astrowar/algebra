// result.cpp — pontes witness→NumericalResult (transporte puro; ver header para arbitragens).
#include "symmath/numeric/result.hpp"

#include "symmath/numeric/roots.hpp"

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

}  // namespace symmath