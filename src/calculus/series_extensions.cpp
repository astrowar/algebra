// Extensões de série aditivas: expansão no infinito e multivariável polinomial.
// Reuso: asymptotic_series delega a series() (derivadas públicas) após x = 1/u;
// multivariate_series delega a canon_polynomial e filtra por grau total.
#include "internal/ast_args.hpp"
#include "internal/atom_intern.hpp"
#include "internal/poly_canon.hpp"
#include "symmath/calculus/series.hpp"

#include "calc_detail.hpp"
#include "symmath/algebra/rational.hpp"   // together(): forma racional do candidato
#include "symmath/core/identifier_generator.hpp"
#include "symmath/core/trap.hpp"

#include <functional>

namespace symmath {

Expression order_term(const Expression& term, long long order) { return big_o(term, order); }

SeriesData asymptotic_series(const Expression& expression, const Expression& variable, long long order) {
  SeriesData data;
  data.variable = variable;
  data.expansion_point = positive_infinity();
  data.order = order;
  if (order < 0) reject("asymptotic_series: ordem negativa é entrada inválida");
  if (order > 64) reject_overflow("asymptotic_series: ordem acima do teto local");
  if (expression.is_null() || variable.type() != NodeType::Symbol)
    reject("asymptotic_series: expressão e variável símbolo exigidos");
  if (order == 0) return data;
  // Símbolo fresco para u (nunca colide com símbolo do usuário).
  const Identifier fresh_id = IdentifierGenerator{Identifier{"u"}}.generate();
  const Expression u = symbol(fresh_id);
  const Expression substituted = calc_detail::subst_var(expression, variable, make_pow(u, number(-1)));
  // Achata torres (u^{-1})^{-1} → u, que series() não simplifica; e tenta a forma racional
  // de together() (ex.: 1/(1+1/u) → u/(1+u)) quando a forma direta não expande.
  std::function<Expression(const Expression&)> flatten_towers = [&](const Expression& e) -> Expression {
    // Add/Mul/Pow via rebuild(); Fn de catálogo via make_fn (rebuild perde FnKind);
    // funções customizadas e demais tipos ficam intactos.
    if (e.type() != NodeType::Add && e.type() != NodeType::Mul && e.type() != NodeType::Pow &&
        !(e.type() == NodeType::Fn && !is_custom_function(e)))
      return e;
    std::vector<Expression> rebuilt;
    const std::size_t n = ast_arg_count(e);
    for (std::size_t i = 0; i < n; ++i) rebuilt.push_back(flatten_towers(ast_arg_at(e, i)));
    if (e.type() == NodeType::Pow && n == 2) {
      if (const auto outer = rebuilt.back().try_rational())
        if (const auto tower = canon_tower_read(make_pow(rebuilt.front(), rebuilt.back()), *outer))
          return make_pow(tower->first, canon_rat_expr(tower->second));
    }
    return e.type() == NodeType::Fn ? make_fn(e.fn_kind(), rebuilt) : rebuild(e.type(), rebuilt);
  };
  const Expression flat = flatten_towers(substituted);
  SeriesData inner = series(flat, u, order, number(0));
  if (!inner.resolved()) {
    const Expression rational_form = together(flat);
    if (!rational_form.is_null() && !expr_equal(rational_form, flat))
      inner = series(rational_form, u, order, number(0));
  }
  if (!inner.resolved()) {
    data.failure = inner.failure;
    return data;
  }
  // Traduz de volta: u^k → x^{-k}; resíduo O(u^order) → O((1/x)^order).
  const Expression mapped = flatten_towers(calc_detail::subst_var(inner.expression, u,
                                                                  make_pow(variable, number(-1))));
  data.expression = mapped;
  data.failure = FailureKind::None;
  return data;
}

SeriesData multivariate_series(const Expression& expression,
                               const std::vector<Expression>& variables, long long order) {
  SeriesData data;
  if (variables.empty()) reject("multivariate_series: ao menos uma variável é exigida");
  if (order <= 0) reject("multivariate_series: ordem deve ser positiva");
  data.variable = variables.front();
  data.expansion_point = number(0);
  data.order = order;
  for (const Expression& var : variables)
    if (var.type() != NodeType::Symbol)
      reject("multivariate_series: variáveis devem ser símbolos");
  CanonBudget budget{4096};
  CanonAtoms registry;
  const auto poly = canon_polynomial(expression, Assumptions{}, budget, &registry);
  if (!poly) {
    data.failure = FailureKind::NotSupported;
    return data;
  }
  CanonPoly filtered;
  for (const auto& entry : *poly) {
    std::size_t total_degree = 0;
    for (const auto& monomial_entry : entry.first) total_degree += monomial_entry.second;
    if (static_cast<long long>(total_degree) < order) filtered.insert(entry);
  }
  if (filtered.empty()) {
    data.expression = number(0);
    return data;
  }
  // Átomos transcendentes (Fn: sin, exp…) não são polinômio: rejeita em vez de tratar
  // sin(x) como monômio de grau 0 e publicar a entrada como "série".
  for (const auto& atom_entry : registry)
    if (atom_entry.second.type() == NodeType::Fn) {
      data.failure = FailureKind::NotSupported;
      return data;
    }
  const auto rendered = canon_render(filtered, registry, CanonRenderOrder::AtomKey);
  if (!rendered) {
    data.failure = FailureKind::NotSupported;
    return data;
  }
  data.expression = *rendered;
  return data;
}

}  // namespace symmath
