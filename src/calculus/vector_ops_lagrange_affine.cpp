// vector_ops_lagrange_affine — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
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

// --- L-COV residual (c): Lagrange — helpers da fatia afim/quadratica ------------------

namespace {
/// Rational como Expression (numerador/denominador literais).

/// Rational negado como Expression.

/// Valor racional de expr em (x,y)=(xv,yv) por substituição + avaliação; nullopt se não for racional.

/// Diferença racional a−b por avaliação; nullopt se não for racional.

// Coeficientes afins por avaliacao nos pontos (0,0), (1,0), (0,1) + PROVA de que a

// forma reconstruida e equivalente a expr (expand+equivalent): avaliacao so nao

// basta — x^2 avaliada nos mesmos pontos projetaria x, e a prova rejeita.

std::optional<vt_detail::AffineCoefficients> affine_coefficients(const Expression& expr,
                                                      const Expression& x,
                                                      const Expression& y) {
  const auto at_00 = vt_detail::rational_at(expr, x, y, number(0), number(0));
  const auto at_10 = vt_detail::rational_at(expr, x, y, number(1), number(0));
  const auto at_01 = vt_detail::rational_at(expr, x, y, number(0), number(1));
  if (!at_00 || !at_10 || !at_01) return std::nullopt;
  const auto x_coeff = vt_detail::rational_difference(vt_detail::rational_expr(*at_10), vt_detail::rational_expr(*at_00));
  const auto y_coeff = vt_detail::rational_difference(vt_detail::rational_expr(*at_01), vt_detail::rational_expr(*at_00));
  if (!x_coeff || !y_coeff) return std::nullopt;
  std::vector<Expression> terms;
  if (!at_00->is_zero()) terms.push_back(vt_detail::rational_expr(*at_00));
  if (!x_coeff->is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(*x_coeff), x}));
  if (!y_coeff->is_zero()) terms.push_back(make_mul({vt_detail::rational_expr(*y_coeff), y}));
  const Expression reconstructed = terms.empty() ? number(0) : make_add(terms);
  if (!equivalent(expand(reconstructed), expand(expr))) return std::nullopt;
  return vt_detail::AffineCoefficients{*at_00, *x_coeff, *y_coeff};
}

/// True quando expr, após substituição, avalia a zero exato (ou expande a 0).

// --- Lagrange exato em n variaveis (helpers generalizados) ---

/// Valor racional de expr no ponto dado (vetor de Rationals), por substituicao + avaliacao.

// Coeficientes afins em n variaveis por avaliacao no zero e nos vetores unitarios,

// com PROVA de que a forma reconstruida e equivalente a expr (expand+equivalent).

/// True quando expr, apos substituicao pelo ponto (Expressoes), avalia a zero exato.

}  // namespace
LagrangeMultiplierResult lagrange_multiplier(const Expression& objective,
                                             const Expression& constraint,
                                             const Expression& constraint_value,
                                             const Expression& x, const Expression& y) {
  LagrangeMultiplierResult result;
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      x.is_null() || y.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNeedsTwoVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierConstraintValueNotRational;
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
  std::optional<vt_detail::AffineCoefficients> fx = affine_coefficients(grad_f.components[0], x, y);
  std::optional<vt_detail::AffineCoefficients> fy = affine_coefficients(grad_f.components[1], x, y);
  std::optional<vt_detail::AffineCoefficients> gx = affine_coefficients(grad_g.components[0], x, y);
  std::optional<vt_detail::AffineCoefficients> gy = affine_coefficients(grad_g.components[1], x, y);
  if (!fx || !fy || !gx || !gy) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // ∇g constante <=> g afim: sem isso o sistema ∇f = λ·∇g nao e linear em (x, y, λ).
  if (!gx->x_coefficient.is_zero() || !gx->y_coefficient.is_zero() ||
      !gy->x_coefficient.is_zero() || !gy->y_coefficient.is_zero()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const auto constraint_affine = affine_coefficients(constraint, x, y);
  if (!constraint_affine) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  if (constraint_affine->x_coefficient.is_zero() && constraint_affine->y_coefficient.is_zero()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // Sistema linear: fx - λ·gx_const = 0, fy - λ·gy_const = 0, p·x + q·y = c - r.
  const auto matrix_result = Matrix::from_rows({
      {vt_detail::rational_expr(fx->x_coefficient), vt_detail::rational_expr(fx->y_coefficient),
       vt_detail::negated_rational_expr(gx->constant_term)},
      {vt_detail::rational_expr(fy->x_coefficient), vt_detail::rational_expr(fy->y_coefficient),
       vt_detail::negated_rational_expr(gy->constant_term)},
      {vt_detail::rational_expr(constraint_affine->x_coefficient),
       vt_detail::rational_expr(constraint_affine->y_coefficient), number(0)}});
  if (!ok(matrix_result)) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const Expression constraint_rhs = n_evaluate(make_add(
      {constraint_value, make_mul({number(-1), vt_detail::rational_expr(constraint_affine->constant_term)})}));
  const auto rhs_value = constraint_rhs.is_null() ? std::nullopt : constraint_rhs.try_rational();
  if (!rhs_value) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const LinearSolution solution = linear_solve(
      value_of(matrix_result),
      Vector{vt_detail::negated_rational_expr(fx->constant_term), vt_detail::negated_rational_expr(fy->constant_term),
             vt_detail::rational_expr(*rhs_value)});
  if (!solution.unique() || solution.particular.size() != 3) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const Vector point{solution.particular[0], solution.particular[1]};
  const Expression multiplier = solution.particular[2];
  const std::vector<Replacement> point_replacements{{x, point[0]}, {y, point[1]}};
  // Reprova independente: condicao de gradiente e restricao nos ORIGINAIS f e g.
  const bool grad_x_ok = vt_detail::proven_zero(
      make_add({grad_f.components[0], make_mul({number(-1), multiplier, grad_g.components[0]})}),
      point_replacements);
  const bool grad_y_ok = vt_detail::proven_zero(
      make_add({grad_f.components[1], make_mul({number(-1), multiplier, grad_g.components[1]})}),
      point_replacements);
  const bool constraint_ok = vt_detail::proven_zero(
      make_add({constraint, make_mul({number(-1), constraint_value})}), point_replacements);
  const Expression objective_at_point = n_evaluate(substitute(objective, point_replacements));
  if (!grad_x_ok || !grad_y_ok || !constraint_ok || objective_at_point.is_null()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // Segunda ordem reduzida: v ⊥ ∇g com v = (-q, p); H do gradiente afim de f.
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  if (fx->y_coefficient == fy->x_coefficient) {  // H simetrica: h_xy = h_yx
    const Expression vx = vt_detail::negated_rational_expr(constraint_affine->y_coefficient);
    const Expression vy = vt_detail::rational_expr(constraint_affine->x_coefficient);
    const Expression second = n_evaluate(make_add({
        make_mul({vt_detail::rational_expr(fx->x_coefficient), pow(vx, number(2))}),
        make_mul({make_mul({number(2), vt_detail::rational_expr(fx->y_coefficient)}), vx, vy}),
        make_mul({vt_detail::rational_expr(fy->y_coefficient), pow(vy, number(2))})}));
    if (!second.is_null()) {
      if (const auto second_value = second.try_rational()) {
        if (second_value->sign() < 0) extremum = LagrangeExtremumKind::LocalMaximum;
        else if (second_value->sign() > 0) extremum = LagrangeExtremumKind::LocalMinimum;
      }
    }
  }
  result.point = point;
  result.multiplier = multiplier;
  result.objective_value = objective_at_point;
  result.extremum = extremum;
  result.verified = true;
  return result;
}

// --- L-COV residual: Lagrange exato em n variaveis (KKT linear) ----------------------

// Generalizacao exata do lagrange_multiplier de 2 variaveis: gradiente de f

// afim (f quadratica), gradiente de g constante (g afim), UMA restricao

// g(x)=c racional. O sistema KKT (n+1 equacoes) e linear em (x, lambda) e

// resolvido por linear_solve; a solucao so e publicada se unica E se a

// condicao de gradiente e a restricao forem reprovadas por substituicao

// nos ORIGINAIS. Segunda ordem: H de f deve ser simetrica e a forma

// reduzida b^T H b sobre a base racional do nucleo de (nabla g)^T decide

// minimo/maximo por menores-lideres de Sylvester exatos (determinant());

// nao-simétrica, semidefinida ou menores mistos => StationaryOnly.

// Multiplas restricoes e desigualdades (KKT com multiplos lambdas /

// complementaridade) seguem residuais: aqui ha exatamente uma restricao

// de igualdade.

LagrangeMultiplierNResult lagrange_multiplier_n(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const std::vector<Expression>& vars) {
  LagrangeMultiplierNResult result;
  bool distinct = vars.size() >= 2;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) distinct = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) distinct = false;
  }
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() || !distinct) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNNeedsVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNConstraintValueNotRational;
    return result;
  }
  std::vector<DiffVar> dv;
  for (const Expression& v : vars) dv.push_back(diff_var(v));
  const GradientResult grad_f = gradient(objective, dv);
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  const GradientResult grad_g = gradient(constraint, dv);
  if (!grad_g.complete()) {
    result.failure = grad_g.failure;
    result.reason = grad_g.reason;
    return result;
  }
  const std::size_t n = vars.size();
  std::vector<std::optional<vt_detail::AffineCoefficientsN>> fx(n), gx(n);
  for (std::size_t i = 0; i < n; ++i) {
    fx[i] = vt_detail::affine_coefficients_n(grad_f.components[i], vars);
    gx[i] = vt_detail::affine_coefficients_n(grad_g.components[i], vars);
    if (!fx[i] || !gx[i]) {
      result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103)
      return result;
    }
  }
  // nabla g constante <=> g afim.
  for (const std::optional<vt_detail::AffineCoefficientsN>& g_opt : gx)
    for (const Rational& coeff : g_opt->coefficients)
      if (!coeff.is_zero()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
  const auto constraint_affine = vt_detail::affine_coefficients_n(constraint, vars);
  if (!constraint_affine) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  bool any_constraint_coeff = false;
  for (const Rational& coeff : constraint_affine->coefficients)
    if (!coeff.is_zero()) any_constraint_coeff = true;
  if (!any_constraint_coeff) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  // KKT linear: sum_j H[i][j] x_j - lambda * g_const[i] = -const_i (i<n);
  // sum_j g_j x_j = c - g_const (linha da restricao).
  std::vector<Vector> rows;
  Vector rhs;
  for (std::size_t i = 0; i < n; ++i) {
    Vector row;
    for (std::size_t j = 0; j < n; ++j) row.push_back(vt_detail::rational_expr(fx[i]->coefficients[j]));
    row.push_back(vt_detail::negated_rational_expr(gx[i]->constant_term));
    rows.push_back(row);
    rhs.push_back(vt_detail::negated_rational_expr(fx[i]->constant_term));
  }
  Vector last_row;
  for (const Rational& coeff : constraint_affine->coefficients)
    last_row.push_back(vt_detail::rational_expr(coeff));
  last_row.push_back(number(0));
  rows.push_back(last_row);
  const Expression constraint_rhs = n_evaluate(make_add(
      {constraint_value, make_mul({number(-1), vt_detail::rational_expr(constraint_affine->constant_term)})}));
  const auto rhs_value = constraint_rhs.is_null() ? std::nullopt : constraint_rhs.try_rational();
  if (!rhs_value) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  rhs.push_back(vt_detail::rational_expr(*rhs_value));
  const auto matrix_result = Matrix::from_rows(rows);
  if (!ok(matrix_result)) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
  if (!solution.unique() || solution.particular.size() != n + 1) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  Vector point(solution.particular.begin(), solution.particular.begin() + static_cast<long long>(n));
  const Expression multiplier = solution.particular[n];
  bool verified_ok = true;
  for (std::size_t i = 0; i < n; ++i)
    verified_ok = verified_ok && vt_detail::proven_zero_n(
        make_add({grad_f.components[i],
                  make_mul({number(-1), multiplier, grad_g.components[i]})}),
        vars, point);
  verified_ok = verified_ok && vt_detail::proven_zero_n(
      make_add({constraint, make_mul({number(-1), constraint_value})}), vars, point);
  std::vector<Replacement> point_replacements;
  for (std::size_t i = 0; i < n; ++i) point_replacements.push_back({vars[i], point[i]});
  const Expression objective_at_point = n_evaluate(substitute(objective, point_replacements));
  if (!verified_ok || objective_at_point.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  // Segunda ordem reduzida sobre o nucleo de (nabla g)^T.
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  bool symmetric = true;
  for (std::size_t i = 0; i < n && symmetric; ++i)
    for (std::size_t j = 0; j < n; ++j)
      if (fx[i]->coefficients[j] != fx[j]->coefficients[i]) symmetric = false;
  if (symmetric) {
    std::size_t pivot = n;
    for (std::size_t i = 0; i < n; ++i)
      if (!constraint_affine->coefficients[i].is_zero()) { pivot = i; break; }
    if (pivot < n && n >= 2) {
      // Base do nucleo: para j != pivot, e_j - (g_j/g_pivot) e_pivot.
      std::vector<std::vector<Rational>> basis;
      for (std::size_t j = 0; j < n; ++j) {
        if (j == pivot) continue;
        std::vector<Rational> vec(n, Rational(0));
        vec[j] = Rational(1);
        const Rational& gj = constraint_affine->coefficients[j];
        const Rational& gk = constraint_affine->coefficients[pivot];
        vec[pivot] = Rational(-gj.numerator() * gk.denominator(),
                              gj.denominator() * gk.numerator());
        basis.push_back(std::move(vec));
      }
      const std::size_t m = basis.size();
      std::vector<std::vector<Rational>> reduced(m, std::vector<Rational>(m, Rational(0)));
      bool reduced_ok = true;
      for (std::size_t a = 0; a < m && reduced_ok; ++a) {
        for (std::size_t b = 0; b < m && reduced_ok; ++b) {
          Expression sum;
          for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = 0; j < n; ++j) {
              if (basis[a][i].is_zero() || basis[b][j].is_zero() ||
                  fx[i]->coefficients[j].is_zero())
                continue;
              const Expression term = make_mul({vt_detail::rational_expr(fx[i]->coefficients[j]),
                                                vt_detail::rational_expr(basis[a][i]),
                                                vt_detail::rational_expr(basis[b][j])});
              sum = sum.is_null() ? term : make_add({sum, term});
            }
          }
          const Expression evaluated = sum.is_null() ? number(0) : n_evaluate(sum);
          if (evaluated.is_null()) { reduced_ok = false; break; }
          const auto value = evaluated.try_rational();
          if (!value) { reduced_ok = false; break; }
          reduced[a][b] = *value;
        }
      }
      if (reduced_ok) {
        bool all_positive = true, all_alternating = true;
        for (std::size_t k = 1; k <= m; ++k) {
          std::vector<Vector> sub_rows;
          for (std::size_t i = 0; i < k; ++i) {
            Vector row;
            for (std::size_t j = 0; j < k; ++j) row.push_back(vt_detail::rational_expr(reduced[i][j]));
            sub_rows.push_back(row);
          }
          const auto sub = Matrix::from_rows(sub_rows);
          if (!ok(sub)) { all_positive = all_alternating = false; break; }
          const DetResult det = determinant(value_of(sub));
          if (det.failure != FailureKind::None || det.value.is_null() ||
              !det.value.try_rational()) {
            all_positive = all_alternating = false;
            break;
          }
          const int sign = det.value.try_rational()->sign();
          if (sign <= 0) all_positive = false;
          const int expected = (k % 2 == 0) ? 1 : -1;
          if (sign != expected) all_alternating = false;
        }
        if (all_positive) extremum = LagrangeExtremumKind::LocalMinimum;
        else if (all_alternating) extremum = LagrangeExtremumKind::LocalMaximum;
      }
    }
  }
  result.point = point;
  result.multiplier = multiplier;
  result.objective_value = objective_at_point;
  result.extremum = extremum;
  result.verified = true;
  return result;
}

}  // namespace symmath
