// Limites REAL por avaliacao exata + analise racional (calculo/limit_detail): pontos de
// continuidade viram valor direto; 0/0 racionais saem por cancel()/gcd; polos resolvem por
// paridade de multiplicidade nas laterais; +-infinito comparando grau-vs-grau. Oscilacao
// detectada sintaticamente vira Bounded ("tem cotas"); qualquer forma fora desses dominios
// devolve Unknown SEM valor — "não sei" nunca vira numero fabricado nem "não existe".
#include "internal/ast_args.hpp"
#include "symmath/calculus/limit.hpp"
#include "calculus/calc_detail.hpp"
#include <functional>

#include "calculus/limit_detail.hpp"
#include "internal/trace.hpp"

namespace symmath {

namespace {

/**
 * @details Monta um resultado de limite desconhecido, sem valor e sem falha estrutural, para ausência honesta.
 * @return LimitResult com status Unknown.
 */
LimitResult make_unknown() {
  LimitResult result;
  result.status = LimitStatus::Unknown;
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details Contrato do header: limit NUNCA aceita entrada aproximada (exatidade racional evita o cancelamento numerico documentado em "Possible Issues").
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Varredura estrutural barata.
 */
bool carries_approximate_approximation(const Expression& expression) {
  if (expression.is_null()) return false;
  if (expression.type() == identity_of(NumericNodeType::Approximate)) return true;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    if (carries_approximate_approximation(ast_arg_at(expression, i))) return true;
  return false;
}

/**
 * @details Converte um resultado interno de ponto em LimitResult, marcando origem exata apenas para Exists sem falha.
 * @param point resultado interno do ponto.
 * @return LimitResult correspondente.
 */
LimitResult from_point(const limit_detail::PointResult& point) {
  LimitResult result;
  result.status = point.status;
  result.failure = point.failure;
  result.accum_bounds = point.accum_bounds;   // [C-F04] chokepoint único: só propaga o provado
  if (point.value) result.value = *point.value;
  /* [SPRINT-2/F1] chokepoint único PointResult->LimitResult: Exists sem falha estruturada é
   * decisão EXATA da rota racional/estendida (canon_rat / limites estendidos provados em
   * limit_detail) => ExactComputation. Demais statuses (DoesNotExist/Bounded/Unknown) não alegam
   * origem de validação: permanecem no default Unverified (ausência != palpite). */
  if (result.status == LimitStatus::Exists && result.failure == FailureKind::None)
    result.origin = ProofOrigin::ExactComputation;
  return result;
}

/**
 * @details Condicoes so quando a politica pede explicitamente (Always) e o caminho usou cancelamento: registra var- != alvo.
 * @return Assumptions produzido pela operação.
 * @note Automatic/Never nao fabricam condicao alguma (contrato do header).
 */
Assumptions conditions_for(const Expression& variable, const Expression& target, bool cancelled,
                           ConditionPolicy policy) {
  Assumptions conditions;
  if (!cancelled || policy != ConditionPolicy::Always) return conditions;
  Assumption item;
  item.kind = PredicateKind::Nonzero;
  item.subject = make_add({variable, make_mul({number(-1), target})});
  return Assumptions{std::vector<Assumption>{item}};
}

/**
 * @details Avalia um limite em um ponto despachando para infinito, alvo finito racional ou alvo finito simbólico, conforme a forma do alvo.
 * @param expression expressão cujo limite é avaliado.
 * @param point ponto de limite (variável, alvo, direção).
 * @param policy política de geração de condições.
 * @param budget orçamento de canonização.
 * @return Resultado do limite; Unknown honesto para direções Complex/Angle sem algoritmo.
 */
LimitResult apply_point(const Expression& expression, const LimitPoint& point,
                        ConditionPolicy policy, CanonBudget& budget) {
  if (!point.target) return make_unknown();   // alvo ausente: ausência honesta (defensivo; limit() já guarda)
  const DirectionKind direction = point.direction.kind;
  if (direction == DirectionKind::Complex || direction == DirectionKind::Angle) {
    TRACE_STEP("limit/direction_unsupported", expression, Expression(),
               "direcao Complex/Angle sem algoritmo aqui: Unknown honesto, nunca palpite");
    return make_unknown();   // modos sem algoritmo aqui: ausencia honesta
  }
  if (limit_detail::is_negative_infinity_bound(*point.target))
    return from_point(limit_detail::infinite_limit(expression, point.variable,
                                                   ExtendedKind::NegInfinity, budget));
  if (is_extended(*point.target)) {
    const ExtendedKind kind = extended_kind_of(*point.target);
    if (kind != ExtendedKind::PosInfinity)
      return make_unknown();
    return from_point(limit_detail::infinite_limit(expression, point.variable, kind, budget));
  }
  const auto target = point.target->try_rational();
  if (!target) {
    // Alvo FINITO SIMBÓLICO (não-racional): número real exato (√2, π, e), variável/parâmetro,
    // constante, raiz (RootOf) ou função customizada. Continuidade simbólica + 0/0 por
    // divisão sintética por (var − target); sem decisão ⇒ Unknown honesto (nunca palpite).
    const auto point_result = limit_detail::symbolic_finite_limit(
        expression, point.variable, *point.target, direction, budget);
    LimitResult result = from_point(point_result);
    result.conditions = conditions_for(point.variable, *point.target,
                                       point_result.used_cancellation, policy);
    return result;
  }
  const auto point_result =
      limit_detail::finite_limit(expression, point.variable, *target, direction, budget);
  LimitResult result = from_point(point_result);
  result.conditions = conditions_for(point.variable, *point.target, point_result.used_cancellation,
                                     policy);
  if (result.status == LimitStatus::Unknown && result.failure == FailureKind::None)
    TRACE_STEP("limit/status_decision", expression, result.value,
               "nenhuma regra cobriu a forma (continuidade/cancelamento/polo/grau): Unknown honesto");
  return result;
}

/**
 * @details Motivo nomeado para o bloqueio: falha estruturada do escalar propaga verbatim; sem valor e sem falha declarada = as regras nao cobrem a forma => NotSupported (categoria do enum).
 * @return FailureKind produzido pela operação.
 */
FailureKind blocking_kind(const LimitResult& component) {
  return is_failure(component.failure) ? component.failure : FailureKind::NotSupported;
}

/**
 * @details Monta um resultado de limite vetorial inválido para entrada sem nó List, com falha nomeada em vez de vazio silencioso.
 * @return LimitVectorResult com failure InvalidArgument e sem componentes.
 */
LimitVectorResult invalid_container() {
  LimitVectorResult result;   // entrada sem no List: motivo nomeado, nunca vazio mudo
  result.failure = FailureKind::InvalidArgument;
  return result;
}

}  // namespace

namespace {
/**
 * @details [SHC-233] Local named guard mirroring the integrate/series family: counts two logarithm nodes whose constant argument folds to a negative rational (outside the real domain).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Same conservative scope as documented at the integration site; existing refusal channel reused (InvalidArgument structured result).
 */
bool limit_detail_carries_duplicate_literal_invalid_log(const Expression& expression) {
  if (expression.is_null()) return false;
  // [ROM-08] Shared traversal owner in calc_detail (identical body to the integration site);
  // threshold stays here.
  const long long occurrences = calc_detail::count_literal_invalid_log_nodes(expression);
  return occurrences >= 2;
}
}  // namespace

LimitResult limit(const Expression& expression, const LimitPoint& point,
                  const Assumptions&, const LimitOptions& options) {
  LimitPoint effective = point;
  if (!effective.target) {
    LimitResult result;
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  // Forma-equação de alvo: lim(f, x, x == a) ≡ lim(f, x, a) (regra de aproximação); vale
  // também com os lados trocados. Alvo x == x é auto-referente: recusado aqui, antes de
  // virar o alvo x (sem esta guarda, cairia em Unknown em vez de InvalidArgument).
  if (relation_kind_of(*effective.target) == RelationKind::Equal &&
      ast_arg_count(*effective.target) == 2 &&
      expr_equal(ast_arg_at(*effective.target, 0), effective.variable) &&
      expr_equal(ast_arg_at(*effective.target, 1), effective.variable)) {
    LimitResult result;
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  if (relation_kind_of(*effective.target) == RelationKind::Equal &&
      ast_arg_count(*effective.target) == 2) {
    if (expr_equal(ast_arg_at(*effective.target, 0), effective.variable))
      effective.target = ast_arg_at(*effective.target, 1);
    else if (expr_equal(ast_arg_at(*effective.target, 1), effective.variable))
      effective.target = ast_arg_at(*effective.target, 0);
  }
  if (expression.is_null() || effective.variable.type() != identity_of(AtomicNodeType::Symbol)) {
    LimitResult result;
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  // [SHC-233] Symmetric literal duplicate-invalid-log guard at the entry: the constant pair
  // log(-1) - log(-1) evaluated to Exists 0 (measured) while series refuses the class since B-03.
  // Conservative scope: CONSTANT arguments folding to a negative rational only (see integrate.cpp note).
  if (limit_detail_carries_duplicate_literal_invalid_log(expression)) {
    LimitResult result;
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  if (carries_approximate_approximation(expression)) {   // F6/gap anterior: contrato "nunca aproxima" agora VALIDADO
    LimitResult result;
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  // Oscilação em alvo FINITO: Bounded aqui. Em ±inf, infinite_limit decide primeiro
  // pela composição (argumento limitado, ex.: sin(1/x) -> 0) e só depois marca Bounded
  // para argumento genuinamente ilimitado — a pré-checagem incondicional roubava os
  // casos de argumento limitado.
  const bool infinite_target =
      limit_detail::is_negative_infinity_bound(*effective.target) ||
      (is_extended(*effective.target) &&
       (extended_kind_of(*effective.target) == ExtendedKind::PosInfinity ||
        extended_kind_of(*effective.target) == ExtendedKind::NegInfinity));
  if (!infinite_target && limit_detail::oscillatory(expression, effective.variable)) {
    TRACE_STEP("limit/oscillatory_bounded", expression, Expression(),
               "oscilacao detectada SINTATICAMENTE (sin/cos de argumento nao limitado): Bounded");
    LimitResult result;
    result.status = LimitStatus::Bounded;
    // [C-F04] sin/cos têm faixa exata provada [-1, 1] em todo R — intervalo de
    // acumulação publicado; o status Bounded permanece (sem valor único).
    result.accum_bounds = std::pair{number(-1), number(1)};
    return result;
  }
  CanonBudget budget{options.limits.max_nodes == 0 ? 4096 : options.limits.max_nodes};
  return apply_point(expression, effective, options.conditions, budget);
}

// Despacho unico: monta o LimitPoint e delega a limit().
LimitResult limit_call(const LimitCall& call) {
  return limit(call.expression, limit_point(call.variable, call.target, call.direction),
               call.assumptions, call.options);
}

LimitResult limit_nested(const Expression& expression, const std::vector<LimitPoint>& points,
                         const Assumptions&, const LimitOptions& options) {
  // Ordem aplicada LITERALMENTE: points[0] primeiro, cada passo sobre o resultado anterior.
  // Um passo nao resolvido propaga seu status — a ordem interna/externa jamais se perde.
  if (points.empty()) {
    LimitResult result;
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  LimitResult current = limit(expression, points[0], {}, options);
  for (std::size_t i = 1; i < points.size() && current.resolved(); ++i)
    current = limit(current.value, points[i], {}, options);
  return current;
}

LimitResult limit_multivariate(const Expression&, const std::vector<LimitPoint>&,
                               const Assumptions&, const LimitOptions&) {
  // GAP documentado: existencia simultanea nao decorre dos iterados e os caminhos especiais
  // exigem deteccao explicita que ainda nao ha — permanece ausencia honesta.
  LimitResult result;
  result.failure = FailureKind::NotSupported;
  return result;
}

/**
 * @details [N4=A] Canal vetor-like: o MESMO ponto vale para todos os elementos do List, em ordem literal.
 * @return LimitVectorResult produzido pela operação.
 * @note O primeiro componente sem valor bloqueia o canal com motivo nomeado; os resolvidos ate ai permanecem reportáveis em `.components` (o bloqueante entra com seu proprio status).
 */
LimitVectorResult limit_vector(const Expression& vector_expression, const LimitPoint& point,
                               const Assumptions& assumptions, const LimitOptions& options) {
  if (!is_list(vector_expression)) return invalid_container();
  LimitVectorResult result;
  for (std::size_t index = 0; index < ast_arg_count(vector_expression); ++index) {
    const Expression element = ast_arg_at(vector_expression, index);
    const LimitResult component = limit(element, point, assumptions, options);
    result.components.push_back(component);
    if (!component.resolved()) {
      TRACE_STEP("limit/vector_blocked", element, Expression(),
                 "componente sem valor: canal bloqueado com motivo nomeado (N4=A)");
      result.blocked_at = index;
      result.failure = blocking_kind(component);
      return result;
    }
  }
  return result;
}

// [ROM-PAS-6] Out-of-line definitions of the public result special members declared in
// include/symmath/calculus/limit.hpp and include/symmath/solver/solve.hpp.

LimitResult::LimitResult() = default;
LimitResult::~LimitResult() = default;
LimitResult::LimitResult(const LimitResult&) = default;
LimitResult::LimitResult(LimitResult&&) noexcept = default;
LimitResult& LimitResult::operator=(const LimitResult&) = default;
LimitResult& LimitResult::operator=(LimitResult&&) noexcept = default;

}  // namespace symmath