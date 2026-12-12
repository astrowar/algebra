// Limites — ESQUELETO (superficie da pagina de referencia de Limit).
//
// A pagina mostra tres coisas que a versao anterior misturava:
//   * limites ANINHADOS, em que a ordem das variaveis muda o resultado;
//   * limites MULTIVARIADOS simultaneos, que podem nao existir mesmo quando os iterados existem;
//   * direcao por cima/por baixo, na Wolfram codificada como -1/+1 (oposto da intuicao).
// As tres viram rotinas e tipos distintos, no espirito ja usado em Index.
//
// Contratos adicionais registrados:
//   * `limit` nunca aceita entrada aproximada: exatidade racional evita a classe de erro
//     documentada em "Possible Issues" (cancelamento numerico);
//   * status distingue "nao existe", "tem cotas" (oscilante) e "nao consegui calcular";
//   * valores estendidos (+-∞, Indeterminate) saoNodeType::Extended, fora de Rational.
#pragma once
#include "symmath/core/api.hpp"


#include <vector>

#include "symmath/core/assumptions.hpp"   // ConditionPolicy, Assumptions
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"       // FailureKind em todo resultado estruturado
#include "symmath/engine/limits.hpp"      // ResourceLimits compartilhado

namespace symmath {

enum class DirectionKind { TwoSided, FromAbove, FromBelow, Complex, Angle };

SYMMATH_API const char* direction_kind_name(DirectionKind kind);   // diagnostico

struct Direction {
  DirectionKind kind = DirectionKind::TwoSided;
  Expression angle;   // usado apenas com DirectionKind::Angle
};

struct LimitPoint {
  Expression variable;             // variavel como Expressao: comparacao estrutural, coerente
                                   // com series/solve e com D[f, f[x]] das paginas
  Expression target;      // Expression() para limites no infinito
  Direction direction;
};

SYMMATH_API inline LimitPoint limit_point(const Expression& variable, const Expression& target,
                              Direction direction = {}) {
  return LimitPoint{variable, target, direction};
}

enum class LimitStatus { Exists, DoesNotExist, Bounded, Unknown };

SYMMATH_API const char* limit_status_name(LimitStatus status);   // diagnostico

struct LimitResult {
  Expression value;                       // valor quando status == Exists (pode ser Extended)
  LimitStatus status = LimitStatus::Unknown;
  Assumptions conditions;                 // condicoes geradas conforme ConditionPolicy
  FailureKind failure = FailureKind::None;   // stubs se declaram NotSupported

  SYMMATH_API bool resolved() const { return !value.is_null(); }
  SYMMATH_API bool needs_conditions() const { return !conditions.empty(); }
};

struct LimitOptions {
  ConditionPolicy conditions = ConditionPolicy::Automatic;   // GenerateConditions
  ResourceLimits limits;
};

SYMMATH_API LimitResult limit(const Expression& expression, const LimitPoint& point,
                  const Assumptions& assumptions = {}, const LimitOptions& options = {});

// Limites aninhados: a ORDEM do vetor importa e deve ser respeitada literalmente.
SYMMATH_API LimitResult limit_nested(const Expression& expression,
                         const std::vector<LimitPoint>& points,
                         const Assumptions& assumptions = {}, const LimitOptions& options = {});

// Limite simultaneo multivariado: existencia nao se deduz dos limites iterados.
SYMMATH_API LimitResult limit_multivariate(const Expression& expression,
                               const std::vector<LimitPoint>& points,
                               const Assumptions& assumptions = {},
                               const LimitOptions& options = {});

}  // namespace symmath
