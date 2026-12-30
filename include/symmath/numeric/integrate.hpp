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
#include "symmath/core/failure_enums.hpp"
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

  /**
   * @details Verifica se a integração convergiu sem falha tipada.
   * @return true quando status é Converged e failure é None.
   */
  SYMMATH_API bool converged() const {
    return status == NumericStatus::Converged && failure == FailureKind::None;
  }
};

/**
 * @details Integra numericamente o integrando nas faixas iteradas.
 * @param ranges faixas iteradas, com a primeira entrada como a dimensão mais externa.
 * @return Resultado da integração com valor, status, avisos e número de avaliações.
 */
SYMMATH_API NIntegrationResult n_integrate(const Expression& integrand,
                                          const std::vector<IteratedRange>& ranges,
                                          const NIntegrateOptions& options = {});

/**
 * @details Integra numericamente uma função fornecida por amostras pontuais.
 * @param sample função que devolve o valor pontual para as coordenadas dadas.
 * @return Resultado da integração com valor, status, avisos e número de avaliações.
 * @note Todo resultado é Estimated no melhor dos casos, pois não há pré-processamento do integrando.
 * @note Com ranges.size() >= 2, usa quadratura adaptativa aninhada com orçamento global max_evaluations e máximo de 8 dimensões; entrada inválida ou forma fora da classe retorna ausência estruturada.
 */
SYMMATH_API NIntegrationResult n_integrate_black_box(
    const std::function<Numeric(const std::vector<Numeric>&)>& sample,
    const std::vector<IteratedRange>& ranges, const NIntegrateOptions& options = {});

/**
 * @details Integra numericamente o integrando ao longo de um contorno no plano complexo.
 * @param waypoints vértices do contorno; repete o primeiro para fechar o laço.
 * @return Aproximação complexa do valor da integral ao longo do contorno.
 * @note Fatia R6b: integrandos racionais P(z)/Q(z) com coeficientes em Q(i) sobre polígono simples fechado devolvem 2πi·ΣRes (Estimated; zero exato Rigorous quando ΣRes=0). Fora da fatia (denominador não fatorável em Q(i), polo na borda, integrando não-racional) devolve ComplexApproximation vazio — ausência, nunca palpite.
 */
SYMMATH_API ComplexApproximation n_integrate_contour(const Expression& integrand,
                                                    const Expression& variable,
                                                    const std::vector<Expression>& waypoints,
                                                    const NIntegrateOptions& options = {});

}  // namespace symmath
