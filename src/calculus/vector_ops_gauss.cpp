// vector_ops_gauss — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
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

// --- L-COV residual: Gauss na esfera -------------------------------------------------

GaussTheoremSphereResult gauss_theorem_sphere(const Expression& field, const Expression& x,
                                              const Expression& y, const Expression& z,
                                              const Expression& radius, const Expression& r_var,
                                              const Expression& phi_var,
                                              const Expression& theta_var) {
  GaussTheoremSphereResult result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || phi_var.is_null() ||
      theta_var.is_null() || expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) ||
      expr_equal(x, r_var) || expr_equal(x, phi_var) || expr_equal(x, theta_var) ||
      expr_equal(y, r_var) || expr_equal(y, phi_var) || expr_equal(y, theta_var) ||
      expr_equal(z, r_var) || expr_equal(z, phi_var) || expr_equal(z, theta_var) ||
      expr_equal(r_var, phi_var) || expr_equal(r_var, theta_var) ||
      expr_equal(phi_var, theta_var)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremSphereVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremSphereNeedsThreeComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremSphereRadiusNotPositive;
    return result;
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const Expression sin_phi = make_fn(FnKind::Sin, {phi_var});
  const Expression cos_phi = make_fn(FnKind::Cos, {phi_var});
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const std::vector<Expression> spherical{
      make_mul({r_var, sin_phi, cos_theta}), make_mul({r_var, sin_phi, sin_theta}),
      make_mul({r_var, cos_phi})};
  const Expression spherical_list = list(spherical);
  const JacobianResult jac =
      jacobian(spherical_list, {diff_var(r_var), diff_var(phi_var), diff_var(theta_var)});
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;
  }
  // Prova do fator de volume: det J = r^2*sin(phi) por expand+equivalent.
  const Expression volume_factor = make_mul({make_pow(r_var, number(2)), sin_phi});
  if (!equivalent(expand(det.value), expand(volume_factor))) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Replacement> polar_replacements{{x, spherical[0]}, {y, spherical[1]},
                                                    {z, spherical[2]}};
  const Expression div_polar = substitute(result.divergence_value, polar_replacements);
  if (div_polar.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult volume = integrate_iterated(
      make_mul({div_polar, volume_factor}),
      std::vector<IteratedRange>{{r_var, number(0), radius}, {phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  // Fluxo: elemento de area = d_phi X x d_theta X avaliado em r=R, por derivadas
  // formais (produto vetorial construido abaixo), sem fator pre-assumido.
  std::vector<Expression> d_phi, d_theta;
  for (const Expression& component : spherical) {
    const DiffComponentOutcome dp = diff_component(component, DiffVar{phi_var, number(1)});
    const DiffComponentOutcome dt = diff_component(component, DiffVar{theta_var, number(1)});
    if (dp.value.is_null() || dt.value.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    d_phi.push_back(dp.value);
    d_theta.push_back(dt.value);
  }
  const auto cross_component = [](const Expression& a, const Expression& b,
                                  const Expression& c, const Expression& d) {
    return make_add({make_mul({a, b}), make_mul({number(-1), c, d})});
  };
  const std::vector<Expression> cross{
      cross_component(d_phi[1], d_theta[2], d_phi[2], d_theta[1]),
      cross_component(d_phi[2], d_theta[0], d_phi[0], d_theta[2]),
      cross_component(d_phi[0], d_theta[1], d_phi[1], d_theta[0])};
  const std::vector<Replacement> at_radius{{r_var, radius}};
  Expression flux_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)),
                                       polar_replacements);
    const Expression cross_on = substitute(cross[i], at_radius);
    if (f_on.is_null() || cross_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    // F esta em coordenadas cartesianas; o elemento de area ja esta em r=R,
    // mas F precisa ser avaliado na esfera (r=R) e nao em r generico.
    const Expression f_on_sphere = substitute(f_on, at_radius);
    if (f_on_sphere.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on_sphere, cross_on});
    flux_integrand = flux_integrand.is_null() ? term : make_add({flux_integrand, term});
  }
  const IntegrationResult flux = integrate_iterated(
      flux_integrand,
      std::vector<IteratedRange>{{phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (flux.failure != FailureKind::None || flux.value.is_null()) {
    result.failure = flux.failure;
    return result;
  }
  result.flux = flux.value;
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

// --- L-COV residual: Gauss num elipsoide ------------------------------------

struct EllipsoidOutcome {
  Expression divergence_value;
  Expression volume_integral;
  Expression flux;
  bool verified = false;
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
};

// Core comum de Gauss num elipsoide (centrado: offset=false, centro
// ignorado; deslocado: offset=true, centro racional). A translacao nao
// altera o Jacobiano nem as derivadas parciais; entra na avaliacao de
// F/divergencia na superficie e no volume.
EllipsoidOutcome gauss_theorem_ellipsoid_core(const Expression& field, const Expression& x,
                                              const Expression& y, const Expression& z,
                                              const Expression& cx, const Expression& cy,
                                              const Expression& cz, const Expression& a,
                                              const Expression& b, const Expression& c,
                                              const Expression& r_var, const Expression& phi_var,
                                              const Expression& theta_var, bool offset) {
  EllipsoidOutcome result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || phi_var.is_null() ||
      theta_var.is_null() || (offset && (cx.is_null() || cy.is_null() || cz.is_null())) ||
      expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) ||
      expr_equal(x, r_var) || expr_equal(x, phi_var) || expr_equal(x, theta_var) ||
      expr_equal(y, r_var) || expr_equal(y, phi_var) || expr_equal(y, theta_var) ||
      expr_equal(z, r_var) || expr_equal(z, phi_var) || expr_equal(z, theta_var) ||
      expr_equal(r_var, phi_var) || expr_equal(r_var, theta_var) || expr_equal(phi_var, theta_var)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = offset ? FailureDetail::GaussTheoremEllipsoidOffsetVariableNull
                           : FailureDetail::GaussTheoremEllipsoidVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = offset ? FailureDetail::GaussTheoremEllipsoidOffsetNeedsThreeComponents
                           : FailureDetail::GaussTheoremEllipsoidNeedsThreeComponents;
    return result;
  }
  if (offset) {
    for (const Expression& center : {cx, cy, cz}) {
      if (!center.try_rational()) {
        result.failure = FailureKind::InvalidArgument;
        result.reason = FailureDetail::GaussTheoremEllipsoidOffsetCenterNotRational;
        return result;
      }
    }
  }
  for (const Expression& semi_axis : {a, b, c}) {
    const auto value = semi_axis.try_rational();
    if (!value || value->sign() <= 0) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = offset ? FailureDetail::GaussTheoremEllipsoidOffsetRadiusNotPositive
                             : FailureDetail::GaussTheoremEllipsoidRadiusNotPositive;
      return result;
    }
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const Expression sin_phi = make_fn(FnKind::Sin, {phi_var});
  const Expression cos_phi = make_fn(FnKind::Cos, {phi_var});
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  // Mudanca de variaveis da esfera unitaria: (r,phi,theta) ->
  // (a*r*sin(phi)*cos(theta), b*r*sin(phi)*sin(theta), c*r*cos(phi)).
  auto component = [&](const Expression& center, const Expression& scale, const Expression& phi_factor,
                        const Expression& theta_factor) {
    const Expression scaled =
        theta_factor.is_null() ? make_mul({scale, r_var, phi_factor})
                               : make_mul({scale, r_var, phi_factor, theta_factor});
    return offset ? make_add({center, scaled}) : scaled;
  };
  const std::vector<Expression> ellipsoid{
      component(cx, a, sin_phi, cos_theta), component(cy, b, sin_phi, sin_theta),
      component(cz, c, cos_phi, Expression{})};;
  const JacobianResult jac =
      jacobian(list(ellipsoid), {diff_var(r_var), diff_var(phi_var), diff_var(theta_var)});
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;
  }
  const Expression volume_factor =
      make_mul({a, b, c, make_pow(r_var, number(2)), sin_phi});
  if (!equivalent(expand(det.value), expand(volume_factor))) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Replacement> ellipsoid_replacements{{x, ellipsoid[0]}, {y, ellipsoid[1]},
                                                       {z, ellipsoid[2]}};
  const Expression div_ellipsoid = substitute(result.divergence_value, ellipsoid_replacements);
  if (div_ellipsoid.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult volume = integrate_iterated(
      make_mul({div_ellipsoid, volume_factor}),
      std::vector<IteratedRange>{{r_var, number(0), number(1)}, {phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  // Fluxo: elemento de area = d_phi X x d_theta X avaliado em r=1.
  std::vector<Expression> d_phi, d_theta;
  for (const Expression& component : ellipsoid) {
    const DiffComponentOutcome dp = diff_component(component, DiffVar{phi_var, number(1)});
    const DiffComponentOutcome dt = diff_component(component, DiffVar{theta_var, number(1)});
    if (dp.value.is_null() || dt.value.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    d_phi.push_back(dp.value);
    d_theta.push_back(dt.value);
  }
  const auto cross_component = [](const Expression& aa, const Expression& bb,
                                  const Expression& cc, const Expression& dd) {
    return make_add({make_mul({aa, bb}), make_mul({number(-1), cc, dd})});
  };
  const std::vector<Expression> cross{
      cross_component(d_phi[1], d_theta[2], d_phi[2], d_theta[1]),
      cross_component(d_phi[2], d_theta[0], d_phi[0], d_theta[2]),
      cross_component(d_phi[0], d_theta[1], d_phi[1], d_theta[0])};
  const std::vector<Replacement> at_unit{{r_var, number(1)}};
  Expression flux_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)),
                                       ellipsoid_replacements);
    const Expression cross_on = substitute(cross[i], at_unit);
    if (f_on.is_null() || cross_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression f_on_surface = substitute(f_on, at_unit);
    if (f_on_surface.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on_surface, cross_on});
    flux_integrand = flux_integrand.is_null() ? term : make_add({flux_integrand, term});
  }
  const IntegrationResult flux = integrate_iterated(
      flux_integrand,
      std::vector<IteratedRange>{{phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (flux.failure != FailureKind::None || flux.value.is_null()) {
    result.failure = flux.failure;
    return result;
  }
  result.flux = flux.value;
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

GaussTheoremEllipsoidResult gauss_theorem_ellipsoid(const Expression& field, const Expression& x,
                                                    const Expression& y, const Expression& z,
                                                    const Expression& a, const Expression& b,
                                                    const Expression& c, const Expression& r_var,
                                                    const Expression& phi_var,
                                                    const Expression& theta_var) {
  const EllipsoidOutcome core = gauss_theorem_ellipsoid_core(
      field, x, y, z, Expression{}, Expression{}, Expression{}, a, b, c, r_var, phi_var, theta_var,
      false);
  GaussTheoremEllipsoidResult result;
  result.divergence_value = core.divergence_value;
  result.volume_integral = core.volume_integral;
  result.flux = core.flux;
  result.verified = core.verified;
  result.failure = core.failure;
  result.reason = core.reason;
  return result;
}




// --- L-COV residual: Gauss num elipsoide deslocado --------------------

// Parametrizacao (cx + a*r*sin(phi)*cos(theta), cy + b*r*sin(phi)*sin(theta),

// cz + c*r*cos(phi)): a translacao nao altera o Jacobiano (det J provado

// igual ao do elipsoide centrado) nem as derivadas parciais, mas entra na

// avaliacao de F/divergencia na superficie e no volume.

GaussTheoremEllipsoidOffsetResult gauss_theorem_ellipsoid_offset(
    const Expression& field, const Expression& x, const Expression& y,
    const Expression& z, const Expression& cx, const Expression& cy,
    const Expression& cz, const Expression& a, const Expression& b,
    const Expression& c, const Expression& r_var, const Expression& phi_var,
    const Expression& theta_var) {
  GaussTheoremEllipsoidOffsetResult result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || phi_var.is_null() ||
      theta_var.is_null() || cx.is_null() || cy.is_null() || cz.is_null() ||
      expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) || expr_equal(x, r_var) ||
      expr_equal(x, phi_var) || expr_equal(x, theta_var) || expr_equal(y, r_var) ||
      expr_equal(y, phi_var) || expr_equal(y, theta_var) || expr_equal(z, r_var) ||
      expr_equal(z, phi_var) || expr_equal(z, theta_var) || expr_equal(r_var, phi_var) ||
      expr_equal(r_var, theta_var) || expr_equal(phi_var, theta_var)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremEllipsoidOffsetVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremEllipsoidOffsetNeedsThreeComponents;
    return result;
  }
  for (const Expression& center : {cx, cy, cz}) {
    if (!center.try_rational()) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::GaussTheoremEllipsoidOffsetCenterNotRational;
      return result;
    }
  }
  for (const Expression& semi_axis : {a, b, c}) {
    const auto value = semi_axis.try_rational();
    if (!value || value->sign() <= 0) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::GaussTheoremEllipsoidOffsetRadiusNotPositive;
      return result;
    }
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const Expression sin_phi = make_fn(FnKind::Sin, {phi_var});
  const Expression cos_phi = make_fn(FnKind::Cos, {phi_var});
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const std::vector<Expression> ellipsoid{
      make_add({cx, make_mul({a, r_var, sin_phi, cos_theta})}),
      make_add({cy, make_mul({b, r_var, sin_phi, sin_theta})}),
      make_add({cz, make_mul({c, r_var, cos_phi})})};
  const JacobianResult jac =
      jacobian(list(ellipsoid), {diff_var(r_var), diff_var(phi_var), diff_var(theta_var)});
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;
  }
  const Expression volume_factor =
      make_mul({a, b, c, make_pow(r_var, number(2)), sin_phi});
  if (!equivalent(expand(det.value), expand(volume_factor))) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Replacement> ellipsoid_replacements{{x, ellipsoid[0]}, {y, ellipsoid[1]},
                                                       {z, ellipsoid[2]}};
  const Expression div_ellipsoid = substitute(result.divergence_value, ellipsoid_replacements);
  if (div_ellipsoid.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult volume = integrate_iterated(
      make_mul({div_ellipsoid, volume_factor}),
      std::vector<IteratedRange>{{r_var, number(0), number(1)}, {phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  std::vector<Expression> d_phi, d_theta;
  for (const Expression& component : ellipsoid) {
    const DiffComponentOutcome dp = diff_component(component, DiffVar{phi_var, number(1)});
    const DiffComponentOutcome dt = diff_component(component, DiffVar{theta_var, number(1)});
    if (dp.value.is_null() || dt.value.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    d_phi.push_back(dp.value);
    d_theta.push_back(dt.value);
  }
  const auto cross_component = [](const Expression& aa, const Expression& bb,
                                  const Expression& cc, const Expression& dd) {
    return make_add({make_mul({aa, bb}), make_mul({number(-1), cc, dd})});
  };
  const std::vector<Expression> cross{
      cross_component(d_phi[1], d_theta[2], d_phi[2], d_theta[1]),
      cross_component(d_phi[2], d_theta[0], d_phi[0], d_theta[2]),
      cross_component(d_phi[0], d_theta[1], d_phi[1], d_theta[0])};
  const std::vector<Replacement> at_unit{{r_var, number(1)}};
  Expression flux_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)),
                                       ellipsoid_replacements);
    const Expression cross_on = substitute(cross[i], at_unit);
    if (f_on.is_null() || cross_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression f_on_surface = substitute(f_on, at_unit);
    if (f_on_surface.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on_surface, cross_on});
    flux_integrand = flux_integrand.is_null() ? term : make_add({flux_integrand, term});
  }
  const IntegrationResult flux = integrate_iterated(
      flux_integrand,
      std::vector<IteratedRange>{{phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (flux.failure != FailureKind::None || flux.value.is_null()) {
    result.failure = flux.failure;
    return result;
  }
  result.flux = flux.value;
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

// --- L-COV residual: Gauss num paraboloides z=x^2+y^2 ------------------------

// Volume em polares (det J provado igual a r) vs fluxo pelas TRES faces

// da fronteira: paraboloide X(r,theta)=(r*cos, r*sin, r^2) via

// X_r x X_theta, base z=0 via normal (0,0,-1), e parede cilindrica

// r=R via X(theta,z) com elemento X_theta x X_z (normal radial

// exterior). Omitir o cilindro quebraria o teorema para a regiao

// definida pelo conjunto (ver o header).

GaussTheoremParaboloidResult gauss_theorem_paraboloid(const Expression& field,
                                                      const Expression& x,
                                                      const Expression& y,
                                                      const Expression& z,
                                                      const Expression& radius,
                                                      const Expression& r_var,
                                                      const Expression& theta_var) {
  GaussTheoremParaboloidResult result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || theta_var.is_null() ||
      expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) || expr_equal(x, r_var) ||
      expr_equal(x, theta_var) || expr_equal(y, r_var) || expr_equal(y, theta_var) ||
      expr_equal(z, r_var) || expr_equal(z, theta_var) || expr_equal(r_var, theta_var)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremParaboloidVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremParaboloidNeedsThreeComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremParaboloidRadiusNotPositive;
    return result;
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const Expression two_pi = make_mul({number(2), constant("pi")});
  // Volume: (r,theta,z) -> (r*cos, r*sin, z); det J provado igual a r.
  const std::vector<Expression> polar{
      make_mul({r_var, cos_theta}), make_mul({r_var, sin_theta}), z};
  const JacobianResult jac =
      jacobian(list(polar), {diff_var(r_var), diff_var(theta_var), diff_var(z)});
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;
  }
  const Expression volume_factor = r_var;
  const Expression expanded_det = expand(det.value);
  if (!equivalent(expanded_det, volume_factor) &&
      !equivalent(trig_reduce(expanded_det), volume_factor)) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Replacement> polar_replacements{{x, polar[0]}, {y, polar[1]}};
  const Expression div_polar = substitute(result.divergence_value, polar_replacements);
  if (div_polar.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult volume = integrate_iterated(
      make_mul({div_polar, volume_factor}),
      std::vector<IteratedRange>{{theta_var, number(0), two_pi},
                                 {r_var, number(0), radius},
                                 {z, number(0), make_pow(r_var, number(2))}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  const auto cross_component = [](const Expression& a, const Expression& b,
                                  const Expression& c, const Expression& d) {
    return make_add({make_mul({a, b}), make_mul({number(-1), c, d})});
  };
  const auto cross_of = [&](const std::vector<Expression>& first,
                           const std::vector<Expression>& second) {
    return std::vector<Expression>{
        cross_component(first[1], second[2], first[2], second[1]),
        cross_component(first[2], second[0], first[0], second[2]),
        cross_component(first[0], second[1], first[1], second[0])};
  };
  const auto partials = [&](const std::vector<Expression>& surface,
                            const Expression& var) -> std::optional<std::vector<Expression>> {
    std::vector<Expression> out;
    for (const Expression& component : surface) {
      const DiffComponentOutcome d = diff_component(component, DiffVar{var, number(1)});
      if (d.value.is_null()) return std::nullopt;
      out.push_back(d.value);
    }
    return out;
  };
  // Fluxo no paraboloides: X(r,theta) = (r*cos, r*sin, r^2), X_r x X_theta
  // (componente z = r > 0: normal exterior, para fora da regiao abaixo).
  const std::vector<Expression> paraboloid{
      make_mul({r_var, cos_theta}), make_mul({r_var, sin_theta}), make_pow(r_var, number(2))};
  const auto d_r = partials(paraboloid, r_var);
  if (!d_r) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto d_theta = partials(paraboloid, theta_var);
  if (!d_theta) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> cross_para = cross_of(*d_r, *d_theta);
  const std::vector<Replacement> on_paraboloid{{x, paraboloid[0]}, {y, paraboloid[1]},
                                              {z, paraboloid[2]}};
  Expression flux_paraboloid_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)), on_paraboloid);
    if (f_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on, cross_para[i]});
    flux_paraboloid_integrand =
        flux_paraboloid_integrand.is_null() ? term : make_add({flux_paraboloid_integrand, term});
  }
  const IntegrationResult flux_paraboloid = integrate_iterated(
      flux_paraboloid_integrand,
      std::vector<IteratedRange>{{theta_var, number(0), two_pi}, {r_var, number(0), radius}});
  if (flux_paraboloid.failure != FailureKind::None || flux_paraboloid.value.is_null()) {
    result.failure = flux_paraboloid.failure;
    return result;
  }
  // Fluxo na base z=0: normal (0,0,-1) => -F_z(x,y,0) * r em polares.
  const Expression fz_on_base = substitute(
      ast_arg_at(field, 2),
      std::vector<Replacement>{{x, polar[0]}, {y, polar[1]}, {z, number(0)}});
  if (fz_on_base.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult flux_base = integrate_iterated(
      make_mul({number(-1), fz_on_base, r_var}),
      std::vector<IteratedRange>{{theta_var, number(0), two_pi}, {r_var, number(0), radius}});
  if (flux_base.failure != FailureKind::None || flux_base.value.is_null()) {
    result.failure = flux_base.failure;
    return result;
  }
  // Fluxo na parede cilindrica r=R: X(theta,z) = (R*cos, R*sin, z),
  // elemento X_theta x X_z (radial para fora).
  const std::vector<Expression> cylinder{
      make_mul({radius, cos_theta}), make_mul({radius, sin_theta}), z};
  const auto d_theta_cyl = partials(cylinder, theta_var);
  if (!d_theta_cyl) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto d_z_cyl = partials(cylinder, z);
  if (!d_z_cyl) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> cross_cyl = cross_of(*d_theta_cyl, *d_z_cyl);
  const std::vector<Replacement> on_cylinder{{x, cylinder[0]}, {y, cylinder[1]}};
  Expression flux_cylinder_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)), on_cylinder);
    if (f_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on, cross_cyl[i]});
    flux_cylinder_integrand =
        flux_cylinder_integrand.is_null() ? term : make_add({flux_cylinder_integrand, term});
  }
  const IntegrationResult flux_cylinder = integrate_iterated(
      flux_cylinder_integrand,
      std::vector<IteratedRange>{{theta_var, number(0), two_pi},
                                 {z, number(0), make_pow(radius, number(2))}});
  if (flux_cylinder.failure != FailureKind::None || flux_cylinder.value.is_null()) {
    result.failure = flux_cylinder.failure;
    return result;
  }
  result.flux = make_add({flux_paraboloid.value, flux_base.value, flux_cylinder.value});
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

namespace {
// Integral de linha 3D: F.(dr/ds) sobre curva parametrizada (integrate_definite 1-D).

}  // namespace
}  // namespace symmath
