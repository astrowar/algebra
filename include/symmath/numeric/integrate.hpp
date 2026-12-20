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
#include "symmath/core/numeric_facade.hpp"   // [SPRINT-2/L2] NumericOrigin — rótulo canônico append-only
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
  /* [SPRINT-2/L2] RÓTULO DA ORIGEM do número — campo APPEND-ONLY no fim (molde OdeSolution.origin
   * de n_ode). Todo caminho de n_integrate é AMOSTRAGEM (Simpson adaptativo em double da config):
   * o default MachineApproximation declara esse fato como dado, nunca silêncio. Literal canônico
   * público: numeric_origin_name(). Layout/aggregate-init inalterados (campo no fim com default).
   * Witness de erro: o próprio Approximation::error (cota Estimated acumulada entre TODAS as
   * dimensões no caminho iterado, incluindo desvio de digitalização de bordas quando houver). */
  NumericOrigin origin = NumericOrigin::MachineApproximation;

  SYMMATH_API bool converged() const {
    return status == NumericStatus::Converged && failure == FailureKind::None;
  }
};

SYMMATH_API NIntegrationResult n_integrate(const Expression& integrand,
                                          const std::vector<IteratedRange>& ranges,
                                          const NIntegrateOptions& options = {});

/* [SPRINT-2/L2] MULTIDIMENSÃO: ranges.size() >= 2 fecha por QUADRATURA ADAPTATIVA ANINHADA
 * (Fubini-consistente: cada dimensão roda seu próprio Simpson; faixas internas dependem das
 * externas exatamente como na porta simbólica). Contratos da fatia:
 *   * bordas: constantes racionais (caminho exato) ou pi/e puros digitalizados (witness δ + aviso
 *     BoundaryDigitized como no caminho 1D); dependentes avaliadas EXATAMENTE em Q nas coordenadas
 *     já amostradas (aritmética racional via canon_rat_add/mul e exact_power); formas fora dessa classe
 *     (ex.: pi·x em borda, Fn em borda) permanecem AUSÊNCIA estruturada {} — gap declarado;
 *   * orçamento: max_evaluations é GLOBAL entre dimensões (esgotado => EvaluationLimit +
 *     SlowConvergence, jamais convergência fingida); máximo declarado de dimensões = 8;
 *   * ordem inválida / variável duplicada / breakpoints enviados: ausência estruturada (ordem e
 *     duplicata com FailureKind::InvalidArgument; breakpoints NotSupported como no caminho 1D);
 *   * determinismo: mesma entrada => mesmo valor/cota/número de amostras entre execuções.
 * Ex.: n_integrate(x*y, {{x,0,1},{y,0,x}}) ≈ 1/8 (GT Wolfram medido). */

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
