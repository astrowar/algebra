// ESQUELETO: derivacao ainda nao existe; operadores e parciais mistas sao valores.
#include "symmath/calculus/differentiate.hpp"

namespace symmath {

Expression differentiate(const Expression& expression, const Identifier&) { return expression; }

Expression differentiate(const Expression& expression, const Identifier&, long long order) {
  return order <= 0 ? expression : Expression();
}

Expression differentiate(const Expression& expression, std::initializer_list<DiffVar>) {
  // TODO(Algebra Engine): aplicar as derivadas por variavel em sequencia; a ordem das
  // variaveis nao altera o resultado para funcoes suaves, mas isso deve ser verificado,
  // nao assumido (Schwarz).
  return expression;
}

Expression differentiate(const Expression&, const Identifier&, const RewriteTable&) {
  // As regras do usuario entram como valor; o motor deve tenta-las antes das regras internas.
  return Expression();
}

Expression derivative_of(const Expression& function_term, const std::vector<long long>& orders) {
  return derivative_term(function_term, orders);
}

bool is_derivative_operator(const Expression& expression) { return is_derivative(expression); }

std::vector<long long> derivative_orders(const Expression& expression) {
  std::vector<long long> orders;
  if (!is_derivative(expression)) return orders;
  const auto args = expression.args();
  if (args.size() < 2 || !is_list(args[1])) return orders;
  for (const auto& element : args[1].args())
    if (element.type() == NodeType::Literal)
      orders.push_back(element.literal_value().numerator());
  return orders;
}

long long total_order(const Expression& operator_expression) {
  long long sum = 0;
  for (const long long order : derivative_orders(operator_expression)) sum += order;
  return sum;
}

ExprFunction operator_form(const Expression& operator_expression) {
  return [operator_expression](const Expression& argument) {
    return apply_function(operator_expression, {argument});
  };
}

// TODO(Algebra Engine): regras formais de derivacao (soma, produto, cadeia, potencias de
// expoente racional, funcoes inverseas) e reducao do operador aplicado a funcao concreta.

}  // namespace symmath
