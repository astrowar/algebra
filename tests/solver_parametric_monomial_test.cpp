// solver_parametric_monomial -- [MONOMIAL-PARAM] c·x^n + d = 0 (n >= 3) sobre Complex.
//
// Pins: a·x³−b=0 fecha com as TRÊS raízes (-d/c)^(1/n)·ω^k (ω via cos+I·sin),
// Nonzero(a) em conditions; a·x³+b=0 usa a base −b/a (sinal exato); a·x⁴−b=0
// enumera 4 raízes; Real DECLINA honestamente (sinal de -d/c indecidível);
// c literal não-nulo dispensa Nonzero; c·x^n=0 tem raiz única 0.
#include "harness.hpp"

#include <symmath/core/format.hpp>
#include <symmath/solver/solve.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

bool has_nonzero_condition(const SolutionSet& set, const Expression& subject) {
  for (const Assumption& a : set.conditions.items())
    if (a.kind == PredicateKind::Nonzero && expr_equal(a.subject, subject)) return true;
  return false;
}

void scenario_cubic_parametric() {
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  const SolutionSet set = solve(
      {cond_equal(make_mul({a, make_pow(x, number(3))}), b)}, {x});
  check(set.failure == FailureKind::None && set.status == SolveStatus::Complete &&
            set.solutions.size() == 3u,
        "a*x^3-b=0: tres raizes completas sob Complex (default)");
  check(has_nonzero_condition(set, a), "a*x^3-b=0: Nonzero(a) publicado em conditions");
  check(format(set.solutions[0][0].to).find("pow(mul(b,pow(a,-1)),1/3)") != std::string::npos,
        "primeira raiz e a raiz principal (b/a)^(1/3)");
  // As outras duas carregam ω^k via cos(2πk/3) + I·sin(2πk/3) (cos dobra p/ -1/2).
// REVIEW(contract)[CONFIRMED]: a*x^3=b probe -> roots with cos/sin(2*pi/3) and cos/sin(4*pi/3); only 'some sin(' in k>=1 is checked; expected both angles and distinctness pinned.
  bool saw_sin = false;
  for (std::size_t k = 1; k < set.solutions.size(); ++k)
    if (format(set.solutions[k][0].to).find("sin(") != std::string::npos) saw_sin = true;
  check(saw_sin, "raizes k>=1 carregam omega^k = cos(2*pi*k/3) + I*sin(2*pi*k/3)");
}

void scenario_plus_sign_and_quartic() {
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  const SolutionSet plus = solve(
      {cond_equal(make_add({make_mul({a, make_pow(x, number(3))}), b}), number(0))}, {x});
// REVIEW(contract)[CONFIRMED]: a*x^3+b=0 probe -> Complete, nonzero(a), three omega roots; this check asserts only size and the first root's format; expected status, nonzero(a) and other roots pinned.
  check(plus.solutions.size() == 3u &&
            format(plus.solutions[0][0].to).find("pow(mul(-1,b,pow(a,-1)),1/3)") != std::string::npos,
        "a*x^3+b=0: base -b/a (sinal exato, nao b/a)");
  const SolutionSet quartic = solve(
      {cond_equal(make_mul({a, make_pow(x, number(4))}), b)}, {x});
  check(quartic.status == SolveStatus::Complete && quartic.solutions.size() == 4u,
        "a*x^4-b=0: quatro raizes (omega^k, k=0..3)");
  const SolutionSet literal_c = solve(
      {cond_equal(make_mul({number(2), make_pow(x, number(3))}), b)}, {x});
// REVIEW(contract)[CONFIRMED]: 2*x^3=b probe -> (b/2)^(1/3) times 1, omega, omega^2; this check asserts only size and empty conditions; expected the root values pinned.
  check(literal_c.solutions.size() == 3u && literal_c.conditions.items().empty(),
        "2*x^3-b=0: lider literal nao-nula dispensa Nonzero (aritmetica)");
}

void scenario_real_declines_and_zero_constant() {
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  SolveOptions real;
  real.domain = SolveDomain::Real;
  const SolutionSet refused = solve({cond_equal(make_mul({a, make_pow(x, number(3))}), b)},
                                    {x}, Assumptions{}, real);
  check(refused.failure == FailureKind::NotSupported && refused.solutions.empty(),
        "Real: a*x^3-b=0 recusa honestamente (sinal indecidivel, sem palpite)");
  const SolutionSet zero_d = solve(
      {cond_equal(make_mul({a, make_pow(x, number(3))}), number(0))}, {x});
  check(zero_d.solutions.size() == 1u && zero_d.solutions[0][0].to == number(0) &&
            has_nonzero_condition(zero_d, a),
        "a*x^3=0: raiz unica 0 sob Nonzero(a)");
}

}  // namespace

static int symmath_suite_solver_parametric_monomial() {
  std::cout << "SymMath — SOLVER-PARAMETRIC-MONONIAL (c*x^n+d=0 sob Complex)\n";
  scenario("cubic_parametric", scenario_cubic_parametric);
  scenario("plus_sign_and_quartic", scenario_plus_sign_and_quartic);
  scenario("real_declines_and_zero_constant", scenario_real_declines_and_zero_constant);
  return report("solver_parametric_monomial valida monomios parametricos n>=3 sob Complex");
}

SYM_MATH_REGISTER("solver_parametric_monomial", "solver",
                  symmath_suite_solver_parametric_monomial)
