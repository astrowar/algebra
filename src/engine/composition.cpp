// Composicao e operacoes funcions REAIS: map/nest/fold/select sobre a AST via o walker
// compartilhado (internal/walk.hpp) e reducao beta na unidade privada engine/term_apply.
//
// CONTRATO DE PARADA das rotas iterativas (fixed_point / nest_while): as assinaturas publicas
// puras devolvem apenas Expression; os limites defensivos vem de default_limits() e o estouro
// devolve a ultima forma observavel sem sinalizar erro (gap historico documentado no relatorio).
// [BUG-11/DEC-24(5)] As rotas ITERATIVAS ganharam irmaS com canal de falha NOMEADO
// (*_with_status / try_*): mesmo nucleo compartilhado => a API antiga permanece byte-idêntica
// por construcao; o struct CompositionOutcome carrega converged/steps_used/FailureKind/reason.
#include "engine/term_apply.hpp"

#include "internal/walk.hpp"
#include "symmath/core/trap.hpp"
#include "symmath/engine/composition.hpp"
#include "symmath/engine/limits.hpp"

#include <optional>
#include <vector>

namespace symmath {

namespace {

bool positive_count(long long times) {
  if (times < 0) reject("nest/nest_list: contagem negativa nao tem dominio");
  return true;
}

void collect_matching(const Expression& expression, const ExpressionPredicate& predicate,
                      std::vector<Expression>& out) {
  if (expression.is_null()) return;
  if (predicate(expression)) out.push_back(expression);
  for (const Expression& child : expression.args()) collect_matching(child, predicate, out);
}

bool all_lists(const std::initializer_list<Expression>& operands) {
  for (const Expression& operand : operands)
    if (!is_list(operand)) return false;
  return true;
}

std::size_t list_size(const Expression& operand) { return operand.args().size(); }

bool aligned_lengths(const std::initializer_list<Expression>& operands) {
  std::size_t expected = 0;
  bool first = true;
  for (const Expression& operand : operands) {
    if (first) { expected = list_size(operand); first = false; continue; }
    if (list_size(operand) != expected) return false;
  }
  return true;
}

// Classificacao unica dos operandos do MapThread: motivo literal nomeado para o canal try_*
// (paridade com a recusa silenciosa da API antiga via mesmo predicado).
bool map_thread_classify(const std::initializer_list<Expression>& operands, const char*& refusal) {
  if (!all_lists(operands)) { refusal = "map_thread_operand_not_a_list"; return false; }
  if (!aligned_lengths(operands)) { refusal = "map_thread_lists_length_mismatch"; return false; }
  return true;
}

// Nucleo com canal estruturado — UNICA fonte verdade da rota (a API pura devolve apenas
// .expression; paridade byte-idêntica por construcao). Paradas nomeadas:
//   functor devolve ausencia -> InvalidArgument; node ceiling / teto de iteracoes -> ResourceLimit;
//   reaparecencia estrutural (ciclo) -> converged=false + reason, failure permanece None
//   (nenhuma categoria da casa descreve orbita periodica; o veredito vive em `converged`).
CompositionOutcome fixed_point_core(const Expression& expression, const ExprFunction& function) {
  const ResourceLimits limits = default_limits();
  std::vector<Expression> seen{expression};
  Expression current = expression;
  CompositionOutcome outcome;
  for (long long step = 0; step < limits.iterations; ++step) {
    Expression next = function(current);
    outcome.expression = next;
    outcome.steps_used = step + 1;
    if (next.is_null()) {
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = "fixed_point_functor_returns_absence";
      return outcome;
    }
    if (next == current) { outcome.converged = true; return outcome; }
    if (limits.exceeds(count_nodes(next))) {
      outcome.failure = FailureKind::ResourceLimit;
      outcome.reason = "fixed_point_node_ceiling_exceeded";
      return outcome;
    }
    for (const Expression& form : seen)
      if (form == next) { outcome.reason = "fixed_point_structural_cycle"; return outcome; }
    seen.push_back(next);
    current = next;
  }
  outcome.failure = FailureKind::ResourceLimit;
  outcome.reason = "fixed_point_iteration_ceiling_exceeded";
  return outcome;
}

// Saida pelo teto de iteracoes implica predicado AINDA verdadeiro na ultima avaliacao (a condicao
// `step < iterations` falhou antes do teste do predicado) => nao-convergencia e deterministica.
CompositionOutcome nest_while_core(const Expression& expression, const ExpressionPredicate& keep_going,
                                   const ExprFunction& function) {
  const ResourceLimits limits = default_limits();
  Expression current = expression;
  CompositionOutcome outcome;
  outcome.expression = expression;
  long long step = 0;
  for (; step < limits.iterations && keep_going(current); ++step) {
    current = function(current);
    outcome.expression = current;
    outcome.steps_used = step + 1;
  }
  if (step < limits.iterations) {
    outcome.converged = true;
    return outcome;
  }
  outcome.failure = FailureKind::ResourceLimit;
  outcome.reason = "nest_while_predicate_holds_at_iteration_limit";
  return outcome;
}

Expression zip_positions(ExprMultiFunction function,
                         const std::initializer_list<Expression>& operands, std::size_t length) {
  std::vector<Expression> results;
  for (std::size_t position = 0; position < length; ++position) {
    std::vector<Expression> tuple;
    for (const Expression& operand : operands) tuple.push_back(operand.args()[position]);
    results.push_back(function(tuple));
  }
  return list(results);
}

}  // namespace

ExprFunction apply_term(const Expression& function_term) {
  return [function_term](const Expression& argument) {
    return term_apply(function_term, argument);
  };
}

Expression map_terms(const Expression& expression, ExprFunction function) {
  return map_at_levels(expression, std::move(function), first_level());
}

Expression map_at_levels(const Expression& expression, ExprFunction function, LevelSpec levels) {
  if (expression.is_null()) return expression;
  return rewrite_levels(expression, levels, [&](const Expression& node, long long) {
    return std::optional<Expression>(function(node));
  });
}

Expression compose(const Expression& expression, const std::initializer_list<ExprFunction>& steps) {
  Expression current = expression;
  for (const ExprFunction& step : steps) current = step(current);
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
  for (long long step = 0; step < times; ++step) history.push_back(function(history.back()));
  return history;
}

Expression nest_while(const Expression& expression, ExpressionPredicate keep_going,
                      ExprFunction function) {
  return nest_while_core(expression, std::move(keep_going), std::move(function)).expression;
}

CompositionOutcome nest_while_with_status(const Expression& expression, ExpressionPredicate keep_going,
                                          ExprFunction function) {
  return nest_while_core(expression, std::move(keep_going), std::move(function));
}

Expression fold_left(const Expression& initial, const std::vector<Expression>& elements,
                     ExprBinary operation) {
  Expression accumulator = initial;
  for (const Expression& element : elements) accumulator = operation(accumulator, element);
  return accumulator;
}

Expression fixed_point(const Expression& expression, ExprFunction function) {
  return fixed_point_core(expression, std::move(function)).expression;
}

CompositionOutcome fixed_point_with_status(const Expression& expression, ExprFunction function) {
  return fixed_point_core(expression, std::move(function));
}

std::vector<Expression> select_subexpressions(const Expression& expression,
                                              ExpressionPredicate predicate) {
  std::vector<Expression> matches;
  collect_matching(expression, predicate, matches);
  return matches;
}

bool try_select_subexpressions(const Expression& expression, ExpressionPredicate predicate,
                               std::vector<Expression>& matches, FrontierReport& report) {
  matches.clear();
  if (expression.is_null()) {
    report = FrontierReport{Expression(), FailureKind::InvalidArgument, "select_null_expression"};
    return false;
  }
  collect_matching(expression, predicate, matches);
  report = FrontierReport{expression, FailureKind::None, nullptr};  // vazio legitimo = classe-L
  return true;
}

Expression map_thread(ExprMultiFunction function,
                      const std::initializer_list<Expression>& operand_lists) {
  const char* refusal = nullptr;
  if (!map_thread_classify(operand_lists, refusal)) return Expression();
  std::size_t length = 0;
  for (const Expression& operand : operand_lists) { length = list_size(operand); break; }
  return zip_positions(function, operand_lists, length);
}

bool try_map_thread(ExprMultiFunction function, const std::initializer_list<Expression>& operand_lists,
                    std::vector<Expression>& results, FrontierReport& report) {
  results.clear();
  const char* refusal = nullptr;
  if (!map_thread_classify(operand_lists, refusal)) {
    report = FrontierReport{Expression(), FailureKind::InvalidArgument, refusal};
    return false;
  }
  std::size_t length = 0;
  for (const Expression& operand : operand_lists) { length = list_size(operand); break; }
  Expression zipped = zip_positions(function, operand_lists, length);
  report = FrontierReport{zipped, FailureKind::None, nullptr};
  results = zipped.args();
  return true;
}

}  // namespace symmath