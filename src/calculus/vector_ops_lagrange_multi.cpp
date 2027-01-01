// vector_ops_lagrange_multi — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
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

// --- L-COV residual: Lagrange multiplas restricoes / KKT de desigualdade ---

namespace {
// Base racional do nucleo de A (m x n) por RREF exato em Q (canon_rat_*).

// Cada vetor de base tem 1 nas coordenadas livres e -RREF[i][livre] nas pivote.

std::vector<std::vector<Rational>> nullspace_basis_rational(
    const std::vector<std::vector<Rational>>& a) {
  const std::size_t m = a.size();
  if (m == 0) return {};
  const std::size_t n = a.front().size();
  std::vector<std::vector<Rational>> rref = a;
  std::vector<std::size_t> pivot_cols;
  std::size_t row = 0;
  for (std::size_t col = 0; col < n && row < m; ++col) {
    std::size_t pivot = m;
    for (std::size_t i = row; i < m; ++i)
      if (!rref[i][col].is_zero()) { pivot = i; break; }
    if (pivot == m) continue;
    if (pivot != row) std::swap(rref[pivot], rref[row]);
    const auto inv = canon_rat_div(Rational(1), rref[row][col]);
    if (!inv) return {};
    for (std::size_t j = 0; j < n; ++j) rref[row][j] = canon_rat_mul(rref[row][j], *inv);
    for (std::size_t i = 0; i < m; ++i) {
      if (i == row || rref[i][col].is_zero()) continue;
      const Rational factor = rref[i][col];
      for (std::size_t j = 0; j < n; ++j)
        rref[i][j] = canon_rat_sub(rref[i][j], canon_rat_mul(factor, rref[row][j]));
    }
    pivot_cols.push_back(col);
    ++row;
  }
  std::vector<bool> is_pivot(n, false);
  for (std::size_t c : pivot_cols) is_pivot[c] = true;
  std::vector<std::vector<Rational>> basis;
  for (std::size_t free_col = 0; free_col < n; ++free_col) {
    if (is_pivot[free_col]) continue;
    std::vector<Rational> vec(n, Rational(0));
    vec[free_col] = Rational(1);
    for (std::size_t i = 0; i < pivot_cols.size(); ++i)
      vec[pivot_cols[i]] = canon_rat_neg(rref[i][free_col]);
    basis.push_back(std::move(vec));
  }
  return basis;
}

// Segunda ordem reduzida B^T H B sobre a base dada (H = coeficientes de

// fx afins). Menores-lideres de Sylvester de B^T H B: todos >0 => minimo,

// sinais alternando a partir de <0 => maximo; resto (incl. H nao-sim.,

// base vazia) => StationaryOnly.

LagrangeExtremumKind reduced_extremum_from_basis(
    const std::vector<std::optional<vt_detail::AffineCoefficientsN>>& fx,
    const std::vector<std::vector<Rational>>& basis) {
  const std::size_t n = fx.size();
  bool symmetric = n > 0;
  for (std::size_t i = 0; i < n && symmetric; ++i)
    for (std::size_t j = 0; j < n; ++j)
      if (!fx[i] || !fx[j] || fx[i]->coefficients[j] != fx[j]->coefficients[i]) symmetric = false;
  if (!symmetric || basis.empty()) return LagrangeExtremumKind::StationaryOnly;
  const std::size_t mm = basis.size();
  std::vector<std::vector<Rational>> reduced(mm, std::vector<Rational>(mm, Rational(0)));
  for (std::size_t a = 0; a < mm; ++a)
    for (std::size_t b = 0; b < mm; ++b) {
      Rational sum(Rational(0));
      for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j) {
          if (basis[a][i].is_zero() || basis[b][j].is_zero() ||
              fx[i]->coefficients[j].is_zero())
            continue;
          sum = canon_rat_add(sum, canon_rat_mul(canon_rat_mul(basis[a][i], fx[i]->coefficients[j]),
                                                 basis[b][j]));
        }
      reduced[a][b] = sum;
    }
  bool all_positive = true, all_alternating = true;
  for (std::size_t k = 1; k <= mm; ++k) {
    std::vector<Vector> sub_rows;
    for (std::size_t i = 0; i < k; ++i) {
      Vector rrow;
      for (std::size_t j = 0; j < k; ++j) rrow.push_back(vt_detail::rational_expr(reduced[i][j]));
      sub_rows.push_back(std::move(rrow));
    }
    const auto sub = Matrix::from_rows(sub_rows);
    if (!ok(sub)) return LagrangeExtremumKind::StationaryOnly;
    const DetResult det = determinant(value_of(sub));
    if (det.failure != FailureKind::None || det.value.is_null() || !det.value.try_rational())
      return LagrangeExtremumKind::StationaryOnly;
    const int sign = det.value.try_rational()->sign();
    if (sign <= 0) all_positive = false;
    if (sign != ((k % 2 == 0) ? 1 : -1)) all_alternating = false;
  }
  if (all_positive) return LagrangeExtremumKind::LocalMinimum;
  if (all_alternating) return LagrangeExtremumKind::LocalMaximum;
  return LagrangeExtremumKind::StationaryOnly;
}

}  // namespace
LagrangeMultiplierMultiResult lagrange_multiplier_multi(
    const Expression& objective, const std::vector<Expression>& constraints,
    const std::vector<Expression>& constraint_values,
    const std::vector<Expression>& vars) {
  LagrangeMultiplierMultiResult result;
  bool distinct = vars.size() >= 2 && constraints.size() >= 2 &&
                  constraints.size() == constraint_values.size();
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) distinct = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) distinct = false;
  }
  for (std::size_t i = 0; i < constraints.size(); ++i)
    if (constraints[i].is_null() || constraint_values[i].is_null()) distinct = false;
  if (objective.is_null() || !distinct) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierMultiNeedsConstraints;
    return result;
  }
  for (const Expression& cv : constraint_values)
    if (!cv.try_rational()) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::LagrangeMultiplierMultiConstraintValueNotRational;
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
  std::vector<std::optional<vt_detail::AffineCoefficientsN>> fx(n);
  std::vector<std::vector<std::optional<vt_detail::AffineCoefficientsN>>> gx(m);
  for (std::size_t i = 0; i < n; ++i) {
    fx[i] = vt_detail::affine_coefficients_n(grad_f.components[i], vars);
    if (!fx[i]) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
  }
  std::vector<std::optional<vt_detail::AffineCoefficientsN>> constraint_affine(m);
  for (std::size_t j = 0; j < m; ++j) {
    grad_gs[j] = gradient(constraints[j], dv);
    if (!grad_gs[j].complete()) {
      result.failure = grad_gs[j].failure;
      result.reason = grad_gs[j].reason;
      return result;
    }
    gx[j].assign(n, std::nullopt);
    for (std::size_t i = 0; i < n; ++i) {
      gx[j][i] = vt_detail::affine_coefficients_n(grad_gs[j].components[i], vars);
      if (!gx[j][i]) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
      for (const Rational& coeff : gx[j][i]->coefficients)
        if (!coeff.is_zero()) {
          result.failure = FailureKind::NotSupported;  // nabla g_j nao constante
          return result;
        }
    }
    constraint_affine[j] = vt_detail::affine_coefficients_n(constraints[j], vars);
    if (!constraint_affine[j]) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    bool any = false;
    for (const Rational& coeff : constraint_affine[j]->coefficients)
      if (!coeff.is_zero()) any = true;
    if (!any) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
  }
  // KKT linear: H x - sum_j lambda_j * g_j_const = -const_f (i<n);
  // g_j^T x = c_j - const_j (linha de cada restricao).
  std::vector<Vector> rows;
  Vector rhs;
  for (std::size_t i = 0; i < n; ++i) {
    Vector row;
    for (std::size_t j = 0; j < n; ++j) row.push_back(vt_detail::rational_expr(fx[i]->coefficients[j]));
    for (std::size_t j = 0; j < m; ++j) row.push_back(vt_detail::negated_rational_expr(gx[j][i]->constant_term));
    rows.push_back(std::move(row));
    rhs.push_back(vt_detail::negated_rational_expr(fx[i]->constant_term));
  }
  for (std::size_t j = 0; j < m; ++j) {
    Vector row;
    for (const Rational& coeff : constraint_affine[j]->coefficients)
      row.push_back(vt_detail::rational_expr(coeff));
    for (std::size_t t = 0; t < m; ++t) row.push_back(number(0));  // lambdas nao entram
    rows.push_back(std::move(row));
    const Expression crhs = n_evaluate(make_add({constraint_values[j],
                                                 make_mul({number(-1),
                                                           vt_detail::rational_expr(constraint_affine[j]->constant_term)})}));
    const auto rhs_value = crhs.is_null() ? std::nullopt : crhs.try_rational();
    if (!rhs_value) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    rhs.push_back(vt_detail::rational_expr(*rhs_value));
  }
  const auto matrix_result = Matrix::from_rows(rows);
  if (!ok(matrix_result)) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
  if (!solution.unique() || solution.particular.size() != n + m) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  Vector point(solution.particular.begin(), solution.particular.begin() + static_cast<long long>(n));
  Vector multipliers(solution.particular.begin() + static_cast<long long>(n),
                     solution.particular.end());
  std::vector<Replacement> point_replacements;
  for (std::size_t i = 0; i < n; ++i) point_replacements.push_back({vars[i], point[i]});
  bool verified_ok = true;
  for (std::size_t i = 0; i < n && verified_ok; ++i) {
    Expression expr = grad_f.components[i];
    for (std::size_t j = 0; j < m; ++j)
      expr = make_add({expr, make_mul({number(-1), multipliers[j], grad_gs[j].components[i]})});
    verified_ok = vt_detail::proven_zero_n(expr, vars, point);
  }
  for (std::size_t j = 0; j < m && verified_ok; ++j)
    verified_ok = vt_detail::proven_zero_n(make_add({constraints[j], make_mul({number(-1), constraint_values[j]})}),
                                vars, point);
  const Expression objective_at_point = n_evaluate(substitute(objective, point_replacements));
  if (!verified_ok || objective_at_point.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  std::vector<std::vector<Rational>> jacobian(m, std::vector<Rational>(n));
  for (std::size_t j = 0; j < m; ++j)
    for (std::size_t i = 0; i < n; ++i) jacobian[j][i] = constraint_affine[j]->coefficients[i];
  result.point = point;
  result.multipliers = multipliers;
  result.objective_value = objective_at_point;
  result.extremum = reduced_extremum_from_basis(fx, nullspace_basis_rational(jacobian));
  result.verified = true;
  return result;
}

LagrangeInequalityResult lagrange_kkt_inequality(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const std::vector<Expression>& vars, bool maximize) {
  LagrangeInequalityResult result;
  bool distinct = vars.size() >= 2;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) distinct = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) distinct = false;
  }
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() || !distinct) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeKktInequalityNeedsVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeKktInequalityConstraintValueNotRational;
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
      result.failure = FailureKind::NotSupported;
      return result;
    }
    for (const Rational& coeff : gx[i]->coefficients)
      if (!coeff.is_zero()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
  }
  const auto constraint_affine = vt_detail::affine_coefficients_n(constraint, vars);
  if (!constraint_affine) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  bool any_coeff = false;
  for (const Rational& coeff : constraint_affine->coefficients)
    if (!coeff.is_zero()) any_coeff = true;
  if (!any_coeff) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto matches_direction = [](LagrangeExtremumKind kind, bool maximize) {
    return maximize ? kind == LagrangeExtremumKind::LocalMaximum
                    : kind == LagrangeExtremumKind::LocalMinimum;
  };
  // Candidato ATIVO: KKT de igualdade g=c (sistema linear n+1).
  {
    std::vector<Vector> rows;
    Vector rhs;
    for (std::size_t i = 0; i < n; ++i) {
      Vector row;
      for (std::size_t j = 0; j < n; ++j) row.push_back(vt_detail::rational_expr(fx[i]->coefficients[j]));
      row.push_back(vt_detail::negated_rational_expr(gx[i]->constant_term));
      rows.push_back(std::move(row));
      rhs.push_back(vt_detail::negated_rational_expr(fx[i]->constant_term));
    }
    Vector last_row;
    for (const Rational& coeff : constraint_affine->coefficients)
      last_row.push_back(vt_detail::rational_expr(coeff));
    last_row.push_back(number(0));
    rows.push_back(std::move(last_row));
    const Expression crhs = n_evaluate(make_add({constraint_value,
                                                 make_mul({number(-1),
                                                           vt_detail::rational_expr(constraint_affine->constant_term)})}));
    const auto rhs_value = crhs.is_null() ? std::nullopt : crhs.try_rational();
    if (rhs_value) {
      rhs.push_back(vt_detail::rational_expr(*rhs_value));
      const auto matrix_result = Matrix::from_rows(rows);
      if (ok(matrix_result)) {
        const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
        if (solution.unique() && solution.particular.size() == n + 1) {
          Vector point(solution.particular.begin(),
                       solution.particular.begin() + static_cast<long long>(n));
          const Expression multiplier = solution.particular[n];
          const auto lambda = multiplier.try_rational();
          bool verified_ok = lambda.has_value();
          if (lambda) verified_ok = verified_ok && ((maximize && lambda->sign() >= 0) ||
                                                    (!maximize && lambda->sign() <= 0));
          for (std::size_t i = 0; i < n && verified_ok; ++i)
            verified_ok = vt_detail::proven_zero_n(
                make_add({grad_f.components[i],
                          make_mul({number(-1), multiplier, grad_g.components[i]})}),
                vars, point);
          verified_ok = verified_ok && vt_detail::proven_zero_n(
              make_add({constraint, make_mul({number(-1), constraint_value})}), vars, point);
          std::vector<Replacement> reps;
          for (std::size_t i = 0; i < n; ++i) reps.push_back({vars[i], point[i]});
          const Expression objective_at_point = n_evaluate(substitute(objective, reps));
          const LagrangeExtremumKind extremum = reduced_extremum_from_basis(
              fx, nullspace_basis_rational({constraint_affine->coefficients}));
          if (verified_ok && !objective_at_point.is_null() && matches_direction(extremum, maximize)) {
            result.point = point;
            result.multiplier = multiplier;
            result.objective_value = objective_at_point;
            result.extremum = extremum;
            result.constraint_active = true;
            result.verified = true;
            return result;
          }
        }
      }
    }
  }
  // Candidato INATIVO: nabla f = 0, lambda = 0, g(ponto) < c estrito.
  {
    std::vector<Vector> rows;
    Vector rhs;
    for (std::size_t i = 0; i < n; ++i) {
      Vector row;
      for (std::size_t j = 0; j < n; ++j) row.push_back(vt_detail::rational_expr(fx[i]->coefficients[j]));
      rows.push_back(std::move(row));
      rhs.push_back(vt_detail::negated_rational_expr(fx[i]->constant_term));
    }
    const auto matrix_result = Matrix::from_rows(rows);
    if (ok(matrix_result)) {
      const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
      if (solution.unique() && solution.particular.size() == n) {
        const Vector& point = solution.particular;
        bool verified_ok = true;
        for (std::size_t i = 0; i < n && verified_ok; ++i)
          verified_ok = vt_detail::proven_zero_n(grad_f.components[i], vars, point);
        std::vector<Replacement> reps;
        for (std::size_t i = 0; i < n; ++i) reps.push_back({vars[i], point[i]});
        const Expression g_at_point = n_evaluate(substitute(constraint, reps));
        const auto g_value = g_at_point.is_null() ? std::nullopt : g_at_point.try_rational();
        const Expression objective_at_point = n_evaluate(substitute(objective, reps));
        const std::optional<Rational> diff =
            g_value ? std::optional<Rational>(canon_rat_sub(*g_value, *target))
                    : std::nullopt;
        std::vector<std::vector<Rational>> identity(n, std::vector<Rational>(n, Rational(0)));
        for (std::size_t i = 0; i < n; ++i) identity[i][i] = Rational(1);
        const LagrangeExtremumKind extremum = reduced_extremum_from_basis(fx, identity);
        if (verified_ok && g_value && diff && diff->sign() < 0 && !objective_at_point.is_null() &&
            matches_direction(extremum, maximize)) {
          result.point = point;
          result.multiplier = number(0);
          result.objective_value = objective_at_point;
          result.extremum = extremum;
          result.constraint_active = false;
          result.verified = true;
          return result;
        }
      }
    }
  }
  result.failure = FailureKind::NotSupported;
  return result;
}

// --- L-COV residual: KKT de desigualdade com m>=2 restricoes afins ------------------

// Enumeracao de todos os subconjuntos de restricoes ativas (2^m, m<=6).

// Cada subconjunto resolve o sistema KKT linear de igualdade; a

// verificacao reusa proven_zero_n/substituicao nos originais e a

// segunda ordem de reduced_extremum_from_basis sobre o nucleo dos

// gradientes ativos. Nucleos vazios com restricoes ativas (posto n)

// sao aceitos por primeira ordem: deslocamentos viaveis satisfazem

// nabla g_j . d <= 0 e, com sinais KKT, nabla f . d <= 0 (max) ou

// >= 0 (min). Entre candidatos verificados, o de melhor valor em Q.

LagrangeInequalitiesResult lagrange_kkt_inequalities(
    const Expression& objective, const std::vector<Expression>& constraints,
    const std::vector<Expression>& constraint_values,
    const std::vector<Expression>& vars, bool maximize) {
  LagrangeInequalitiesResult result;
  bool vars_ok = vars.size() >= 2;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) vars_ok = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) vars_ok = false;
  }
  if (!vars_ok) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeKktInequalitiesNeedsVars;
    return result;
  }
  bool constraints_ok = constraints.size() >= 2 && constraints.size() == constraint_values.size();
  for (std::size_t i = 0; i < constraints.size(); ++i)
    if (constraints[i].is_null() || constraint_values[i].is_null()) constraints_ok = false;
  if (objective.is_null() || !constraints_ok) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeKktInequalitiesNeedsConstraints;
    return result;
  }
  for (const Expression& cv : constraint_values) {
    if (!cv.try_rational()) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::LagrangeKktInequalitiesConstraintValueNotRational;
      return result;
    }
  }
  const std::size_t n = vars.size();
  const std::size_t m = constraints.size();
  if (m > 6) {  // teto de enumeracao 2^m declarado no header
    result.failure = FailureKind::NotSupported;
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
  std::vector<std::optional<vt_detail::AffineCoefficientsN>> fx(n);
  for (std::size_t i = 0; i < n; ++i) {
    fx[i] = vt_detail::affine_coefficients_n(grad_f.components[i], vars);
    if (!fx[i]) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
  }
  std::vector<GradientResult> grad_gs(m);
  std::vector<std::vector<std::optional<vt_detail::AffineCoefficientsN>>> gx(m);
  std::vector<std::optional<vt_detail::AffineCoefficientsN>> constraint_affine(m);
  for (std::size_t j = 0; j < m; ++j) {
    grad_gs[j] = gradient(constraints[j], dv);
    if (!grad_gs[j].complete()) {
      result.failure = grad_gs[j].failure;
      result.reason = grad_gs[j].reason;
      return result;
    }
    gx[j].assign(n, std::nullopt);
    for (std::size_t i = 0; i < n; ++i) {
      gx[j][i] = vt_detail::affine_coefficients_n(grad_gs[j].components[i], vars);
      if (!gx[j][i]) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
      for (const Rational& coeff : gx[j][i]->coefficients)
        if (!coeff.is_zero()) {
          result.failure = FailureKind::NotSupported;  // nabla g_j nao constante
          return result;
        }
    }
    constraint_affine[j] = vt_detail::affine_coefficients_n(constraints[j], vars);
    if (!constraint_affine[j]) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    bool any = false;
    for (const Rational& coeff : constraint_affine[j]->coefficients)
      if (!coeff.is_zero()) any = true;
    if (!any) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
  }
  struct Candidate {
    Vector point;
    Vector multipliers;
    Expression objective_value;
    LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
    std::vector<bool> active;
  };
  std::vector<Candidate> candidates;
  const std::size_t total_masks = std::size_t(1) << m;
  for (std::size_t mask = 0; mask < total_masks; ++mask) {
    std::vector<std::size_t> active_idx;
    for (std::size_t j = 0; j < m; ++j)
      if ((mask & (std::size_t(1) << j)) != 0) active_idx.push_back(j);
    const std::size_t s = active_idx.size();
    std::vector<Vector> rows;
    Vector rhs;
    for (std::size_t i = 0; i < n; ++i) {
      Vector row;
      for (std::size_t j = 0; j < n; ++j) row.push_back(vt_detail::rational_expr(fx[i]->coefficients[j]));
      for (const std::size_t j : active_idx)
        row.push_back(vt_detail::negated_rational_expr(gx[j][i]->constant_term));
      rows.push_back(std::move(row));
      rhs.push_back(vt_detail::negated_rational_expr(fx[i]->constant_term));
    }
    bool rhs_ok = true;
    for (const std::size_t j : active_idx) {
      Vector row;
      for (const Rational& coeff : constraint_affine[j]->coefficients)
        row.push_back(vt_detail::rational_expr(coeff));
      for (std::size_t t = 0; t < s; ++t) row.push_back(number(0));
      rows.push_back(std::move(row));
      const Expression crhs = n_evaluate(make_add({constraint_values[j],
                                                   make_mul({number(-1),
                                                             vt_detail::rational_expr(constraint_affine[j]->constant_term)})}));
      const auto rhs_value = crhs.is_null() ? std::nullopt : crhs.try_rational();
      if (!rhs_value) {
        rhs_ok = false;
        break;
      }
      rhs.push_back(vt_detail::rational_expr(*rhs_value));
    }
    if (!rhs_ok) continue;
    const auto matrix_result = Matrix::from_rows(rows);
    if (!ok(matrix_result)) continue;
    const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
    if (!solution.unique() || solution.particular.size() != n + s) continue;
    Vector point(solution.particular.begin(), solution.particular.begin() + static_cast<long long>(n));
    std::vector<Expression> active_lambdas(solution.particular.begin() + static_cast<long long>(n),
                                           solution.particular.end());
    bool sign_ok = true;
    for (const Expression& lam_expr : active_lambdas) {
      const auto lam = lam_expr.try_rational();
      if (!lam || (maximize && lam->sign() < 0) || (!maximize && lam->sign() > 0)) sign_ok = false;
    }
    if (!sign_ok) continue;
    std::vector<Replacement> reps;
    for (std::size_t i = 0; i < n; ++i) reps.push_back({vars[i], point[i]});
    bool verified_ok = true;
    for (std::size_t i = 0; i < n && verified_ok; ++i) {
      Expression expr = grad_f.components[i];
      for (std::size_t t = 0; t < s && verified_ok; ++t)
        expr = make_add({expr, make_mul({number(-1), active_lambdas[t], grad_gs[active_idx[t]].components[i]})});
      verified_ok = vt_detail::proven_zero_n(expr, vars, point);
    }
    for (std::size_t t = 0; t < s && verified_ok; ++t) {
      const std::size_t j = active_idx[t];
      verified_ok = vt_detail::proven_zero_n(make_add({constraints[j], make_mul({number(-1), constraint_values[j]})}),
                                  vars, point);
    }
    if (!verified_ok) continue;
    bool inactive_ok = true;
    for (std::size_t j = 0; j < m && inactive_ok; ++j) {
      if ((mask & (std::size_t(1) << j)) != 0) continue;
      const Expression g_at = n_evaluate(substitute(constraints[j], reps));
      const auto g_value = g_at.is_null() ? std::nullopt : g_at.try_rational();
      const auto target = constraint_values[j].try_rational();
      if (!g_value || !target || canon_rat_sub(*g_value, *target).sign() >= 0) inactive_ok = false;
    }
    if (!inactive_ok) continue;
    const Expression objective_at_point = n_evaluate(substitute(objective, reps));
    if (objective_at_point.is_null()) continue;
    std::vector<std::vector<Rational>> jacobian;
    for (const std::size_t j : active_idx) jacobian.push_back(constraint_affine[j]->coefficients);
    auto basis = nullspace_basis_rational(jacobian);
    if (s == 0) {  // sem restricoes ativas: Hessiana plena (base identidade)
      basis.assign(n, std::vector<Rational>(n, Rational(0)));
      for (std::size_t i = 0; i < n; ++i) basis[i][i] = Rational(1);
    }
    LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
    if (s > 0 && basis.empty()) {
      // Posto n: o ponto e isolado pelas restricoes ativas; primeira ordem basta.
      extremum = maximize ? LagrangeExtremumKind::LocalMaximum
                          : LagrangeExtremumKind::LocalMinimum;
    } else {
      extremum = reduced_extremum_from_basis(fx, basis);
      if (maximize ? extremum != LagrangeExtremumKind::LocalMaximum
                   : extremum != LagrangeExtremumKind::LocalMinimum)
        continue;
    }
    Candidate candidate;
    candidate.point = point;
    candidate.multipliers.assign(m, number(0));
    for (std::size_t t = 0; t < s; ++t) candidate.multipliers[active_idx[t]] = active_lambdas[t];
    candidate.objective_value = objective_at_point;
    candidate.extremum = extremum;
    candidate.active.assign(m, false);
    for (const std::size_t j : active_idx) candidate.active[j] = true;
    candidates.push_back(std::move(candidate));
  }
  if (candidates.empty()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  // Melhor valor objetivo em Q quando todos fecham em Q; senão, primeiro da enumeracao.
  std::size_t best = 0;
  bool all_rational = true;
  for (const Candidate& cand : candidates)
    if (!cand.objective_value.try_rational()) all_rational = false;
  if (all_rational && candidates.size() > 1) {
    for (std::size_t i = 1; i < candidates.size(); ++i) {
      const auto value = candidates[i].objective_value.try_rational();
      const auto best_value = candidates[best].objective_value.try_rational();
      if (value && best_value &&
          ((maximize && canon_rat_sub(*value, *best_value).sign() > 0) ||
           (!maximize && canon_rat_sub(*value, *best_value).sign() < 0)))
        best = i;
    }
  }
  result.point = candidates[best].point;
  result.multipliers = candidates[best].multipliers;
  result.objective_value = candidates[best].objective_value;
  result.extremum = candidates[best].extremum;
  result.active = candidates[best].active;
  result.verified = true;
  return result;
}

}  // namespace symmath
