// solver_exp_family — [B3] família de injetividade exp(A)=exp(B) sob Complex.
//
// Pins: diferença cúbica deprimida com p==0 (exp(x³)=exp(1) ⇒ ω^j·(1+2πik)^(1/3), k∈ℤ),
// quadrática (Bhaskara em k) e afim (rede 2πik/c1). A completude é por enumeração da
// rede period·ℤ: k=0 recupera a raiz principal (verificação por substituição exata).
#include "harness.hpp"

#include <symmath/algebra/simplify.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/core/format.hpp>
#include <symmath/solver/solve.hpp>

#include <string>

#include <iostream>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression K() { return symbol("k"); }

bool has_integer_k(const SolutionSet& set) {
  for (const Assumption& a : set.conditions.items()) {
    if (a.kind == PredicateKind::Integer && expr_equal(a.subject, K())) return true;
  }
  return false;
}

void scenario_cubic_p0() {
  const SolutionSet set = solve(
      std::vector<Expression>{cond_equal(make_fn(FnKind::Exp, {make_pow(X(), number(3))}),
                                         make_fn(FnKind::Exp, {number(1)}))},
      {X()});
  check(set.status == SolveStatus::Complete, "[B3] exp(x³)=exp(1) completa sob Complex (rede 2πik)");
  check(set.solutions.size() == 3u, "[B3] cúbica p=0: três geradores ω^j·(1+2πik)^(1/3)");
  check(has_integer_k(set), "[B3] família parametrizada por integer(k)");
  // k=0 ⇒ primeira raiz é 1^(1/3) = 1 (raiz principal, verificação exata).
  const Expression at_k0 = simplify(substitute(set.solutions[0][0].to, {{K(), number(0)}}));
  check(at_k0 == number(1), "[B3] k=0 recupera x=1 em exp(x³)=exp(1)");
  if (set.solutions.size() == 3u) {
    const std::string f1 = format(set.solutions[1][0].to);
    const std::string f2 = format(set.solutions[2][0].to);
    check(set.solutions[1][0].to != set.solutions[0][0].to &&
              set.solutions[2][0].to != set.solutions[0][0].to &&
              set.solutions[1][0].to != set.solutions[2][0].to,
          "[B3] os tres geradores de exp(x³)=exp(1) sao distintos");
    // Geradores j=1,2: omega e omega^2 vezes a raiz cubica principal (fator -1/2 ± sqrt(3)/2·I).
    check(f1.find("pow(3,1/2)") != std::string::npos && f1.find("I") != std::string::npos &&
              f1.find("1/3") != std::string::npos && f1.find("pi") != std::string::npos,
          "[B3] gerador j=1 carrega omega = -1/2 + sqrt(3)/2·I sobre (1+2πik)^(1/3): " + f1);
    check(f2.find("pow(3,1/2)") != std::string::npos && f2.find("I") != std::string::npos &&
              f2.find("1/3") != std::string::npos && f2.find("pi") != std::string::npos,
          "[B3] gerador j=2 carrega omega^2 = -1/2 - sqrt(3)/2·I sobre (1+2πik)^(1/3): " + f2);
    const Expression at_k0_1 = simplify(substitute(set.solutions[1][0].to, {{K(), number(0)}}));
    const Expression at_k0_2 = simplify(substitute(set.solutions[2][0].to, {{K(), number(0)}}));
    check(at_k0_1 != number(1) && at_k0_2 != number(1) && at_k0_1 != at_k0_2,
          "[B3] k=0: os outros dois geradores sao distintos de 1 e entre si (omega, omega^2)");
  }
}

void scenario_quadratic_affine() {
  const SolutionSet quad = solve(
      std::vector<Expression>{cond_equal(make_fn(FnKind::Exp, {make_pow(X(), number(2))}),
                                         make_fn(FnKind::Exp, {number(1)}))},
      {X()});
  check(quad.status == SolveStatus::Complete && quad.solutions.size() == 2u &&
            has_integer_k(quad),
        "[B3] exp(x²)=exp(1): Bhaskara em k, duas raízes por k");
  if (quad.solutions.size() == 2u) {
    int seen_one = 0, seen_minus_one = 0;
    for (const auto& solution : quad.solutions) {
      const Expression at_k0 = simplify(substitute(solution.front().to, {{K(), number(0)}}));
      seen_one += at_k0 == number(1) ? 1 : 0;
      seen_minus_one += at_k0 == number(-1) ? 1 : 0;
      check(at_k0 == number(1) || at_k0 == number(-1),
            "[B3] k=0 em exp(x²)=exp(1) simplifica para 1 ou -1");
    }
    check(seen_one == 1 && seen_minus_one == 1,
          "[B3] k=0 em exp(x²)=exp(1): os dois valores 1 e -1 ocorrem, cada um uma vez");
  }
  const SolutionSet affine = solve(
      std::vector<Expression>{cond_equal(make_fn(FnKind::Exp, {X()}),
                                         make_fn(FnKind::Exp, {number(1)}))},
      {X()});
  check(affine.status == SolveStatus::Complete && affine.solutions.size() == 1u &&
            has_integer_k(affine),
        "[B3] exp(x)=exp(1): rede x=1+2πik");
}

// exp(A)=c (exp_value_route): família completa sob Complex — x=(log(c)-a0+2πik)/a1.
// Medido no fuzz (ex.: exp(7x)=1 saía só x=0 em <unknown> antes da correção).
void scenario_exp_value_family() {
  const SolutionSet seven = solve(
      std::vector<Expression>{cond_equal(make_fn(FnKind::Exp, {make_mul({number(7), X()})}),
                                         number(1))},
      {X()});
  check(seven.status == SolveStatus::Complete && seven.solutions.size() == 1u &&
            has_integer_k(seven),
        "[EXP-VAL] exp(7x)=1: família 2πik/7 completa sob Complex");
  check(simplify(substitute(seven.solutions[0][0].to, {{K(), number(0)}})) == number(0),
        "[EXP-VAL] exp(7x)=1: k=0 recupera x=0");

  const SolutionSet two = solve(
      std::vector<Expression>{cond_equal(make_fn(FnKind::Exp, {X()}), number(2))}, {X()});
  check(two.status == SolveStatus::Complete && has_integer_k(two),
        "[EXP-VAL] exp(x)=2: família log(2)+2πik completa");
  check(expr_equal(simplify(substitute(two.solutions[0][0].to, {{K(), number(0)}})),
                   make_fn(FnKind::Log, {number(2)})),
        "[EXP-VAL] exp(x)=2: k=0 recupera log(2)");

  const SolutionSet affine = solve(
      std::vector<Expression>{
          cond_equal(make_fn(FnKind::Exp, {make_add({make_mul({number(2), X()}), number(1)})}),
                     number(4))},
      {X()});
  check(affine.status == SolveStatus::Complete && affine.solutions.size() == 1u &&
            has_integer_k(affine),
        "[EXP-VAL] exp(2x+1)=4: família completa com intercepto afim");
  if (!affine.solutions.empty()) {
    const Expression expected =
        (make_fn(FnKind::Log, {number(4)}) - number(1)) / number(2);
    check(expr_equal(simplify(substitute(affine.solutions.front().front().to, {{K(), number(0)}})),
                     simplify(expected)),
          "[EXP-VAL] exp(2x+1)=4: k=0 recupera (log(4)-1)/2");
  }
}

// a^x=c (power_value_route): família (log(c)-a0+2πik)/(a1·log(a)) sob Complex.
// Medido no fuzz: 2^x=8 saía só log(8)/log(2) em <unknown> antes da correção.
void scenario_power_value_family() {
  const SolutionSet two_pow = solve(
      std::vector<Expression>{cond_equal(make_pow(number(2), X()), number(8))}, {X()});
  check(two_pow.status == SolveStatus::Complete && has_integer_k(two_pow),
        "[POW-VAL] 2^x=8: família (log(8)+2πik)/log(2) completa sob Complex");
  check(expr_equal(simplify(substitute(two_pow.solutions[0][0].to, {{K(), number(0)}})),
                   make_fn(FnKind::Log, {number(8)}) / make_fn(FnKind::Log, {number(2)})),
        "[POW-VAL] 2^x=8: k=0 recupera log(8)/log(2)");

  const SolutionSet three_pow = solve(
      std::vector<Expression>{cond_equal(make_pow(number(3), make_mul({number(2), X()})), number(9))},
      {X()});
  check(three_pow.status == SolveStatus::Complete && three_pow.solutions.size() == 1u &&
            has_integer_k(three_pow),
        "[POW-VAL] 3^(2x)=9: família completa com expoente afim");
  if (!three_pow.solutions.empty()) {
    const Expression expected = make_fn(FnKind::Log, {number(9)}) /
                                (number(2) * make_fn(FnKind::Log, {number(3)}));
    check(expr_equal(simplify(substitute(three_pow.solutions.front().front().to,
                                         {{K(), number(0)}})),
                     simplify(expected)),
          "[POW-VAL] 3^(2x)=9: k=0 recupera log(9)/(2*log(3)) (= 1)");
  }
}

// Base Euler e (modo canônico escreve exp como e^(...)): constante positiva
// conhecida com log(e)=1 — e^(7x)=1 publica a mesma família de exp(7x)=1.
void scenario_euler_base_family() {
  const SolutionSet set = solve(
      std::vector<Expression>{cond_equal(
          make_pow(constant("e"), make_mul({number(7), X()})), number(1))},
      {X()});
  check(set.status == SolveStatus::Complete && set.solutions.size() == 1u && has_integer_k(set),
        "[EULER] e^(7x)=1: família 2πik/7 completa sob Complex (base e sem hipótese)");
  check(simplify(substitute(set.solutions[0][0].to, {{K(), number(0)}})) == number(0),
        "[EULER] e^(7x)=1: k=0 recupera x=0");
}

}  // namespace

static int symmath_suite_solver_exp_family() {
  std::cout << "SymMath — SOLVER-EXP-FAMILY (injetividade exp em rede period·ℤ)\n";
  scenario("cubic_p0", scenario_cubic_p0);
  scenario("quadratic_affine", scenario_quadratic_affine);
  scenario("exp_value_family", scenario_exp_value_family);
  scenario("power_value_family", scenario_power_value_family);
  scenario("euler_base_family", scenario_euler_base_family);
  return report("solver_exp_family valida as famílias afim/quadrática/cúbica-p0 de exp");
}

SYM_MATH_REGISTER("solver_exp_family", "solver", symmath_suite_solver_exp_family)
