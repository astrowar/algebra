// ESQUELETO: derivacao ainda nao existe; operadores sao valores, sem reducao.
#include "symmath/calculus/differentiate.hpp"

namespace symmath {

Expression differentiate(const Expression& expression, const Expression&) { return expression; }

Expression differentiate(const Expression& expression, const Expression&, const Assumptions&) {
  return expression;
}

Expression differentiate(const Expression& expression, const Expression&, long long order) {
  return order <= 0 ? expression : Expression();
}

Expression derivative_operator(const Expression& function_term,
                               const std::vector<long long>& orders) {
  // Reutiliza o no do nucleo (Derivative); a identidade Derivative[0][f] == f ja vive la.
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
  // Glue puro: aplica o operador a um argumento via diferenciacao formal (hoje stub).
  return [operator_expression](const Expression& argument) {
    return differentiate(apply_function(operator_expression, {argument}), symbol("x"));
  };
}

// TODO(Algebra Engine): regras de derivacao formal sobre a AST (soma, produto, cadeia,
// potencias de expoente racional) usando a forma canonica de polinomio como base; e
// reducao do operador quando aplicado a uma funcao concreta.

}  // namespace symmath
