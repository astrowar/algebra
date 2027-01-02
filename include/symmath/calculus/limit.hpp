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
//   * valores estendidos (+-∞, Indeterminate) são nós Numeric::Extended, fora de Rational.
#pragma once
#include "symmath/core/api.hpp"

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "symmath/core/assumptions.hpp"   // ConditionPolicy, Assumptions
#include "symmath/core/expression.hpp"
#include "symmath/core/failure_enums.hpp"       // FailureKind em todo resultado estruturado
#include "symmath/core/proof_origin.hpp"  // [SPRINT-2/F1] ProofOrigin append-only nos Results
#include "symmath/engine/limits.hpp"      // ResourceLimits compartilhado

namespace symmath {

enum class DirectionKind { TwoSided, FromAbove, FromBelow, Complex, Angle };

   // diagnostico

struct Direction {
  DirectionKind kind = DirectionKind::TwoSided;
  Expression angle{};   // usado apenas com DirectionKind::Angle
};

struct LimitPoint {
  Expression variable;             // variavel como Expressao: comparacao estrutural, coerente
                                   // com series/solve e com D[f, f[x]] das paginas
  std::optional<Expression> target;   // nullopt = alvo não fornecido (recusa nomeada, nunca ∞)
  Direction direction;
};


/**
 * @details Monta um ponto de limite a partir de variável, alvo e direção, usando direção bilateral por padrão.
 * @param variable variável tendendo ao alvo
 * @param target alvo do limite (engajado; infinity é nó Extended, não nulo)
 * @param direction lado de aproximação; padrão bilateral
 * @return LimitPoint montado.
 */
SYMMATH_API inline LimitPoint limit_point(const Expression& variable, const Expression& target,
                              Direction direction = {}) {
  return LimitPoint{variable, target, direction};
}

enum class LimitStatus { Exists, DoesNotExist, Bounded, Unknown };

   // diagnostico

struct LimitResult {
  Expression value;                       // valor quando status == Exists (pode ser Extended)
  LimitStatus status = LimitStatus::Unknown;
  Assumptions conditions;                 // condicoes geradas conforme ConditionPolicy
  FailureKind failure = FailureKind::None;   // stubs se declaram NotSupported
  ProofOrigin origin = ProofOrigin::Unverified;   // [SPRINT-2/F1] append-only no fim; Exists por decisão exata fecha ExactComputation, demais statuses ficam Unverified
  // [C-F04 — DECISÃO ADOTADA 2026-12-27] Append-only no fim: intervalo provado
  // (lower, upper) para o conjunto de acumulação/eventual faixa da expressão,
  // publicado SOMENTE quando um intervalo é provável — nunca inventado. Casos
  // publicados: sin/cos oscilantes -> Bounded com (-1, 1) (faixa exata da
  // função); Gamma(z) -> +∞ por Stirling (z -> +∞) -> Exists +∞ com (1, +∞)
  // (para z >= 2, Gamma é crescente com Gamma(2) = 1). Oscilação sem intervalo
  // provado (ex.: sin(x)+1) mantém status Bounded/Unknown e accum_bounds vazio;
  // limites finitos exatos (ex.: gamma(1/x+3) -> 2) também deixam o campo vazio.
  std::optional<std::pair<Expression, Expression>> accum_bounds;

/**
 * @details Indica se o resultado de limite contém um valor publicado.
 * @note True somente quando status == Exists, failure == None e value não é nula:
 * um valor publicado sob Bounded/DoesNotExist/Unknown, ou com failure, não é
 * “resolvido” (mesma régua de SeriesData::resolved()).
 */
  SYMMATH_API bool resolved() const {
    return status == LimitStatus::Exists && failure == FailureKind::None && !value.is_null();
  }
/**
 * @details Indica se o resultado de limite gerou condições de validade.
 * @note True quando conditions não está vazia.
 */
  SYMMATH_API bool needs_conditions() const { return !conditions.empty(); }

  // [ROM-PAS-6] Membros especiais fora de linha (corpo em limit.cpp): explicitamente defaulted,
  // portanto o tipo continua aggregate. Um consumidor que copia/destroi um resultado deixa de
  // instanciar as destruccoes aninhadas no proprio objeto.
  SYMMATH_API LimitResult();
  /// Destrutor defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API ~LimitResult();
  /// Construtor de cópia defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API LimitResult(const LimitResult&);
  /// Construtor de movimento defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API LimitResult(LimitResult&&) noexcept;
  /// Atribuição por cópia defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API LimitResult& operator=(const LimitResult&);
  /// Atribuição por movimento defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API LimitResult& operator=(LimitResult&&) noexcept;
};

struct LimitOptions {
  ConditionPolicy conditions = ConditionPolicy::Automatic;   // GenerateConditions
  ResourceLimits limits;
};

// Pedido unificado de limite escalar: o UNICO ponto de entrada para quem
// despacha por forma (ex.: adaptador/REPL). A montagem do LimitPoint mora
// aqui na biblioteca, em vez de reimplementada em cada chamador.
struct LimitCall {
  Expression expression;
  Expression variable;
  Expression target;
  Direction direction = {};
  Assumptions assumptions = {};
  LimitOptions options = {};
};

/**
 * @details [KNOWN LIMITATION — DEC-10=C / origem CAL-002; temporária até DEC-04/A] `limit` nao checa dominio lateral: o ramo de continuidade exata (src/calculus/limit_detail.cpp:409, com eval_pow:63) avalia direto ignorando a direcao, entao limit(sqrt(x), x→0) publica Exists 0 tambem em TwoSided/FromBelow — sobre ℝ puro o dominio e so a direita.
 * @return LimitResult produzido pela operação.
 * @note Convenção pinada em tests/calculus_derivative_limit_test.cpp (cenario "dec10-convencao-temporaria-bilateral-ramo"). Quando DEC-04/A chegar: esses casos viram Unknown (falta de dominio lateral); 0+ = 0 e a rota de polos (+-∞/DoesNotExist) permanecem inalterados.
 * `assumptions` é aceito por compatibilidade de assinatura (convenção A3), mas hoje as
 * regras escalares de limit() não o consultam: ele é repassado por limit_vector e descartado
 * em limit/limit_nested/limit_multivariate. Não prometa regra condicionada por hipótese aqui.
 */
SYMMATH_API LimitResult limit(const Expression& expression, const LimitPoint& point,
                  const Assumptions& assumptions = {}, const LimitOptions& options = {});

// Despacha LimitCall montando o LimitPoint (mesma face limit()).
SYMMATH_API LimitResult limit_call(const LimitCall& call);

/**
 * @details Limites aninhados: a ORDEM do vetor importa e deve ser respeitada literalmente.
 * @return LimitResult produzido pela operação.
 */
SYMMATH_API LimitResult limit_nested(const Expression& expression,
                         const std::vector<LimitPoint>& points,
                         const Assumptions& assumptions = {}, const LimitOptions& options = {});

/**
 * @details Limite simultaneo multivariado: existencia nao se deduz dos limites iterados.
 * @return LimitResult produzido pela operação.
 */
SYMMATH_API LimitResult limit_multivariate(const Expression& expression,
                               const std::vector<LimitPoint>& points,
                               const Assumptions& assumptions = {},
                               const LimitOptions& options = {});

// --- canal componente-a-componente (decisao N4 = OPCAO_A) ---------------------------------
//
// Análogo escalar de `limit_nested`: o mesmo LimitPoint vale para TODOS os elementos do nó
// List e a ordem é literal. `limit(List, ...)` continua devolvendo ausência estruturada
// (pin XD6a em tests/cross_domain_test.cpp); o consumo vetor-like passa por AQUI.
// PROPAGAÇÃO HONESTA: o primeiro componente SEM valor (Unknown/DoesNotExist/Bounded ou falha
// do caminho escalar) bloqueia o canal; os componentes já resolvidos permanecem reportáveis
// em `components` (o bloqueante entra com seu próprio status — nada de palpite).
// Mapeamento documentado do motivo: falha estruturada do escalar propaga verbatim
// (InvalidArgument aproximação, ResourceLimit orçamento); quando o escalar respondeu sem
// falha mas sem valor, o motivo é NotSupported ("as regras nao cobrem esta forma").
// Lista vazia eh caso DETERMINISTICAMENTE definido: completo() == true com zero componentes.
struct LimitVectorResult {
  std::vector<LimitResult> components;   // um por componente processado (inclui o bloqueante)
  std::optional<std::size_t> blocked_at;   // indice do 1º componente sem valor
  FailureKind failure = FailureKind::None;

/**
 * @details Completo = todos os elementos processados com valor e sem motivo estruturado declarado (entrada fora do dominio também é incomplete: nada foi processado).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
  SYMMATH_API bool complete() const {
    return !blocked_at.has_value() && failure == FailureKind::None;
  }
};

/**
 * @details Aplica o mesmo ponto de limite a cada componente de uma expressão List, na ordem literal.
 * @param vector_expression expressão List cujos elementos são avaliados
 * @param point ponto de limite comum a todos os componentes
 * @return Componentes resolvidos até o primeiro sem valor, que bloqueia o canal com motivo nomeado.
 */
SYMMATH_API LimitVectorResult limit_vector(const Expression& vector_expression,
                                          const LimitPoint& point,
                                          const Assumptions& assumptions = {},
                                          const LimitOptions& options = {});

}  // namespace symmath
