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

SYMMATH_API const char* numeric_warning_name(NumericWarning warning);

// Valor com raio: |verdadeiro - value| <= error. Error zero com BoundKind::Rigorous significa EXATO.
struct Approximation {
  Rational value;
  Rational error;                        // nunca negativo por construção
  BoundKind bound = BoundKind::Unknown;

  SYMMATH_API bool trustworthy() const { return bound != BoundKind::Unknown; }
  SYMMATH_API bool exact() const { return bound == BoundKind::Rigorous && error.is_zero(); }
};

// Leitura defensiva ADITIVA (DEC-07=B / F10 item 2): o único caminho SONORO de sair um valor
// daqui. O default Approximation{} tem value==Rational() — um ZERO MÁGICO para quem lê `.value`
// sem checar `trustworthy()`. Esta função devolve std::nullopt em toda aproximação não
// confiável: ausência tipada no lugar do zero silencioso. Quem usar `.value` diretamente assume
// a checagem manual (pinada em goldens: default => nullopt; Rigorous/Estimated => o valor).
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

// N[expr, n]: avaliação com dígitos declarados. NÃO é stub: quando a trajetória do argumento é
// EXATA em Q, devolve Approximation com BoundKind::Rigorous e error 0 (trajetória auditável via
// trace); fora da aritmética exata (pi, sqrt(2), transcendentes em pontos racionais) devolve
// ausência honesta (absent/Unknown) em vez de fabricar valor. digits <= 0 é rejeitado.
// Implementação: src/numeric/value.cpp (n_value).
SYMMATH_API Result<Approximation> n_value(const Expression& expression, long long digits,
                                  const Assumptions& assumptions = {});

// [P1-a/§5.0] Face IRMÃ gaussiana: mesma política de n_value, porém a trajetória pode dobrar em
// Q(i) EXATO (literal "I", complex_number e combinações Add/Mul/Pow-inteiro literais). Quando
// fecha, publica ComplexApproximation com re/im independentes RIGOROSAS e error zero; fora da
// aritmética exata em Q(i) (branch semantics de pow(-1,1/2), pi, ilha double) permanece AUSÊNCIA
// honesta — ausência != palpite. O n_value original NÃO muda: trajetórias reais seguem idênticas
// bit-a-bit (goldens preservados). Implementação: src/numeric/value.cpp.
SYMMATH_API Result<ComplexApproximation> n_value_complex(const Expression& expression, long long digits,
                                                const Assumptions& assumptions = {});

}  // namespace symmath
