// numeric_values_regression_test.cpp — valores NUMERICOS verificados contra
// oraculo independente (stdlib do host) para transcendentes, derivadas,
// integrais, solves (exatos e Newton) e dsolves (exatos e IVP).
//
// Disciplina: cada grupo fixa o valor esperado da matematica (nao do motor);
// a tolerancia vem de tests/harness.hpp (tol_decimal/tol_numeric). A cota
// publicada (absolute_error_bound) deve cobrir o desvio real — witness R5.
#include "harness.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/numeric/roots.hpp"
#include "symmath/numeric/transcendent.hpp"
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/solve.hpp"

#include <cmath>

using namespace symmath;
using namespace symmath::testing;

namespace {

const Expression kX = symbol("x");
const Expression kY = symbol("y");


void check_numv_close(const Expression& e, double expected, const char* label) {
  const NumvEvaluated r = numv_eval(e, 16);
  check(r.available, label);
  const double got = r.value.to_double().value_or(std::nan(""));
  check(std::fabs(got - expected) <= tol_decimal, label);
  check(std::fabs(got - expected) <= r.absolute_error_bound + 1e-15,
        "[NUM-VAL] cota absoluta cobre o desvio real");
}

void check_at(const Expression& e, const Expression& var, double point, double expected,
              const char* label) {
  const Expression sub = substitute(e, std::vector<Replacement>{{var, number(point)}});
  check_numv_close(sub, expected, label);
}

}  // namespace

void test_transcendentals_numeric() {
  group("transcendentais numericos");
  check_numv_close(make_fn(FnKind::Sin, {number(1)}), std::sin(1.0), "sin(1)");
  check_numv_close(make_fn(FnKind::Cos, {number(1)}), std::cos(1.0), "cos(1)");
  check_numv_close(make_fn(FnKind::Tan, {number(1)}), std::tan(1.0), "tan(1)");
  check_numv_close(make_fn(FnKind::Exp, {number(1)}), std::exp(1.0), "exp(1)");
  check_numv_close(make_fn(FnKind::Exp, {number(-1)}), std::exp(-1.0), "exp(-1)");
  check_numv_close(make_fn(FnKind::Log, {number(2)}), std::log(2.0), "log(2)");
  check_numv_close(make_fn(FnKind::Log, {euler()}), 1.0, "log(e) == 1");
  check_numv_close(pi(), 3.14159265358979323846, "pi");
  check_numv_close(euler(), 2.71828182845904523536, "euler");
  check_numv_close(make_fn(FnKind::Sin, {pi()}), 0.0, "sin(pi) == 0");
  check_numv_close(make_fn(FnKind::Cos, {make_mul({pi(), rational(1, 2)})}), 0.0,
                   "cos(pi/2) == 0");
  check_numv_close(make_pow(number(2), rational(1, 2)), std::sqrt(2.0), "sqrt(2)");
}

void test_derivatives_numeric() {
  group("derivadas numericas");
  check(format(differentiate(make_fn(FnKind::Sin, {kX}), kX)) == "cos(x)", "D(sin(x)) == cos(x)");
  check_at(differentiate(make_fn(FnKind::Sin, {kX}), kX), kX, 1.0, std::cos(1.0), "D(sin)(1) == cos(1)");
  check_at(differentiate(make_pow(kX, number(3)), kX), kX, 2.0, 12.0, "D(x^3)(2) == 12");
  check_at(differentiate(make_fn(FnKind::Exp, {kX}), kX), kX, 0.0, 1.0, "D(exp)(0) == 1");
  check_at(differentiate(make_pow(kX, number(-1)), kX), kX, 2.0, -0.25, "D(1/x)(2) == -1/4");
  check_at(differentiate(make_fn(FnKind::Log, {kX}), kX), kX, 2.0, 0.5, "D(log)(2) == 1/2");
}

void test_integrals_numeric() {
  group("integrais numericas");
  const IntegrationResult x2 = integrate_definite(make_pow(kX, number(2)), IteratedRange{kX, number(0), number(1)});
  check(x2.status == IntegrationStatus::Closed, "int x^2 [0,1] fechada");
  if (const auto r = x2.value.try_rational()) {
    check(*r == Rational{1, 3}, "int x^2 [0,1] == 1/3 exato");
  } else {
    check(false, "int x^2 [0,1] deve ser racional 1/3");
  }
  const IntegrationResult sin_pi =
      integrate_definite(make_fn(FnKind::Sin, {kX}), IteratedRange{kX, number(0), pi()});
  check(sin_pi.status == IntegrationStatus::Closed, "int sin(x) [0,pi] fechada");
  check_numv_close(sin_pi.value, 2.0, "int sin(x) [0,pi] == 2");
  const IntegrationResult indef = integrate(make_pow(kX, number(2)), kX);
  check(indef.status == IntegrationStatus::Closed, "int indefinida x^2 fechada");
  check(format(indef.value).find("pow(x,3)") != std::string::npos ||
            format(indef.value).find("x^3") != std::string::npos,
        "int x^2 dx tem x^3");
  const IntegrationResult exp_neg =
      integrate_definite(make_fn(FnKind::Exp, {make_mul({number(-1), kX})}),
                         IteratedRange{kX, number(0), number(1)});
  check(exp_neg.status == IntegrationStatus::Closed, "int exp(-x) [0,1] fechada");
  check_numv_close(exp_neg.value, 1.0 - std::exp(-1.0), "int exp(-x) [0,1] == 1 - 1/e");
}

void test_solves_numeric() {
  group("solves numericos");
  const SolutionSet quad = solve({cond_equal(make_pow(kX, number(2)), number(2))}, {kX});
  check(quad.failure == FailureKind::None && quad.solutions.size() == 2,
        "solve(x^2-2==0) encontra 2 solucoes");
  bool has_pos = false, has_neg = false;
  for (const auto& sol : quad.solutions) {
    const std::string s = format(sol[0].to);
    if (s.find("pow(2,1/2)") != std::string::npos) has_pos = true;
    if (s.find("-2^(1/2)") != std::string::npos || s.find("mul(-1,pow(2") != std::string::npos)
      has_neg = true;
  }
  check(has_pos && has_neg, "raizes sao +-2^(1/2)");
  // Newton (find_root): testemunha numerica da raiz positiva.
  const FindRootResult newton =
      find_root({make_add({make_pow(kX, number(2)), number(-2)})}, {StartPoint{kX, number(1)}});
  check(newton.converged(), "find_root Newton converge para x^2-2=0");
  if (!newton.point.empty()) {
    const Rational rv = newton.point[0].re.value;
    const NumvEvaluated ev = numv_eval(rational(rv.numerator(), rv.denominator()), 16);
    check(ev.available && std::fabs(ev.value.to_double().value_or(0.0) - std::sqrt(2.0)) <= tol_numeric,
          "find_root x^2-2 ~ sqrt(2)");
  }
  // Sistema linear exato.
  const SolutionSet lin = solve(
      {cond_equal(make_add({make_mul({number(2), kX}), kY}), number(1)),
       cond_equal(make_add({kX, make_mul({number(3), kY})}), number(1))},
      {kX, kY});
  check(lin.failure == FailureKind::None && !lin.solutions.empty(), "sistema linear resolvido");
  if (!lin.solutions.empty()) {
    const auto& sol = lin.solutions[0];
    const auto xv = sol[0].to.try_rational();
    const auto yv = sol[1].to.try_rational();
    check(xv.has_value() && *xv == Rational{2, 5}, "x == 2/5");
    check(yv.has_value() && *yv == Rational{1, 5}, "y == 1/5");
  }
}

void test_dsolve_numeric() {
  group("dsolve numericos");
  // y'' + y = 0 (coeficientes 0,0,1): familia C1*cos(x) + C2*sin(x), resíduo provado.
  OdeSpec spec;
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 2;
  spec.coeffs = {number(0), number(0), number(1)};
  const SymbolicOdeResult r = ode_solve_exact(spec);
  check(r.failure == FailureKind::None && r.residual_verified && !r.family.is_null(),
        "y''+y=0: familia verificada");
  // IVP: y' = -y, y(0) = 1 -> y = exp(-x); avaliar em x=1 -> 1/e.
  OdeSpec lin;
  lin.kind = OdeClass::FirstOrderLinear;
  lin.order = 1;
  lin.px = number(1);
  lin.qx = number(0);
  const SymbolicIvResult iv = ode_solve_ivp(lin, {{0, number(0), number(1)}});
  check(iv.failure == FailureKind::None && iv.determined && !iv.solution.is_null(),
        "y'=-y, y(0)=1: IVP determinada");
  if (!iv.solution.is_null()) {
    check_at(iv.solution, kX, 1.0, std::exp(-1.0), "IVP y(1) == 1/e");
    check_at(iv.solution, kX, 0.0, 1.0, "IVP y(0) == 1");
  }
}

int symmath_suite_numeric_values() {
  scenario("transcendentais numericos", test_transcendentals_numeric);
  scenario("derivadas numericas", test_derivatives_numeric);
  scenario("integrais numericas", test_integrals_numeric);
  scenario("solves numericos", test_solves_numeric);
  scenario("dsolve numericos", test_dsolve_numeric);
  return report("numeric_values_regression valida");
}

SYM_MATH_REGISTER("numeric_values_regression", "core", symmath_suite_numeric_values)
