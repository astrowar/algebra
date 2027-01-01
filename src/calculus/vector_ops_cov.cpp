// vector_ops_cov — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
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

// --- L-COV: change_of_variables_2d / line_integral / green_theorem_2d ------------------------

namespace {
/// True quando DiffVar é primeira ordem: variável não-nula e ordem exatamente 1.

bool is_first_order_var(const DiffVar& entry) {
  if (entry.variable.is_null() || entry.order.is_null()) return false;
  const auto order = entry.order.try_rational();
  return order && order->is_integer() && order->numerator() == Integer{1} &&
         order->denominator() == Integer{1};
}

// base + (end - base) * s — interpolacao afim de um lado do retangulo (Green).

Expression affine_interp(const Expression& base, const Expression& end,
                         const Expression& parameter) {
  return make_add({base,
                   make_mul({make_add({end, make_mul({number(-1), base})}), parameter})});
}

}  // namespace
/// Núcleo de change_of_variables_2d: Jacobiano, determinante e |det| (formal Abs quando o sinal não é provado).

static ChangeOfVariables2dResult change_of_variables_2d_impl(
    const Expression& substitution, const std::vector<DiffVar>& vars) {
  ChangeOfVariables2dResult result;
  if (vars.size() != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ChangeOfVariablesNeedsTwoVars;
    return result;
  }
  if (!is_list(substitution) || ast_arg_count(substitution) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ChangeOfVariablesNeedsTwoComponents;
    return result;
  }
  for (const DiffVar& entry : vars) {
    if (!is_first_order_var(entry)) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::ChangeOfVariablesNeedsFirstOrderVars;
      return result;
    }
  }
  const std::vector<DiffVar> first_order{{vars[0].variable, number(1)},
                                         {vars[1].variable, number(1)}};
  const JacobianResult jac = jacobian(substitution, first_order);
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;  // canal tipado: kind propaga sem literal novo
  }
  const Expression expanded = expand(det.value);
  // trig_reduce sobre expand (polares: r*sin²θ + r*cos²θ -> r) — adotado SO quando
  // equivalent() prova que a reducao preserva o valor; caso contrario fica expand.
  const Expression reduced = trig_reduce(expanded);
  const Expression signed_det = equivalent(reduced, expanded) ? reduced : expanded;
  result.det_jacobian = signed_det;
  if (equivalent(expand(signed_det), number(0))) {
    result.det_is_zero = true;
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ChangeOfVariablesSingularJacobian;  // Phi degenerada: recusada, nao |det|=0 silencioso
    return result;
  }
  if (const auto rat = signed_det.try_rational()) {
    result.abs_det_jacobian =
        rat->sign() < 0 ? rational(-rat->numerator(), rat->denominator())
                        : rational(rat->numerator(), rat->denominator());
    result.abs_decided = true;
  } else {
    result.abs_det_jacobian = make_fn(FnKind::Abs, {signed_det});  // sinal nao provado: formal, sinalizado
  }
  return result;
}

ChangeOfVariables2dResult change_of_variables_2d(
    const Expression& substitution, const std::initializer_list<DiffVar>& vars) {
  return change_of_variables_2d_impl(substitution, std::vector<DiffVar>(vars));
}

ChangeOfVariables2dResult change_of_variables_2d(
    const Expression& substitution, const std::vector<DiffVar>& vars) {
  return change_of_variables_2d_impl(substitution, vars);
}

LineIntegralResult line_integral(const Expression& field, const Expression& curve,
                                 const Expression& x, const Expression& y,
                                 const Expression& parameter, const Expression& lower,
                                 const Expression& upper) {
  LineIntegralResult result;
  if (x.is_null() || y.is_null() || parameter.is_null() || lower.is_null() ||
      upper.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 2 || !is_list(curve) ||
      ast_arg_count(curve) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralNeedsTwoComponents;
    return result;
  }
  const Expression curve_x = ast_arg_at(curve, 0);
  const Expression curve_y = ast_arg_at(curve, 1);
  const DiffComponentOutcome dx = diff_component(curve_x, DiffVar{parameter, number(1)});
  if (dx.value.is_null()) {
    result.failure = dx.kind;
    result.reason = dx.reason;
    return result;
  }
  const DiffComponentOutcome dy = diff_component(curve_y, DiffVar{parameter, number(1)});
  if (dy.value.is_null()) {
    result.failure = dy.kind;
    result.reason = dy.reason;
    return result;
  }
  const std::vector<Replacement> replacements{{x, curve_x}, {y, curve_y}};
  const Expression p_on_curve = substitute(ast_arg_at(field, 0), replacements);
  const Expression q_on_curve = substitute(ast_arg_at(field, 1), replacements);
  if (p_on_curve.is_null() || q_on_curve.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  result.integrand = make_add({make_mul({p_on_curve, dx.value}), make_mul({q_on_curve, dy.value})});
  result.integral = integrate_definite(result.integrand, IteratedRange{parameter, lower, upper});
  return result;
}

GreenTheoremResult green_theorem_2d(const Expression& field, const Expression& x,
                                    const Expression& y, const Expression& x0,
                                    const Expression& x1, const Expression& y0,
                                    const Expression& y1, const Expression& parameter) {
  GreenTheoremResult result;
  if (x.is_null() || y.is_null() || parameter.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralVariableNull;
    return result;
  }
  if (x0.is_null() || x1.is_null() || y0.is_null() || y1.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GreenTheoremBoundNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralNeedsTwoComponents;
    return result;
  }
  const Expression curl = scalar_curl_2d(ast_arg_at(field, 0), ast_arg_at(field, 1), x, y);
  if (curl.is_null()) {
    result.failure = FailureKind::NotSupported;  // derivada fora das regras: ausencia, sem literal
    return result;
  }
  result.scalar_curl_value = curl;
  const IntegrationResult area = integrate_iterated(
      curl, std::vector<IteratedRange>{{x, x0, x1}, {y, y0, y1}});
  if (area.failure != FailureKind::None || area.value.is_null()) {
    result.failure = area.failure;
    return result;
  }
  result.area_integral = area.value;
  // Circulacao CCW sobre 4 lados interpolados, s in [0,1] (ordem: base, direita, topo, esquerda).
  const std::vector<Expression> sides{
      list({affine_interp(x0, x1, parameter), y0}),
      list({x1, affine_interp(y0, y1, parameter)}),
      list({affine_interp(x1, x0, parameter), y1}),
      list({x0, affine_interp(y1, y0, parameter)}),
  };
  Expression circulation;
  for (const Expression& side : sides) {
    const LineIntegralResult part =
        line_integral(field, side, x, y, parameter, number(0), number(1));
    if (!part.ok()) {
      result.failure = part.failure != FailureKind::None ? part.failure : part.integral.failure;
      result.reason = part.reason;
      return result;
    }
    circulation = circulation.is_null() ? part.integral.value
                                        : make_add({circulation, part.integral.value});
  }
  result.circulation = circulation;
  result.verified = equivalent(expand(result.area_integral), expand(circulation));
  return result;
}

}  // namespace symmath
