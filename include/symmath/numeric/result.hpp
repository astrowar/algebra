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

/**
 * @details Devolve o nome diagnóstico do método numérico.
 * @return Nome ASCII do método, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* numerical_method_name(NumericalMethod method);

struct NumericalResult {
  // Valor ± raio; nullopt = AUSÊNCIA (zero-mágico proibido). Error zero + Rigorous == EXATO.
  std::optional<Approximation> value;
  // Resíduo pós-substituição quando o método o calcula; opcional genuíno (spec §11.1).
  std::optional<Approximation> residual;
  // Dígitos DECIMAIS GARANTIDOS pela cota de erro publicada (derivados do
  // `Approximation::error` do witness, não os effective digits internos do engine): o maior
  // `d >= 0` com `error <= 10^-d` (0 = nenhuma casa decimal garantida). Valor exato
  // (`error == 0`) reporta `machine_working_digits()` como teto finito conservador — toda
  // casa é garantida, o teto é um piso, não uma alegação de inexatidão. `0` no default
  // significa "sem witness": nenhuma casa garantida.
  long long precision_digits = 0;
  long long iterations = 0;
  NumericalMethod method = NumericalMethod::Unspecified;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::None;
  // Avisos viram DADOS (contrato vigente de value.hpp), nunca mensagem impressa.
  std::vector<NumericWarning> warnings;

  /**
   * @details Verifica se a convergência é afirmativa.
   * @return true somente quando value está presente, status é Converged e failure é None.
   */
  SYMMATH_API bool converged() const {
    return value.has_value() && status == NumericStatus::Converged && failure == FailureKind::None;
  }
  /**
   * @details Devolve o valor racional confiável do resultado.
   * @return O valor racional quando presente e confiável, ou std::nullopt em caso contrário.
   */
  SYMMATH_API std::optional<Rational> trusted_value() const;
};

/**
 * @details Converte um witness de busca de raiz em resultados por componente.
 * @return Um NumericalResult por componente real e imaginária, na ordem do witness.
 * @note Transporte puro, sem recálculo; componente sem rastreio confiável vira ausência tipada.
 */
SYMMATH_API std::vector<NumericalResult> results_from_find_root(const FindRootResult& witness);
/**
 * @details Converte um witness de raízes em resultados, usando a primeira raiz.
 * @return Um NumericalResult por componente real e imaginária da primeira raiz, ou vetor vazio quando não há raízes.
 * @note Transporte puro, sem recálculo; multiplicidade e completude de conjunto ficam em RootsResult.
 */
SYMMATH_API std::vector<NumericalResult> results_from_roots(const RootsResult& witness);
/**
 * @details Converte um witness de raízes em resultados, usando TODAS as raízes.
 * @return Dois NumericalResult por raiz de `witness.roots` (componentes real e imaginária,
 *         nesta ordem), na ordem do witness — um par por raiz, sem descartar nenhuma.
 * @note ADITIVA (A.7/L-API-SIG, antes de qualquer migração de retorno): `results_from_roots`
 *       permanece como ponte da primeira raiz; esta não substitui nem altera aquela.
 *       Transporte puro, sem recálculo; multiplicidade e completude de conjunto ficam em
 *       RootsResult. Escopo igual ao de `results_from_roots`: só `roots` (não `points`).
 */
SYMMATH_API std::vector<NumericalResult> results_from_roots_all(const RootsResult& witness);

/**
 * @details Converte um witness de integração numérica no contrato unificado.
 * @return NumericalResult com valor, iterações, método e status espelhados do witness.
 * @note Transporte puro, sem reinterpretar o witness.
 */
SYMMATH_API NumericalResult result_from_n_integration(const NIntegrationResult& witness);
/**
 * @details Converte um witness de otimização no contrato unificado.
 * @return NumericalResult com valor, método, status, falha e avisos espelhados do witness.
 * @note Transporte puro, sem recálculo.
 */
SYMMATH_API NumericalResult result_from_optimization(const OptimizationResult& witness);
/**
 * @details Converte um witness de soma numérica no contrato unificado.
 * @return NumericalResult com valor, método, status, falha e avisos espelhados do witness.
 * @note convergence_verified falso: o aviso ConvergenceNotVerified viaja UMA vez (deduplicado
 * contra `witness.warnings`) e, num valor Converged com `failure == None`, a falha vira
 * `FailureKind::NotProven` — a ausência de prova é fato tipado, não só um aviso derivado de bool.
 */
SYMMATH_API NumericalResult result_from_n_sum(const NSumResult& witness);
/**
 * @details Converte uma aproximação complexa em resultados por componente.
 * @param status status explícito, pois ComplexApproximation não carrega status próprio.
 * @param failure falha associada, com padrão FailureKind::None.
 * @return Um NumericalResult por componente real e imaginária, na ordem do witness.
 * @note Não inventa Converged.
 */
SYMMATH_API std::vector<NumericalResult> results_from_complex(
    const ComplexApproximation& witness, NumericStatus status,
    FailureKind failure = FailureKind::None);
/**
 * @details Converte uma aproximação genérica no contrato unificado.
 * @param status status associado à aproximação.
 * @param failure falha associada, com padrão FailureKind::None.
 * @return NumericalResult com o valor quando confiável e os canais de status e falha dados.
 * @note Transporte puro, sem recálculo.
 */
SYMMATH_API NumericalResult result_from_approximation(
    const Approximation& value, NumericStatus status, FailureKind failure = FailureKind::None);

}  // namespace symmath