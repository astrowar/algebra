// vector_ops_lagrange_newton — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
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
#include "internal/gauss_double.hpp"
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

namespace {
std::optional<double> rational_to_double(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long())
    return std::nullopt;
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

// Avalia expressao em (px,py) por substituicao com approximate + n_evaluate.

std::optional<double> eval_double_at(const Expression& expr, const Expression& x,
                                     const Expression& y, double px, double py) {
  const Expression evaluated = n_evaluate(substitute(
      expr, std::vector<Replacement>{{x, approximate(px)},
                                     {y, approximate(py)}}));
  if (evaluated.is_null()) return std::nullopt;
  if (const auto payload = evaluated.try_numeric_payload()) return payload;
  if (const auto rat = evaluated.try_rational()) return rational_to_double(*rat);
  return std::nullopt;
}

// Resolve A*d = rhs (3x3) por eliminacao gaussiana com pivoteo parcial.

// std::nullopt quando um pivô é (numericamente) nulo.

std::optional<std::array<double, 3>> solve_3x3(const double a[3][3], const double rhs[3]) {
  double m[3][4];
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) m[i][j] = a[i][j];
    m[i][3] = rhs[i];
  }
  for (int col = 0; col < 3; ++col) {
    int pivot = col;
    for (int r = col + 1; r < 3; ++r)
      if (std::fabs(m[r][col]) > std::fabs(m[pivot][col])) pivot = r;
    if (std::fabs(m[pivot][col]) < 1e-14) return std::nullopt;
    if (pivot != col)
      for (int j = col; j < 4; ++j) std::swap(m[pivot][j], m[col][j]);
    for (int r = col + 1; r < 3; ++r) {
      const double factor = m[r][col] / m[col][col];
      for (int j = col; j < 4; ++j) m[r][j] -= factor * m[col][j];
    }
  }
  std::array<double, 3> out{};
  for (int r = 2; r >= 0; --r) {
    double sum = m[r][3];
    for (int j = r + 1; j < 3; ++j) sum -= m[r][j] * out[j];
    out[r] = sum / m[r][r];
  }
  return out;
}

}  // namespace
// --- L-COV residual: Lagrange nao-linear por Newton ----------------------------------

LagrangeNewtonResult lagrange_multiplier_newton(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const Expression& x, const Expression& y,
    const Vector& initial_point, const Expression& initial_multiplier) {
  LagrangeNewtonResult result;
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      x.is_null() || y.is_null() || expr_equal(x, y) || initial_point.size() != 2 ||
      initial_multiplier.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonNeedsTwoVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  const auto lam0 = initial_multiplier.try_rational();
  const auto x0 = initial_point[0].try_rational();
  const auto y0 = initial_point[1].try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonConstraintValueNotRational;
    return result;
  }
  if (!lam0 || !x0 || !y0 || !rational_to_double(*target) || !rational_to_double(*lam0) ||
      !rational_to_double(*x0) || !rational_to_double(*y0)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonInitialPointNotRational;
    return result;
  }
  const GradientResult grad_f = gradient(objective, {diff_var(x), diff_var(y)});
  const GradientResult grad_g = gradient(constraint, {diff_var(x), diff_var(y)});
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  if (!grad_g.complete()) {
    result.failure = grad_g.failure;
    result.reason = grad_g.reason;
    return result;
  }
  const HessianResult hess_f = hessian(objective, {diff_var(x), diff_var(y)});
  const HessianResult hess_g = hessian(constraint, {diff_var(x), diff_var(y)});
  if (hess_f.failure != FailureKind::None || hess_g.failure != FailureKind::None) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression fx = grad_f.components[0], fy = grad_f.components[1];
  const Expression gx = grad_g.components[0], gy = grad_g.components[1];
  const Expression fxx = value_of(hess_f.hessian.at(1, 1)), fxy = value_of(hess_f.hessian.at(1, 2));
  const Expression fyy = value_of(hess_f.hessian.at(2, 2));
  const Expression gxx = value_of(hess_g.hessian.at(1, 1)), gxy = value_of(hess_g.hessian.at(1, 2));
  const Expression gyy = value_of(hess_g.hessian.at(2, 2));
  double px = *rational_to_double(*x0), py = *rational_to_double(*y0);
  double lam = *rational_to_double(*lam0);
  const double c = *rational_to_double(*target);
  bool converged = false;
  for (long long iteration = 1; iteration <= 50; ++iteration) {
    const auto fxv = eval_double_at(fx, x, y, px, py);
    const auto fyv = eval_double_at(fy, x, y, px, py);
    const auto gxv = eval_double_at(gx, x, y, px, py);
    const auto gyv = eval_double_at(gy, x, y, px, py);
    const auto gv = eval_double_at(constraint, x, y, px, py);
    if (!fxv || !fyv || !gxv || !gyv || !gv) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const double residual[3] = {*fxv - lam * *gxv, *fyv - lam * *gyv, *gv - c};
    if (std::fabs(residual[0]) < 1e-12 && std::fabs(residual[1]) < 1e-12 &&
        std::fabs(residual[2]) < 1e-12) {
      converged = true;
      result.iterations = iteration - 1;
      break;
    }
    const auto fxxv = eval_double_at(fxx, x, y, px, py);
    const auto fxyv = eval_double_at(fxy, x, y, px, py);
    const auto fyyv = eval_double_at(fyy, x, y, px, py);
    const auto gxxv = eval_double_at(gxx, x, y, px, py);
    const auto gxyv = eval_double_at(gxy, x, y, px, py);
    const auto gyyv = eval_double_at(gyy, x, y, px, py);
    if (!fxxv || !fxyv || !fyyv || !gxxv || !gxyv || !gyyv) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const double jac[3][3] = {{*fxxv - lam * *gxxv, *fxyv - lam * *gxyv, -*gxv},
                              {*fxyv - lam * *gxyv, *fyyv - lam * *gyyv, -*gyv},
                              {*gxv, *gyv, 0.0}};
    const double rhs[3] = {-residual[0], -residual[1], -residual[2]};
    const auto step = solve_3x3(jac, rhs);
    if (!step) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    px += (*step)[0];
    py += (*step)[1];
    lam += (*step)[2];
    if (iteration == 50) result.iterations = 50;
  }
  if (!converged) {
    // Ultima chance: o passo 50 pode ter aterrissado no residuo (loop saiu sem
    // reavaliar). Reavalia abaixo; se nao for < 1e-12, a verificacao final
    // (tolerancia 1e-9) decide.
    result.iterations = 50;
  }
  // Verificacao INDEPENDENTE por substituicao nas equacoes originais.
  const auto fxv = eval_double_at(fx, x, y, px, py);
  const auto fyv = eval_double_at(fy, x, y, px, py);
  const auto gxv = eval_double_at(gx, x, y, px, py);
  const auto gyv = eval_double_at(gy, x, y, px, py);
  const auto gv = eval_double_at(constraint, x, y, px, py);
  const auto obj = eval_double_at(objective, x, y, px, py);
  if (!fxv || !fyv || !gxv || !gyv || !gv || !obj) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const double max_residual = std::max({std::fabs(*fxv - lam * *gxv),
                                        std::fabs(*fyv - lam * *gyv), std::fabs(*gv - c)});
  result.max_residual = approximate(max_residual);
  if (max_residual > 1e-9) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  result.point = Vector{approximate(px), approximate(py)};
  result.multiplier = approximate(lam);
  result.objective_value = approximate(*obj);
  result.verified = true;
  return result;
}

namespace {
std::optional<double> eval_double_at_n(const Expression& expr,
                                       const std::vector<Expression>& vars,
                                       const std::vector<double>& point) {
  std::vector<Replacement> replacements;
  for (std::size_t i = 0; i < vars.size(); ++i)
    replacements.push_back({vars[i], approximate(point[i])});
  const Expression evaluated = n_evaluate(substitute(expr, replacements));
  if (evaluated.is_null()) return std::nullopt;
  if (const auto payload = evaluated.try_numeric_payload()) return payload;
  if (const auto rat = evaluated.try_rational()) return rational_to_double(*rat);
  return std::nullopt;
}

// Resolve A*d = rhs por eliminacao gaussiana com pivoteo parcial (quadrada m x m).
// std::nullopt quando o sistema nao e quadrado ou um pivo e (numericamente) nulo.
// Implementacao unica em internal/gauss_double.hpp: o piso estrito < 1e-14 da
// versao local e preservado passando o maior double < 1e-14 como piso <=.
std::optional<std::vector<double>> solve_square_system(
    std::vector<std::vector<double>> a, std::vector<double> rhs) {
  return internal::solve_dense_system_double(
      std::move(a), std::move(rhs), std::nextafter(1e-14, 0.0));
}

}  // namespace
// --- L-COV residual: Lagrange por Newton em n variaveis -----------------------

LagrangeNewtonNResult lagrange_multiplier_newton_n(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const std::vector<Expression>& vars,
    const Vector& initial_point, const Expression& initial_multiplier) {
  LagrangeNewtonNResult result;
  bool distinct = true;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) distinct = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) distinct = false;
  }
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      vars.size() < 2 || !distinct || initial_point.size() != vars.size() ||
      initial_multiplier.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonNNeedsVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  const auto lam0 = initial_multiplier.try_rational();
  std::vector<double> point;
  bool point_rational = lam0.has_value();
  for (const Expression& component : initial_point) {
    const auto value = component.try_rational();
    const auto as_double = value ? rational_to_double(*value) : std::nullopt;
    if (!as_double) point_rational = false;
    else point.push_back(*as_double);
  }
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonNConstraintValueNotRational;
    return result;
  }
  const auto target_double = rational_to_double(*target);
  const auto lam_double = lam0 ? rational_to_double(*lam0) : std::nullopt;
  if (!point_rational || !target_double || !lam_double) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonNInitialPointNotRational;
    return result;
  }
  std::vector<DiffVar> dv;
  for (const Expression& v : vars) dv.push_back(diff_var(v));
  const GradientResult grad_f = gradient(objective, dv);
  const GradientResult grad_g = gradient(constraint, dv);
  if (!grad_f.complete() || !grad_g.complete()) {
    result.failure = grad_f.complete() ? grad_g.failure : grad_f.failure;
    result.reason = grad_f.complete() ? grad_g.reason : grad_f.reason;
    return result;
  }
  const HessianResult hess_f = hessian(objective, dv);
  const HessianResult hess_g = hessian(constraint, dv);
  if (hess_f.failure != FailureKind::None || hess_g.failure != FailureKind::None) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::size_t n = vars.size();
  std::vector<std::vector<Expression>> hf(n, std::vector<Expression>(n)), hg(n, std::vector<Expression>(n));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) {
      hf[i][j] = value_of(hess_f.hessian.at(static_cast<long long>(i + 1), static_cast<long long>(j + 1)));
      hg[i][j] = value_of(hess_g.hessian.at(static_cast<long long>(i + 1), static_cast<long long>(j + 1)));
      if (hf[i][j].is_null() || hg[i][j].is_null()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
    }
  double lam = *lam_double;
  const double c = *target_double;
  bool converged = false;
  for (long long iteration = 1; iteration <= 50; ++iteration) {
    std::vector<double> grad_f_vals(n), grad_g_vals(n);
    bool ok_eval = true;
    for (std::size_t i = 0; i < n; ++i) {
      grad_f_vals[i] = eval_double_at_n(grad_f.components[i], vars, point).value_or(0.0);
      grad_g_vals[i] = eval_double_at_n(grad_g.components[i], vars, point).value_or(0.0);
      if (!eval_double_at_n(grad_f.components[i], vars, point) ||
          !eval_double_at_n(grad_g.components[i], vars, point))
        ok_eval = false;
    }
    const auto constraint_value_at = eval_double_at_n(constraint, vars, point);
    if (!ok_eval || !constraint_value_at) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    std::vector<double> residual(n + 1);
    for (std::size_t i = 0; i < n; ++i) residual[i] = grad_f_vals[i] - lam * grad_g_vals[i];
    residual[n] = *constraint_value_at - c;
    bool small = true;
    for (double value : residual)
      if (std::fabs(value) >= 1e-12) small = false;
    if (small) {
      converged = true;
      result.iterations = iteration - 1;
      break;
    }
    std::vector<std::vector<double>> jac(n + 1, std::vector<double>(n + 1, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        const auto hfv = eval_double_at_n(hf[i][j], vars, point);
        const auto hgv = eval_double_at_n(hg[i][j], vars, point);
        if (!hfv || !hgv) {
          result.failure = FailureKind::NotSupported;
          return result;
        }
        jac[i][j] = *hfv - lam * *hgv;
      }
      jac[i][n] = -grad_g_vals[i];
      jac[n][i] = grad_g_vals[i];
    }
    std::vector<double> rhs(n + 1);
    for (std::size_t i = 0; i <= n; ++i) rhs[i] = -residual[i];
    const auto step = solve_square_system(jac, rhs);
    if (!step) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    for (std::size_t i = 0; i < n; ++i) point[i] += (*step)[i];
    lam += (*step)[n];
    if (iteration == 50) result.iterations = 50;
  }
  if (!converged) result.iterations = 50;
  // Verificacao INDEPENDENTE por substituicao nas equacoes originais.
  double max_residual = 0.0;
  bool ok_eval = true;
  for (std::size_t i = 0; i < n; ++i) {
    const auto fxv = eval_double_at_n(grad_f.components[i], vars, point);
    const auto gxv = eval_double_at_n(grad_g.components[i], vars, point);
    if (!fxv || !gxv) ok_eval = false;
    else max_residual = std::max(max_residual, std::fabs(*fxv - lam * *gxv));
  }
  const auto gv = eval_double_at_n(constraint, vars, point);
  const auto obj = eval_double_at_n(objective, vars, point);
  if (!ok_eval || !gv || !obj) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  max_residual = std::max(max_residual, std::fabs(*gv - c));
  result.max_residual = approximate(max_residual);
  if (max_residual > 1e-9) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  Vector result_point;
  for (double value : point) result_point.push_back(approximate(value));
  result.point = result_point;
  result.multiplier = approximate(lam);
  result.objective_value = approximate(*obj);
  result.verified = true;
  return result;
}

// --- L-COV residual: Lagrange por Newton com multiplas restricoes nao-afins ---

// Newton no sistema KKT (n+m equacoes em x e lambdas): residuo

// (grad f - sum_j lambda_j grad g_j, g_j - c_j) e Jacobiano com

// Hessianas de f e de cada g_j. Verificacao final independente por

// substituicao nas equacoes originais (tolerancia 1e-9, como os

// Newtons de uma restricao).

LagrangeNewtonMultiResult lagrange_multiplier_newton_multi(
    const Expression& objective, const std::vector<Expression>& constraints,
    const std::vector<Expression>& constraint_values,
    const std::vector<Expression>& vars, const Vector& initial_point,
    const Vector& initial_multipliers) {
  LagrangeNewtonMultiResult result;
  bool structural = vars.size() >= 2 && constraints.size() >= 1 &&
                    constraints.size() == constraint_values.size() &&
                    initial_point.size() == vars.size() &&
                    initial_multipliers.size() == constraints.size();
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) structural = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) structural = false;
  }
  for (std::size_t i = 0; i < constraints.size(); ++i)
    if (constraints[i].is_null() || constraint_values[i].is_null()) structural = false;
  if (objective.is_null() || !structural) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonMultiNeedsVars;
    return result;
  }
  std::vector<double> targets;
  for (const Expression& cv : constraint_values) {
    const auto value = cv.try_rational();
    const auto as_double = value ? rational_to_double(*value) : std::nullopt;
    if (!as_double) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::LagrangeMultiplierNewtonMultiConstraintValueNotRational;
      return result;
    }
    targets.push_back(*as_double);
  }
  std::vector<double> point;
  std::vector<double> lam;
  bool initial_ok = true;
  for (const Expression& component : initial_point) {
    const auto as_double = component.try_rational() ? rational_to_double(*component.try_rational()) : std::nullopt;
    if (!as_double) initial_ok = false;
    else point.push_back(*as_double);
  }
  for (const Expression& component : initial_multipliers) {
    const auto as_double = component.try_rational() ? rational_to_double(*component.try_rational()) : std::nullopt;
    if (!as_double) initial_ok = false;
    else lam.push_back(*as_double);
  }
  if (!initial_ok) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonMultiInitialPointNotRational;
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
  const std::size_t n = vars.size();
  const std::size_t m = constraints.size();
  std::vector<GradientResult> grad_gs(m);
  for (std::size_t j = 0; j < m; ++j) {
    grad_gs[j] = gradient(constraints[j], dv);
    if (!grad_gs[j].complete()) {
      result.failure = grad_gs[j].failure;
      result.reason = grad_gs[j].reason;
      return result;
    }
  }
  const HessianResult hess_f = hessian(objective, dv);
  if (hess_f.failure != FailureKind::None) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  std::vector<std::vector<Expression>> hf(n, std::vector<Expression>(n));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) {
      hf[i][j] = value_of(hess_f.hessian.at(static_cast<long long>(i + 1), static_cast<long long>(j + 1)));
      if (hf[i][j].is_null()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
    }
  std::vector<std::vector<std::vector<Expression>>> hg(m);
  for (std::size_t j = 0; j < m; ++j) {
    const HessianResult hess_g = hessian(constraints[j], dv);
    if (hess_g.failure != FailureKind::None) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    hg[j].assign(n, std::vector<Expression>(n));
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t k = 0; k < n; ++k) {
        hg[j][i][k] = value_of(hess_g.hessian.at(static_cast<long long>(i + 1), static_cast<long long>(k + 1)));
        if (hg[j][i][k].is_null()) {
          result.failure = FailureKind::NotSupported;
          return result;
        }
      }
  }
  const auto residuals_at = [&](const std::vector<double>& px, const std::vector<double>& pl)
      -> std::optional<std::vector<double>> {
    std::vector<double> gf(n), gg(m, 0.0);
    std::vector<std::vector<double>> ggv(m, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
      const auto value = eval_double_at_n(grad_f.components[i], vars, px);
      if (!value) return std::nullopt;
      gf[i] = *value;
    }
    for (std::size_t j = 0; j < m; ++j) {
      for (std::size_t i = 0; i < n; ++i) {
        const auto value = eval_double_at_n(grad_gs[j].components[i], vars, px);
        if (!value) return std::nullopt;
        ggv[j][i] = *value;
      }
      const auto g_value = eval_double_at_n(constraints[j], vars, px);
      if (!g_value) return std::nullopt;
      gg[j] = *g_value;
    }
    std::vector<double> residual(n + m, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      double value = gf[i];
      for (std::size_t j = 0; j < m; ++j) value -= pl[j] * ggv[j][i];
      residual[i] = value;
    }
    for (std::size_t j = 0; j < m; ++j) residual[n + j] = gg[j] - targets[j];
    return residual;
  };
  bool converged = false;
  for (long long iteration = 1; iteration <= 50; ++iteration) {
    const auto residual = residuals_at(point, lam);
    if (!residual) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    bool small = true;
    for (double value : *residual)
      if (std::fabs(value) >= 1e-12) small = false;
    if (small) {
      converged = true;
      result.iterations = iteration - 1;
      break;
    }
    std::vector<std::vector<double>> jac(n + m, std::vector<double>(n + m, 0.0));
    bool jac_ok = true;
    for (std::size_t i = 0; i < n && jac_ok; ++i) {
      for (std::size_t k = 0; k < n; ++k) {
        const auto hfv = eval_double_at_n(hf[i][k], vars, point);
        if (!hfv) { jac_ok = false; break; }
        double value = *hfv;
        for (std::size_t j = 0; j < m; ++j) {
          const auto hgv = eval_double_at_n(hg[j][i][k], vars, point);
          if (!hgv) { jac_ok = false; break; }
          value -= lam[j] * *hgv;
        }
        if (!jac_ok) break;
        jac[i][k] = value;
      }
      if (!jac_ok) break;
      for (std::size_t j = 0; j < m; ++j) {
        const auto g_value = eval_double_at_n(grad_gs[j].components[i], vars, point);
        if (!g_value) { jac_ok = false; break; }
        jac[i][n + j] = -*g_value;
      }
    }
    if (!jac_ok) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    for (std::size_t j = 0; j < m; ++j)
      for (std::size_t k = 0; k < n; ++k) {
        const auto g_value = eval_double_at_n(grad_gs[j].components[k], vars, point);
        if (!g_value) {
          result.failure = FailureKind::NotSupported;
          return result;
        }
        jac[n + j][k] = *g_value;
      }
    std::vector<double> rhs(n + m);
    for (std::size_t i = 0; i < n + m; ++i) rhs[i] = -(*residual)[i];
    const auto step = solve_square_system(jac, rhs);
    if (!step) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    for (std::size_t i = 0; i < n; ++i) point[i] += (*step)[i];
    for (std::size_t j = 0; j < m; ++j) lam[j] += (*step)[n + j];
    if (iteration == 50) result.iterations = 50;
  }
  if (!converged) result.iterations = 50;
  // Verificacao INDEPENDENTE por substituicao nas equacoes originais.
  const auto residual = residuals_at(point, lam);
  const auto obj = eval_double_at_n(objective, vars, point);
  if (!residual || !obj) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  double max_residual = 0.0;
  for (double value : *residual) max_residual = std::max(max_residual, std::fabs(value));
  result.max_residual = approximate(max_residual);
  if (max_residual > 1e-9) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  Vector result_point;
  for (double value : point) result_point.push_back(approximate(value));
  Vector result_multipliers;
  for (double value : lam) result_multipliers.push_back(approximate(value));
  result.point = result_point;
  result.multipliers = result_multipliers;
  result.objective_value = approximate(*obj);
  result.verified = true;
  return result;
}

}  // namespace symmath
