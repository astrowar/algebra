// vector_ops_stokesdisk_gausscube — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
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

// --- L-COV residual (a): Stokes 2D no disco -----------------------------------------

StokesTheoremDiskResult stokes_theorem_disk(const Expression& field, const Expression& x,
                                            const Expression& y, const Expression& radius,
                                            const Expression& r_var,
                                            const Expression& theta_var,
                                            const Expression& parameter) {
  StokesTheoremDiskResult result;
  if (x.is_null() || y.is_null() || r_var.is_null() || theta_var.is_null() ||
      parameter.is_null() || expr_equal(x, y) || expr_equal(x, r_var) || expr_equal(x, theta_var) ||
      expr_equal(x, parameter) || expr_equal(y, r_var) || expr_equal(y, theta_var) ||
      expr_equal(y, parameter) || expr_equal(r_var, theta_var) ||
      expr_equal(r_var, parameter) || expr_equal(theta_var, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralNeedsTwoComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremDiskRadiusNotPositive;
    return result;
  }
  const Expression curl = scalar_curl_2d(ast_arg_at(field, 0), ast_arg_at(field, 1), x, y);
  if (curl.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  result.scalar_curl_value = curl;
  // Polares via change_of_variables_2d: det J deve PROVAR-se igual a r (fator |det J| = r
  // para r in [0,R]); qualquer outra forma e recusa — nunca supor o sinal do jacobiano.
  const Expression polar = list({
      make_mul({r_var, make_fn(FnKind::Cos, {theta_var})}),
      make_mul({r_var, make_fn(FnKind::Sin, {theta_var})})});
  const ChangeOfVariables2dResult cov =
      change_of_variables_2d(polar, {diff_var(r_var), diff_var(theta_var)});
  if (!cov.complete()) {
    result.failure = cov.failure;
    result.reason = cov.reason;
    return result;
  }
  if (!equivalent(expand(cov.det_jacobian), r_var)) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const std::vector<Replacement> polar_replacements{
      {x, make_mul({r_var, make_fn(FnKind::Cos, {theta_var})})},
      {y, make_mul({r_var, make_fn(FnKind::Sin, {theta_var})})}};
  const Expression curl_polar = substitute(curl, polar_replacements);
  if (curl_polar.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression area_integrand = make_mul({curl_polar, cov.det_jacobian});
  const IntegrationResult area = integrate_iterated(
      area_integrand,
      std::vector<IteratedRange>{{r_var, number(0), radius},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (area.failure != FailureKind::None || area.value.is_null()) {
    result.failure = area.failure;
    return result;
  }
  result.area_integral = area.value;
  const Expression boundary_curve = list({
      make_mul({radius, make_fn(FnKind::Cos, {parameter})}),
      make_mul({radius, make_fn(FnKind::Sin, {parameter})})});
  const LineIntegralResult boundary = line_integral(
      field, boundary_curve, x, y, parameter, number(0), make_mul({number(2), constant("pi")}));
  if (!boundary.ok()) {
    result.failure = boundary.failure != FailureKind::None ? boundary.failure
                                                            : boundary.integral.failure;
    result.reason = boundary.reason;
    return result;
  }
  result.boundary_integral = boundary.integral.value;
  result.verified = equivalent(expand(result.area_integral), expand(result.boundary_integral));
  return result;
}

// --- L-COV residual (b): Gauss no cubo -------------------------------------------------

GaussTheoremCubeResult gauss_theorem_cube(const Expression& field, const Expression& x,
                                          const Expression& y, const Expression& z,
                                          const Expression& x0, const Expression& x1,
                                          const Expression& y0, const Expression& y1,
                                          const Expression& z0, const Expression& z1) {
  GaussTheoremCubeResult result;
  if (x.is_null() || y.is_null() || z.is_null() || expr_equal(x, y) || expr_equal(x, z) ||
      expr_equal(y, z)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremCubeVariableNull;
    return result;
  }
  if (x0.is_null() || x1.is_null() || y0.is_null() || y1.is_null() || z0.is_null() ||
      z1.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremCubeBoundNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremCubeNeedsThreeComponents;
    return result;
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const IntegrationResult volume = integrate_iterated(
      result.divergence_value,
      std::vector<IteratedRange>{{x, x0, x1}, {y, y0, y1}, {z, z0, z1}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  // Fluxo: 6 faces, uma por (eixo, limite). Normal exterior: +1 superior, -1 inferior;
  // coordenada da face fixada por substituicao e as outras duas integradas em ordem.
  const Expression vars[3] = {x, y, z};
  const std::pair<const Expression*, const Expression*> bounds[3] = {
      {&x0, &x1}, {&y0, &y1}, {&z0, &z1}};
  Expression flux;
  for (std::size_t axis = 0; axis < 3; ++axis) {
    for (std::size_t side = 0; side < 2; ++side) {
      const Expression bound_expr = (side == 0) ? *bounds[axis].first : *bounds[axis].second;
      const Expression face_integrand =
          substitute(ast_arg_at(field, axis),
                     std::vector<Replacement>{{vars[axis], bound_expr}});
      if (face_integrand.is_null()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
      const Expression signed_integrand =
          side == 0 ? make_mul({number(-1), face_integrand}) : face_integrand;
      std::vector<IteratedRange> ranges;
      for (std::size_t other = 0; other < 3; ++other) {
        if (other == axis) continue;
        ranges.push_back(IteratedRange{vars[other], *bounds[other].first,
                                       *bounds[other].second});
      }
      const IntegrationResult face = integrate_iterated(signed_integrand, ranges);
      if (face.failure != FailureKind::None || face.value.is_null()) {
        result.failure = face.failure;
        return result;
      }
      flux = flux.is_null() ? face.value : make_add({flux, face.value});
    }
  }
  result.flux = flux;
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

}  // namespace symmath
