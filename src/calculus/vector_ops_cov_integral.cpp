// vector_ops_cov_integral — fatia de src/calculus/vector_ops_theorems.cpp (L-COV). Ver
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

// --- L-COV residual: integrate_iterated_with_change_of_variables ------------------------

ChangeOfVariablesIntegralResult integrate_iterated_with_change_of_variables(
    const Expression& integrand, const Expression& x, const Expression& y,
    const Expression& substitution, const Expression& u, const Expression& v,
    const std::vector<IteratedRange>& original_ranges,
    const std::vector<IteratedRange>& new_ranges,
    const Assumptions& assumptions, const IntegrateOptions& options) {
  ChangeOfVariablesIntegralResult result;
  const auto reject_variable = [&]() {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::IntegrateIteratedWithChangeOfVariablesVariableNull;
    return result;
  };
  if (integrand.is_null() || x.is_null() || y.is_null() || u.is_null() || v.is_null() ||
      expr_equal(x, y) || expr_equal(x, u) || expr_equal(x, v) || expr_equal(y, u) ||
      expr_equal(y, v) || expr_equal(u, v))
    return reject_variable();
  if (original_ranges.size() != 2u || new_ranges.size() != 2u) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::IntegrateIteratedWithChangeOfVariablesNeedsTwoRanges;
    return result;
  }
  const auto ranges_cover = [](const std::vector<IteratedRange>& ranges, const Expression& a,
                               const Expression& b) {
    return (expr_equal(ranges[0].variable, a) && expr_equal(ranges[1].variable, b)) ||
           (expr_equal(ranges[0].variable, b) && expr_equal(ranges[1].variable, a));
  };
  if (!ranges_cover(original_ranges, x, y) || !ranges_cover(new_ranges, u, v))
    return reject_variable();
  // Jacobiano via change_of_variables_2d: singular (det provado zero) e
  // demais recusas estruturais propagam o literal/kind ja normatizado.
  const ChangeOfVariables2dResult cov =
      change_of_variables_2d(substitution, {diff_var(u), diff_var(v)});
  if (!cov.complete()) {
    result.failure = cov.failure;
    result.reason = cov.reason;
    return result;
  }
  if (!cov.abs_decided) {
    // |det J| formal (Abs nao decidido em Q, ex.: polares): o fator nao
    // fecha exatamente -- canal tipado, sem literal novo (OAD-103).
    result.failure = FailureKind::NotSupported;
    return result;
  }
  if (!is_list(substitution) || ast_arg_count(substitution) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ChangeOfVariablesNeedsTwoComponents;
    return result;
  }
  const std::vector<Replacement> replacements{
      {x, ast_arg_at(substitution, 0)}, {y, ast_arg_at(substitution, 1)}};
  const Expression transformed = substitute(integrand, replacements);
  if (transformed.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  result.transformed_integrand = make_mul({transformed, cov.abs_det_jacobian});
  result.integral = integrate_iterated(result.transformed_integrand, new_ranges, assumptions, options);
  if (result.integral.failure != FailureKind::None || !result.integral.resolved()) {
    result.failure = result.integral.failure != FailureKind::None ? result.integral.failure
                                                                  : FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult direct =
      integrate_iterated(integrand, original_ranges, assumptions, options);
  if (direct.failure != FailureKind::None || !direct.resolved()) {
    result.failure = direct.failure != FailureKind::None ? direct.failure
                                                         : FailureKind::NotSupported;
    return result;
  }
  result.direct_value = direct.value;
  // A igualdade das duas rotas (integracao transformada vs direta) e o
  // certificado da transformacao de fronteira: sem prova, verified=false.
  result.verified = equivalent(expand(result.integral.value), expand(direct.value));
  return result;
}

}  // namespace symmath
