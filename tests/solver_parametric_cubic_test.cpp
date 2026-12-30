// solver_parametric_cubic -- cubica parametrica A*x^3+B*x^2+C*x+D=0 sobre Complex.
//
// MEDIDO ANTES (REPL host): solve((x+5*x^3-1)==0,x) fechava (rootof, racional),
// mas solve((a*x+5*x^3-1)==0,x) recusava NotSupported — parametric_refusal_set so
// conhecia quadratica, linear e monomial c*x^n+d; um termo de grau 1 junto ao grau 3
// caia fora de todas as dobras.
//
// PINADO DEPOIS (src/solver/solve.cpp, parametric_cubic_set): depressegamento
// formal + Cardano com v DERIVADO (v=-p/(3u), u*v=-p/3 por construcao) — nao duas
// raizes cubicas principais, cuja troca de folha e o risco documentado em
// exp_complex_family (p!=0). Sob Real: recusa (sinal do discriminante indecidivel).
#include "harness.hpp"

#include "symmath/algebra/structural.hpp"   // substitute
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/solver/solve.hpp"

#include <cmath>
#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression A() { return symbol("a"); }

SolveOptions complex_options() { return SolveOptions{}; }   // default: Complex
SolveOptions real_options() {
  SolveOptions options;
  options.domain = SolveDomain::Real;
  return options;
}

double rat_double(const Rational& value) {
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

// Avaliador double local (mesmo padrao de algebra_trig_identities): Rational/Add/Mul/Pow;
// simbolos livres (I, a) devolvem NaN — so a primeira raiz de a=2 e' real (disc > 0).
double eval_real(const Expression& expression) {
  const auto args = expression.args();
  if (is_kind(expression.type(), NumericNodeType::Rational)) return rat_double(expression.rational_value());
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    double total = 0.0;
    for (const Expression& term : args) total += eval_real(term);
    return total;
  }
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    double product = 1.0;
    for (const Expression& factor : args) product *= eval_real(factor);
    return product;
  }
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) && args.size() == 2)
    return std::pow(eval_real(args[0]), eval_real(args[1]));
  return std::nan("");
}

Expression cubic_ax_5x3_minus1() {
  return make_add({make_mul({A(), X()}), make_mul({number(5), make_pow(X(), number(3))}),
                   number(-1)});
}

// --- a*x + 5*x^3 - 1 = 0 (depressada, p = a/5) --------------------------------
void scenario_depressada_a() {
  const SolutionSet set =
      solve({cond_equal(cubic_ax_5x3_minus1(), number(0))}, {X()}, Assumptions(), complex_options());
  check(set.status == SolveStatus::Complete && set.solutions.size() == 3,
        "[param-cubic] a*x+5*x^3-1 sob Complex => Complete com 3 raizes (medido: NotSupported)");
  check(set.conditions.has_nonzero(A()),
        "[param-cubic] nonzero(a) publicado (guarda p != 0 => u != 0)");
  // Apresentacao: omega distribuido — nenhuma raiz imprime justaposição
  // 'pow(3,1/2)I' (fallback verbatim do render_pretty medido em 2/3 antes).
  for (const auto& solution : set.solutions)
    check(format(solution.front().to).find("pow(3,1/2)I") == std::string::npos,
          "[param-cubic] raiz sem justaposicao pow(3,1/2)I: " + format(solution.front().to));
  // Residual numerico da primeira raiz com a=2 (disc > 0: raiz real, u e v reais).
// REVIEW(contract)[CONFIRMED]: a*x+5*x^3-1 probe -> 3 distinct Cardano roots; only the first root's residual at a=2 is checked; expected residuals for all three roots pinned.
  const Expression root = substitute(set.solutions.front().front().to, A(), number(2));
  const Expression residual =
      make_add({make_mul({number(5), make_pow(root, number(3))}), make_mul({number(2), root}),
                number(-1)});
  const double value = eval_real(residual);
  check(std::isfinite(value) && std::fabs(value) < 1e-9,
        "[param-cubic] residual numerico da 1a raiz (a=2) ~ 0: " + std::to_string(value));
}

// --- x^3 + a*x^2 - 1 = 0 (com termo x^2: depressegamento com shift simbolico) --
void scenario_com_x2() {
  const Expression equation =
      make_add({make_pow(X(), number(3)), make_mul({A(), make_pow(X(), number(2))}), number(-1)});
  const SolutionSet set =
      solve({cond_equal(equation, number(0))}, {X()}, Assumptions(), complex_options());
// REVIEW(contract)[CONFIRMED]: x^3+a*x^2-1 probe -> 3 shifted Cardano roots; this check asserts only status/size/nonzero(a); expected at least one root's value/residual pinned.
  check(set.status == SolveStatus::Complete && set.solutions.size() == 3 &&
            set.conditions.has_nonzero(A()),
        "[param-cubic] x^3+a*x^2-1 => Complete com 3 raizes e nonzero(a)");
}

// --- Sob Real: ausencia honesta -------------------------------------------------
void scenario_real_recusa() {
  const SolutionSet set =
      solve({cond_equal(cubic_ax_5x3_minus1(), number(0))}, {X()}, Assumptions(), real_options());
  check(set.failure == FailureKind::NotSupported,
        "[param-cubic] a*x+5*x^3-1 sob Real => NotSupported (sinal do discriminante indecidivel)");
}

// --- Bordas: D = 0 (q = 0) e p = 0 apos depressegamento ------------------------
void scenario_d_zero() {
  const Expression equation =
      make_add({make_mul({A(), X()}), make_mul({number(5), make_pow(X(), number(3))})});
  const SolutionSet set =
      solve({cond_equal(equation, number(0))}, {X()}, Assumptions(), complex_options());
  // Escopo D != 0: a dobra cubica nao reivindica este caso — o desfecho segue o
  // pre-existente (raiz racional 0 deflacionada, status parcial), nao Complete.
// REVIEW(contract)[CONFIRMED]: a*x+5*x^3=0 probe -> status Unknown (not Complete), one root 0; this check asserts only !=Complete; expected the root 0 and failure==None pinned.
  check(set.status != SolveStatus::Complete,
        "[param-cubic] a*x+5*x^3=0 (D=0) => nao-Complete (escopo D != 0 intacto)");
}

void scenario_p_zero() {
  // B=3a, C=3a^2 => p = C/A - B^2/(3A) = 0 apos depressegamento.
  const Expression equation = make_add(
      {make_pow(X(), number(3)), make_mul({number(3), make_mul({A(), make_pow(X(), number(2))})}),
       make_mul({number(3), make_mul({make_pow(A(), number(2)), X()})}), number(-1)});
  const SolutionSet set =
      solve({cond_equal(equation, number(0))}, {X()}, Assumptions(), complex_options());
// REVIEW(contract)[CONFIRMED]: p=0 cubic probe -> NotSupported with zero solutions; this check asserts only failure; expected solutions.empty() also pinned.
  check(set.failure == FailureKind::NotSupported,
        "[param-cubic] x^3+3a*x^2+3a^2*x-1 (p=0 depressado) => NotSupported");
}

}  // namespace

static int symmath_suite_solver_parametric_cubic() {
  std::cout << "SymMath — CUBICA PARAMETRICA (Cardano v=-p/(3u) sobre Complex)\n";
  scenario("depressada_a", scenario_depressada_a);
  scenario("com_x2", scenario_com_x2);
  scenario("real_recusa", scenario_real_recusa);
  scenario("d_zero", scenario_d_zero);
  scenario("p_zero", scenario_p_zero);
  return report("solver-parametric-cubic valida a cubica parametrica em forma fechada");
}

SYM_MATH_REGISTER("solver_parametric_cubic", "solver", symmath_suite_solver_parametric_cubic)
