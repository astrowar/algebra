// Composicao e operacoes funcions REAIS: map/nest/fold/select sobre a AST via o walker
// compartilhado (internal/walk.hpp) e reducao beta na unidade privada engine/term_apply.
//
// CONTRATO DE PARADA das rotas iterativas (fixed_point / nest_while): as assinaturas publicas
// devolvem apenas Expression, sem canal de falha; os limites defensivos vem de default_limits()
// e o estouro devolve a ultima forma observavel em vez de sinalizar erro (gap documentado no
// relatorio: TransformOptions/RewriteOptions tem campos proprios, estas funcoes nao).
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
  const ResourceLimits limits = default_limits();
  Expression current = expression;
  for (long long step = 0; step < limits.iterations && keep_going(current); ++step)
    current = function(current);
  return current;  // teto interno: ultima forma observavel (sem canal de falha na assinatura)
}

Expression fold_left(const Expression& initial, const std::vector<Expression>& elements,
                     ExprBinary operation) {
  Expression accumulator = initial;
  for (const Expression& element : elements) accumulator = operation(accumulator, element);
  return accumulator;
}

Expression fixed_point(const Expression& expression, ExprFunction function) {
  const ResourceLimits limits = default_limits();
  std::vector<Expression> seen{expression};
  Expression current = expression;
  for (long long step = 0; step < limits.iterations; ++step) {
    Expression next = function(current);
    if (next.is_null() || next == current) return next;
    if (limits.exceeds(count_nodes(next))) return next;  // teto de nos: forma observavel
    for (const Expression& form : seen)
      if (form == next) return next;  // ciclo structural: estabiliza na reaparencia
    seen.push_back(next);
    current = next;
  }
  return current;  // teto de iteracoes: devolve a ultima forma (gap documentado)
}

std::vector<Expression> select_subexpressions(const Expression& expression,
                                              ExpressionPredicate predicate) {
  std::vector<Expression> matches;
  collect_matching(expression, predicate, matches);
  return matches;
}

Expression map_thread(ExprMultiFunction function,
                      const std::initializer_list<Expression>& operand_lists) {
  if (!all_lists(operand_lists) || !aligned_lengths(operand_lists))
    return Expression();  // ausencia honesta: operandos nao sao listas alinhadas
  std::size_t length = 0;
  for (const Expression& operand : operand_lists) { length = list_size(operand); break; }
  return zip_positions(function, operand_lists, length);
}

}  // namespace symmath