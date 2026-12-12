// ESQUELETO: operacoes funcions sem traversal nem reducao beta.
#include "symmath/engine/composition.hpp"

namespace symmath {

ExprFunction apply_term(const Expression& function_term) {
  return [function_term](const Expression& argument) {
    return apply_function(function_term, {argument});
  };
}

Expression map_terms(const Expression& expression, ExprFunction) { return expression; }

Expression map_at_levels(const Expression& expression, ExprFunction, LevelSpec) {
  return expression;
}

Expression map_thread(ExprMultiFunction, const std::initializer_list<Expression>&) {
  return Expression();
}

Expression compose(const Expression& expression,
                   const std::initializer_list<ExprFunction>&) {
  return expression;
}

ExprFunction compose_functions(ExprFunction outer, ExprFunction inner) {
  // Composicao de valores: e pura e ja pode ser representada, mas nada a executa.
  return [outer = std::move(outer), inner = std::move(inner)](const Expression& expression) {
    return outer(inner(expression));
  };
}

Expression nest(const Expression& expression, long long, ExprFunction) { return expression; }

std::vector<Expression> nest_list(const Expression&, long long, ExprFunction) { return {}; }

Expression nest_while(const Expression& expression, ExpressionPredicate, ExprFunction) {
  return expression;
}

Expression fold_left(const Expression& initial, const std::vector<Expression>&, ExprBinary) {
  return initial;
}

Expression fixed_point(const Expression& expression, ExprFunction) { return expression; }

std::vector<Expression> collect_subexpressions(const Expression&, ExpressionPredicate) {
  return {};
}

// TODO(Transformation Engine):
//  * map_terms / map_at_levels / collect_subexpressions: percorrer a AST conforme
//    LevelSpec e reconstruir nos alterados;
//  * map_thread: exigir operandos com o mesmo comprimento e alinhar por posicao;
//  * nest / nest_list / nest_while: iterar respeitando ResourceLimits;
//  * fold_left: acumular sobre os elementos de um no List;
//  * fixed_point: deteccao de ciclos (formas ja visitadas por igualdade estrutural).

}  // namespace symmath
