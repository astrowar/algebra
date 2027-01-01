// vector_ops_lagrange_cubic — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
// include/symmath/calculus/vector_ops.hpp para as decisoes de design.
// Operacoes vetoriais de calculo multivariado — implementacao. Ver o header
// include/symmath/calculus/vector_ops.hpp para as decisoes de design (N1/N2/N10 do doc de
// propostas). COSTURA PURA: toda aritmetica passa pelas maquinas vigentes (diff_core via
// differentiate*, substitute/n_evaluate, equivalent/expand, determinant Bareiss) — nada aqui
// redistribui produtos nem reescreve formas; o papel de normalizacao continua sendo do
// poly_canon (mesma nota MAT-NOTA registrada em matrix.cpp/vector_geometry.cpp).
#include "symmath/calculus/vector_ops.hpp"
#include "calculus/vector_ops_detail.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"            // canon_rat_* — aritmetica canonica em Q
#include "calculus/diff_detail.hpp"          // classify_component_block (motivo tipado, item1)
#include "symmath/algebra/expand.hpp"        // expand — achata potencias antes da canonizacao
#include "symmath/algebra/trigonometric.hpp" // trig_reduce (L-COV: det J de polares r*sin²+r*cos² -> r)
#include "symmath/algebra/structural.hpp"    // substitute + n_evaluate (avaliacao local T02/COR-03)
#include "symmath/core/equivalence.hpp"      // equivalent — prova, nunca palpite
#include "symmath/core/index.hpp"            // span — menores-lideres por block()
#include "symmath/core/rational_value.hpp"   // Rational::sign/is_zero — decisao exata em Q
#include "symmath/linalg/eigen.hpp"         // eigensystem — assinatura de Indefinite (autovalores racionais)
#include "symmath/linalg/solve.hpp"          // determinant/Bareiss + LinalgOptions
#include "symmath/solver/solve.hpp"          // solve_one — eliminacao univariada exata (Lagrange quadratico)

#include "calculus/vector_ops_theorems_detail.hpp"

namespace symmath {

// --- L-COV residual: Lagrange exato cubico (helpers) ---

namespace {
// Coeficientes de um polinomio bivariado de grau total <= 3, na ordem

// (1, x, y, x^2, xy, y^2, x^3, x^2 y, x y^2, y^3).

Expression cubic_to_expression(const vt_detail::CubicCoefficients& c, const Expression& x,
                               const Expression& y) {
  std::vector<Expression> terms;
  const auto add_term = [&](const Rational& coeff, Expression term) {
    if (!coeff.is_zero())
      terms.push_back(make_mul({vt_detail::rational_expr(coeff), term}));
  };
  if (!c.constant_term.is_zero()) terms.push_back(vt_detail::rational_expr(c.constant_term));
  if (!c.x_coefficient.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(c.x_coefficient), x}));
  if (!c.y_coefficient.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(c.y_coefficient), y}));
  add_term(c.xx_coefficient, pow(x, number(2)));
  if (!c.xy_coefficient.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(c.xy_coefficient), x, y}));
  add_term(c.yy_coefficient, pow(y, number(2)));
  add_term(c.xxx_coefficient, pow(x, number(3)));
  add_term(c.xxy_coefficient, make_mul({pow(x, number(2)), y}));
  add_term(c.xyy_coefficient, make_mul({x, pow(y, number(2))}));
  add_term(c.yyy_coefficient, pow(y, number(3)));
  return terms.empty() ? number(0) : make_add(terms);
}

// Sistema quadrado exato em Q por Gauss-Jordan com canon_rat_*; nullopt

// quando algum pivote falta (matriz singular) ou a divisao por pivote falha.

std::optional<std::vector<Rational>> solve_rational_system(
    const std::vector<std::vector<Rational>>& a, const std::vector<Rational>& b) {
  const std::size_t n = a.size();
  if (n == 0 || b.size() != n) return std::nullopt;
  std::vector<std::vector<Rational>> m(n, std::vector<Rational>(n + 1, Rational(0)));
  for (std::size_t i = 0; i < n; ++i) {
    if (a[i].size() != n) return std::nullopt;
    for (std::size_t j = 0; j < n; ++j) m[i][j] = a[i][j];
    m[i][n] = b[i];
  }
  for (std::size_t col = 0; col < n; ++col) {
    std::size_t pivot = n;
    for (std::size_t row = col; row < n; ++row)
      if (!m[row][col].is_zero()) { pivot = row; break; }
    if (pivot == n) return std::nullopt;
    if (pivot != col) std::swap(m[pivot], m[col]);
    const auto inv = canon_rat_div(Rational(1), m[col][col]);
    if (!inv) return std::nullopt;
    for (std::size_t j = 0; j <= n; ++j) m[col][j] = canon_rat_mul(m[col][j], *inv);
    for (std::size_t row = 0; row < n; ++row) {
      if (row == col || m[row][col].is_zero()) continue;
      const Rational factor = m[row][col];
      for (std::size_t j = 0; j <= n; ++j)
        m[row][j] = canon_rat_sub(m[row][j], canon_rat_mul(factor, m[col][j]));
    }
  }
  std::vector<Rational> solution(n, Rational(0));
  for (std::size_t i = 0; i < n; ++i) solution[i] = m[i][n];
  return solution;
}

// Coeficientes cubicos por avaliacao nos 10 pontos com sinal

// (0,0),(1,0),(-1,0),(2,0),(0,1),(0,-1),(0,2),(1,1),(1,-1),(-1,1) —

// Vandermonde dos monomios de grau <= 3 verificada invertivel — e PROVA de

// que a forma reconstruida e equivalente a expr (expand+equivalent), como

// quadratic_coefficients: avaliacao so nao basta (grau > 3 ou transcendente

// projeta nos mesmos pontos e a prova rejeita). Resolve o sistema em Q.

std::optional<vt_detail::CubicCoefficients> cubic_coefficients(const Expression& expr,
                                                    const Expression& x,
                                                    const Expression& y) {
  const std::array<std::pair<int, int>, 10> monomials = {{
      {0, 0}, {1, 0}, {0, 1}, {2, 0}, {1, 1}, {0, 2}, {3, 0}, {2, 1}, {1, 2}, {0, 3}}};
  const std::array<std::pair<long long, long long>, 10> points = {{
      {0, 0}, {1, 0}, {-1, 0}, {2, 0}, {0, 1}, {0, -1}, {0, 2}, {1, 1}, {1, -1}, {-1, 1}}};
  const auto int_pow = [](long long base, int exponent) {
    Rational value(1);
    for (int k = 0; k < exponent; ++k) value = canon_rat_mul(value, Rational(base));
    return value;
  };
  std::vector<std::vector<Rational>> matrix;
  std::vector<Rational> rhs;
  for (const auto& point : points) {
    const auto value = vt_detail::rational_at(expr, x, y, number(point.first), number(point.second));
    if (!value) return std::nullopt;
    std::vector<Rational> row;
    for (const auto& monomial : monomials)
      row.push_back(canon_rat_mul(int_pow(point.first, monomial.first),
                                  int_pow(point.second, monomial.second)));
    matrix.push_back(std::move(row));
    rhs.push_back(*value);
  }
  const auto solution = solve_rational_system(matrix, rhs);
  if (!solution) return std::nullopt;
  const vt_detail::CubicCoefficients coeffs{(*solution)[0], (*solution)[1], (*solution)[2], (*solution)[3],
                                 (*solution)[4], (*solution)[5], (*solution)[6], (*solution)[7],
                                 (*solution)[8], (*solution)[9]};
  if (!equivalent(expand(cubic_to_expression(coeffs, x, y)), expand(expr)))
    return std::nullopt;
  return coeffs;
}

// Valor racional de uma quadratica em (xv, yv) por aritmetica canonica em Q.

Rational quadratic_at(const vt_detail::QuadraticCoefficients& q, const Rational& xv, const Rational& yv) {
  Rational value = q.constant_term;
  value = canon_rat_add(value, canon_rat_mul(q.x_coefficient, xv));
  value = canon_rat_add(value, canon_rat_mul(q.y_coefficient, yv));
  value = canon_rat_add(value, canon_rat_mul(q.xx_coefficient, canon_rat_mul(xv, xv)));
  value = canon_rat_add(value, canon_rat_mul(q.xy_coefficient, canon_rat_mul(xv, yv)));
  value = canon_rat_add(value, canon_rat_mul(q.yy_coefficient, canon_rat_mul(yv, yv)));
  return value;
}

// (afim) x (quadratica) -> cubica, por soma de expoentes monomial a monomial.

vt_detail::CubicCoefficients affine_times_quadratic(const vt_detail::AffineCoefficientsQuad& a,
                                         const vt_detail::QuadraticCoefficients& q) {
  return vt_detail::CubicCoefficients{
      canon_rat_mul(a.constant_term, q.constant_term),
      canon_rat_add(canon_rat_mul(a.constant_term, q.x_coefficient),
                    canon_rat_mul(a.x_coefficient, q.constant_term)),
      canon_rat_add(canon_rat_mul(a.constant_term, q.y_coefficient),
                    canon_rat_mul(a.y_coefficient, q.constant_term)),
      canon_rat_add(canon_rat_mul(a.constant_term, q.xx_coefficient),
                    canon_rat_mul(a.x_coefficient, q.x_coefficient)),
      canon_rat_add(canon_rat_add(canon_rat_mul(a.constant_term, q.xy_coefficient),
                                  canon_rat_mul(a.x_coefficient, q.y_coefficient)),
                    canon_rat_mul(a.y_coefficient, q.x_coefficient)),
      canon_rat_add(canon_rat_mul(a.constant_term, q.yy_coefficient),
                    canon_rat_mul(a.y_coefficient, q.y_coefficient)),
      canon_rat_mul(a.x_coefficient, q.xx_coefficient),
      canon_rat_add(canon_rat_mul(a.x_coefficient, q.xy_coefficient),
                    canon_rat_mul(a.y_coefficient, q.xx_coefficient)),
      canon_rat_add(canon_rat_mul(a.x_coefficient, q.yy_coefficient),
                    canon_rat_mul(a.y_coefficient, q.xy_coefficient)),
      canon_rat_mul(a.y_coefficient, q.yy_coefficient)};
}

vt_detail::CubicCoefficients cubic_difference(const vt_detail::CubicCoefficients& a, const vt_detail::CubicCoefficients& b) {
  return vt_detail::CubicCoefficients{canon_rat_sub(a.constant_term, b.constant_term),
                           canon_rat_sub(a.x_coefficient, b.x_coefficient),
                           canon_rat_sub(a.y_coefficient, b.y_coefficient),
                           canon_rat_sub(a.xx_coefficient, b.xx_coefficient),
                           canon_rat_sub(a.xy_coefficient, b.xy_coefficient),
                           canon_rat_sub(a.yy_coefficient, b.yy_coefficient),
                           canon_rat_sub(a.xxx_coefficient, b.xxx_coefficient),
                           canon_rat_sub(a.xxy_coefficient, b.xxy_coefficient),
                           canon_rat_sub(a.xyy_coefficient, b.xyy_coefficient),
                           canon_rat_sub(a.yyy_coefficient, b.yyy_coefficient)};
}

// Derivadas parciais de uma cubica: quadraticas em Q.

vt_detail::QuadraticCoefficients cubic_derivative_x(const vt_detail::CubicCoefficients& c) {
  return vt_detail::QuadraticCoefficients{c.x_coefficient, canon_rat_mul(Rational(2), c.xx_coefficient),
                              c.xy_coefficient, canon_rat_mul(Rational(3), c.xxx_coefficient),
                              canon_rat_mul(Rational(2), c.xxy_coefficient), c.xyy_coefficient};
}

vt_detail::QuadraticCoefficients cubic_derivative_y(const vt_detail::CubicCoefficients& c) {
  return vt_detail::QuadraticCoefficients{c.y_coefficient, c.xy_coefficient,
                              canon_rat_mul(Rational(2), c.yy_coefficient),
                              c.xxy_coefficient, canon_rat_mul(Rational(2), c.xyy_coefficient),
                              canon_rat_mul(Rational(3), c.yyy_coefficient)};
}

// Coeficientes em y de uma cubica: indice = grau em y, cada entrada um

// vt_detail::RatPoly em x (grau crescente, grau <= 3).

std::array<vt_detail::RatPoly, 4> cubic_in_y(const vt_detail::CubicCoefficients& c) {
  return std::array<vt_detail::RatPoly, 4>{
      vt_detail::trim_poly(vt_detail::RatPoly{c.constant_term, c.x_coefficient, c.xx_coefficient, c.xxx_coefficient}),
      vt_detail::trim_poly(vt_detail::RatPoly{c.y_coefficient, c.xy_coefficient, c.xxy_coefficient}),
      vt_detail::trim_poly(vt_detail::RatPoly{c.yy_coefficient, c.xyy_coefficient}),
      vt_detail::trim_poly(vt_detail::RatPoly{c.yyy_coefficient})};
}

// Grau em y de uma cubica; -1 se identicamente nula.

int degree_in_y_cubic(const vt_detail::CubicCoefficients& c) {
  if (!c.yyy_coefficient.is_zero()) return 3;
  if (!c.yy_coefficient.is_zero() || !c.xyy_coefficient.is_zero()) return 2;
  if (!c.y_coefficient.is_zero() || !c.xy_coefficient.is_zero()) return 1;
  if (!c.constant_term.is_zero() || !c.x_coefficient.is_zero() || !c.xx_coefficient.is_zero() ||
      !c.xxx_coefficient.is_zero())
    return 0;
  return -1;
}

// Resultante em y de duas cubicas: matriz de Sylvester de tamanho

// (grau_y(p) + grau_y(q)) sobre Q[x], determinante por permutacoes com

// sinal — generalizacao de vt_detail::resultant_y (que fica restrita a quadraticas).

// O tamanho usa o grau REAL em y (coeficiente-lider identicamente nulo em

// Q[x] reduz o grau). Coeficientes sao polinomios em x de grau <= 3;

// graus (0,0) sao degenerados (ambas independentes de y) e recusados pelo

// chamador. Tamanho maximo aqui 3+3=6 (720 permutacoes, trivial em Q).

vt_detail::RatPoly resultant_y_cubic(const vt_detail::CubicCoefficients& p, const vt_detail::CubicCoefficients& q) {
  const std::array<vt_detail::RatPoly, 4> a = cubic_in_y(p);
  const std::array<vt_detail::RatPoly, 4> b = cubic_in_y(q);
  const auto degree_in_y = [](const std::array<vt_detail::RatPoly, 4>& coeffs) {
    int deg = -1;
    for (int d = 0; d <= 3; ++d)
      if (!vt_detail::poly_is_zero(coeffs[d])) deg = d;
    return deg;
  };
  const int m = degree_in_y(a);
  const int n = degree_in_y(b);
  if (m < 0 || n < 0) return {};
  const int size = m + n;
  if (size == 0) return vt_detail::RatPoly{Rational(1)};
  std::vector<std::vector<vt_detail::RatPoly>> sylvester(static_cast<std::size_t>(size),
                                              std::vector<vt_detail::RatPoly>(static_cast<std::size_t>(size)));
  for (int row = 0; row < size; ++row) {
    const std::array<vt_detail::RatPoly, 4>& coeffs = (row < n) ? a : b;
    const int deg = (row < n) ? m : n;
    const int shift = (row < n) ? row : row - n;
    for (int col = 0; col < size; ++col) {
      const int exponent = deg - (col - shift);
      sylvester[row][col] =
          (exponent >= 0 && exponent <= deg) ? coeffs[exponent] : vt_detail::RatPoly{};
    }
  }
  std::vector<int> perm(static_cast<std::size_t>(size));
  for (int i = 0; i < size; ++i) perm[i] = i;
  vt_detail::RatPoly total;
  do {
    int inversions = 0;
    for (int i = 0; i < size; ++i)
      for (int j = i + 1; j < size; ++j)
        if (perm[i] > perm[j]) ++inversions;
    vt_detail::RatPoly product{Rational(1)};
    for (int row = 0; row < size; ++row)
      product = vt_detail::poly_mul(product, sylvester[row][perm[row]]);
    if ((inversions % 2) != 0)
      for (Rational& coeff : product) coeff = canon_rat_neg(coeff);
    total = vt_detail::poly_add(total, product);
  } while (std::next_permutation(perm.begin(), perm.end()));
  return total;
}

}  // namespace
LagrangeMultiplierCubicResult lagrange_multiplier_cubic(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const Expression& x, const Expression& y) {
  LagrangeMultiplierCubicResult result;
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      x.is_null() || y.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierCubicNeedsTwoVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierCubicConstraintValueNotRational;
    return result;
  }
  const GradientResult grad_f = gradient(objective, {diff_var(x), diff_var(y)});
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  const GradientResult grad_g = gradient(constraint, {diff_var(x), diff_var(y)});
  if (!grad_g.complete()) {
    result.failure = grad_g.failure;
    result.reason = grad_g.reason;
    return result;
  }
  const auto f_cubic = cubic_coefficients(objective, x, y);
  const auto h_cubic = cubic_coefficients(constraint, x, y);
  if (!f_cubic || !h_cubic || f_cubic->has_cubic_term() || !f_cubic->has_quadratic_term() ||
      !h_cubic->has_cubic_term()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // Objetivo provado quadratico: forma quadratica para o gradiente afim e H_f.
  const vt_detail::QuadraticCoefficients f_quad{f_cubic->constant_term, f_cubic->x_coefficient,
                                     f_cubic->y_coefficient, f_cubic->xx_coefficient,
                                     f_cubic->xy_coefficient, f_cubic->yy_coefficient};
  // Gradientes afins de f e quadratico de h a partir das formas provadas.
  const vt_detail::AffineCoefficientsQuad fx{f_quad.x_coefficient, canon_rat_mul(Rational(2), f_quad.xx_coefficient),
                                  f_quad.xy_coefficient};
  const vt_detail::AffineCoefficientsQuad fy{f_quad.y_coefficient, f_quad.xy_coefficient,
                                  canon_rat_mul(Rational(2), f_quad.yy_coefficient)};
  const vt_detail::QuadraticCoefficients hx = cubic_derivative_x(*h_cubic);
  const vt_detail::QuadraticCoefficients hy = cubic_derivative_y(*h_cubic);
  // Eliminacao de lambda por cross-multiplicacao: fx*hy - fy*hx = 0.
  const vt_detail::CubicCoefficients cross =
      cubic_difference(affine_times_quadratic(fx, hy), affine_times_quadratic(fy, hx));
  if (cross.is_zero()) {
    result.failure = FailureKind::NotSupported;  // gradientes sempre paralelos: sem fatia
    return result;
  }
  vt_detail::CubicCoefficients constraint_cubic = *h_cubic;
  constraint_cubic.constant_term = canon_rat_sub(h_cubic->constant_term, *target);
  if (constraint_cubic.is_zero()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  if (degree_in_y_cubic(cross) == 0 && degree_in_y_cubic(constraint_cubic) == 0) {
    result.failure = FailureKind::NotSupported;  // ambas independentes de y: degenerado
    return result;
  }
  const vt_detail::RatPoly resultant = resultant_y_cubic(cross, constraint_cubic);
  if (vt_detail::poly_is_zero(resultant)) {
    result.failure = FailureKind::NotSupported;  // sistemas dependentes: infinito/degenerado
    return result;
  }
  const SolutionSet solved =
      solve_one({cond_equal(vt_detail::poly_to_expression(resultant, x), number(0))}, x);
  if (solved.failure != FailureKind::None) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression cross_expr = cubic_to_expression(cross, x, y);
  const Expression constraint_expr = cubic_to_expression(constraint_cubic, x, y);
  struct VerifiedCandidate {
    Rational xv;
    Rational yv;
    Rational lambda;
    Expression objective_value;
    LagrangeExtremumKind extremum;
  };
  std::vector<VerifiedCandidate> candidates;
  for (const std::vector<Replacement>& sol : solved.solutions) {
    const auto x_value = substitute(x, sol).try_rational();
    if (!x_value) continue;  // so a fatia racional e publicada
    for (const Rational& y_value : vt_detail::y_candidates_for_x(cross_expr, constraint_expr, *x_value, x, y)) {
      const Rational fxv = vt_detail::affine_at(fx, *x_value, y_value);
      const Rational fyv = vt_detail::affine_at(fy, *x_value, y_value);
      const Rational gxv = quadratic_at(hx, *x_value, y_value);
      const Rational gyv = quadratic_at(hy, *x_value, y_value);
      if (gxv.is_zero() && gyv.is_zero()) continue;  // singular: lambda nao unico
      const auto lambda = !gxv.is_zero() ? canon_rat_div(fxv, gxv) : canon_rat_div(fyv, gyv);
      if (!lambda) continue;
      if (!canon_rat_sub(fxv, canon_rat_mul(*lambda, gxv)).is_zero() ||
          !canon_rat_sub(fyv, canon_rat_mul(*lambda, gyv)).is_zero())
        continue;
      const std::vector<Replacement> replacements{{x, vt_detail::rational_expr(*x_value)},
                                                  {y, vt_detail::rational_expr(y_value)}};
      // Reprova independente nos ORIGINAIS (gradientes de f/h e restricao).
      const bool grad_x_ok = vt_detail::proven_zero(
          make_add({grad_f.components[0],
                    make_mul({number(-1), vt_detail::rational_expr(*lambda), grad_g.components[0]})}),
          replacements);
      const bool grad_y_ok = vt_detail::proven_zero(
          make_add({grad_f.components[1],
                    make_mul({number(-1), vt_detail::rational_expr(*lambda), grad_g.components[1]})}),
          replacements);
      const bool constraint_ok = vt_detail::proven_zero(
          make_add({constraint, make_mul({number(-1), constraint_value})}), replacements);
      const Expression objective_at_point = n_evaluate(substitute(objective, replacements));
      if (!grad_x_ok || !grad_y_ok || !constraint_ok || objective_at_point.is_null() ||
          !objective_at_point.try_rational())
        continue;
      // Segunda ordem reduzida: tangente v = (-gy, gx) (perp. a nabla h);
      // menor-lider de Sylvester 1x1 da forma reduzida v^T H_f v.
      LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
      const Rational vx = canon_rat_neg(gyv);
      const Rational vy = gxv;
      const Rational hxx = canon_rat_mul(Rational(2), f_quad.xx_coefficient);
      const Rational hxy = f_quad.xy_coefficient;
      const Rational hyy = canon_rat_mul(Rational(2), f_quad.yy_coefficient);
      Rational second = canon_rat_mul(hxx, canon_rat_mul(vx, vx));
      second = canon_rat_add(second, canon_rat_mul(canon_rat_mul(Rational(2), hxy),
                                                  canon_rat_mul(vx, vy)));
      second = canon_rat_add(second, canon_rat_mul(hyy, canon_rat_mul(vy, vy)));
      if (second.sign() > 0) extremum = LagrangeExtremumKind::LocalMinimum;
      else if (second.sign() < 0) extremum = LagrangeExtremumKind::LocalMaximum;
      candidates.push_back(VerifiedCandidate{*x_value, y_value, *lambda, objective_at_point, extremum});
    }
  }
  if (candidates.empty()) {
    result.failure = FailureKind::NotSupported;  // sem candidato racional verificado
    return result;
  }
  std::sort(candidates.begin(), candidates.end(), [](const VerifiedCandidate& a,
                                                      const VerifiedCandidate& b) {
    if (a.xv != b.xv) return a.xv > b.xv;
    return a.yv > b.yv;
  });
  const VerifiedCandidate& chosen = candidates.front();
  result.point = Vector{vt_detail::rational_expr(chosen.xv), vt_detail::rational_expr(chosen.yv)};
  result.multiplier = vt_detail::rational_expr(chosen.lambda);
  result.objective_value = chosen.objective_value;
  result.extremum = chosen.extremum;
  result.verified = true;
  return result;
}

}  // namespace symmath
