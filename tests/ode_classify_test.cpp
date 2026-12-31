// Contrato de classify_ode_equation — P0/ode (migrada de classify_deq_equation do adaptador).
// Ver include/symmath/solver/ode_exact.hpp.
//
// Disciplina: [CONTRACT] = promessa do header (spec PRONTO para ode_solve_exact: lado livre
// negado, qx nulo-de-fato -> ausência nas classes homogêneas; motivo tipado com literal exato
// do REPL); [CHARACTERIZATION] = retrato medido do classificador histórico (ex.: Leibniz sob D,
// cap k<=64 na pré-expansão, linear com qx zero NÃO vira ausência).
// Separable/Homogênea/Bernoulli/Exata entram como FALLBACK de primeira ordem (só quando a
// coleta linear falha), com spec pronto para ode_solve_exact via OdeClass append-only.
#include "harness.hpp"

#include <symmath/solver/ode_exact.hpp>
#include <symmath/algebra/expand.hpp>   // expand: variante expandida de h*(lado)
#include <symmath/algebra/factor.hpp>   // factor: variante fatorada de h*(lado)
#include <symmath/algebra/simplify.hpp>  // full_simplify: equivalência canônica (mul(1,…) etc.)
#include <symmath/algebra/structural.hpp>  // substitute: canonização das constantes C#k
#include <symmath/core/equivalence.hpp>  // equivalent(): identidade provada, não spelling
#include <symmath/core/format.hpp>
#include "solver/ode_common.hpp"  // prove_zero/residual_zero_basic: canal tipado de zero (C-05)

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace symmath::testing {
namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression K() { return symbol("k"); }
Expression D1() { return derivative_term(Y(), {1}); }
Expression D2() { return derivative_term(Y(), {2}); }
Expression D3() { return derivative_term(Y(), {3}); }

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
    // x^2*y'' − 2x*y' + 2y = x^3: Euler NÃO-homogênea com forcante polinomial ⇒
    // cauchy-euler com coeffs [2,-2,1] e qx = x^3 (lado livre negado); spec resolve.
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({make_mul({make_pow(X(), number(2)), D2()}),
                        make_mul({make_mul({number(-2), X()}), D1()}),
                        make_mul({number(2), Y()})}),
              make_pow(X(), number(3))),
        Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::CauchyEuler &&
              r.spec.kind == OdeClass::CauchyEuler && r.spec.order == 2 &&
              r.spec.coeffs.size() == 3u && expr_equal(r.spec.coeffs[0], number(2)) &&
              expr_equal(r.spec.coeffs[1], number(-2)) && expr_equal(r.spec.coeffs[2], number(1)),
          "[CONTRACT] x^2*y''-2x*y'+2y=x^3 -> cauchy-euler com coeffs [2,-2,1]");
    check(expr_equiv(r.spec.qx, make_pow(X(), number(3))),
          "[CONTRACT] qx Euler não-homogênea é x^3");
    const SymbolicOdeResult solved = ode_solve_exact(r.spec);
    check(solved.failure == FailureKind::None && solved.residual_verified,
          "[CONTRACT] spec Euler x^3 resolve com resíduo provado");
  });

  run([] {
    // Forcante NÃO polinomial (exp(x)): Euler recusado como antes —
    // coefficient_unsupported_form (fatia contida é só polinômios).
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({make_mul({make_pow(X(), number(2)), D2()}),
                        make_mul({make_mul({number(-2), X()}), D1()}),
                        make_mul({number(2), Y()})}),
              exp(X())),
        Y(), X());
    check(!r.ok && r.reason == OdeClassificationReason::CoefficientUnsupportedForm,
          "[CONTRACT] x^2*y''-2x*y'+2y=exp(x) -> recusa coefficient_unsupported_form");
  });

  run([] {
    // D(x^2*y', x) = x^2*y'' + 2x*y' (Leibniz): pré-expansão vira Euler [0,2,1].
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(derivative_term(make_mul({make_pow(X(), number(2)), D1()}), {1}), number(0)),
        Y(), X());
    // Coeffs completos [0,2,1]: o termo de ordem 0 tem de ser ZERO (x^2*y''+2x*y' não
    // tem termo em y) — checar só coeffs[1]/[2] deixaria um coeficiente líder errado passar.
    check(r.ok && r.reason == OdeClassificationReason::CauchyEuler &&
              r.spec.coeffs.size() == 3u && expr_equal(r.spec.coeffs[0], number(0)) &&
              expr_equal(r.spec.coeffs[1], number(2)) &&
              expr_equal(r.spec.coeffs[2], number(1)),
          "[CHARACTERIZATION] D(x^2*y',x)=0 -> cauchy-euler via Leibniz (coeffs [0,2,1])");
    if (r.ok && r.spec.coeffs.size() == 3u) {
      const SymbolicOdeResult solved = ode_solve_exact(r.spec);
      check(solved.failure == FailureKind::None && solved.residual_verified,
            "[CHARACTERIZATION] spec Leibniz D(x^2*y') resolve com residuo provado");
    }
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
    // REVIEW(contract)[LIKELY]: Hermite classification -> only coeffs[0] checked (probe coeffs=[1-x^2,0,1], qx null); expected size==3, coeffs[1]==0, coeffs[2]==1 and qx null.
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

  run([] {
    // [L-QUANTICO] y''+(1/2-x^2/4)y=0: D_0, SpecialODE com parameter=0; spec pronto resolve.
    const Expression coeff = make_add({rational(1, 2),
                                       make_mul({rational(-1, 4), make_pow(X(), number(2))})});
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D2(), make_mul({coeff, Y()})}), number(0)), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::SpecialODE &&
              r.spec.kind == OdeClass::SpecialODE && expr_equiv(r.spec.parameter, number(0)) &&
              r.spec.variable == X(),
          "[L-QUANTICO] y''+(1/2-x^2/4)y=0 -> special-ode com parameter=0");
    check(ode_solve_exact(r.spec).failure == FailureKind::None &&
              ode_solve_exact(r.spec).residual_verified,
          "[L-QUANTICO] spec D_0 classificado resolve com residuo provado");
    // nu=1/2 (P = 1 - x^2/4) fica fora do detector: recusa preservada, sem chute.
    const Expression half_coeff = make_add({number(1),
                                            make_mul({rational(-1, 4), make_pow(X(), number(2))})});
    const OdeClassificationResult half = classify_ode_equation(
        eq_of(make_add({D2(), make_mul({half_coeff, Y()})}), number(0)), Y(), X());
    check(!half.ok, "[L-QUANTICO] y''+(1-x^2/4)y=0 (nu=1/2): nao classificado como D_nu");
  });

  run([] {
    // [L-COVERAGE/BESSEL] y'' + (1/x)y' + (1 - nu^2/x^2)y = 0: SpecialODE com
    // parameter=nu, spec pronto resolve (J_nu/Y_nu com residuo provado).
    auto bessel_eq = [](const Expression& nu_sq) {
      const Expression coeff = make_add({number(1),
                                         make_mul({number(-1), make_mul({nu_sq, make_pow(X(), number(-2))})})});
      return eq_of(make_add({D2(), make_mul({make_pow(X(), number(-1)), D1()}),
                             make_mul({coeff, Y()})}),
                   number(0));
    };
    const OdeClassificationResult one = classify_ode_equation(bessel_eq(number(1)), Y(), X());
    check(one.ok && one.reason == OdeClassificationReason::SpecialODE &&
              one.spec.kind == OdeClass::SpecialODE && expr_equiv(one.spec.parameter, number(1)) &&
              one.spec.coeffs.size() == 3u && one.spec.qx.is_null(),
          "[BESSEL] nu=1: special-ode com parameter=1, qx ausente");
    check(ode_solve_exact(one.spec).failure == FailureKind::None &&
              ode_solve_exact(one.spec).residual_verified,
          "[BESSEL] spec nu=1 resolve em SpecialODE com residuo provado");
    const Expression nu_sym = symbol("nu");
    const OdeClassificationResult sym =
        classify_ode_equation(bessel_eq(make_pow(nu_sym, number(2))), Y(), X());
    check(sym.ok && expr_equiv(sym.spec.parameter, nu_sym),
          "[BESSEL] nu simbolico: parameter extraido de nu^2");
    check(ode_solve_exact(sym.spec).failure == FailureKind::None,
          "[BESSEL] spec nu simbolico resolve (J_nu/Y_nu)");
    // 1 - 2/x^2: -scaled = 2 nao e quadrado racional -> recusa preservada, com motivo
    // tipado (qualquer recusa genérica não basta: o motivo tem de ser o de coeficiente
    // fora da forma casável).
    const OdeClassificationResult bad = classify_ode_equation(bessel_eq(number(2)), Y(), X());
    check(!bad.ok && bad.reason == OdeClassificationReason::CoefficientUnsupportedForm,
          "[BESSEL] 1-2/x^2 (nu^2 nao-quadrado): recusa coefficient_unsupported_form");
  });
}

// -------------------------------------------------- fallback de primeira ordem --
void suite_ode_classify_first_order_fallback() {
  run([] {
    // y' = x/y: separável f=x, g=1/y (antes: nonlinear_dependent_term).
    const OdeClassificationResult r =
        classify_ode_equation(eq_of(D1(), make_mul({X(), make_pow(Y(), number(-1))})), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::Separable &&
              r.spec.kind == OdeClass::Separable,
          "[CONTRACT] y'=x/y -> separable (fallback)");
    check(expr_equiv(r.spec.fx, X()) && expr_equiv(r.spec.gy, make_pow(Y(), number(-1))),
          "[CONTRACT] separable fx=x, gy=1/y");
    const SymbolicOdeResult solved = ode_solve_exact(r.spec);
    check(solved.failure == FailureKind::None && solved.residual_verified &&
              solved.implicit_form,
          "[CONTRACT] spec separável resolve com resíduo provado");
  });
  run([] {
    // y' = y*(1-y): separável autônoma por fator comum (gy = y - y^2).
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(D1(), make_mul({Y(), make_add({number(1), make_mul({number(-1), Y()})})})), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::Separable &&
              expr_equiv(r.spec.fx, number(1)) &&
              expr_equiv(r.spec.gy, make_add({Y(), make_mul({number(-1), make_pow(Y(), number(2))})})),
          "[CONTRACT] y'=y*(1-y) -> separable com gy=y-y^2");
    check(ode_solve_exact(r.spec).failure == FailureKind::None,
          "[CONTRACT] separável autônoma resolve");
  });
  run([] {
    // y' + y = x*y^2: Bernoulli P=1, Q=x, n=2 (antes: nonlinear_dependent_term).
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D1(), Y()}), make_mul({X(), make_pow(Y(), number(2))})), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::Bernoulli &&
              r.spec.kind == OdeClass::Bernoulli && expr_equiv(r.spec.px, number(1)) &&
              expr_equiv(r.spec.qx, X()) && expr_equiv(r.spec.bernoulli_exponent, number(2)),
          "[CONTRACT] y'+y=x*y^2 -> bernoulli P=1,Q=x,n=2");
    check(ode_solve_exact(r.spec).failure == FailureKind::None,
          "[CONTRACT] Bernoulli detectada resolve via ode_solve_exact");
  });
  run([] {
    // y' = (y^2-x^2)/(x*y): homogênea grau 0, F(v) = (v^2-1)/v.
    const Expression v = symbol("v");
    const Expression slope = make_mul(
        {make_add({make_pow(Y(), number(2)), make_mul({number(-1), make_pow(X(), number(2))})}),
         make_pow(make_mul({X(), Y()}), number(-1))});
    const OdeClassificationResult r = classify_ode_equation(eq_of(D1(), slope), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::HomogeneousFirstOrder &&
              r.spec.kind == OdeClass::HomogeneousFirstOrder,
          "[CONTRACT] y'=(y^2-x^2)/(x*y) -> homogeneous");
    check(expr_equiv(r.spec.homogeneous_ratio,
                     make_mul({make_add({make_pow(v, number(2)), number(-1)}),
                               make_pow(v, number(-1))})),
          "[CONTRACT] F(v) = (v^2-1)/v");
    check(ode_solve_exact(r.spec).failure == FailureKind::None,
          "[CONTRACT] homogênea detectada resolve");
  });
  run([] {
    // 2x + y + (x-2y)*y' = 0: exata, ∂M/∂y = 1 = ∂N/∂x provado por derivação.
    const Expression eq = make_add(
        {make_add({make_mul({number(2), X()}), Y()}),
         make_mul({make_add({X(), make_mul({number(-2), Y()})}), D1()})});
    const OdeClassificationResult r = classify_ode_equation(eq, Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::ExactDifferential &&
              r.spec.kind == OdeClass::ExactDifferential &&
              expr_equiv(r.spec.exact_mx, make_add({make_mul({number(2), X()}), Y()})) &&
              expr_equiv(r.spec.exact_nx, make_add({X(), make_mul({number(-2), Y()})})),
          "[CONTRACT] 2x+y+(x-2y)y'=0 -> exact M=2x+y, N=x-2y");
    check(ode_solve_exact(r.spec).failure == FailureKind::None,
          "[CONTRACT] exata detectada resolve");
  });
  run([] {
    // y' + sin(x)*y = cos(x): linear por slope (coeficiente de y' unitário mas RHS com soma).
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D1(), make_mul({make_fn(FnKind::Sin, {X()}), Y()})}),
              make_fn(FnKind::Cos, {X()})),
        Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::FirstOrderLinear &&
              expr_equiv(r.spec.px, make_fn(FnKind::Sin, {X()})) &&
              expr_equiv(r.spec.qx, make_fn(FnKind::Cos, {X()})),
          "[CONTRACT] y'+sin(x)y=cos(x) -> linear por slope");
  });
  run([] {
    // Variáveis mutadas: dependente z, independente t — y'=t/z separável em t/z.
    const Expression t = symbol("t");
    const Expression z = symbol("z");
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(derivative_term(z, {1}), make_mul({t, make_pow(z, number(-1))})), z, t);
    check(r.ok && r.reason == OdeClassificationReason::Separable &&
              expr_equiv(r.spec.fx, t) && expr_equiv(r.spec.gy, make_pow(z, number(-1))) &&
              r.spec.variable == t && r.spec.unknown == z,
          "[CONTRACT] z'=t/z -> separable em t (independente) / z (dependente)");
  });
  run([] {
    // Literais das razões novas (append-only).
    check(std::string(ode_classification_reason_name(OdeClassificationReason::Separable)) ==
              "separable",
          "[CONTRACT] literal Separable");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::HomogeneousFirstOrder)) ==
              "homogeneous",
          "[CONTRACT] literal HomogeneousFirstOrder");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::Bernoulli)) ==
              "bernoulli",
          "[CONTRACT] literal Bernoulli");
    check(std::string(ode_classification_reason_name(OdeClassificationReason::ExactDifferential)) ==
              "exact",
          "[CONTRACT] literal ExactDifferential");
    check(std::string(ode_class_name(OdeClass::Bernoulli)) == "bernoulli" &&
              std::string(ode_class_name(OdeClass::HomogeneousFirstOrder)) ==
                  "homogeneous-first-order" &&
              std::string(ode_class_name(OdeClass::ExactDifferential)) == "exact-differential",
          "[CONTRACT] literais ode_class_name das novas classes");
  });
}

// ------------------------------------------------------------- disfarces dobrados --
void suite_ode_classify_disguises() {
  run([] {
    // cos(0*x) É 1: y''+cos(0*x)*y=0 é constcoef [1,0,1], não coefficient_unsupported_form.
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({D2(),
                        make_mul({make_fn(FnKind::Cos, {make_mul({number(0), X()})}), Y()})}),
              number(0)),
        Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::ConstantCoefficients &&
              r.spec.coeffs.size() == 3u && expr_equal(r.spec.coeffs[0], number(1)),
          "[CONTRACT] y''+cos(0*x)*y=0 -> constcoef (cos(0*x)->1)");
  });
  run([] {
    // (x+1)/(x+cos(0*x)) É 1: y''+((x+1)/(x+cos(0*x)))*y=0 é constcoef [1,0,1].
    const Expression disguise = make_mul(
        {make_add({X(), number(1)}),
         make_pow(make_add({X(), make_fn(FnKind::Cos, {make_mul({number(0), X()})})}),
                  number(-1))});
    const OdeClassificationResult r =
        classify_ode_equation(eq_of(make_add({D2(), make_mul({disguise, Y()})}), number(0)), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::ConstantCoefficients &&
              r.spec.coeffs.size() == 3u && expr_equal(r.spec.coeffs[0], number(1)),
          "[CONTRACT] y''+((x+1)/(x+cos(0*x)))*y=0 -> constcoef (quociente->1)");
    check(ode_solve_exact(r.spec).failure == FailureKind::None,
          "[CONTRACT] constcoef dobrado resolve como y''+y=0");
  });
  run([] {
    // y' = cos(0*x) é direct com fx=1 (antes: not-supported no integrador).
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(D1(), make_fn(FnKind::Cos, {make_mul({number(0), X()})})), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::Direct &&
              expr_equiv(r.spec.fx, number(1)),
          "[CONTRACT] y'=cos(0*x) -> direct fx=1");
    check(ode_solve_exact(r.spec).failure == FailureKind::None,
          "[CONTRACT] direct dobrado resolve");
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

// ------------------------------------------ Euler metamórfico (h em ambos lados) ---
// Propriedade: multiplicar os DOIS lados de x^2*y'' - 2x*y' + 2y = x^3 por qualquer
// h(x) (com h(x) != 0 no domínio) não muda a família geral: a equação é a mesma.
// A suíte gera, para cada h, a forma crua h*lhs == h*rhs e a expandida, e para um
// subconjunto também fatorada, com termos permutados, com um termo movido para o
// outro lado e com tudo movido para um lado (rhs = 0). Cada variante passa pelo
// caminho de resolução usado pelos testes existentes: classify_ode_equation
// (eq = lhs + (-1)*rhs) -> ode_solve_exact(spec), e deve (a) classificar como
// cauchy-euler, (b) resolver com resíduo provado e (c) publicar a MESMA família
// que a base, a menos da ordem das constantes C#1/C#2 (canonizadas por posição,
// tentando as duas permutações) e da condição de domínio: a forma crua publicava
// positive(x) e a generalização genérica publica nonzero(x) (h(x)!=0 é implícito
// na equivalência, não na forma da condição — por isso a condição NÃO é asserta
// aqui; asserti-la bloquearia a mudança legítima de domínio).
// Não há XFAIL/espera de recusa: se a generalização genérica ainda não pousou,
// as variantes com h não-constante falham aqui e a falha é o relatório.
Expression sum_terms(const std::vector<Expression>& terms) {
  return terms.size() == 1 ? terms.front() : make_add(terms);
}

// Decompõe um Add em seus operandos (true se houver >= 2): base para permutar
// termos e para mover um termo do lado esquerdo para o direito.
bool split_add_terms(const Expression& e, std::vector<Expression>& out) {
  if (e.type() != identity_of(AlgebraicNodeType::Add)) return false;
  out = e.args();
  return out.size() >= 2;
}

// Família com as constantes arbitrárias substituídas por meta_C{perm[i]+1} na
// ordem dada por result.constants: torna a comparação insensível à numeração
// gerada, sem fingir que a família é só texto.
Expression canonical_family(const SymbolicOdeResult& result,
                            const std::vector<int>& perm) {
  if (result.constants.size() != perm.size() || result.family.is_null())
    return Expression();
  std::vector<Replacement> reps;
  for (std::size_t i = 0; i < perm.size(); ++i) {
    reps.push_back(Replacement{symbol(result.constants[i]),
                               symbol("meta_C" + std::to_string(perm[i] + 1))});
  }
  return substitute(result.family, reps);
}

bool same_euler_family(const SymbolicOdeResult& variant,
                       const SymbolicOdeResult& base) {
  if (variant.constants.size() != 2 || base.constants.size() != 2) return false;
  const Expression base_canon = canonical_family(base, {0, 1});
  if (base_canon.is_null()) return false;
  for (const std::vector<int>& perm : std::vector<std::vector<int>>{{0, 1}, {1, 0}}) {
    if (!canonical_family(variant, perm).is_null() &&
        expr_equiv(canonical_family(variant, perm), base_canon))
      return true;
  }
  return false;
}

// Resolve uma variante pelo caminho classify -> ode_solve_exact e asserta as
// três propriedades metamórficas contra a família da base. Retorna se resolveu.
bool check_euler_variant(const Expression& lhs, const Expression& rhs,
                         const SymbolicOdeResult& base, const std::string& label) {
  const OdeClassificationResult cls =
      classify_ode_equation(eq_of(lhs, rhs), Y(), X());
  check(cls.ok && cls.reason == OdeClassificationReason::CauchyEuler,
        "[EULER-META] " + label + " classifica cauchy-euler (reason=" +
            std::string(ode_classification_reason_name(cls.reason)) +
            ", lhs=" + format(lhs) + ", rhs=" + format(rhs) + ")");
  if (!cls.ok) return false;
  const SymbolicOdeResult solved = ode_solve_exact(cls.spec);
  check(solved.failure == FailureKind::None && solved.residual_verified &&
            !solved.family.is_null(),
        "[EULER-META] " + label + " resolve com resíduo provado (failure=" +
            std::to_string(static_cast<int>(solved.failure)) +
            ", family=" + format(solved.family) + ")");
  if (solved.failure != FailureKind::None) return false;
  check(same_euler_family(solved, base),
        "[EULER-META] " + label + " publica a mesma família da base (family=" +
            format(solved.family) + ")");
  return true;
}

void suite_ode_classify_euler_metamorphic() {
  run([] {
    const std::vector<Expression> base_terms = {
        make_mul({make_pow(X(), number(2)), D2()}),
        make_mul({make_mul({number(-2), X()}), D1()}),
        make_mul({number(2), Y()})};
    const Expression base_lhs = sum_terms(base_terms);
    const Expression base_rhs = make_pow(X(), number(3));

    const OdeClassificationResult base_cls =
        classify_ode_equation(eq_of(base_lhs, base_rhs), Y(), X());
    check(base_cls.ok && base_cls.reason == OdeClassificationReason::CauchyEuler,
          "[EULER-META] base x^2*y''-2x*y'+2y=x^3 classifica cauchy-euler");
    if (!base_cls.ok) return;
    const SymbolicOdeResult base = ode_solve_exact(base_cls.spec);
    check(base.failure == FailureKind::None && base.residual_verified &&
              base.constants.size() == 2,
          "[EULER-META] base resolve com resíduo provado e 2 constantes");
    if (base.failure != FailureKind::None) return;

    // Transformações estruturais sobre a forma expandida (sem h): permutação
    // de termos, termo movido de lado, tudo para um lado e fatoração.
    const Expression base_exp_lhs = expand(base_lhs);
    const Expression base_exp_rhs = expand(base_rhs);
    check_euler_variant(base_exp_lhs, base_exp_rhs, base, "base-expanded");
    check_euler_variant(factor(base_exp_lhs), factor(base_exp_rhs), base,
                        "base-factored");
    std::vector<Expression> terms;
    const bool base_has_terms = split_add_terms(base_exp_lhs, terms);
    check(base_has_terms, "[EULER-META] base-expanded e um Add de >=2 termos");
    if (base_has_terms) {
      std::vector<Expression> reversed = terms;
      std::reverse(reversed.begin(), reversed.end());
      check_euler_variant(sum_terms(reversed), base_exp_rhs, base, "base-permuted");
      std::vector<Expression> rest(terms.begin() + 1, terms.end());
      check_euler_variant(sum_terms(rest),
                          make_add({base_exp_rhs,
                                    make_mul({number(-1), terms.front()})}),
                          base, "base-side-moved");
      check_euler_variant(
          make_add({base_exp_lhs, make_mul({number(-1), base_exp_rhs})}), number(0),
          base, "base-all-to-one-side");
    }

    // REVIEW(contract)[LIKELY]: Euler metamorphic multiplies by h=sin(x), (x^2-1), (x+1)/(x-1) but asserts only family equality, no domain condition; expected conditions.has_nonzero(h) / singular-h domain pin, otherwise equivalence at h=0 or poles passes.
    const std::vector<std::pair<std::string, Expression>> hs = {
        {"7", number(7)},
        {"x^5", make_pow(X(), number(5))},
        {"x^-3", make_pow(X(), number(-3))},
        {"(x+1)/(x-1)",
         make_mul({make_add({X(), number(1)}),
                   make_pow(make_add({X(), number(-1)}), number(-1))})},
        {"exp(x)", exp(X())},
        {"sin(x)", make_fn(FnKind::Sin, {X()})},
        {"(x^2+1)", make_add({make_pow(X(), number(2)), number(1)})},
        {"(x^2-1)", make_add({make_pow(X(), number(2)), number(-1)})}};
    // Subconjunto com h "de prova" (constante, monômio, trigonométrica,
    // polinômio fatorável) para as transformações estruturais além de expand.
    const std::vector<std::size_t> structural = {0, 1, 5, 7};
    for (std::size_t hi = 0; hi < hs.size(); ++hi) {
      const Expression& h = hs[hi].second;
      const std::string hn = hs[hi].first;
      const Expression lhs_raw = make_mul({h, base_lhs});
      const Expression rhs_raw = make_mul({h, base_rhs});
      check_euler_variant(lhs_raw, rhs_raw, base, "h=" + hn + " raw");
      const Expression lhs_exp = expand(lhs_raw);
      const Expression rhs_exp = expand(rhs_raw);
      check_euler_variant(lhs_exp, rhs_exp, base, "h=" + hn + " expanded");
      if (std::find(structural.begin(), structural.end(), hi) == structural.end())
        continue;
      check_euler_variant(factor(lhs_exp), factor(rhs_exp), base,
                          "h=" + hn + " factored");
      std::vector<Expression> eterms;
      const bool has_eterms = split_add_terms(lhs_exp, eterms);
      check(has_eterms,
            "[EULER-META] h=" + hn + " expanded e um Add de >=2 termos");
      if (has_eterms) {
        std::vector<Expression> reversed = eterms;
        std::reverse(reversed.begin(), reversed.end());
        check_euler_variant(sum_terms(reversed), rhs_exp, base,
                            "h=" + hn + " permuted");
        std::vector<Expression> rest(eterms.begin() + 1, eterms.end());
        check_euler_variant(sum_terms(rest),
                            make_add({rhs_exp,
                                      make_mul({number(-1), eterms.front()})}),
                            base, "h=" + hn + " side-moved");
        check_euler_variant(
            make_add({lhs_exp, make_mul({number(-1), rhs_exp})}), number(0), base,
            "h=" + hn + " all-to-one-side");
      }
    }
  });
}

}  // namespace
}  // namespace symmath::testing

namespace symmath::testing {
namespace {
// --------------------------------- Euler generalizado (a_k, h(x), deslocada) --
void suite_ode_classify_euler_variants() {
  auto expect_euler = [](const Expression& lhs, const Expression& rhs,
                         const std::string& label) {
    const OdeClassificationResult r = classify_ode_equation(eq_of(lhs, rhs), Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::CauchyEuler &&
              r.spec.kind == OdeClass::CauchyEuler && r.spec.order == 2 &&
              r.spec.coeffs.size() == 3u && expr_equal(r.spec.coeffs[0], number(2)) &&
              expr_equal(r.spec.coeffs[1], number(-2)) &&
              expr_equal(r.spec.coeffs[2], number(1)),
          "[EULER] " + label + " classifica cauchy-euler coeffs normalizados [2,-2,1]");
    if (r.ok) {
      check(expr_equiv(r.spec.qx, make_pow(X(), number(3))),
            "[EULER] " + label + " qx normalizado é x^3");
      const SymbolicOdeResult solved = ode_solve_exact(r.spec);
      check(solved.failure == FailureKind::None && solved.residual_verified,
            "[EULER] " + label + " resolve com resíduo provado");
      check(solved.conditions.has_nonzero(X()),
            "[EULER] " + label + " domínio nonzero(x)");
    }
  };
  run([&] {
    // Normalizada: y'' - (2/x)y' + (2/x^2)y = x (a_n=1, coeficientes 1/x).
    expect_euler(make_add({D2(), make_mul({number(-2), make_pow(X(), number(-1)), D1()}),
                           make_mul({number(2), make_pow(X(), number(-2)), Y()})}),
                 X(), "normalizada");
    // Escalonada por 3: 3x^2 y'' - 6x y' + 6y = 3x^3 (a_k normaliza para [2,-2,1]).
    expect_euler(make_add({make_mul({number(3), make_pow(X(), number(2)), D2()}),
                           make_mul({number(-6), X(), D1()}), make_mul({number(6), Y()})}),
                 make_mul({number(3), make_pow(X(), number(3))}), "escalada x3");
    // Fator comum x: x^3 y'' - 2x^2 y' + 2x y = x^4.
    expect_euler(make_add({make_mul({make_pow(X(), number(3)), D2()}),
                           make_mul({number(-2), make_pow(X(), number(2)), D1()}),
                           make_mul({number(2), X(), Y()})}),
                 make_pow(X(), number(4)), "fator comum");
    // Fatorada: x·(x y'' - 2 y' + (2/x) y) = x^3.
    expect_euler(make_mul({X(), make_add({make_mul({X(), D2()}), make_mul({number(-2), D1()}),
                                         make_mul({number(2), make_pow(X(), number(-1)), Y()})})}),
                 make_pow(X(), number(3)), "fatorada");
    // h(x) agressivos fora da metamórfica: x^10, x^8, x^-2, x^-4 (forma expandida).
    const std::vector<Expression> base_terms = {
        make_mul({make_pow(X(), number(2)), D2()}),
        make_mul({make_mul({number(-2), X()}), D1()}), make_mul({number(2), Y()})};
    const Expression base_lhs = sum_terms(base_terms);
    for (long long exponent : {10LL, 8LL, -2LL, -4LL}) {
      const Expression h = make_pow(X(), number(exponent));
      expect_euler(expand(make_mul({h, base_lhs})),
                   expand(make_mul({h, make_pow(X(), number(3))})),
                   "h=x^" + std::to_string(exponent));
    }
  });
  run([] {
    // Deslocada: (x-2)^2 y'' - 2(x-2) y' + 2y = (x-2)^3.
    const Expression u = make_add({X(), number(-2)});
    const OdeClassificationResult r = classify_ode_equation(
        eq_of(make_add({make_mul({make_pow(u, number(2)), D2()}),
                        make_mul({number(-2), u, D1()}), make_mul({number(2), Y()})}),
              make_pow(u, number(3))),
        Y(), X());
    check(r.ok && r.reason == OdeClassificationReason::CauchyEuler &&
              r.spec.coeffs.size() == 3u && expr_equal(r.spec.coeffs[0], number(2)) &&
              expr_equal(r.spec.coeffs[1], number(-2)) &&
              expr_equal(r.spec.coeffs[2], number(1)) && expr_equiv(r.spec.euler_base, u),
          "[EULER] deslocada (x-2) classifica com euler_base=x-2 e coeffs [2,-2,1]");
    if (r.ok) {
      check(expr_equiv(r.spec.qx, make_pow(u, number(3))),
            "[EULER] deslocada qx é (x-2)^3");
      const SymbolicOdeResult solved = ode_solve_exact(r.spec);
      check(solved.failure == FailureKind::None && solved.residual_verified &&
                solved.conditions.has_nonzero(u),
            "[EULER] deslocada resolve com resíduo provado e domínio nonzero(x-2)");
    }
    // Terceira ordem: x^3 y''' - 3x^2 y'' + 6x y' - 6y = 0.
    const OdeClassificationResult r3 = classify_ode_equation(
        eq_of(make_add({make_mul({make_pow(X(), number(3)), D3()}),
                        make_mul({number(-3), make_pow(X(), number(2)), D2()}),
                        make_mul({number(6), X(), D1()}), make_mul({number(-6), Y()})}),
              number(0)),
        Y(), X());
    check(r3.ok && r3.spec.kind == OdeClass::CauchyEuler && r3.spec.order == 3 &&
              r3.spec.coeffs.size() == 4u && expr_equal(r3.spec.coeffs[0], number(-6)) &&
              expr_equal(r3.spec.coeffs[1], number(6)) &&
              expr_equal(r3.spec.coeffs[2], number(-3)) &&
              expr_equal(r3.spec.coeffs[3], number(1)),
          "[EULER] terceira ordem classifica coeffs [-6,6,-3,1]");
    if (r3.ok)
      check(ode_solve_exact(r3.spec).failure == FailureKind::None,
            "[EULER] terceira ordem resolve");
    // Forçante não polinomial continua recusada.
    const OdeClassificationResult bad = classify_ode_equation(
        eq_of(make_add({make_mul({make_pow(X(), number(2)), D2()}),
                        make_mul({make_mul({number(-2), X()}), D1()}),
                        make_mul({number(2), Y()})}),
              make_fn(FnKind::Sin, {X()})),
        Y(), X());
    check(!bad.ok && bad.reason == OdeClassificationReason::CoefficientUnsupportedForm,
          "[CONTRACT] x^2*y''-2x*y'+2y=sin(x) recusa coefficient_unsupported_form");
  });
}

// --- C-05: prova de zero tipada (prove_zero) + face legada bool ---
void suite_ode_common_zero_proof() {
  run([] {
    const ZeroProof plain = prove_zero(make_add({X(), make_mul({number(-1), X()})}));
    check(plain.proven() && plain.failure == FailureKind::None &&
              plain.gates.size() == 1u && plain.proven_by() == ZeroGate::PlainSimplify,
          "[C-05] x−x prova no gate PlainSimplify, sem precisar expandir");
    const Expression x_minus_x = make_add({X(), make_mul({number(-1), X()})});
    check(residual_zero_basic(x_minus_x) && prove_zero(x_minus_x).proven(),
          "[C-05] face legada bool é a projeção de prove_zero");
    const ZeroProof unproven = prove_zero(X());
    check(!unproven.proven() && unproven.failure == FailureKind::NotProven &&
              !unproven.proven_by().has_value() && unproven.gates.size() == 2u &&
              !unproven.gates[0].proven && !unproven.gates[1].proven &&
              unproven.gates[0].gate == ZeroGate::PlainSimplify &&
              unproven.gates[1].gate == ZeroGate::ExpandedSimplify,
          "[C-05] x não prova: NotProven (não ResourceLimit) com os dois gates registrados");
    const ZeroProof absent = prove_zero(Expression());
    check(!absent.proven() && absent.failure == FailureKind::InvalidArgument &&
              absent.gates.empty(),
          "[C-05] candidato nulo é InvalidArgument, sem gates tentadas (não é falha de prova)");
    check(prove_zero(number(0)).proven(), "[C-05] zero literal prova");
    // Domínio viaja com a prova: |x|−x só prova zero sob positive(x),
    // pelo gate DomainSimplify (refine sob as hipóteses).
    const Expression abs_diff =
        make_add({make_fn(FnKind::Abs, {X()}), make_mul({number(-1), X()})});
    check(!prove_zero(abs_diff).proven(),
          "[C-05] |x|−x não prova sem domínio");
    const ZeroProof with_domain = prove_zero(abs_diff, assumptions({positive(X())}));
    check(with_domain.proven() && with_domain.proven_by() == ZeroGate::DomainSimplify &&
              with_domain.gates.size() == 3u,
          "[C-05] |x|−x prova sob positive(x) pelo gate DomainSimplify");
  });
}


// --- S-06: decisão de classificação como valor (face aditiva) ---
void suite_classification_decision() {
  run([] {
    const ClassificationDecision direct = classify_ode_equation_decision(
        eq_of(D2(), make_fn(FnKind::Sin, {X()})), Y(), X());
    check(direct.accepted() && direct.reason == OdeClassificationReason::Direct &&
              direct.spec.kind == OdeClass::DirectIntegrate,
          "[S-06] y''=sin(x): decisão aceita, kind derivado de accepted()");
    const ClassificationDecision refusal =
        classify_ode_equation_decision(make_add({X(), number(1)}), Y(), X());
    check(!refusal.accepted() && refusal.spec.kind == OdeClass::Unspecified &&
              refusal.reason == OdeClassificationReason::NoDerivativeTerms,
          "[S-06] sem derivada: decisão recusa com motivo tipado, kind Unspecified");
    // Concordância com a face legada na mesma equação.
    const OdeClassificationResult legacy =
        classify_ode_equation(eq_of(D2(), make_fn(FnKind::Sin, {X()})), Y(), X());
    check(legacy.ok == direct.accepted() && legacy.reason == direct.reason &&
              legacy.spec.kind == direct.spec.kind,
          "[S-06] decisão-valor concorda com classify_ode_equation na mesma equação");
  });
}
}  // namespace
}  // namespace symmath::testing

// Fora do namespace: o macro SYM_MATH_REGISTER cola o nome da funcao num identificador proprio.
int symmath_suite_ode_classify() {
  using namespace symmath::testing;
  scenario("ode_classify/direct", suite_ode_classify_direct);
  scenario("ode_classify/constcoef_linear", suite_ode_classify_constcoef_linear);
  scenario("ode_classify/first_order_fallback", suite_ode_classify_first_order_fallback);
  scenario("ode_classify/disguises", suite_ode_classify_disguises);
  scenario("ode_classify/special_families", suite_ode_classify_special_families);
  scenario("ode_classify/refusals", suite_ode_classify_refusals);
  scenario("ode_classify/euler_metamorphic", suite_ode_classify_euler_metamorphic);
  scenario("ode_classify/euler_variants", suite_ode_classify_euler_variants);
  scenario("ode_common/zero_proof", suite_ode_common_zero_proof);
  scenario("ode_classify/decision", suite_classification_decision);
  return report("OK suites ode_classify");
}

SYM_MATH_REGISTER("ode_classify", "ode_classify", symmath_suite_ode_classify)
