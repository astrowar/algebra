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

// --- helpers do canal componente-a-componente [N4=A] -------------------------------------

DerivativeVectorResult invalid_container() {
  DerivativeVectorResult result;   // entrada sem nó List: motivo nomeado, nunca vazio mudo
  result.failure = FailureKind::InvalidArgument;
  return result;
}

DerivativeVectorResult blocked(DerivativeVectorResult result, std::size_t index,
                               FailureKind kind) {
  result.blocked_at = index;
  result.failure = kind;
  return result;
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

// [BUG-05b/DEC-24(3)] Canal estruturado: mesma leitura de derivative_orders, mas cada forma que
// lá era descartada em silêncio vira recusa nomeada InvalidArgument (canal antes do valor, A5).
bool try_derivative_orders(const Expression& expression,
                           std::vector<long long>& orders, FailureKind& failure) {
  orders.clear();
  if (!is_derivative(expression)) {   // não-operador: ordens vazias é a resposta exata (paridade)
    failure = FailureKind::None;
    return true;
  }
  const auto args = expression.args();
  if (args.size() < 2 || !is_list(args[1])) {
    failure = FailureKind::InvalidArgument;   // Derivative malformado: ilegível, nunca mudo
    return false;
  }
  for (const auto& element : args[1].args()) {
    // Não-Racional (símbolo 'n' etc.): fora-do-contrato — nunca vira ordem zero fabricated.
    if (element.type() != NodeType::Rational) {
      failure = FailureKind::InvalidArgument;
      return false;
    }
    const auto order_value = element.rational_value();
    // Fracionária (denominador ≠ 1): a API antiga pegava o numerador sem conferir.
    if (order_value.denominator() != Integer{1}) {
      failure = FailureKind::InvalidArgument;
      return false;
    }
    const Integer numerator = order_value.numerator();
    if (!numerator.fits_long_long()) {   // fora do intervalo representável: jamais truncar
      failure = FailureKind::InvalidArgument;
      return false;
    }
    orders.push_back(numerator.to_long_long());
  }
  failure = FailureKind::None;
  return true;
}

ExprFunction operator_form(const Expression& operator_expression) {
  return [operator_expression](const Expression& argument) {
    return apply_function(operator_expression, {argument});
  };
}

// [N4=A] Canal vetor-like: D[elemento, variable] elemento a elemento, na ordem literal do List.
// O primeiro elemento fora do dominio das regras bloqueia o canal com NotSupported e os
// parciais já obtidos ficam reportáveis em `.derivatives` (prefixo dos indices bem-sucedidos).
DerivativeVectorResult derive_vector(const Expression& vector_expression,
                                     const Expression& variable) {
  if (!is_list(vector_expression)) return invalid_container();
  const std::vector<Expression> elements = vector_expression.args();
  DerivativeVectorResult result;
  for (std::size_t index = 0; index < elements.size(); ++index) {
    const auto derivative = diff_core(elements[index], variable, Assumptions{});
    if (!derivative)
      return blocked(result, index, FailureKind::NotSupported);   // ausencia honesta, sem palpite
    result.derivatives.push_back(*derivative);
  }
  return result;
}

}  // namespace symmath