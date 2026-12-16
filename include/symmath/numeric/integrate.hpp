// Integração numérica com avisos como dados.
//
// Duas decisões contra a superfície Wolfram:
//   * a lista única de pontos intermediários tem DOIS significados lá (singularidades reais OU vértices
//     de contorno complexo). Aqui são tipos separados: `breakpoints` e n_integrate_contour();
//   * o aviso "há singularidade no meio da região" e afins viram std::vector<NumericWarning>, não texto.
//
// Reuso: as regiões seguem IteratedRange de calculus/integrate.hpp (primeira entrada = mais externa),
// então limites internos podem depender das externas, como em {x,0,1},{y,0,x}.
#pragma once

#include <functional>
#include <vector>

#include "symmath/calculus/integrate.hpp"   // IteratedRange
#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/numeric/value.hpp"

namespace symmath {

struct NIntegrateOptions : NumericOptions {
  std::vector<Expression> breakpoints;   // singularidades conhecidas, reais
};

struct NIntegrationResult {
  Approximation value;
  NumericStatus status = NumericStatus::NotConverged;
  std::vector<NumericWarning> warnings;
  long long evaluations = 0;
  FailureKind failure = FailureKind::NotSupported;
};

SYMMATH_API NIntegrationResult n_integrate(const Expression& integrand,
                                          const std::vector<IteratedRange>& ranges,
                                          const NIntegrateOptions& options = {});

// Caixa-preta: o chamador fornece avalições pontuais; sem pré-processamento possível, todo resultado
// é Estimated no melhor dos casos.
SYMMATH_API NIntegrationResult n_integrate_black_box(
    const std::function<Numeric(const std::vector<Numeric>&)>& sample,
    const std::vector<IteratedRange>& ranges, const NIntegrateOptions& options = {});

// Contorno no plano complexo: waypoints são VÉRTICES (fecha o laço se repete o primeiro).
SYMMATH_API ComplexApproximation n_integrate_contour(const Expression& integrand,
                                                    const Expression& variable,
                                                    const std::vector<Expression>& waypoints,
                                                    const NIntegrateOptions& options = {});

}  // namespace symmath
