// Valor aproximado COM RASTREIO DE ERRO — o tipo que a politica deste projeto exige antes de
// [PAYLOAD→RESULT bridge hub] Approximation é o valor±raio dentro de NumericalResult;
// donos e migração em docs/api_map.md.
// qualquer metodo numerico.
//
// Motivacao registrada (tutorial de Numerical Operations da Wolfram): metodo numerico ve AMOSTRAS da
// funcao, entao pode errar sem avisar — o exemplo classico e NIntegrate perder um pico estreito de
// Exp[-x^2] em [-10000, 10000] e devolver ~0 como se estivesse convergido. Logo o resultado nao trae
// só o numero: traz quanto ele vale e COMO se sabe isso.
//
// Decisoes aqui, todas contra o comportamento padrao da Wolfram:
//   * o valor é RATIONAL exato com raio de erro, não double solto: a perda de precisão fica visível
//     no crescimento do denominador (D7) em vez de silenciosa no mantissa;
//   * BoundKind distingue cota PROVADA (bisseção racional) de estimativa de método adaptativo;
//   * resultados vindos de Numeric (double) são sempre Unknown: o double sabe o valor, não o erro;
//   * avisos viram dados (std::vector<NumericWarning>), nunca mensagem impressa.
#pragma once

#include <optional>
#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/error.hpp"        // Result<T> (digits <= 0 = erro previsível)
#include "symmath/core/failure.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/engine/limits.hpp"

namespace symmath {

// Como o erro foi obtido. Rigorous exige aritmética exata/provada; Estimated é adaptação clássica.
enum class BoundKind { Rigorous, Estimated, Unknown };

/**
 * @details Devolve o nome diagnóstico do tipo de cota de erro.
 * @return Nome ASCII do tipo de cota, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* bound_kind_name(BoundKind kind);

// Motivos pelos quais um cálculo numérico parou. Separados de FailureKind: este diz SOBRE O MÉTODO,
// aquele sobre o suporte da operação. StopReason continua restrito ao motor de regras (ver
// engine/rules.hpp): aqui não há motor, logo não há "parou por falta de regras".
enum class NumericStatus {
  Converged,
  GoalNotReached,
  EvaluationLimit,
  RecursionLimit,
  NonIntegrableSingularity,
  StepTooSmall,
  Diverged,
  NotConverged
};

/**
 * @details Devolve o nome diagnóstico do status numérico.
 * @return Nome ASCII do status, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* numeric_status_name(NumericStatus status);

enum class NumericWarning {
  InteriorSingularity,        // singularidade dentro da região de integração
  GoalAboveWorkingPrecision,  // meta acima da precisão de trabalho: inatingível por construção
  ConvergenceNotVerified,     // método adaptativo sem prova
  ExtrapolationUsed,          // resultado depende de extrapolação
  SlowConvergence,            // orçamento consumido perto do limite
  /* [SPRINT-0/DEF-1] append-only no fim: bordas pi/e foram DIGITIZADAS via transcendental_digits
   * antes da quadratura (canal numv já existente). O valor segue Estimated como sempre; o custo
   * honesto da digitalização entra na cota como |f(borda)|·desvio por extremidade (witness R5),
   * e este aviso rotula COMO DADO que a fronteira não é racional exato. */
  BoundaryDigitized
};

/**
 * @details Devolve o nome diagnóstico do aviso numérico.
 * @return Nome ASCII do aviso, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* numeric_warning_name(NumericWarning warning);

// Valor com raio: |verdadeiro - value| <= error. Error zero com BoundKind::Rigorous significa EXATO.
struct Approximation {
  Rational value;
  Rational error;                        // nunca negativo por construção
  BoundKind bound = BoundKind::Unknown;

  /**
   * @details Verifica se a aproximação tem rastreio de erro confiável.
   * @return true quando bound não é Unknown.
   */
  SYMMATH_API bool trustworthy() const { return bound != BoundKind::Unknown; }
  /**
   * @details Verifica se a aproximação é exata.
   * @return true quando bound é Rigorous e error é zero.
   */
  SYMMATH_API bool exact() const { return bound == BoundKind::Rigorous && error.is_zero(); }
};

/**
 * @details Devolve o valor racional de uma aproximação confiável.
 * @return O valor racional quando a aproximação é confiável, ou std::nullopt em caso contrário.
 * @note O default Approximation{} devolve nullopt, sem zero mágico.
 */
SYMMATH_API std::optional<Rational> trusted_value(const Approximation& approximation);

// Parte imaginária tem o mesmo rastreio: complexos não têm ordem total, então comparação aqui seria
// mentira silenciosa (mesma filosofia de compare_values).
struct ComplexApproximation {
  Approximation re;
  Approximation im;
};

// nullopt significa "ignorar" (o Infinity da Wolfram), não zero nem valor máximo mágico.
struct Goals {
  std::optional<long long> precision_digits;
  std::optional<long long> accuracy_digits;
};

struct NumericLimits {
  long long min_recursion = 0;
  // Alinhado com ResourceLimits::recursion_depth (256). A proposta original pedia 12, o que criava
  // dois orçamentos de recursão com valores diferentes para o mesmo conceito.
  long long max_recursion = 256;
  long long max_evaluations = 100000;
  ResourceLimits resources;
};

struct NumericOptions {
  long long working_digits = 16;   // TETO da precisão; as metas ficam abaixo dele
  Goals goals;
  NumericLimits limits;
  // B-17: comment aligned with the measured implementation (reference: docs/trace_design.md and
  // src/internal/trace.{hpp,cpp}; live wiring documented in evidence/orch-integration/frag-num01.md).
  // The recorded steps are NOT returned inside a result object: this flag gates whether the numeric
  // path contributes its steps to the single module-level collector of src/internal/trace.cpp, which
  // the investor reads through symmath::trace_drain()/trace_clear(). The collector itself exists only
  // when the library is built with -DSYMMATH_TRACE=ON; with the toggle off, TRACE_STEP expands to
  // ((void)0) and no collection code compiles, so the shipped path keeps contract C1 and pays zero
  // cost. Declaration, type and default value are unchanged by this comment.
  bool record_trace = false;
};

/**
 * @details Avalia a expressão com dígitos declarados quando a trajetória é exata em Q.
 * @param digits dígitos declarados; valores <= 0 são rejeitados.
 * @return Result com Approximation Rigorous de erro zero, ou erro de ausência honesta fora da aritmética exata.
 */
SYMMATH_API Result<Approximation> n_value(const Expression& expression, long long digits,
                                  const Assumptions& assumptions = {});

/**
 * @details Avalia a expressão com dígitos declarados quando a trajetória é exata em Q(i).
 * @param digits dígitos declarados; valores <= 0 são rejeitados.
 * @return Result com ComplexApproximation Rigorous de erro zero, ou erro de ausência honesta fora da aritmética exata em Q(i).
 * @note Primeiro tenta a trajetória real em Q, idêntica a n_value.
 */
SYMMATH_API Result<ComplexApproximation> n_value_complex(const Expression& expression, long long digits,
                                                const Assumptions& assumptions = {});

}  // namespace symmath
