// solver_exp_family — [B3] família de injetividade exp(A)=exp(B) sob Complex.
//
// Pins: diferença cúbica deprimida com p==0 (exp(x³)=exp(1) ⇒ ω^j·(1+2πik)^(1/3), k∈ℤ),
// quadrática (Bhaskara em k) e afim (rede 2πik/c1). A completude é por enumeração da
// rede period·ℤ: k=0 recupera a raiz principal (verificação por substituição exata).
#include "harness.hpp"

#include <symmath/algebra/simplify.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/solver/solve.hpp>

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
}

void scenario_quadratic_affine() {
  const SolutionSet quad = solve(
      std::vector<Expression>{cond_equal(make_fn(FnKind::Exp, {make_pow(X(), number(2))}),
                                         make_fn(FnKind::Exp, {number(1)}))},
      {X()});
  check(quad.status == SolveStatus::Complete && quad.solutions.size() == 2u &&
            has_integer_k(quad),
        "[B3] exp(x²)=exp(1): Bhaskara em k, duas raízes por k");
  const SolutionSet affine = solve(
      std::vector<Expression>{cond_equal(make_fn(FnKind::Exp, {X()}),
                                         make_fn(FnKind::Exp, {number(1)}))},
      {X()});
  check(affine.status == SolveStatus::Complete && affine.solutions.size() == 1u &&
            has_integer_k(affine),
        "[B3] exp(x)=exp(1): rede x=1+2πik");
}

}  // namespace

static int symmath_suite_solver_exp_family() {
  std::cout << "SymMath — SOLVER-EXP-FAMILY (injetividade exp em rede period·ℤ)\n";
  scenario("cubic_p0", scenario_cubic_p0);
  scenario("quadratic_affine", scenario_quadratic_affine);
  return report("solver_exp_family valida as famílias afim/quadrática/cúbica-p0 de exp");
}

SYM_MATH_REGISTER("solver_exp_family", "solver", symmath_suite_solver_exp_family)
