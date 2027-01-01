// vector_ops_stokes — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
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

// --- L-COV residual: Stokes 3D num triangulo plano -----------------------------------

StokesTheoremTriangleResult stokes_theorem_triangle(const Expression& field,
                                                     const Expression& x, const Expression& y,
                                                     const Expression& z,
                                                     const Expression& parameter) {
  StokesTheoremTriangleResult result;
  if (x.is_null() || y.is_null() || z.is_null() || parameter.is_null() || expr_equal(x, y) ||
      expr_equal(x, z) || expr_equal(y, z) || expr_equal(x, parameter) ||
      expr_equal(y, parameter) || expr_equal(z, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremTriangleVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremTriangleNeedsThreeComponents;
    return result;
  }
  const VectorFieldOutcome curl_out =
      curl(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!curl_out.ok()) {
    result.failure = curl_out.failure;
    result.reason = curl_out.reason;
    return result;
  }
  result.curl_value = curl_out.value;
  const Expression one_minus_x =
      make_add({number(1), make_mul({number(-1), x})});
  const IntegrationResult surface = integrate_iterated(
      curl_out.value[2],
      std::vector<IteratedRange>{{x, number(0), number(1)}, {y, number(0), one_minus_x}});
  if (surface.failure != FailureKind::None || surface.value.is_null()) {
    result.failure = surface.failure;
    return result;
  }
  result.surface_integral = surface.value;
  const Expression zero = number(0), one = number(1);
  const std::vector<Expression> sides{
      list({parameter, zero, zero}),
      list({make_add({one, make_mul({number(-1), parameter})}), parameter, zero}),
      list({zero, make_add({one, make_mul({number(-1), parameter})}), zero})};
  Expression circulation;
  for (const Expression& side : sides) {
    const IntegrationResult part =
        vt_detail::line_integral_3d(field, side, x, y, z, parameter, zero, one);
    if (part.failure != FailureKind::None || part.value.is_null()) {
      result.failure = part.failure;
      return result;
    }
    circulation = circulation.is_null() ? part.value : make_add({circulation, part.value});
  }
  result.circulation = circulation;
  result.verified = equivalent(expand(result.surface_integral), expand(result.circulation));
  return result;
}

// --- L-COV residual: Stokes num hemiesferio ---------------------------------

StokesTheoremHemisphereResult stokes_theorem_hemisphere(const Expression& field,
                                                         const Expression& x, const Expression& y,
                                                         const Expression& z, const Expression& radius,
                                                         const Expression& phi_var,
                                                         const Expression& theta_var,
                                                         const Expression& parameter) {
  StokesTheoremHemisphereResult result;
  if (x.is_null() || y.is_null() || z.is_null() || phi_var.is_null() || theta_var.is_null() ||
      parameter.is_null() || expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) ||
      expr_equal(x, phi_var) || expr_equal(x, theta_var) || expr_equal(x, parameter) ||
      expr_equal(y, phi_var) || expr_equal(y, theta_var) || expr_equal(y, parameter) ||
      expr_equal(z, phi_var) || expr_equal(z, theta_var) || expr_equal(z, parameter) ||
      expr_equal(phi_var, theta_var) || expr_equal(phi_var, parameter) ||
      expr_equal(theta_var, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremHemisphereVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremHemisphereNeedsThreeComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremHemisphereRadiusNotPositive;
    return result;
  }
  const VectorFieldOutcome curl_out = curl(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!curl_out.ok()) {
    result.failure = curl_out.failure;
    result.reason = curl_out.reason;
    return result;
  }
  result.curl_value = curl_out.value;
  const Expression sin_phi = make_fn(FnKind::Sin, {phi_var});
  const Expression cos_phi = make_fn(FnKind::Cos, {phi_var});
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const std::vector<Expression> surface{
      make_mul({radius, sin_phi, cos_theta}), make_mul({radius, sin_phi, sin_theta}),
      make_mul({radius, cos_phi})};
  std::vector<Expression> d_phi, d_theta;
  for (const Expression& component : surface) {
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
  const std::vector<Replacement> surface_replacements{{x, surface[0]}, {y, surface[1]},
                                                     {z, surface[2]}};
  Expression surface_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression curl_on = substitute(result.curl_value[i], surface_replacements);
    if (curl_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({curl_on, cross[i]});
    surface_integrand = surface_integrand.is_null() ? term : make_add({surface_integrand, term});
  }
  const IntegrationResult surface_integral = integrate_iterated(
      surface_integrand,
      std::vector<IteratedRange>{{phi_var, number(0), make_mul({rational(1, 2), constant("pi")})},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (surface_integral.failure != FailureKind::None || surface_integral.value.is_null()) {
    result.failure = surface_integral.failure;
    return result;
  }
  result.surface_integral = surface_integral.value;
  // Fronteira: circulo grande z=0 (phi=pi/2), CCW.
  const Expression boundary = list({make_mul({radius, make_fn(FnKind::Cos, {parameter})}),
                                    make_mul({radius, make_fn(FnKind::Sin, {parameter})}),
                                    number(0)});
  const IntegrationResult circulation = vt_detail::line_integral_3d(
      field, boundary, x, y, z, parameter, number(0), make_mul({number(2), constant("pi")}));
  if (circulation.failure != FailureKind::None || circulation.value.is_null()) {
    result.failure = circulation.failure;
    return result;
  }
  result.circulation = circulation.value;
  result.verified = equivalent(expand(result.surface_integral), expand(result.circulation));
  return result;
}

// --- L-COV residual: Stokes numa superficie grafica z = f(x, y) ----------------

StokesTheoremGraphResult stokes_theorem_graph(const Expression& field, const Expression& x,
                                              const Expression& y, const Expression& z,
                                              const Expression& surface_function,
                                              const Expression& x0, const Expression& x1,
                                              const Expression& y0, const Expression& y1,
                                              const Expression& parameter) {
  StokesTheoremGraphResult result;
  if (x.is_null() || y.is_null() || z.is_null() || parameter.is_null() ||
      surface_function.is_null() || expr_equal(x, y) || expr_equal(x, z) ||
      expr_equal(y, z) || expr_equal(x, parameter) || expr_equal(y, parameter) ||
      expr_equal(z, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremGraphVariableNull;
    return result;
  }
  if (x0.is_null() || x1.is_null() || y0.is_null() || y1.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremGraphBoundNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremGraphNeedsThreeComponents;
    return result;
  }
  const VectorFieldOutcome curl_out = curl(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!curl_out.ok()) {
    result.failure = curl_out.failure;
    result.reason = curl_out.reason;
    return result;
  }
  result.curl_value = curl_out.value;
  // X(x,y) = (x, y, f(x,y)): X_x x X_y = (-f_x, -f_y, 1) por derivadas formais.
  const DiffComponentOutcome fx = diff_component(surface_function, DiffVar{x, number(1)});
  const DiffComponentOutcome fy = diff_component(surface_function, DiffVar{y, number(1)});
  if (fx.value.is_null() || fy.value.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> cross{make_mul({number(-1), fx.value}),
                                      make_mul({number(-1), fy.value}), number(1)};
  Expression surface_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression curl_on = substitute(curl_out.value[i],
                                          std::vector<Replacement>{{z, surface_function}});
    if (curl_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({curl_on, cross[i]});
    surface_integrand = surface_integrand.is_null() ? term : make_add({surface_integrand, term});
  }
  const IntegrationResult surface = integrate_iterated(
      surface_integrand,
      std::vector<IteratedRange>{{x, x0, x1}, {y, y0, y1}});
  if (surface.failure != FailureKind::None || surface.value.is_null()) {
    result.failure = surface.failure;
    return result;
  }
  result.surface_integral = surface.value;
  // Fronteira CCW: inferior (x0->x1), direita (y0->y1), superior (x1->x0),
  // esquerda (y1->y0), sempre com z = f nos pontos do lado.
  auto f_at = [&](const Expression& xv, const Expression& yv) {
    return substitute(surface_function, std::vector<Replacement>{{x, xv}, {y, yv}});
  };
  const Expression f_bottom = f_at(parameter, y0);
  const Expression f_right = f_at(x1, parameter);
  const Expression f_top = f_at(parameter, y1);
  const Expression f_left = f_at(x0, parameter);
  if (f_bottom.is_null() || f_right.is_null() || f_top.is_null() || f_left.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> sides{
      list({parameter, y0, f_bottom}), list({x1, parameter, f_right}),
      list({parameter, y1, f_top}), list({x0, parameter, f_left})};
  const Expression lowers[4] = {x0, y0, x1, y1};
  const Expression uppers[4] = {x1, y1, x0, y0};
  Expression circulation;
  for (std::size_t i = 0; i < sides.size(); ++i) {
    const IntegrationResult part =
        vt_detail::line_integral_3d(field, sides[i], x, y, z, parameter, lowers[i], uppers[i]);
    if (part.failure != FailureKind::None || part.value.is_null()) {
      result.failure = part.failure;
      return result;
    }
    circulation = circulation.is_null() ? part.value : make_add({circulation, part.value});
  }
  result.circulation = circulation;
  result.verified = equivalent(expand(result.surface_integral), expand(result.circulation));
  return result;
}

// --- L-COV residual: Stokes num paraboloides z = x^2+y^2 ----------------

// Superficie X(r,theta) = (r*cos, r*sin, r^2) por X_r x X_theta via

// derivadas formais (sem normal pre-assumida) vs circulacao no circulo

// r=R, z=R^2 CCW via line_integral_3d. Mesma disciplina de

// stokes_theorem_graph/gauss_theorem_paraboloid: recusas InvalidArgument

// nomeadas para variaveis nulas/repetidas, campo sem 3 componentes e R

// nao-racional/nao-positivo; integracao que nao fecha propaga o canal

// tipado (NotSupported), nunca valor palpitado.

StokesTheoremParaboloidResult stokes_theorem_paraboloid(const Expression& field,
                                                        const Expression& x,
                                                        const Expression& y,
                                                        const Expression& z,
                                                        const Expression& radius,
                                                        const Expression& r_var,
                                                        const Expression& theta_var,
                                                        const Expression& parameter) {
  StokesTheoremParaboloidResult result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || theta_var.is_null() ||
      parameter.is_null() || expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) ||
      expr_equal(x, r_var) || expr_equal(x, theta_var) || expr_equal(x, parameter) ||
      expr_equal(y, r_var) || expr_equal(y, theta_var) || expr_equal(y, parameter) ||
      expr_equal(z, r_var) || expr_equal(z, theta_var) || expr_equal(z, parameter) ||
      expr_equal(r_var, theta_var) || expr_equal(r_var, parameter) ||
      expr_equal(theta_var, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremParaboloidVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremParaboloidNeedsThreeComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremParaboloidRadiusNotPositive;
    return result;
  }
  const VectorFieldOutcome curl_out = curl(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!curl_out.ok()) {
    result.failure = curl_out.failure;
    result.reason = curl_out.reason;
    return result;
  }
  result.curl_value = curl_out.value;
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const Expression two_pi = make_mul({number(2), constant("pi")});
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
  const auto partials = [&](const std::vector<Expression>& surface, const Expression& var)
      -> std::optional<std::vector<Expression>> {
    std::vector<Expression> out;
    for (const Expression& component : surface) {
      const DiffComponentOutcome d = diff_component(component, DiffVar{var, number(1)});
      if (d.value.is_null()) return std::nullopt;
      out.push_back(d.value);
    }
    return out;
  };
  // Superficie: X(r,theta) = (r*cos, r*sin, r^2); X_r x X_theta por
  // derivadas formais (componente z = r > 0: orientacao compatavel com a
  // fronteira CCW vista de cima, sem normal pre-assumida).
  const std::vector<Expression> surface{
      make_mul({r_var, cos_theta}), make_mul({r_var, sin_theta}), make_pow(r_var, number(2))};
  const auto d_r = partials(surface, r_var);
  if (!d_r) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto d_theta = partials(surface, theta_var);
  if (!d_theta) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> cross = cross_of(*d_r, *d_theta);
  const std::vector<Replacement> on_surface{{x, surface[0]}, {y, surface[1]}, {z, surface[2]}};
  Expression surface_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression curl_on = substitute(result.curl_value[i], on_surface);
    if (curl_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({curl_on, cross[i]});
    surface_integrand = surface_integrand.is_null() ? term : make_add({surface_integrand, term});
  }
  const IntegrationResult surface_integral = integrate_iterated(
      surface_integrand,
      std::vector<IteratedRange>{{theta_var, number(0), two_pi}, {r_var, number(0), radius}});
  if (surface_integral.failure != FailureKind::None || surface_integral.value.is_null()) {
    result.failure = surface_integral.failure;
    return result;
  }
  result.surface_integral = surface_integral.value;
  // Fronteira: circulo r=R, z=R^2, CCW visto de cima.
  const Expression boundary = list({make_mul({radius, make_fn(FnKind::Cos, {parameter})}),
                                    make_mul({radius, make_fn(FnKind::Sin, {parameter})}),
                                    make_pow(radius, number(2))});
  const IntegrationResult boundary_integral = vt_detail::line_integral_3d(
      field, boundary, x, y, z, parameter, number(0), two_pi);
  if (boundary_integral.failure != FailureKind::None || boundary_integral.value.is_null()) {
    result.failure = boundary_integral.failure;
    return result;
  }
  result.boundary_integral = boundary_integral.value;
  result.verified = equivalent(expand(result.surface_integral), expand(result.boundary_integral));
  return result;
}

}  // namespace symmath
