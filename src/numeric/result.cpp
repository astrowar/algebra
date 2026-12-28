// result.cpp — pontes witness→NumericalResult (transporte puro; ver header para arbitragens).
#include <algorithm>  // std::find (deduplicação de avisos em result_from_n_sum)

#include "symmath/core/machine_precision.hpp"  // teto finito conservador para valores exatos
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
 * @details Deriva `precision_digits` da cota de erro do witness (nunca um 0 fixo).
 * @return Maior `d >= 0` com `error <= 10^-d`; `machine_working_digits()` para erro zero
 *         (valor exato — teto finito conservador); 0 quando não confiável ou erro negativo.
 * @note Comparação em aritmética exata de Integer: `num/den <= 1/10^d` sse
 * `num * 10^d <= den`. A busca é limitada (teto de segurança): um `d` menor que o
 * garantido real ainda é um piso verdadeiro, nunca uma alegação falsa.
 */
long long precision_digits_from_error(const Approximation& component) {
  if (!component.trustworthy() || component.error.is_negative()) return 0;
  if (component.error.is_zero()) return machine_working_digits();
  constexpr long long kSearchCap = 1024;  // teto de busca: piso garantido, nunca alegação falsa
  const Integer numerator = component.error.numerator().abs();
  const Integer denominator = component.error.denominator();
  Integer power_of_ten = Integer(1);  // 10^d, d crescente
  long long digits = 0;
  while (digits < kSearchCap) {
    const Integer next_power = power_of_ten * Integer(10);  // 10^(d+1)
    if (!(numerator * next_power <= denominator)) break;
    power_of_ten = next_power;
    ++digits;
  }
  return digits;
}

/**
 * @details Converte um componente de aproximação no contrato unificado.
 * @return NumericalResult com o componente quando confiável, sem resíduo fabricado.
 * @note precision_digits é derivado da cota de erro do witness (ver precision_digits_from_error).
 */
NumericalResult bridge_component(const Approximation& component, NumericStatus status,
                                 FailureKind failure, long long iterations,
                                 NumericalMethod method) {
  NumericalResult result;
  // Um componente sem rastreio confiável NÃO vira valor publicado: ausência tipada.
  if (component.trustworthy()) result.value = component;
  result.residual.reset();               // ponte nunca fabrica resíduo (§11.1 opcional genuíno)
  result.precision_digits = precision_digits_from_error(component);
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
  result.precision_digits = precision_digits_from_error(witness.value);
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
  result.precision_digits = precision_digits_from_error(witness.value);
  result.method = NumericalMethod::PatternSearch;
  result.status = witness.status;
  result.failure = witness.failure;
  result.warnings = witness.warnings;   // ConvergenceNotVerified viaja como DADO (não se perde)
  return result;
}

NumericalResult result_from_n_sum(const NSumResult& witness) {
  NumericalResult result;
  if (witness.value.trustworthy()) result.value = witness.value;
  result.precision_digits = precision_digits_from_error(witness.value);
  // Método EFETIVO do witness (não presunção): só WynnEpsilon é rotulado assim;
  // Direct/EulerMaclaurin/AlternatingSigns/Auto → Unspecified (sem rótulo paralelo).
  result.method = witness.method_used == SumMethod::WynnEpsilon ? NumericalMethod::WynnEpsilon
                                                                : NumericalMethod::Unspecified;
  result.status = witness.status;
  result.failure = witness.failure;
  // Sem prova de convergência num valor que se apresenta Converged sem falha: a ausência
  // de prova vira fato TIPADO (NotProven), não só um aviso derivado do bool. Falhas já
  // tipadas no witness (Diverged, NotSupported, ...) são preservadas como estão.
  if (!witness.convergence_verified && witness.status == NumericStatus::Converged &&
      witness.failure == FailureKind::None)
    result.failure = FailureKind::NotProven;
  // Avisos do witness viajam como DADOS, copiados UMA vez; o aviso derivado do bool só
  // entra se ainda não estiver presente (sem duplicação quando o witness já o carregava).
  result.warnings = witness.warnings;
  if (!witness.convergence_verified &&
      std::find(result.warnings.begin(), result.warnings.end(),
                NumericWarning::ConvergenceNotVerified) == result.warnings.end())
    result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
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
  result.precision_digits = precision_digits_from_error(value);
  result.status = status;
  result.failure = failure;
  return result;
}

}  // namespace symmath