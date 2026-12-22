// Extensões de série aditivas: expansão no infinito e multivariável polinomial.
// Reuso: asymptotic_series delega a series() (derivadas públicas) após x = 1/u;
// multivariate_series delega a canon_polynomial e filtra por grau total.
#include "internal/ast_args.hpp"
#include "internal/atom_intern.hpp"
#include "internal/poly_canon.hpp"
#include "symmath/calculus/series.hpp"

#include "calc_detail.hpp"
#include "symmath/algebra/rational.hpp"   // together(): forma racional do candidato
#include "symmath/algebra/simplify.hpp"   // [SER-RAD] simplifica a razão a_{k+1}/a_k
#include "symmath/algebra/structural.hpp"  // [SER-RAD] substitute(k → k+1)
#include "symmath/calculus/limit.hpp"      // [SER-RAD] lim da razão em k → ∞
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

// --- Raio de convergência (SER-RAD) -------------------------------------------
namespace {

bool radius_mentions(const Expression& e, const Expression& var) {
  if (expr_equal(e, var)) return true;
  const std::size_t n = ast_arg_count(e);
  for (std::size_t i = 0; i < n; ++i)
    if (radius_mentions(ast_arg_at(e, i), var)) return true;
  return false;
}

// Polinômio em `index` puro: canon_polynomial aceita, e nenhum átomo Fn (gamma etc.)
// — espelha o gate de multivariate_series.
bool is_polynomial_in(const Expression& e) {
  CanonBudget budget{4096};
  CanonAtoms registry;
  const auto poly = canon_polynomial(e, Assumptions{}, budget, &registry);
  if (!poly) return false;
  for (const auto& atom_entry : registry)
    if (atom_entry.second.type() == NodeType::Fn) return false;
  return true;
}

bool is_gamma_of_index(const Expression& e, const Expression& index, long long shift) {
  if (e.type() != NodeType::Fn || e.fn_kind() != FnKind::Gamma || ast_arg_count(e) != 1) return false;
  const Expression arg = ast_arg_at(e, 0);
  if (shift == 0) return expr_equal(arg, index);
  // index + 1 — fold_exact pode publicar add(1, index) ou add(index, 1).
  if (arg.type() != NodeType::Add || ast_arg_count(arg) != 2) return false;
  const auto is_one = [](const Expression& e) {
    const auto r = e.try_rational();
    return r && r->is_integer() && r->numerator().to_long_long() == 1;
  };
  return (expr_equal(ast_arg_at(arg, 0), index) && is_one(ast_arg_at(arg, 1))) ||
         (expr_equal(ast_arg_at(arg, 1), index) && is_one(ast_arg_at(arg, 0)));
}

RadiusOfConvergenceResult radius_unknown() {
  RadiusOfConvergenceResult result;
  result.failure = FailureKind::NotSupported;
  return result;
}

RadiusOfConvergenceResult radius_decided(Expression radius, RadiusDecision decision) {
  RadiusOfConvergenceResult result;
  result.radius = std::move(radius);
  result.decided_by = decision;
  result.failure = FailureKind::None;
  return result;
}

// 1/|L| como Expression; nulo se L == 0 (chamador decide ∞) ou divisão indisponível.
Expression inv_abs_rational(const Rational& value) {
  const Rational mag = value.is_negative() ? canon_rat_neg(value) : value;
  const auto inv = canon_rat_div(Rational{1}, mag);
  return inv ? canon_rat_expr(*inv) : Expression{};
}

}  // namespace

RadiusOfConvergenceResult radius_of_convergence(const Expression& coefficient, const Expression& index,
                                                const Assumptions& hypotheses) {
  (void)hypotheses;  // c simbólico hoje ⇒ unknown (ver header)
  if (coefficient.is_null() || index.type() != NodeType::Symbol)
    reject("radius_of_convergence: coeficiente e índice símbolo exigidos");
  const Expression folded = calc_detail::fold_exact(coefficient);
  if (folded.is_null()) return radius_unknown();
  if (const auto r = folded.try_rational(); r && r->is_zero())
    return radius_decided(positive_infinity(), RadiusDecision::None);  // série identicamente nula
  if (!radius_mentions(folded, index))
    return radius_decided(number(1), RadiusDecision::RatioTest);  // a_k constante ≠ 0: razão → 1

  std::vector<Expression> factors;
  canon_flatten(folded, NodeType::Mul, factors);

  // Fatorial: gamma(k) = (k−1)!, gamma(k+1) = k! ⇒ razão → ∞ (R = 0); inverso ⇒ R = ∞.
  bool has_factorial = false, has_inv_factorial = false;
  for (const Expression& factor : factors) {
    if (factor.type() == NodeType::Pow && ast_arg_count(factor) == 2) {
      if (const auto expo = ast_arg_at(factor, 1).try_rational();
          expo && expo->is_integer() && expo->numerator().fits_long_long() &&
          expo->numerator().to_long_long() == -1 &&
          (is_gamma_of_index(ast_arg_at(factor, 0), index, 0) ||
           is_gamma_of_index(ast_arg_at(factor, 0), index, 1)))
        has_inv_factorial = true;
    } else if (is_gamma_of_index(factor, index, 0) || is_gamma_of_index(factor, index, 1)) {
      has_factorial = true;
    }
  }
  if (has_factorial != has_inv_factorial)
    return radius_decided(has_factorial ? number(0) : positive_infinity(), RadiusDecision::RatioTest);

  // c^k · polinômio(k), c racional literal ⇒ R = 1/|c|.
  for (const Expression& factor : factors) {
    if (factor.type() != NodeType::Pow || ast_arg_count(factor) != 2 ||
        !expr_equal(ast_arg_at(factor, 1), index))
      continue;
    const auto c = ast_arg_at(factor, 0).try_rational();
    if (!c) continue;
    std::vector<Expression> rest;
    for (const Expression& other : factors)
      if (!expr_equal(other, factor)) rest.push_back(other);
    const Expression remainder = rest.empty() ? number(1) : calc_detail::fold_exact(make_mul(rest));
    if (remainder.is_null() || !is_polynomial_in(remainder)) continue;
    if (c->is_zero())  // 0^k: série finita (só k = 0)
      return radius_decided(positive_infinity(), RadiusDecision::RatioTest);
    const Expression inv = inv_abs_rational(*c);
    return inv.is_null() ? radius_unknown() : radius_decided(inv, RadiusDecision::RatioTest);
  }

  // Teste da razão genérico: L = lim_{k→∞} |a_{k+1}/a_k|.
  const Expression shifted =
      substitute(folded, {Replacement{index, make_add({index, number(1)})}});
  if (shifted.is_null()) return radius_unknown();
  Expression ratio = calc_detail::fold_exact(make_mul({shifted, make_pow(folded, number(-1))}));
  if (ratio.is_null()) return radius_unknown();
  const Expression simplified = simplify(ratio);
  if (!simplified.is_null()) ratio = simplified;
  const LimitResult lr = limit(ratio, limit_point(index, positive_infinity()));
  if (!lr.resolved()) return radius_unknown();
  if (is_extended(lr.value) && extended_kind_of(lr.value) == ExtendedKind::PosInfinity)
    return radius_decided(number(0), RadiusDecision::RatioTest);
  if (const auto L = lr.value.try_rational()) {
    if (L->is_zero()) return radius_decided(positive_infinity(), RadiusDecision::RatioTest);
    const Expression inv = inv_abs_rational(*L);
    return inv.is_null() ? radius_unknown() : radius_decided(inv, RadiusDecision::RatioTest);
  }
  return radius_unknown();
}

}  // namespace symmath
