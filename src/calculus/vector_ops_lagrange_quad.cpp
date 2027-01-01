// vector_ops_lagrange_quad — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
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

// --- L-COV residual: Lagrange exato quadratico nao-afim (helpers) ---

namespace {
// Coeficientes quadraticos por avaliacao nos pontos (0,0), (±1,0), (0,±1),

// (1,1) + PROVA de que a forma reconstruida e equivalente a expr

// (expand+equivalent) — como affine_coefficients, avaliacao so nao basta:

// um termo cubico ou transcendente projeta nos mesmos pontos e a prova rejeita.

// Os pares (±1) separam linear de quadratico: v(1,0)=c+xc+xx e

// v(-1,0)=c-xc+xx (idem em y); usar so (1,0) misturaria xc com xx.

std::optional<vt_detail::QuadraticCoefficients> quadratic_coefficients(const Expression& expr,
                                                            const Expression& x,
                                                            const Expression& y) {
  const auto at = [&](long long xv, long long yv) {
    return vt_detail::rational_at(expr, x, y, number(xv), number(yv));
  };
  const auto v00 = at(0, 0);
  const auto v10 = at(1, 0);
  const auto vm10 = at(-1, 0);
  const auto v01 = at(0, 1);
  const auto v0m1 = at(0, -1);
  const auto v11 = at(1, 1);
  if (!v00 || !v10 || !vm10 || !v01 || !v0m1 || !v11) return std::nullopt;
  const Rational constant = *v00;
  const auto xc = canon_rat_div(canon_rat_sub(*v10, *vm10), Rational(2));
  const auto yc = canon_rat_div(canon_rat_sub(*v01, *v0m1), Rational(2));
  const auto xx = canon_rat_div(canon_rat_add(*v10, *vm10), Rational(2));
  const auto yy = canon_rat_div(canon_rat_add(*v01, *v0m1), Rational(2));
  if (!xc || !yc || !xx || !yy) return std::nullopt;
  // (v(1,0)+v(-1,0))/2 = c + xx, logo xx = essa media - c (idem yy).
  const Rational xc_v = *xc;
  const Rational yc_v = *yc;
  const Rational xx_v = canon_rat_sub(*xx, constant);
  const Rational yy_v = canon_rat_sub(*yy, constant);
  Rational xy = canon_rat_sub(*v11, constant);
  xy = canon_rat_sub(xy, xc_v);
  xy = canon_rat_sub(xy, yc_v);
  xy = canon_rat_sub(xy, xx_v);
  xy = canon_rat_sub(xy, yy_v);
  std::vector<Expression> terms;
  if (!constant.is_zero()) terms.push_back(vt_detail::rational_expr(constant));
  if (!xc_v.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(xc_v), x}));
  if (!yc_v.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(yc_v), y}));
  if (!xx_v.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(xx_v), pow(x, number(2))}));
  if (!xy.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(xy), x, y}));
  if (!yy_v.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(yy_v), pow(y, number(2))}));
  const Expression reconstructed = terms.empty() ? number(0) : make_add(terms);
  if (!equivalent(expand(reconstructed), expand(expr))) return std::nullopt;
  return vt_detail::QuadraticCoefficients{constant, xc_v, yc_v, xx_v, xy, yy_v};
}

Expression quadratic_to_expression(const vt_detail::QuadraticCoefficients& q, const Expression& x,
                                   const Expression& y) {
  std::vector<Expression> terms;
  if (!q.constant_term.is_zero()) terms.push_back(vt_detail::rational_expr(q.constant_term));
  if (!q.x_coefficient.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(q.x_coefficient), x}));
  if (!q.y_coefficient.is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(q.y_coefficient), y}));
  if (!q.xx_coefficient.is_zero())
    terms.push_back(make_mul({vt_detail::rational_expr(q.xx_coefficient), pow(x, number(2))}));
  if (!q.xy_coefficient.is_zero())
    terms.push_back(make_mul({vt_detail::rational_expr(q.xy_coefficient), x, y}));
  if (!q.yy_coefficient.is_zero())
    terms.push_back(make_mul({vt_detail::rational_expr(q.yy_coefficient), pow(y, number(2))}));
  return terms.empty() ? number(0) : make_add(terms);
}

vt_detail::QuadraticCoefficients affine_product(const vt_detail::AffineCoefficientsQuad& a,
                                     const vt_detail::AffineCoefficientsQuad& b) {
  return vt_detail::QuadraticCoefficients{
      canon_rat_mul(a.constant_term, b.constant_term),
      canon_rat_add(canon_rat_mul(a.constant_term, b.x_coefficient),
                    canon_rat_mul(a.x_coefficient, b.constant_term)),
      canon_rat_add(canon_rat_mul(a.constant_term, b.y_coefficient),
                    canon_rat_mul(a.y_coefficient, b.constant_term)),
      canon_rat_mul(a.x_coefficient, b.x_coefficient),
      canon_rat_add(canon_rat_mul(a.x_coefficient, b.y_coefficient),
                    canon_rat_mul(a.y_coefficient, b.x_coefficient)),
      canon_rat_mul(a.y_coefficient, b.y_coefficient)};
}

vt_detail::QuadraticCoefficients quadratic_difference(const vt_detail::QuadraticCoefficients& a,
                                           const vt_detail::QuadraticCoefficients& b) {
  return vt_detail::QuadraticCoefficients{canon_rat_sub(a.constant_term, b.constant_term),
                              canon_rat_sub(a.x_coefficient, b.x_coefficient),
                              canon_rat_sub(a.y_coefficient, b.y_coefficient),
                              canon_rat_sub(a.xx_coefficient, b.xx_coefficient),
                              canon_rat_sub(a.xy_coefficient, b.xy_coefficient),
                              canon_rat_sub(a.yy_coefficient, b.yy_coefficient)};
}

// Polinomio univariado em Q, coeficientes em grau CRESCENTE; vetor vazio = zero.

// Resultante em y de duas quadraticas: matriz de Sylvester de tamanho

// (grau_y(p) + grau_y(q)) sobre Q[x], determinante por permutacoes com

// sinal. O tamanho usa o grau REAL em y (coeficiente-lider identicamente

// nulo em Q[x] reduz o grau): um Sylvester 4x4 fixo daria 0 identico

// quando ambas sao afins em y (ex.: 2x-4xy e x^2+y-2, ambas grau 1 em y).

// Coeficientes sao polinomios em x de grau <= 2. Graus (0,0) sao

// degenerados (ambas independentes de y) e recusados pelo chamador.

// Grau em y de uma quadratica (indice do maior coeficiente em y nao-nulo

// como polinomio em x); -1 se identicamente nula.

int degree_in_y_quad(const vt_detail::QuadraticCoefficients& quad) {
  if (!quad.yy_coefficient.is_zero()) return 2;
  if (!quad.y_coefficient.is_zero() || !quad.xy_coefficient.is_zero()) return 1;
  if (!quad.constant_term.is_zero() || !quad.x_coefficient.is_zero() || !quad.xx_coefficient.is_zero())
    return 0;
  return -1;
}

// Candidatos racionais y para um x racional fixo: solve_one em UMA das

// quadraticas substituidas (rota principal) e na outra (rota de reserva,

// cobre grau-lider que some), filtrando cada raiz por substituicao nas DUAS.

}  // namespace
LagrangeMultiplierQuadResult lagrange_multiplier_quad(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const Expression& x, const Expression& y) {
  LagrangeMultiplierQuadResult result;
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      x.is_null() || y.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierQuadNeedsTwoVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierQuadConstraintValueNotRational;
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
  const auto f_quad = quadratic_coefficients(objective, x, y);
  const auto g_quad = quadratic_coefficients(constraint, x, y);
  if (!f_quad || !g_quad || !f_quad->has_quadratic_term() || !g_quad->has_quadratic_term()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // Gradientes afins a partir das formas quadraticas provadas.
  const vt_detail::AffineCoefficientsQuad fx{f_quad->x_coefficient, canon_rat_mul(Rational(2), f_quad->xx_coefficient),
                                  f_quad->xy_coefficient};
  const vt_detail::AffineCoefficientsQuad fy{f_quad->y_coefficient, f_quad->xy_coefficient,
                                  canon_rat_mul(Rational(2), f_quad->yy_coefficient)};
  const vt_detail::AffineCoefficientsQuad gx{g_quad->x_coefficient, canon_rat_mul(Rational(2), g_quad->xx_coefficient),
                                  g_quad->xy_coefficient};
  const vt_detail::AffineCoefficientsQuad gy{g_quad->y_coefficient, g_quad->xy_coefficient,
                                  canon_rat_mul(Rational(2), g_quad->yy_coefficient)};
  // Eliminacao de lambda por cross-multiplicacao: fx*gy - fy*gx = 0.
  const vt_detail::QuadraticCoefficients cross =
      quadratic_difference(affine_product(fx, gy), affine_product(fy, gx));
  if (cross.is_zero()) {
    result.failure = FailureKind::NotSupported;  // gradientes sempre paralelos: sem fatia
    return result;
  }
  vt_detail::QuadraticCoefficients constraint_quad = *g_quad;
  constraint_quad.constant_term = canon_rat_sub(g_quad->constant_term, *target);
  if (constraint_quad.is_zero()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  if (degree_in_y_quad(cross) == 0 && degree_in_y_quad(constraint_quad) == 0) {
    result.failure = FailureKind::NotSupported;  // ambas independentes de y: degenerado
    return result;
  }
  const vt_detail::RatPoly resultant = vt_detail::resultant_y(cross, constraint_quad);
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
  const Expression cross_expr = quadratic_to_expression(cross, x, y);
  const Expression constraint_expr = quadratic_to_expression(constraint_quad, x, y);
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
      const Rational gxv = vt_detail::affine_at(gx, *x_value, y_value);
      const Rational gyv = vt_detail::affine_at(gy, *x_value, y_value);
      if (gxv.is_zero() && gyv.is_zero()) continue;  // singular: lambda nao unico
      const auto lambda = !gxv.is_zero() ? canon_rat_div(fxv, gxv) : canon_rat_div(fyv, gyv);
      if (!lambda) continue;
      if (!canon_rat_sub(fxv, canon_rat_mul(*lambda, gxv)).is_zero() ||
          !canon_rat_sub(fyv, canon_rat_mul(*lambda, gyv)).is_zero())
        continue;
      const std::vector<Replacement> replacements{{x, vt_detail::rational_expr(*x_value)},
                                                  {y, vt_detail::rational_expr(y_value)}};
      // Reprova independente nos ORIGINAIS (gradientes de f/g e restricao).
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
      // Segunda ordem reduzida: tangente v = (-gy, gx) (perp. a nabla g);
      // menor-lider de Sylvester 1x1 da forma reduzida v^T H_f v.
      LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
      const Rational vx = canon_rat_neg(gyv);
      const Rational vy = gxv;
      const Rational hxx = canon_rat_mul(Rational(2), f_quad->xx_coefficient);
      const Rational hxy = f_quad->xy_coefficient;
      const Rational hyy = canon_rat_mul(Rational(2), f_quad->yy_coefficient);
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
