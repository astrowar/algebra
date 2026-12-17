// result.hpp — [NUMERICAL-RESULT/F2] contrato UNIFICADO de resultado de algoritmo numérico
// [RESULT — contrato canônico de saída de algoritmo numérico] ver docs/api_map.md.
// (especificação do dono §11 adaptada ao estado medido — docs/numeric_architecture_adaptation.md).
//
// Regras desta unificação (disciplina da casa):
//   * ADITIVO: nenhum tipo existente muda; este struct é a face canônica que os engines passam a
//     publicar, construída POR PONTE a partir dos witnesses já provados (Approximation,
//     FindRootResult, RootsResult). Nada aqui recalcula nada.
//   * value é std::optional<Approximation>: ausência tipada no lugar do zero-mágico (mesma regra
//     DEC-07=B/F10 de trusted_value); o raio de erro VIAJA dentro de Approximation — a spec pedia
//     value+error separados, mas a casa já os carrega juntos com BoundKind PROVADO/ESTIMADO, que é
//     MAIS do que a spec pede (princípio 4: aproximado ≠ resultado de algoritmo continua visível).
//   * status/failure REUSAM NumericStatus/FailureKind em vez de enum paralelo: duas verdades sobre
//     o mesmo conceito é exatamente o que o audit §2 caçou.
//   * residual é campo novo genuíno: hoje NENHUM witness carrega resíduo pós-substituição; engines
//     o preenchem quando quiserem — opcional por construção, nunca fabricado pela ponte.
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/numeric/value.hpp"

namespace symmath {

struct FindRootResult;
struct RootsResult;
struct NIntegrationResult;
struct OptimizationResult;
struct NSumResult;

// Método QUE produziu o resultado (vocabulário fechado dos engines presentes em src/numeric/).
// Unspecified = ponte que transporta um witness sem declarar método — honestidade acima de rótulo.
enum class NumericalMethod {
  Unspecified,
  Bisection,            // bisseção racional com sinal trocado nas bordas (Rigorous)
  Newton,               // Newton componentewise com bracket de evidência
  AdaptiveQuadrature,   // ladder de integração adaptativa
  MultistepPECE,        // Adams-Pece (ode.cpp run_adams)
  RungeKuttaDormandPrince,  // DP5 (ode.cpp dp_*)
  PatternSearch,        // otimização por varredura/pattern
  WynnEpsilon,          // aceleração ε de somas
  LinearInterpolation   // dense output Hermite/cordal
};

SYMMATH_API const char* numerical_method_name(NumericalMethod method);

struct NumericalResult {
  // Valor ± raio; nullopt = AUSÊNCIA (zero-mágico proibido). Error zero + Rigorous == EXATO.
  std::optional<Approximation> value;
  // Resíduo pós-substituição quando o método o calcula; opcional genuíno (spec §11.1).
  std::optional<Approximation> residual;
  // Dígitos DECLARADOS na publicação (não os effective digits internos do engine).
  long long precision_digits = 0;
  long long iterations = 0;
  NumericalMethod method = NumericalMethod::Unspecified;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::None;
  // Avisos viram DADOS (contrato vigente de value.hpp), nunca mensagem impressa.
  std::vector<NumericWarning> warnings;

  // Convergência AFIRMATIVA exige valor presente E status Converged E sem falha tipada — as três
  // condições juntas, para que um witness parcial jamais seja lido como sucesso.
  SYMMATH_API bool converged() const {
    return value.has_value() && status == NumericStatus::Converged && failure == FailureKind::None;
  }
  // Leitura sonora única: delega a trusted_value (default => nullopt pinado em goldens).
  SYMMATH_API std::optional<Rational> trusted_value() const;
};

// Pontes ADITIVAS witness→contract (transporte puro, nenhum recálculo):
//   * find_root: cada ponto vira um NumericalResult por componente real; iterations viajam;
//     status/failure espelham o witness源;
//   * roots: a PRIMEIRA raiz (ou ausência honesta quando vazia) + multiplicidade NÃO entra aqui —
//     completude de conjunto continua sendo responsabilidade de RootsResult.
SYMMATH_API std::vector<NumericalResult> results_from_find_root(const FindRootResult& witness);
SYMMATH_API std::vector<NumericalResult> results_from_roots(const RootsResult& witness);

/* ROLLOUT (§11 para TODAS as faces numéricas do módulo): integração adaptativa/black-box,
 * otimização e somas/aceleração convergem para o MESMO contrato via o valor escalar já rastreado
 * (Approximation). Cada ponte espelha status/failure/warnings do witness-fonte SEM reinterpretar:
 * convergence_verified de n_sum vira aviso DADO (ConvergenceNotVerified quando ausente) — nunca
 * silêncio. Trajetórias (OdeSolution/Interpolant) NÃO viram NumericalResult: são dados de curva,
 * não resultados escalares — quem quer o valor pontual usa interpolate() e a ponte genérica abaixo.
 */
SYMMATH_API NumericalResult result_from_n_integration(const NIntegrationResult& witness);
SYMMATH_API NumericalResult result_from_optimization(const OptimizationResult& witness);
SYMMATH_API NumericalResult result_from_n_sum(const NSumResult& witness);
// Componentes complexo (contorno): uma entrada por parcela re/im, na ordem do witness; o status
// é EXPLÍCITO — witnesses de ComplexApproximation não carregam status próprio e inventar
// "Converged" aqui seria exatamente a mentira silenciosa que a casa recusa.
SYMMATH_API std::vector<NumericalResult> results_from_complex(
    const ComplexApproximation& witness, NumericStatus status,
    FailureKind failure = FailureKind::None);
// Ponte genérica para faces que devolvem Approximation direto (n_value, interpolate, tails…).
SYMMATH_API NumericalResult result_from_approximation(
    const Approximation& value, NumericStatus status, FailureKind failure = FailureKind::None);

}  // namespace symmath