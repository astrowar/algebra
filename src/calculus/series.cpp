// ESQUELETO: series ainda nao calculam; o contrato ja suporta ponto no infinito e residual.
#include "symmath/calculus/series.hpp"

namespace symmath {

SeriesData series(const Expression&, const Expression& variable, long long order,
                  const Expression& expansion_point) {
  // TODO(Algebra Engine): expansoes de Taylor/Maclaurin a partir das derivadas formais e,
  // para positive_infinity(), expansao assintótica (que alimenta `limit`). Truncamento deve
  // respeitar a semântica exclusiva: O[x]^n retém expoentes < n.
  SeriesData data;
  data.variable = variable;
  data.expansion_point = expansion_point.is_null() ? number(0) : expansion_point;
  // A ordem PEDIDA é metadado da consulta, não resultado matemático: registrá-la aqui não simula
  // cálculo nenhum, e permite que compose_series/truncate_to_order operem coerentemente mesmo
  // antes de existir expansão real.
  data.order = order;
  return data;
}

SeriesData taylor(const Expression& expression, const Expression& variable, long long order) {
  return series(expression, variable, order, number(0));
}

Expression normal_series(const SeriesData& data) {
  // TODO(Algebra Engine): remover o residual O(...) e devolver a parte polinomial.
  return data.expression;
}

Expression compose_series(const Expression& outer_series, const Expression& inner_series) {
  // TODO(Algebra Engine): compor séries substituindo a variável da externa pela interna,
  // propagando o menor dos resíduos (ordem resultante = mínimo).
  (void)inner_series;
  return outer_series;
}

Expression truncate_to_order(const Expression& expression, const Expression& variable, long long) {
  // TODO(Algebra Engine): aplicar o truncamento coerente com big_o().
  (void)variable;
  return expression;
}

Expression big_o(const Expression& term, long long order) {
  return make_fn(FnKind::BigO, {make_pow(term, number(order))});
}

bool has_residual_term(const Expression& expression) {
  if (expression.is_null()) return false;
  if (expression.type() == NodeType::Fn && expression.fn_kind() == FnKind::BigO) return true;
  for (const auto& argument : expression.args())
    if (has_residual_term(argument)) return true;
  return false;
}

}  // namespace symmath
