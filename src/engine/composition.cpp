// Composicao e operacoes funcions REAIS: map/nest/fold/select sobre a AST via o walker
// compartilhado (internal/walk.hpp) e reducao beta na unidade privada engine/term_apply.
//
// CONTRATO DE PARADA das rotas iterativas (fixed_point / nest_while): as assinaturas publicas
// puras devolvem apenas Expression; os limites defensivos vem de default_limits() e o estouro
// devolve a ultima forma observavel sem sinalizar erro (gap historico documentado no relatorio).
// [BUG-11/DEC-24(5)] As rotas ITERATIVAS ganharam irmaS com canal de falha NOMEADO
// (*_report / try_*): mesmo nucleo compartilhado => a API antiga permanece byte-idêntica
// por construcao; o struct CompositionOutcome carrega converged/steps_used/FailureKind/reason.
// [BUG-11b (=F13)] compose/nest_list/fold_left (rotas NAO iterativas) ganharam irmaS
// *_report por ADICAO pura: as APIs puras ficam textualmente intactas e cada nucleo
// nomeia a propria ausencia (FailureKind + reason ASCII); ver include/.../composition.hpp.
#include "internal/ast_args.hpp"
#include "internal/iterate.hpp"   // núcleo de ponto fixo compartilhado com patterns
#include "engine/term_apply.hpp"

#include "internal/walk.hpp"
#include "symmath/core/complexity.hpp"  // [MEM-BUDGET] estimate_footprint da cobrança pré-alocação
#include "symmath/core/trap.hpp"
#include "symmath/engine/composition.hpp"
#include "symmath/engine/limits.hpp"
#include "engine/limits_detail.hpp"
#include "symmath/engine/patterns.hpp"  // [DEC-FUT-03] match(): matcher REAL reaproveitado, nao reescrito

#include <optional>
#include <vector>

namespace symmath {
// Declaracoes locais (uso so neste TU; removidas do header publico).
ExprFunction apply_term(const Expression& function_term);
CompositionOutcome apply_term_report(const Expression& function_term, const Expression& argument);
Expression fixed_point(const Expression& expression, ExprFunction function);
std::optional<Expression> map_at_levels(const Expression& expression, ExprFunction function, LevelSpec levels);
bool try_map_thread(ExprMultiFunction function, const std::initializer_list<Expression>& operand_lists, std::vector<Expression>& results, FrontierReport& report);


namespace {

/**
 * @details Valida uma contagem de aplicações, recusando contagem negativa.
 * @param times Contagem de aplicações.
 * @return true quando times é não-negativo.
 * @note Contagem negativa é entrada inválida e a rejeição não retorna.
 */
bool positive_count(long long times) {
  if (times < 0) reject("nest/nest_list: contagem negativa nao tem dominio");
  return true;
}

// [MEM-BUDGET/R4(1)(2)] Cobranca PREFEITURA das alocacoes: estimate_footprint(form) ×
// kFootprintSafetyFactor (fator documentado em limits.hpp: subestimação medida ~1,6x no caso
// pesado) contra o orcamento de default_limits(). A recusa e NOMEADA (FailureKind::ResourceLimit
// + reason ASCII por operacao) — forma parcial jamais publicada como sucesso; `expression` do
// outcome conserva a ultima forma observavel, como ja faz o teto de nos.
// over_memory_budget: versão única over_memory_estimate() em engine/limits.hpp.

/**
 * @details Coleta em pré-ordem as subexpressões que satisfazem um predicado.
 * @param expression Expressão percorrida.
 * @param predicate Predicado de seleção.
 * @return Correspondências em pré-ordem.
 * @note Expressão nula não contribui com correspondências.
 */
std::vector<Expression> collect_matching(const Expression& expression,
                                         const ExpressionPredicate& predicate) {
  if (expression.is_null()) return {};
  std::vector<Expression> out;
  if (predicate(expression)) out.push_back(expression);
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const std::vector<Expression> child_matches =
        collect_matching(ast_arg_at(expression, i), predicate);
    out.insert(out.end(), child_matches.begin(), child_matches.end());
  }
  return out;
}

/**
 * @details Coleta em pré-ordem as subexpressões que casam com um padrão.
 * @param expression Expressão percorrida.
 * @param pattern Padrão usado como filtro.
 * @return Correspondências em pré-ordem.
 * @note Delega ao casamento real de patterns, sem segunda varredura.
 */
std::vector<Expression> collect_pattern_matches(const Expression& expression,
                                                const Pattern& pattern) {
  return collect_matching(expression,
                          [&pattern](const Expression& candidate) { return match(candidate, pattern); });
}

/**
 * @details Testa se todos os operandos são nós List.
 * @param operands Operandos a verificar.
 * @return true somente quando cada operando é List.
 */
bool all_lists(const std::initializer_list<Expression>& operands) {
  for (const Expression& operand : operands)
    if (!is_list(operand)) return false;
  return true;
}

/**
 * @details Conta os argumentos de um operando.
 * @param operand Operando contado.
 * @return Número de argumentos do operando.
 */
std::size_t list_size(const Expression& operand) { return ast_arg_count(operand); }

/**
 * @details Testa se todos os operandos têm o mesmo número de argumentos.
 * @param operands Operandos a comparar.
 * @return true somente quando todos os comprimentos coincidem.
 */
bool aligned_lengths(const std::initializer_list<Expression>& operands) {
  std::size_t expected = 0;
  bool first = true;
  for (const Expression& operand : operands) {
    if (first) { expected = list_size(operand); first = false; continue; }
    if (list_size(operand) != expected) return false;
  }
  return true;
}

/**
 * @details Classifica os operandos de MapThread e nomeia a recusa, quando houver.
 * @param operands Operandos a classificar.
 * @param refusal Motivo nomeado da recusa, quando houver.
 * @return true quando todos são listas de comprimentos alinhados.
 * @note Zero operandos falha o portão de operandos-lista (map_thread_operand_not_a_list):
 * all_lists/aligned_lengths seriam vacuously verdadeiras sem ele.
 */
std::optional<FailureDetail> map_thread_classify(const std::initializer_list<Expression>& operands) {
  if (operands.size() == 0) return FailureDetail::MapThreadOperandNotAList;
  if (!all_lists(operands)) return FailureDetail::MapThreadOperandNotAList;
  if (!aligned_lengths(operands)) return FailureDetail::MapThreadListsLengthMismatch;
  return std::nullopt;   // nullopt = operandos classificáveis
}

/**
 * @details Itera uma função até o ponto fixo com canal estruturado de parada.
 * @param expression Expressão inicial.
 * @param function Função iterada.
 * @return CompositionOutcome com a última forma, passos usados e parada nomeada, se houver.
 * @note Ciclo estrutural registra converged falso com failure None; tetos de nó, iteração e memória são ResourceLimit.
 */
CompositionOutcome fixed_point_core(const Expression& expression, const ExprFunction& function) {
  const ResourceLimits limits = default_limits();
  CompositionOutcome outcome;
  const auto result = internal::iterate_until_stable(
      expression, limits.iterations, function,
      [&](const Expression& form) { return over_memory_estimate(form, limits.memory_budget_bytes); },
      [&](const Expression& form) { return limits.exceeds(count_nodes(form)); },
      [&](const Expression& form) { return over_memory_estimate(form, limits.memory_budget_bytes); },
      /*detect_cycles=*/true, /*null_is_failure=*/true);
  // First-pass PreStepBudget: iterate_until_stable returns last_next, still null
  // before any step ran (passes==0), so the last observable form is the initial
  // expression, not absence. On later passes last_next is the previous step.
  outcome.expression = (result.status == internal::IterateStatus::PreStepBudget &&
                        result.passes == 0)
                           ? expression
                           : result.value;
  outcome.steps_used = result.passes;
  switch (result.status) {
    case internal::IterateStatus::FixedPoint:
      outcome.converged = true;
      break;
    case internal::IterateStatus::Cycle:
      outcome.reason = FailureDetail::FixedPointStructuralCycle;  // failure permanece None (ver cabeçalho)
      break;
    case internal::IterateStatus::NullStep:
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = FailureDetail::FixedPointFunctorReturnsAbsence;
      break;
    case internal::IterateStatus::NodeCeiling:
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = FailureDetail::FixedPointNodeCeilingExceeded;
      break;
    case internal::IterateStatus::PreStepBudget:
    case internal::IterateStatus::AdoptionMemory:
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = FailureDetail::FixedPointMemoryBudgetExceeded;
      break;
    case internal::IterateStatus::IterationCeiling:
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = FailureDetail::FixedPointIterationCeilingExceeded;
      break;
  }
  return outcome;
}

/**
 * @details Aplica uma função enquanto um predicado se mantém, com canal estruturado de parada.
 * @param expression Expressão inicial.
 * @param keep_going Predicado que decide continuar.
 * @param function Função aplicada a cada etapa.
 * @return CompositionOutcome com a última forma, passos usados e parada nomeada, se houver.
 * @note Predicado ainda verdadeiro no teto de iterações é ResourceLimit; orçamento de memória é cobrado antes e depois de cada passo.
 */
CompositionOutcome nest_while_core(const Expression& expression, const ExpressionPredicate& keep_going,
                                   const ExprFunction& function) {
  const ResourceLimits limits = default_limits();
  Expression current = expression;
  CompositionOutcome outcome;
  outcome.expression = expression;
  long long step = 0;
  for (; step < limits.iterations && keep_going(current); ++step) {
    if (over_memory_estimate(current, limits.memory_budget_bytes)) {  // ANTES do predicado e do functor alocarem
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = FailureDetail::NestWhileMemoryBudgetExceeded;
      return outcome;
    }
    current = function(current);
    outcome.expression = current;
    outcome.steps_used = step + 1;
    if (over_memory_estimate(current, limits.memory_budget_bytes)) {  // cobranca na adocao do passo
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = FailureDetail::NestWhileMemoryBudgetExceeded;
      return outcome;
    }
  }
  if (step < limits.iterations) {
    outcome.converged = true;  // loop exited because the predicate went false
    return outcome;
  }
  // Loop exited because the iteration ceiling was reached, but the predicate
  // may have gone false on exactly that last step: re-check before naming a
  // ceiling refusal, so predicate-false-at-the-ceiling is converged=true.
  if (!keep_going(current)) {
    outcome.converged = true;
    return outcome;
  }
  outcome.failure = FailureKind::ResourceLimit;
  outcome.reason = FailureDetail::NestWhilePredicateHoldsAtIterationLimit;
  return outcome;
}

/**
 * @details Aplica uma função nas posições correspondentes de várias listas, por posição.
 * @param function Função aplicada a cada tupla de elementos correspondentes.
 * @param operands Listas zipadas por posição.
 * @param length Número de posições a zipar.
 * @return Lista com o resultado de cada posição, ou nullopt se a função é vazia
 * ou uma posição devolve ausência (nullopt antes de qualquer null chegar a list()).
 */
std::optional<Expression> zip_positions(ExprMultiFunction function,
                         const std::initializer_list<Expression>& operands, std::size_t length) {
  if (!function) return std::nullopt;
  std::vector<Expression> results;
  for (std::size_t position = 0; position < length; ++position) {
    std::vector<Expression> tuple;
    for (const Expression& operand : operands) tuple.push_back(ast_arg_at(operand, position));
    const Expression applied = function(tuple);
    if (applied.is_null()) return std::nullopt;  // ausência interrompe o zip inteiro
    results.push_back(applied);
  }
  return list(results);
}

/**
 * @details Encadeia passos à esquerda com canal estruturado de recusa.
 * @param expression Expressão inicial.
 * @param steps Passos aplicados em ordem.
 * @return CompositionOutcome com a última forma válida, passos aplicados e parada nomeada, se houver.
 * @note Lista vazia, functor nulo e passo ausente têm motivos distintos.
 */
CompositionOutcome compose_core(const Expression& expression,
                                const std::initializer_list<ExprFunction>& steps) {
  CompositionOutcome outcome;
  outcome.expression = expression;
  if (steps.size() == 0) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::ComposeEmptyStepList;
    return outcome;
  }
  Expression current = expression;
  long long applied = 0;
  for (const ExprFunction& step : steps) {
    if (!step) {
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = FailureDetail::ComposeNullFunctor;
      break;
    }
    Expression next = step(current);
    if (next.is_null()) {
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = FailureDetail::ComposeStepReturnsAbsence;
      break;
    }
    current = next;
    ++applied;
  }
  outcome.expression = current;
  outcome.steps_used = applied;
  outcome.converged = !is_failure(outcome.failure);
  return outcome;
}

// Resultado por valor de nest_list_core: outcome + history, sem out-param.
// ok() espelha CompositionOutcome::failed(): sucesso <=> converged e failure None.
struct NestListResult {
  CompositionOutcome outcome;
  std::vector<Expression> history;  // inicial seguida das etapas validas executadas
  bool ok() const { return !outcome.failed(); }
};

/**
 * @details Aplica uma função repetidamente com histórico e canal estruturado de parada.
 * @param expression Expressão inicial.
 * @param times Número de aplicações; zero devolve apenas a inicial.
 * @param function Função aplicada a cada etapa.
 * @return NestListResult com a última forma válida, parada nomeada e histórico, se houver.
 * @note history nunca recebe ausência nem forma acima do orçamento de memória.
 */
NestListResult nest_list_core(const Expression& expression, long long times,
                              const ExprFunction& function) {
  const ResourceLimits limits = default_limits();
  CompositionOutcome outcome;
  outcome.expression = expression;
  std::vector<Expression> history;
  history.assign(1, expression);  // minimo coerente {e}; recusas antes do loop nao avaliam nada
  if (times < 0) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::NestListNegativeTimes;
    return NestListResult{outcome, history};
  }
  if (times > limits.iterations) {
    outcome.failure = FailureKind::ResourceLimit;
    outcome.reason = FailureDetail::NestListIterationCeilingExceeded;
    return NestListResult{outcome, history};
  }
  if (!function) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::NestListNullFunctor;
    return NestListResult{outcome, history};
  }
  for (long long step = 0; step < times; ++step) {
    if (over_memory_estimate(history.back(), limits.memory_budget_bytes)) {  // ANTES de alocar dentro do functor
      outcome.steps_used = static_cast<long long>(history.size() - 1);  // etapas validas executadas
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = FailureDetail::NestListMemoryBudgetExceeded;
      return NestListResult{outcome, history};
    }
    Expression next = function(history.back());
    if (next.is_null()) {
      outcome.steps_used = static_cast<long long>(history.size() - 1);  // etapas validas executadas
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = FailureDetail::NestListFunctorReturnsAbsence;
      return NestListResult{outcome, history};  // history nunca recebe a ausencia: so etapas validas executadas
    }
    if (over_memory_estimate(next, limits.memory_budget_bytes)) {  // cobranca antes de history crescer
      outcome.steps_used = static_cast<long long>(history.size() - 1);  // etapas validas executadas
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = FailureDetail::NestListMemoryBudgetExceeded;
      return NestListResult{outcome, history};  // history nunca recebe a forma acima do orcamento
    }
    history.push_back(next);
  }
  outcome.expression = history.back();
  outcome.steps_used = times;
  outcome.converged = true;  // times==0 -> {e} com sucesso explicito (paridade gr-F13)
  return NestListResult{outcome, history};
}

}  // namespace

ExprFunction apply_term(const Expression& function_term) {
  return [function_term](const Expression& argument) {
    // ExprFunction devolve Expression: ausência (nullopt) vira Expression() nulo neste
    // canal interno (o chamador apply_fn distingue ausência por is_null()).
    const auto applied = term_apply(function_term, argument);
    return applied ? *applied : Expression();
  };
}

CompositionOutcome apply_term_report(const Expression& function_term,
                                          const Expression& argument) {
  // [SHC-205] Named-exceedance channel: mirrors the *_report family semantics (expression keeps
  // the last observable form; converged/failure/reason carry the truth about the stop).
  CompositionOutcome outcome;
  if (function_term.is_null()) {
    // Named refusal, not the default converged=false/failure=None/reason=None:
    // reuse the only "null function_term" literal in the normative tables
    // (minting a dedicated one needs failure_detail/failure_matrix edits,
    // outside this TU). Kind stays InvalidArgument either way.
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::MapTermNullFunctionTerm;
    return outcome;
  }
  const TermApplyOutcome run = term_apply_outcome(function_term, argument);
  outcome.expression = run.expression;
  outcome.converged = run.converged;
  outcome.steps_used = run.rounds_used;
  if (!run.converged) {
    outcome.failure = FailureKind::ResourceLimit;
    outcome.reason = FailureDetail::BetaReductionReachedTheInternalRoundCeilingKBetaRounds;
  } else {
    outcome.failure = FailureKind::None;
  }
  return outcome;
}

std::optional<Expression> map_terms(const Expression& expression, ExprFunction function) {
  return map_at_levels(expression, std::move(function), first_level());
}

std::optional<Expression> map_at_levels(const Expression& expression, ExprFunction function, LevelSpec levels) {
  if (expression.is_null()) return std::nullopt;  // absence is nullopt, never an engaged null
  // [SHC-234] Honest absence must not be reinterpreted as corrupt construction. Measured red state
  // before this fix (probe evidence/probe_s234.*): the beta-ceiling absence of SHC-205 (a faithful null from
  // the functor) flowed into this wrapper, where an optional-wrapped NULL counted as a replacement and
  // the parent rebuild hit the push_operand named reject — leaking a construction error through the pure
  // face, and aborting under the NO_EXCEPTIONS profile (exit 127 measured). The walk now records any
  // element-wise absence and propagates honest absence for the WHOLE mapped tree instead of attempting
  // a rebuild around a null operand; refusal beats publication (owner directive DIR-8). Semantics note
  // registered: an element that cannot be mapped makes the entire mapping absent rather than silently
  // publishing the unmapped neighbours as if complete.
  bool element_absent = false;
  const Expression rebuilt = rewrite_levels(expression, levels,
      [&](const Expression& node, long long) -> std::optional<Expression> {
        const Expression applied = function(node);
        if (applied.is_null()) {
          element_absent = true;
          return std::nullopt;   // local no-op keeps the walk well-formed; absence travels upward
        }
        return std::optional<Expression>(applied);
      });
  if (element_absent) return std::nullopt;
  return rebuilt;
}

std::optional<Expression> compose(const Expression& expression, const std::initializer_list<ExprFunction>& steps) {
  Expression current = expression;
  for (const ExprFunction& step : steps) {
    current = step(current);
    if (current.is_null()) return std::nullopt;   // ausência de um passo interrompe a rota
  }
  return current;
}

ExprFunction compose_functions(ExprFunction outer, ExprFunction inner) {
  return [outer = std::move(outer), inner = std::move(inner)](const Expression& expression) {
    return outer(inner(expression));
  };
}

Expression nest(const Expression& expression, long long times, ExprFunction function) {
  if (!positive_count(times)) return expression;  // unreachable: reject eh [[noreturn]]
  Expression current = expression;
  for (long long step = 0; step < times; ++step) current = function(current);
  return current;
}

std::vector<Expression> nest_list(const Expression& expression, long long times,
                                  ExprFunction function) {
  if (!positive_count(times)) return {expression};
  std::vector<Expression> history{expression};
  for (long long step = 0; step < times; ++step) {
    const Expression next = function(history.back());
    if (next.is_null()) break;  // absence interrupts: stop, do not push or apply to a null
    history.push_back(next);
  }
  return history;
}

Expression nest_while(const Expression& expression, ExpressionPredicate keep_going,
                      ExprFunction function) {
  return nest_while_core(expression, std::move(keep_going), std::move(function)).expression;
}

CompositionOutcome nest_while_report(const Expression& expression, ExpressionPredicate keep_going,
                                          ExprFunction function) {
  return nest_while_core(expression, std::move(keep_going), std::move(function));
}

Expression fold_left(const Expression& initial, const std::vector<Expression>& elements,
                     ExprBinary operation) {
  Expression accumulator = initial;
  for (const Expression& element : elements) accumulator = operation(accumulator, element);
  return accumulator;
}

/**
 * @details Acumula elementos com uma operação binária e canal estruturado de recusa.
 * @param initial Acumulador inicial.
 * @param elements Elementos acumulados em ordem.
 * @param operation Operação binária de acumulação.
 * @return CompositionOutcome com o acumulador final e parada nomeada, se houver.
 * @note Lista vazia é sucesso legítimo com zero aplicações; teto de iterações e memória são ResourceLimit.
 */
CompositionOutcome fold_left_core(const Expression& initial,
                                  const std::vector<Expression>& elements,
                                  const ExprBinary& operation) {
  const ResourceLimits limits = default_limits();
  CompositionOutcome outcome;
  outcome.expression = initial;
  if (initial.is_null()) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::FoldLeftNullInitial;
    return outcome;
  }
  if (!operation) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::FoldLeftNullOperation;
    return outcome;
  }
  if (elements.size() > static_cast<std::size_t>(limits.iterations)) {
    outcome.failure = FailureKind::ResourceLimit;
    outcome.reason = FailureDetail::FoldLeftIterationCeilingExceeded;
    return outcome;
  }
  Expression accumulator = initial;
  long long applied = 0;
  for (const Expression& element : elements) {
    if (element.is_null()) {
      outcome.steps_used = applied;
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = FailureDetail::FoldLeftNullElement;
      return outcome;
    }
    if (over_memory_estimate(accumulator, limits.memory_budget_bytes)) {  // ANTES de alocar dentro da operacao
      outcome.steps_used = applied;
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = FailureDetail::FoldLeftMemoryBudgetExceeded;
      return outcome;
    }
    Expression next = operation(accumulator, element);
    if (next.is_null()) {
      outcome.steps_used = applied;
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = FailureDetail::FoldLeftOperationReturnsAbsence;
      return outcome;
    }
    if (over_memory_estimate(next, limits.memory_budget_bytes)) {  // cobranca antes de adotar o acumulado
      outcome.steps_used = applied;
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = FailureDetail::FoldLeftMemoryBudgetExceeded;
      return outcome;
    }
    accumulator = next;
    ++applied;
  }
  outcome.expression = accumulator;
  outcome.steps_used = applied;
  outcome.converged = true;
  return outcome;
}

CompositionOutcome compose_report(const Expression& expression,
                                       const std::initializer_list<ExprFunction>& steps) {
  return compose_core(expression, steps);
}

CompositionOutcome nest_list_report(const Expression& expression, long long times,
                                         ExprFunction function, std::vector<Expression>& history) {
  NestListResult result = nest_list_core(expression, times, function);
  history = std::move(result.history);
  return result.outcome;
}

CompositionOutcome fold_left_report(const Expression& initial,
                                         const std::vector<Expression>& elements,
                                         ExprBinary operation) {
  return fold_left_core(initial, elements, operation);
}

Expression fixed_point(const Expression& expression, ExprFunction function) {
  return fixed_point_core(expression, std::move(function)).expression;
}

CompositionOutcome fixed_point_report(const Expression& expression, ExprFunction function) {
  return fixed_point_core(expression, std::move(function));
}

std::vector<Expression> select_subexpressions(const Expression& expression,
                                              ExpressionPredicate predicate) {
  return collect_matching(expression, predicate);
}

bool try_select_subexpressions(const Expression& expression, ExpressionPredicate predicate,
                               std::vector<Expression>& matches, FrontierReport& report) {
  matches.clear();
  if (expression.is_null()) {
    report = FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::SelectNullExpression};
    return false;
  }
  matches = collect_matching(expression, predicate);
  report = FrontierReport{expression, FailureKind::None, FailureDetail::None};  // vazio legitimo = classe-L
  return true;
}

// [DEC-FUT-03] Face por PADRAO ESTRUTURAL: reusa o traversal pre-order acima + match() real de
// patterns.hpp; `Pattern` é tipo-valor sem estado nulo => nenhum motivo novo nasceu aqui (ver
// bloco normativo em composition.hpp e docs/MIGRATION.md). Gate/relatorio idênticos à irma.
std::vector<Expression> select_subexpressions(const Expression& expression, const Pattern& pattern) {
  return collect_pattern_matches(expression, pattern);
}

bool try_select_subexpressions(const Expression& expression, const Pattern& pattern,
                               std::vector<Expression>& matches, FrontierReport& report) {
  matches.clear();
  if (expression.is_null()) {
    report = FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::SelectNullExpression};
    return false;
  }
  matches = collect_pattern_matches(expression, pattern);
  report = FrontierReport{expression, FailureKind::None, FailureDetail::None};  // vazio legitimo = classe-L
  return true;
}

std::optional<Expression> map_thread(ExprMultiFunction function,
                      const std::initializer_list<Expression>& operand_lists) {
  std::vector<Expression> results;
  FrontierReport report;
  if (!try_map_thread(std::move(function), operand_lists, results, report)) return std::nullopt;
  return report.expression;
}

bool try_map_thread(ExprMultiFunction function, const std::initializer_list<Expression>& operand_lists,
                    std::vector<Expression>& results, FrontierReport& report) {
  results.clear();
  if (const auto refusal = map_thread_classify(operand_lists)) {
    report = FrontierReport{Expression(), FailureKind::InvalidArgument, *refusal};
    return false;
  }
  if (!function) {
    // Named refusal instead of bad_function_call from an empty std::function.
    // Reuse the closest Engine InvalidArgument list-map literal: no dedicated
    // MapThread-null-functor literal exists in the normative tables.
    report = FrontierReport{Expression(), FailureKind::InvalidArgument,
                            FailureDetail::MapListNullFunctor};
    return false;
  }
  std::size_t length = 0;
  for (const Expression& operand : operand_lists) { length = list_size(operand); break; }
  const std::optional<Expression> zipped = zip_positions(function, operand_lists, length);
  if (!zipped) {
    // A position returned absence: refuse the whole zip rather than feed a
    // null operand to list(). Same reuse note as the null-function case.
    report = FrontierReport{Expression(), FailureKind::InvalidArgument,
                            FailureDetail::MapListElementReturnsAbsence};
    return false;
  }
  report = FrontierReport{*zipped, FailureKind::None, FailureDetail::None};
  results = zipped->args();
  return true;
}

// [MAP/APPLY] Núcleo compartilhado do mapa por ELEMENTOS de um nó List — ÚNICA fonte de
// verdade da rota (a face pura devolve apenas o list() construído; paridade por construção,
// padrão DEC-15/DES12-F). Determinismo de ordem: a saída segue a ordem literal dos args do
// List (M1 medido no oráculo); lista vazia percorre zero passos e publica list() legítimo
// (sucesso classe-L, M7={}). Ausência honesta de elemento aborta a rota inteira com vetor
// limpo — vizinhos mapas jamais são publicados como se completos (DIR-8/[SHC-234]).
namespace {

// Resultado por valor de map_list_core: results + refusal (nullopt = sucesso), sem out-params.
struct MapListResult {
  std::vector<Expression> results;  // vazios em recusa
  std::optional<FailureDetail> refusal;
  bool ok() const { return !refusal.has_value(); }
};

/**
 * @details Aplica uma função a cada elemento de um nó List, com motivo de recusa nomeado.
 * @param fn Função aplicada a cada elemento.
 * @param seq Nó List de elementos.
 * @return MapListResult com os resultados por elemento ou o motivo nomeado da recusa.
 * @note Função vazia, alvo não-List e elemento ausente têm motivos distintos; recusa devolve results vazio.
 */
MapListResult map_list_core(const ExprFunction& fn, const Expression& seq) {
  if (!fn) return MapListResult{std::vector<Expression>{}, FailureDetail::MapListNullFunctor};
  if (!is_list(seq)) return MapListResult{std::vector<Expression>{}, FailureDetail::MapListOperandNotAList};
  std::vector<Expression> results;
  for (std::size_t i = 0; i < ast_arg_count(seq); ++i) {
    const Expression element = ast_arg_at(seq, i);
    const Expression applied = fn(element);
    if (applied.is_null())
      return MapListResult{std::vector<Expression>{}, FailureDetail::MapListElementReturnsAbsence};
    results.push_back(applied);
  }
  return MapListResult{std::move(results), std::nullopt};
}

}  // namespace

std::optional<Expression> map_list(ExprFunction fn, const Expression& seq) {
  std::vector<Expression> results;
  FrontierReport report;
  if (!try_map_list(std::move(fn), seq, results, report)) return std::nullopt;
  return list(results);
}

bool try_map_list(ExprFunction fn, const Expression& seq,
                  std::vector<Expression>& results, FrontierReport& report) {
  const MapListResult mapped = map_list_core(std::move(fn), seq);
  results = mapped.results;  // vazio em recusa, como antes (limpo antes do nucleo)
  if (!mapped.ok()) {
    report = FrontierReport{Expression(), FailureKind::InvalidArgument, *mapped.refusal};
    return false;
  }
  report = FrontierReport{list(results), FailureKind::None, FailureDetail::None};
  return true;
}

std::optional<Expression> map_term(const Expression& function_term, const Expression& seq) {
  if (function_term.is_null()) return std::nullopt;  // porta: "map_term_null_function_term"
  // Redução beta delegada à MESMA unidade da casa (apply_term/term_apply): nenhuma segunda
  // implementacao de substituicao nasce aqui. As recusas do alvo (nao-List, elemento ausente)
  // atravessam pelo núcleo nomeado do mapa puro — mesmo vocabulário canônico, sem alias.
  std::vector<Expression> results;
  FrontierReport report;
  if (!try_map_list(apply_term(function_term), seq, results, report)) return std::nullopt;
  return list(results);
}

std::optional<Expression> apply_fn(const Expression& function_term, const Expression& args) {
  FrontierReport report;
  if (!try_apply_fn(function_term, args, report)) return std::nullopt;
  return report.expression;
}

bool try_apply_fn(const Expression& function_term, const Expression& args,
                  FrontierReport& report) {
  if (function_term.is_null()) {
    report = FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::ApplyFnNullTerm};
    return false;
  }
  if (!is_list(args)) {
    report = FrontierReport{Expression(), FailureKind::InvalidArgument,
                            FailureDetail::ApplyFnTargetNotAList};
    return false;
  }
  // Forma estrutural IDÊNTICA à de apply_to_args (troca de cabeca sobre os argumentos da
  // lista; nada reduzido nesta etapa — D10). Sem segunda verdade: o core do node é reusado.
  report = FrontierReport{apply_to_args(function_term, args), FailureKind::None, FailureDetail::None};
  return true;
}

}  // namespace symmath
