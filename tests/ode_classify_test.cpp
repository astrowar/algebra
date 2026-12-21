// Contrato de classify_ode_equation — P0/ode (migrada de classify_deq_equation do adaptador).
// Ver include/symmath/solver/ode_exact.hpp.
//
// Disciplina: [CONTRACT] = promessa do header (spec PRONTO para ode_solve_exact: lado livre
// negado, qx nulo-de-fato -> ausência nas classes homogêneas; motivo tipado com literal exato
// do REPL); [CHARACTERIZATION] = retrato medido do classificador histórico (ex.: Leibniz sob D,
// cap k<=64 na pré-expansão, linear com qx zero NÃO vira ausência).
// Separable/Exact/Homogênea/Bernoulli NÃO entram aqui: não são detectadas a partir de equação.
#include "harness.hpp"

#include <symmath/solver/ode_exact.hpp>
#include <symmath/algebra/simplify.hpp>  // full_simplify: equivalência canônica (mul(1,…) etc.)
#include <symmath/core/equivalence.hpp>  // equivalent(): identidade provada, não spelling
#include <symmath/core/format.hpp>

#include <string>

namespace symmath::testing {
namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression K() { return symbol("k"); }
Expression D1() { return derivative_term(Y(), {1}); }
Expression D2() { return derivative_term(Y(), {2}); }

// Espelho da montagem do adaptador (deq_equation_route): eq = lhs + (-1)*rhs.
Expression eq_of(const Expression& lhs, const Expression& rhs) {
  return make_add({lhs, make_mul({number(-1), rhs})});
}

// Equivalência canônica: full_simplify(a-b) ≡ 0 racional. (equivalent() é estrito demais
// para formas como mul(1,pow(k,-1)) que expand() deixa — o spec é o mesmo do adaptador.)
bool expr_equiv(const Expression& a, const Expression& b) {
  const auto diff = full_simplify(make_add({a, make_mul({number(-1), b})}));
  const auto rat = diff.try_rational();
  return rat.has_value() && rat->is_zero();
}

bool is_zero_expr(const Expression& e) { return expr_equiv(e, number(0)); }

// ---------------------------------------------------------------- direct ----------
void suite_ode_classify_direct() {
  run([] {
    // y'' = sin(x): spec.fx é o lado livre NEGADO (-sin(x)), não a parcela livre crua.
    const OdeClassificationResult r =
        classify_ode_equation(eq_of(D2(), make_fn(FnKind::Sin, {X()})), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::Direct,
          "[CONTRACT] y''=sin(x) detectada como Direct");
    check(std::string(ode_classification_reason_name(r.reason)) == "direct",
          "[CONTRACT] motivo direct preserva o literal do REPL");
    check(r.spec.kind == OdeClass::DirectIntegrate && r.spec.order == 2,
          "[CONTRACT] spec.kind/order prontos (DirectIntegrate, 2)");
    check(expr_equiv(r.spec.fx, make_fn(FnKind::Sin, {X()})),
          "[CONTRACT] spec.fx = sin(x): eq = D2 + (-1)*sin(x), logo a parcela livre é -sin(x) "
          "e a negação da lib devolve +sin(x)");
    check(r.spec.variable == X() && r.cond_nonzero.is_null(),
          "[CONTRACT] variável viaja; cond_nonzero nulo em líder racional");
    // Spec pronto: resolve direto, sem nenhuma convenção extra do adaptador.
    const SymbolicOdeResult solved = ode_solve_exact(r.spec);
    check(solved.failure == FailureKind::None && solved.residual_verified,
          "[CONTRACT] spec classificado resolve em ode_solve_exact com resíduo provado");
  });

  run([] {
    // 2*y'' = 4: divisão exata pelo líder racional (fx = 2: parcela livre -4 dividida por 2).
    const OdeClassificationResult r =
        classify_ode_equation(eq_of(make_mul({number(2), D2()}), number(4)), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::Direct && expr_equiv(r.spec.fx, number(2)),
          "[CHARACTERIZATION] 2*y''=4 -> direct com fx=2 (líder racional dividido)");
  });

  run([] {
    // k*y'' + 1 = 0, k constante-em-x provada por derivação: cond_nonzero viaja separado.
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({make_mul({K(), D2()}), number(1)}), number(0)), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::Direct &&
              expr_equal(r.cond_nonzero, K()),
          "[CONTRACT] k*y''+1=0 -> direct com cond_nonzero=k (divisão pressupõe k!=0)");
    check(expr_equiv(r.spec.fx, make_mul({number(-1), make_pow(K(), number(-1))})),
          "[CONTRACT] fx = -1/k (parcela livre +1, dividida pelo líder k e negada)");
  });

  run([] {
    // y'' + 0*y = 0: termo de coeficiente zero podado antes de classificar -> direct.
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D2(), make_mul({number(0), Y()})}), number(0)), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::Direct && r.spec.order == 2 &&
              is_zero_expr(r.spec.fx),
          "[CHARACTERIZATION] y''+0*y=0 -> direct (termo nulo podado, não constcoef)");
  });
}

// ------------------------------------------------------------- constcoef / linear --
void suite_ode_classify_constcoef_linear() {
  run([] {
    const OdeClassificationResult r =
        classify_ode_equation(eq_of(make_add({D2(), Y()}), number(0)), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::ConstantCoefficients &&
              r.spec.kind == OdeClass::ConstantCoefficients && r.spec.order == 2,
          "[CONTRACT] y''+y=0 -> constcoef");
    check(r.spec.coeffs.size() == 3u && expr_equal(r.spec.coeffs[0], number(1)) &&
              expr_equal(r.spec.coeffs[1], number(0)) && expr_equal(r.spec.coeffs[2], number(1)),
          "[CONTRACT] coeffs p0..p2 = [1,0,1]");
    check(r.spec.qx.is_null(),
          "[CONTRACT] qx nulo-de-fato vira AUSÊNCIA (null), nunca number(0), em constcoef");
    const SymbolicOdeResult solved = ode_solve_exact(r.spec);
    check(solved.failure == FailureKind::None && solved.residual_verified,
          "[CONTRACT] spec constcoef homogêneo resolve com resíduo provado");
  });

  run([] {
    // y' + sin(x)*y = cos(x): linear (líder unitário, px não-racional); qx = cos(x) negado-duas-vezes.
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D1(), make_mul({make_fn(FnKind::Sin, {X()}), Y()})}),
              make_fn(FnKind::Cos, {X()})),
        Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::FirstOrderLinear &&
              r.spec.kind == OdeClass::FirstOrderLinear,
          "[CONTRACT] y'+sin(x)*y=cos(x) -> linear");
    check(equivalent(r.spec.px, make_fn(FnKind::Sin, {X()})),
          "[CONTRACT] px = sin(x)");
    check(equivalent(r.spec.qx, make_fn(FnKind::Cos, {X()})),
          "[CONTRACT] qx = cos(x) (parcela livre -cos(x) negada na lib)");
  });

  run([] {
    // y' + sin(x)*y = 0: linear NÃO faz a conversão qx->null (precedente do adaptador).
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D1(), make_mul({make_fn(FnKind::Sin, {X()}), Y()})}), number(0)), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::FirstOrderLinear && !r.spec.qx.is_null() &&
              is_zero_expr(r.spec.qx),
          "[CHARACTERIZATION] linear homogêneo mantém qx=0 explícito (não-null)");
  });
}

// ------------------------------------------------- Euler / Hermite / Airy / param. --
void suite_ode_classify_special_families() {
  run([] {
    // x^2*y'' + 3*x*y' - y = 0: Euler com a_k racionais via derivação do quociente.
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({make_mul({make_pow(X(), number(2)), D2()}),
                        make_mul({make_mul({number(3), X()}), D1()}),
                        make_mul({number(-1), Y()})}),
              number(0)),
        Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::CauchyEuler &&
              r.spec.kind == OdeClass::CauchyEuler && r.spec.order == 2,
          "[CONTRACT] x^2*y''+3x*y'-y=0 -> cauchy-euler");
    check(r.spec.coeffs.size() == 3u && expr_equal(r.spec.coeffs[0], number(-1)) &&
              expr_equal(r.spec.coeffs[1], number(3)) && expr_equal(r.spec.coeffs[2], number(1)) &&
              r.spec.qx.is_null(),
          "[CONTRACT] coeffs Euler [-1,3,1] e qx nulo (homogênea)");
  });

  run([] {
    // D(x^2*y', x) = x^2*y'' + 2x*y' (Leibniz): pré-expansão vira Euler [0,2,1].
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(derivative_term(make_mul({make_pow(X(), number(2)), D1()}), {1}), number(0)),
        Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::CauchyEuler &&
              r.spec.coeffs.size() == 3u && expr_equal(r.spec.coeffs[1], number(2)) &&
              expr_equal(r.spec.coeffs[2], number(1)),
          "[CHARACTERIZATION] D(x^2*y',x)=0 -> cauchy-euler via Leibniz (x^2*y''+2x*y')");
  });

  run([] {
    // y'' + (1-x^2)*y = 0: autoestado de Hermite n=0 (P + x^2 ≡ 1).
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D2(), make_mul({make_add({number(1), make_mul({number(-1), make_pow(X(), number(2))})}), Y()})}),
              number(0)),
        Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::HermiteEigenfunction &&
              r.spec.kind == OdeClass::HermiteEigenfunction,
          "[CONTRACT] y''+(1-x^2)y=0 -> hermite-eigenfunction");
    check(equivalent(r.spec.coeffs[0], make_add({number(1), make_mul({number(-1), make_pow(X(), number(2))})})),
          "[CONTRACT] coeffs[0] preserva (1-x^2) original");
  });

  run([] {
    // y'' - x*y = 0: Airy (P ≡ -x), kind SpecialODE com motivo "special-ode".
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D2(), make_mul({number(-1), make_mul({X(), Y()})})}), number(0)), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::SpecialODE &&
              r.spec.kind == OdeClass::SpecialODE &&
              std::string(ode_classification_reason_name(r.reason)) == "special-ode",
          "[CONTRACT] y''-x*y=0 -> special-ode (Airy)");
    // y'' + k*x*y = 0: Airy paramétrico (P ≡ k*x, k constante-em-x).
    const OdeClassificationResult rp = classify_ode_equation(
        eq_of(make_add({D2(), make_mul({make_mul({K(), X()}), Y()})}), number(0)), Y(), X());
    check(rp.ok && rp.reason == OdeClassificationReason::AiryParametric &&
              rp.spec.kind == OdeClass::SpecialODE,
          "[CONTRACT] y''+k*x*y=0 -> airy-parametric (kind SpecialODE)");
    // y'' + k^2*y = 0: paramétrico (P constante-em-x simbólico).
    const OdeClassificationResult rq = classify_ode_equation(
        eq_of(make_add({D2(), make_mul({make_pow(K(), number(2)), Y()})}), number(0)), Y(), X());
    check(rq.ok && rq.reason == OdeClassificationReason::ParametricCoefficients &&
              rq.spec.kind == OdeClass::ParametricCoefficients,
          "[CONTRACT] y''+k^2*y=0 -> parametric-coefficients");
  });
}

// --------------------------------------------------------------- recusas nomeadas --
void suite_ode_classify_refusals() {
  run([] {
    // x = 0: sem termo derivado.
    const OdeClassificationResult r =
        classify_ode_equation(eq_of(X(), number(0)), Y(), X());
    check(!r.ok && r.reason == OdeClassificationReason::NoDerivativeTerms &&
              std::string(ode_classification_reason_name(r.reason)) == "no_derivative_terms",
          "[CONTRACT] x=0 -> recusa no_derivative_terms");
  });

  run([] {
    // (y')^2 + y = 0: dependente fora de forma linear reconhecida.
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({make_pow(D1(), number(2)), Y()}), number(0)), Y(), X());
    check(!r.ok && r.reason == OdeClassificationReason::NonlinearDependentTerm &&
              std::string(ode_classification_reason_name(r.reason)) == "nonlinear_dependent_term",
          "[CONTRACT] (y')^2+y=0 -> recusa nonlinear_dependent_term");
  });

  run([] {
    // y'' + x^2*y = 0: coeficiente variável fora de Euler/Hermite/Airy/paramétrico.
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D2(), make_mul({make_pow(X(), number(2)), Y()})}), number(0)), Y(), X());
    check(!r.ok && r.reason == OdeClassificationReason::CoefficientUnsupportedForm &&
              std::string(ode_classification_reason_name(r.reason)) == "coefficient_unsupported_form",
          "[CONTRACT] y''+x^2*y=0 -> recusa coefficient_unsupported_form");
  });

  run([] {
    // D(x*y', x) com ordem 65 (> teto 64 da pré-expansão): monômio permissivo, estrito falha.
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(derivative_term(make_mul({X(), D1()}), {65}), number(0)), Y(), X());
    check(!r.ok && r.reason == OdeClassificationReason::NonconstantFactorUnderDerivative &&
              std::string(ode_classification_reason_name(r.reason)) ==
                  "nonconstant_factor_under_derivative",
          "[CHARACTERIZATION] D(x*y',x,65) -> recusa nonconstant_factor_under_derivative (teto 64)");
  });

  run([] {
    // Literais de TODOS os motivos (inclui order_or_term_unsupported, inalcançável na
    // prática, mas cujo literal o REPL pode exibir — pin do mapeamento enum->texto).
    check(std::string(ode_classification_reason_name(OdeClassificationReason::Direct)) == "direct",
          "[CONTRACT] literal Direct");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::ConstantCoefficients)) ==
              "constcoef",
          "[CONTRACT] literal ConstantCoefficients");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::CauchyEuler)) ==
              "cauchy-euler",
          "[CONTRACT] literal CauchyEuler");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::HermiteEigenfunction)) ==
              "hermite-eigenfunction",
          "[CONTRACT] literal HermiteEigenfunction");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::AiryParametric)) ==
              "airy-parametric",
          "[CONTRACT] literal AiryParametric");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::ParametricCoefficients)) ==
              "parametric-coefficients",
          "[CONTRACT] literal ParametricCoefficients");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::FirstOrderLinear)) ==
              "linear",
          "[CONTRACT] literal FirstOrderLinear");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::OrderOrTermUnsupported)) ==
              "order_or_term_unsupported",
          "[CONTRACT] literal OrderOrTermUnsupported");
  });
}

}  // namespace
}  // namespace symmath::testing

// Fora do namespace: o macro SYM_MATH_REGISTER cola o nome da funcao num identificador proprio.
int symmath_suite_ode_classify() {
  using namespace symmath::testing;
  scenario("ode_classify/direct", suite_ode_classify_direct);
  scenario("ode_classify/constcoef_linear", suite_ode_classify_constcoef_linear);
  scenario("ode_classify/special_families", suite_ode_classify_special_families);
  scenario("ode_classify/refusals", suite_ode_classify_refusals);
  return report("OK suites ode_classify");
}

SYM_MATH_REGISTER("ode_classify", "ode_classify", symmath_suite_ode_classify)
