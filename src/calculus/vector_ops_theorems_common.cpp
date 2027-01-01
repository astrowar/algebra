// vector_ops_theorems_common.cpp — definicoes dos helpers compartilhados de
// vector_ops_theorems_detail.hpp (fatias L-COV de Lagrange afim/quadratico).
#include "symmath/calculus/vector_ops.hpp"
#include "calculus/vector_ops_detail.hpp"
#include "calculus/vector_ops_theorems_detail.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"            // canon_rat_* — aritmetica canonica em Q
#include "internal/dense_rat_poly.hpp"        // densepoly::poly_add/poly_mul/trim_high (dono)
#include "calculus/diff_detail.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/index.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/linalg/eigen.hpp"
#include "symmath/linalg/solve.hpp"
#include "symmath/solver/solve.hpp"

namespace symmath::vt_detail {

Expression negated_rational_expr(const Rational& value) {
  return rational(-value.numerator(), value.denominator());
}

Expression poly_to_expression(const RatPoly& poly, const Expression& var) {
  const RatPoly trimmed = trim_poly(poly);
  if (trimmed.empty()) return number(0);
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < trimmed.size(); ++k) {
    if (trimmed[k].is_zero()) continue;
    if (k == 0) terms.push_back(rational_expr(trimmed[k]));
    else if (k == 1) terms.push_back(make_mul({rational_expr(trimmed[k]), var}));
    else terms.push_back(make_mul({rational_expr(trimmed[k]), pow(var, number(static_cast<long long>(k)))}));
  }
  return terms.empty() ? number(0) : make_add(terms);
}

Expression rational_expr(const Rational& value) {
  return rational(value.numerator(), value.denominator());
}

IntegrationResult line_integral_3d(const Expression& field, const Expression& curve,
                                   const Expression& x, const Expression& y,
                                   const Expression& z, const Expression& parameter,
                                   const Expression& lower, const Expression& upper) {
  Expression integrand;
  const std::vector<Expression> vars{x, y, z};
  for (std::size_t i = 0; i < 3; ++i) {
    const DiffComponentOutcome d = diff_component(ast_arg_at(curve, static_cast<long long>(i)),
                                                  DiffVar{parameter, number(1)});
    if (d.value.is_null()) return IntegrationResult{};
    const std::vector<Replacement> replacements{{x, ast_arg_at(curve, 0)},
                                                {y, ast_arg_at(curve, 1)},
                                                {z, ast_arg_at(curve, 2)}};
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)), replacements);
    if (f_on.is_null()) return IntegrationResult{};
    const Expression term = make_mul({f_on, d.value});
    integrand = integrand.is_null() ? term : make_add({integrand, term});
  }
  return integrate_definite(integrand, IteratedRange{parameter, lower, upper});
}

RatPoly poly_add(const RatPoly& a, const RatPoly& b) { return densepoly::poly_add(a, b); }

RatPoly poly_mul(const RatPoly& a, const RatPoly& b) { return densepoly::poly_mul(a, b); }

RatPoly resultant_y(const QuadraticCoefficients& p, const QuadraticCoefficients& q) {
  const auto in_y = [](const QuadraticCoefficients& quad) {
    // Indice = grau em y: [2]=yy, [1]=y+xy*x, [0]=const+x*x+xx*x^2.
    return std::array<RatPoly, 3>{trim_poly(RatPoly{quad.constant_term, quad.x_coefficient,
                                                    quad.xx_coefficient}),
                                  trim_poly(RatPoly{quad.y_coefficient, quad.xy_coefficient}),
                                  trim_poly(RatPoly{quad.yy_coefficient})};
  };
  const std::array<RatPoly, 3> a = in_y(p);
  const std::array<RatPoly, 3> b = in_y(q);
  const auto degree_in_y = [](const std::array<RatPoly, 3>& coeffs) {
    int deg = -1;
    for (int d = 0; d <= 2; ++d)
      if (!poly_is_zero(coeffs[d])) deg = d;
    return deg;
  };
  const int m = degree_in_y(a);  // grau_y(p)
  const int n = degree_in_y(b);  // grau_y(q)
  if (m < 0 || n < 0) return {};  // um dos dois identicamente nulo
  const int size = m + n;
  if (size == 0) return RatPoly{Rational(1)};  // determinante 0x0 (chamador recusa)
  std::vector<std::vector<RatPoly>> sylvester(static_cast<std::size_t>(size),
                                              std::vector<RatPoly>(static_cast<std::size_t>(size)));
  for (int row = 0; row < size; ++row) {
    const std::array<RatPoly, 3>& coeffs = (row < n) ? a : b;
    const int deg = (row < n) ? m : n;
    const int shift = (row < n) ? row : row - n;
    for (int col = 0; col < size; ++col) {
      const int exponent = deg - (col - shift);
      sylvester[row][col] =
          (exponent >= 0 && exponent <= deg) ? coeffs[exponent] : RatPoly{};
    }
  }
  std::vector<int> perm(static_cast<std::size_t>(size));
  for (int i = 0; i < size; ++i) perm[i] = i;
  RatPoly total;
  do {
    int inversions = 0;
    for (int i = 0; i < size; ++i)
      for (int j = i + 1; j < size; ++j)
        if (perm[i] > perm[j]) ++inversions;
    RatPoly product{Rational(1)};
    for (int row = 0; row < size; ++row)
      product = poly_mul(product, sylvester[row][perm[row]]);
    if ((inversions % 2) != 0)
      for (Rational& coeff : product) coeff = canon_rat_neg(coeff);
    total = poly_add(total, product);
  } while (std::next_permutation(perm.begin(), perm.end()));
  return total;
}

RatPoly trim_poly(RatPoly poly) {
  densepoly::trim_high(poly);
  return poly;
}

Rational affine_at(const AffineCoefficientsQuad& a, const Rational& xv, const Rational& yv) {
  return canon_rat_add(canon_rat_add(a.constant_term, canon_rat_mul(a.x_coefficient, xv)),
                       canon_rat_mul(a.y_coefficient, yv));
}

bool expression_is_zero_proven(const Expression& expr) {
  return !expr.is_null() && equivalent(expand(expr), number(0));
}

bool poly_is_zero(const RatPoly& poly) { return trim_poly(poly).empty(); }

bool proven_zero(const Expression& expr, const std::vector<Replacement>& replacements) {
  const Expression substituted = substitute(expr, replacements);
  if (substituted.is_null()) return false;
  const Expression evaluated = n_evaluate(substituted);
  if (!evaluated.is_null()) {
    if (const auto value = evaluated.try_rational()) return value->is_zero();
  }
  return equivalent(expand(substituted), number(0));
}

bool proven_zero_n(const Expression& expr, const std::vector<Expression>& vars,
                   const Vector& point) {
  if (vars.size() != point.size()) return false;
  std::vector<Replacement> replacements;
  for (std::size_t i = 0; i < vars.size(); ++i) replacements.push_back({vars[i], point[i]});
  return proven_zero(expr, replacements);
}

std::optional<AffineCoefficientsN> affine_coefficients_n(
    const Expression& expr, const std::vector<Expression>& vars) {
  if (vars.empty()) return std::nullopt;
  const std::vector<Rational> zero(vars.size(), Rational(0));
  const auto at_zero = rational_at_n(expr, vars, zero);
  if (!at_zero) return std::nullopt;
  std::vector<Rational> coefficients;
  for (std::size_t j = 0; j < vars.size(); ++j) {
    std::vector<Rational> unit(vars.size(), Rational(0));
    unit[j] = Rational(1);
    const auto at_unit = rational_at_n(expr, vars, unit);
    if (!at_unit) return std::nullopt;
    const auto diff = rational_difference(rational_expr(*at_unit), rational_expr(*at_zero));
    if (!diff) return std::nullopt;
    coefficients.push_back(*diff);
  }
  std::vector<Expression> terms;
  if (!at_zero->is_zero()) terms.push_back(rational_expr(*at_zero));
  for (std::size_t j = 0; j < vars.size(); ++j)
    if (!coefficients[j].is_zero())
      terms.push_back(make_mul({rational_expr(coefficients[j]), vars[j]}));
  const Expression reconstructed = terms.empty() ? number(0) : make_add(terms);
  if (!equivalent(expand(reconstructed), expand(expr))) return std::nullopt;
  return AffineCoefficientsN{*at_zero, coefficients};
}

std::optional<Rational> rational_at(const Expression& expr, const Expression& x,
                                    const Expression& y, const Expression& xv,
                                    const Expression& yv) {
  const Expression evaluated =
      n_evaluate(substitute(expr, std::vector<Replacement>{{x, xv}, {y, yv}}));
  if (evaluated.is_null()) return std::nullopt;
  return evaluated.try_rational();
}

std::optional<Rational> rational_at_n(const Expression& expr,
                                      const std::vector<Expression>& vars,
                                      const std::vector<Rational>& point) {
  if (vars.size() != point.size()) return std::nullopt;
  std::vector<Replacement> replacements;
  for (std::size_t i = 0; i < vars.size(); ++i)
    replacements.push_back({vars[i], rational_expr(point[i])});
  const Expression evaluated = n_evaluate(substitute(expr, replacements));
  if (evaluated.is_null()) return std::nullopt;
  return evaluated.try_rational();
}

std::optional<Rational> rational_difference(const Expression& a, const Expression& b) {
  const Expression difference = n_evaluate(make_add({a, make_mul({number(-1), b})}));
  if (difference.is_null()) return std::nullopt;
  return difference.try_rational();
}

std::vector<Rational> y_candidates_for_x(const Expression& p_expr, const Expression& q_expr,
                                         const Rational& x0, const Expression& x,
                                         const Expression& y) {
  const Expression p_at = substitute(p_expr, std::vector<Replacement>{{x, rational_expr(x0)}});
  const Expression q_at = substitute(q_expr, std::vector<Replacement>{{x, rational_expr(x0)}});
  if (p_at.is_null() || q_at.is_null()) return {};
  if (expression_is_zero_proven(p_at) && expression_is_zero_proven(q_at)) return {};
  std::vector<Rational> out;
  const auto collect_from = [&](const Expression& primary, const Expression& other) {
    (void)other;
    if (expression_is_zero_proven(primary)) return;  // rota sem informacao: a outra cobre
    const SolutionSet solved = solve_one({cond_equal(primary, number(0))}, y);
    if (solved.failure != FailureKind::None) return;
    for (const std::vector<Replacement>& sol : solved.solutions) {
      const auto y_value = substitute(y, sol).try_rational();
      if (!y_value) continue;
      bool duplicate = false;
      for (const Rational& seen : out)
        if (seen == *y_value) duplicate = true;
      if (duplicate) continue;
      const std::vector<Replacement> replacements{{x, rational_expr(x0)},
                                                  {y, rational_expr(*y_value)}};
      if (!proven_zero(p_expr, replacements) || !proven_zero(q_expr, replacements)) continue;
      out.push_back(*y_value);
    }
  };
  collect_from(p_at, q_at);
  collect_from(q_at, p_at);
  return out;
}

}  // namespace symmath::vt_detail
