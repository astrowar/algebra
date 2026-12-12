// Derivacao REAL: regras formais em calculus/diff_detail (privado deste modulo). O contrato
// publica mantem as duas visoes do esqueleto — expressao e operador — com ausencia honesta:
// formas fora do dominio das regras devolvem Expression() nula (contrato de core/failure.hpp),
// ordem negativa continua sendo entrada invalida (reject), e as regras do usuario sao aplicadas
// ANTES da derivacao interna via rewrite() do engine (semantica registrada no relatorio).
#include "symmath/core/trap.hpp"
#include "symmath/calculus/differentiate.hpp"

#include "calculus/diff_detail.hpp"
#include "symmath/engine/definitions.hpp"   // rewrite(expression, table)

namespace symmath {

namespace {

Expression or_null(const std::optional<Expression>& value) {
  return value ? *value : Expression();
}

// Ordem precisa ser inteiro nao negativo; fracionaria/simbolica exigiria prova de integralidade.
std::optional<long long> integral_order(const Expression& order) {
  const auto value = order.try_rational();
  if (!value || !value->is_integer()) return std::nullopt;
  const Integer integer_value = value->numerator();
  if (!integer_value.fits_long_long()) return std::nullopt;
  return integer_value.to_long_long();
}

Expression apply_order(const Expression& expression, const Expression& variable, long long order,
                       const Assumptions& assumptions) {
  Expression current = expression;
  for (long long step = 0; step < order; ++step) {
    auto next = diff_core(current, variable, assumptions);
    if (!next) return Expression();
    current = *next;
  }
  return current;
}

}  // namespace

Expression differentiate(const Expression& expression, const Expression& variable) {
  return or_null(diff_core(expression, variable, Assumptions{}));
}

Expression differentiate(const Expression& expression, const Expression& variable,
                         const Assumptions& assumptions) {
  // Hipoteses com efeito registrado: |x| so deriva sob nonzero(x)/positive(x) (diff_detail).
  return or_null(diff_core(expression, variable, assumptions));
}

Expression differentiate(const Expression& expression, const Expression& variable, long long order) {
  if (order < 0)
    reject("differentiate: ordem negativa — use integrate(); ordem zero eh identidade");
  return apply_order(expression, variable, order, Assumptions{});
}

Expression differentiate(const Expression& expression, std::initializer_list<DiffVar> variables) {
  // Parciais mistas aplicadas em sequencia; ordens negativas sao o mesmo erro mal-formado
  // da sobrecarga escalar, fracionarias sao ausencia honesta (nao ha prova aqui).
  Expression current = expression;
  for (const DiffVar& entry : variables) {
    const auto order = integral_order(entry.order);
    if (!order) return Expression();
    if (*order < 0) reject("differentiate: ordem negativa — use integrate()");
    auto next = apply_order(current, entry.variable, *order, Assumptions{});
    if (next.is_null()) return Expression();
    current = next;
  }
  return current;
}

Expression differentiate(const Expression& expression, const Expression& variable,
                         const RewriteTable& user_rules) {
  // Semantica escolhida: as definicoes do usuario REESCREVEM a funcao antes de derivar
  // (regras de propria forma f[x_] := ... exigiriam padroes de derivada, gap registrado).
  const RewriteOutcome outcome = rewrite(expression, user_rules);
  if (outcome.failed() || outcome.expression.is_null()) return Expression();
  return or_null(diff_core(outcome.expression, variable, Assumptions{}));
}

Expression derivative_of(const Expression& function_term, const std::vector<long long>& orders) {
  for (const long long order : orders)
    if (order < 0)
      reject("derivative_of: ordem negativa nao significa integral neste projeto");
  return derivative_term(function_term, orders);
}

bool is_derivative_operator(const Expression& expression) { return is_derivative(expression); }

std::vector<long long> derivative_orders(const Expression& expression) {
  std::vector<long long> orders;
  if (!is_derivative(expression)) return orders;
  const auto args = expression.args();
  if (args.size() < 2 || !is_list(args[1])) return orders;
  for (const auto& element : args[1].args()) {
    if (element.type() != NodeType::Rational) continue;
    // Ordens de derivação são contagens pequenas. Fora do intervalo ignoramos em vez de
    // truncar; copiamos o valor porque rational_value() devolve por valor.
    const Integer order_value = element.rational_value().numerator();
    if (order_value.fits_long_long()) orders.push_back(order_value.to_long_long());
  }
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

}  // namespace symmath