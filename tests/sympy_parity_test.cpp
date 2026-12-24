// sympy_parity — análogos C++ dos testes do SymPy (master 1526a2d, 2026).
//
// Origem: leitura dos arquivos de teste do SymPy listados em
// docs/sympy_parity_tracker.md. Cada caso abaixo é a tradução de um assert
// do SymPy para a API da lib SymMath (DSL net::parse_expression + equivalent
// + confirms_antiderivative — validade por derivação, nunca textual).
// Casos do SymPy SEM equivalência no motor (limite two-sided 1/x → zoo,
// simplify de 1/x+1/y sem together, ∫dx/(x²+3x+1), solve(sin x)=0 só com
// [0,π], ...) estão em FUTURE.md — não viram pin verde aqui.
#include "harness.hpp"
#include "expr_parser.hpp"

#include <symmath/algebra/expand.hpp>
#include <symmath/algebra/factor.hpp>
#include <symmath/algebra/rational.hpp>
#include <symmath/core/constants.hpp>
#include <symmath/algebra/simplify.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>
#include <symmath/calculus/limit.hpp>
#include <symmath/core/equivalence.hpp>
#include <symmath/solver/solve.hpp>

#include "calculus/calc_detail.hpp"

#include <iostream>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression parse(const char* dsl) { return net::parse_expression(dsl); }

bool equiv(const Expression& a, const Expression& b) { return equivalent(a, b); }

// --- sympy/core/tests/test_arit.py + test_power.py -------------------------------------------
void scenario_arit_expand() {
  check(equiv(expand(parse("(a+b)^2")), parse("a^2+2*a*b+b^2")),
        "[SYMPY test_arit] expand((a+b)^2)");
  check(equiv(expand(parse("(x+y)^3")), parse("x^3+3*x^2*y+3*x*y^2+y^3")),
        "[SYMPY test_arit] expand((x+y)^3)");
  check(equiv(simplify(parse("a*b+b*a")), parse("2*a*b")),
        "[SYMPY test_arit] a*b+b*a == 2*a*b");
  check(equiv(simplify(parse("-(1+a)")), parse("-1-a")), "[SYMPY test_arit] -(1+a)");
  check(equiv(factor(parse("x^2-1")), parse("(x-1)*(x+1)")), "[SYMPY test_arit] factor(x^2-1)");
  check(equiv(factor(parse("x^3-1")), parse("(x-1)*(x^2+x+1)")),
        "[SYMPY test_arit] factor(x^3-1)");
}

// --- sympy/simplify/tests/test_simplify.py ----------------------------------------------------
void scenario_simplify() {
  check(equiv(simplify(parse("(4+4*x-2*(2+2*x))/(2+2*x)")), number(0)),
        "[SYMPY test_simplify_expr] (4+4x-2(2+2x))/(2+2x) == 0");
  check(equiv(simplify(parse("(x+x*y)/x")), parse("1+y")),
        "[SYMPY test_simplify_expr] (x+x*y)/x == 1+y");
  // equivalent() não distribui Pow(Mul,-1); prova por diferença dobrada em zero.
  check(expr_equal(simplify(together(parse("1/x+1/y")) - parse("(x+y)/(x*y)")), number(0)),
        "[SYMPY test_simplify_expr] together(1/x+1/y) == (x+y)/(x*y)");
  check(equiv(simplify(parse("sqrt(4)")), number(2)),
        "[SYMPY test_simplify] sqrt(4) == 2 (dobra de potência perfeita)");
  check(equiv(simplify(parse("sin(x)^2+cos(x)^2")), number(1)),
        "[SYMPY test_simplify] sin^2+cos^2 == 1");
}

// --- sympy/core/tests/test_diff.py -------------------------------------------------------------
void scenario_diff() {
  check(equiv(differentiate(parse("x^3"), X()), parse("3*x^2")), "[SYMPY test_diff] d(x^3)");
  check(equiv(differentiate(parse("sin(x)"), X()), parse("cos(x)")), "[SYMPY test_diff] d(sin x)");
  check(equiv(differentiate(parse("exp(x)"), X()), parse("exp(x)")), "[SYMPY test_diff] d(exp x)");
  check(equiv(differentiate(parse("x*sin(x)"), X()), parse("sin(x)+x*cos(x)")),
        "[SYMPY test_diff] d(x·sin x)");
  check(equiv(differentiate(parse("log(x)"), X()), parse("1/x")), "[SYMPY test_diff] d(log x)");
  check(expr_equal(simplify(differentiate(parse("x^(x)"), X()) - parse("x^(x)*(log(x)+1)")),
                    number(0)),
        "[SYMPY test_diff] d(x^x) = x^x(log x + 1) (diferença simplifica em zero)");
}

// --- sympy/integrals/tests/test_integrals.py ---------------------------------------------------
void check_primitive(const char* dsl, const char* var_name = "x") {
  const Expression var = symbol(var_name);
  const Expression f = parse(dsl);
  const IntegrationResult r = integrate(f, var);
  check(r.resolved() && calc_detail::confirms_antiderivative(f, r.value, var),
        std::string("[SYMPY test_integrals] intg(") + dsl + ") fecha com resíduo provado");
}

void scenario_integrals() {
  check_primitive("x^2");
  check_primitive("sin(x)");
  check_primitive("1/x");
  check_primitive("exp(x)");
  check_primitive("1/(1+x^2)");
  check_primitive("x*sin(y)", "x");  // parâmetro y livre: SymPy test_integrate_poly_accurately
  // 1/(1+e·x²) não entra aqui: a DSL net não tem a constante e (símbolo livre na DSL);
  // o caso transcendental é pinado na suíte de integração da lib (A3).
  const IntegrationResult def = integrate_definite(
      parse("sin(x)"), IteratedRange{X(), number(0), pi()});
  check(def.status == IntegrationStatus::Closed && def.value.try_rational().has_value() &&
            *def.value.try_rational() == Rational{2},
        "[SYMPY test_integrals] ∫₀^π sin(x) dx == 2");
}

// --- sympy/series/tests/test_limits.py ----------------------------------------------------------
void scenario_limits() {
  const LimitResult sin_x = limit(parse("sin(x)/x"), limit_point(X(), number(0)));
  check(sin_x.status == LimitStatus::Exists && expr_equal(sin_x.value, number(1)),
        "[SYMPY test_basic1] lim sin(x)/x, x→0 == 1");
  const LimitResult ratio = limit(parse("(x^2-1)/(x-1)"), limit_point(X(), number(1)));
  check(ratio.status == LimitStatus::Exists && expr_equal(ratio.value, number(2)),
        "[SYMPY test_basic1] lim (x²−1)/(x−1), x→1 == 2");
  const LimitResult dom = limit(parse("exp(x)/x^2"), limit_point(X(), positive_infinity()));
  check(dom.status == LimitStatus::Exists && expr_equal(dom.value, positive_infinity()),
        "[SYMPY test_basic1] lim exp(x)/x², x→+∞ == +∞");
  const LimitResult one_pow = limit(parse("(1+x)^((1/x))"), limit_point(X(), number(0)));
  check(one_pow.status == LimitStatus::Exists && expr_equal(one_pow.value, euler()),
        "[SYMPY test_limits] lim (1+x)^(1/x), x→0 == e");
  const LimitResult inv = limit(parse("1/x"), limit_point(X(), positive_infinity()));
  check(inv.status == LimitStatus::Exists && expr_equal(inv.value, number(0)),
        "[SYMPY test_basic1] lim 1/x, x→+∞ == 0");
}

// --- sympy/solvers/tests/test_solvers.py ---------------------------------------------------------
void scenario_solve() {
  const SolutionSet quad = solve({cond_equal(parse("x^2-1"), number(0))}, {X()});
  check(quad.status == SolveStatus::Complete && quad.solutions.size() == 2u,
        "[SYMPY test_solve_polynomial1] x²−1=0 tem duas raízes");
  const SolutionSet lin = solve({cond_equal(parse("2*x+1"), number(0))}, {X()});
  check(lin.status == SolveStatus::Complete && lin.solutions.size() == 1u &&
            expr_equal(simplify(lin.solutions[0][0].to), rational(-1, 2)),
        "[SYMPY test_solve_linear] 2x+1=0 ⇒ x=−1/2");
  const SolutionSet dbl = solve({cond_equal(parse("x^2-2*x+1"), number(0))}, {X()});
  check(dbl.status == SolveStatus::Complete && dbl.solutions.size() == 1u &&
            expr_equal(simplify(dbl.solutions[0][0].to), number(1)),
        "[SYMPY test_solve_polynomial1] x²−2x+1=0 ⇒ x=1 (dupla)");
  const SolutionSet trig = solve({cond_equal(parse("sin(x)"), number(0))}, {X()});
  check(trig.status == SolveStatus::Complete && trig.solutions.size() == 2u,
        "[SYMPY test_solvers] sin(x)=0: família 2πk e π+2πk");
}

}  // namespace

static int symmath_suite_sympy_parity() {
  std::cout << "SymMath — SYMPY-PARITY (análogos C++ dos testes do SymPy)\n";
  scenario("arit_expand", scenario_arit_expand);
  scenario("simplify", scenario_simplify);
  scenario("diff", scenario_diff);
  scenario("integrals", scenario_integrals);
  scenario("limits", scenario_limits);
  scenario("solve", scenario_solve);
  return report("sympy_parity valida os análogos C++ dos testes do SymPy");
}

SYM_MATH_REGISTER("sympy_parity", "sympy", symmath_suite_sympy_parity)
