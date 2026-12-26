// solver_cardano — ramos exatos de cúbica sob ClosedFormPolicy::Radicals
// (cubic_stuck_set em solve.cpp + cardano_detail.cpp). A política DEFAULT é
// RootObjects (rootof), que desvia TODOS os ramos de Cardano — por isso os
// testes existentes (x³−x−1) só cobrem OneRealRadical. Este arquivo cobre os
// ramos Trig (três raízes reais) e MultipleRational, mais a raiz única
// cúbica de x³−2=0. Valores auditados: raízes de x³−3x+1 são
// 2cos(4π/9)≈0.3473, 2cos(2π/9)≈1.5321, 2cos(8π/9)≈−1.8794.
#include "harness.hpp"

#include <cmath>
#include <symmath/core/expression.hpp>
#include "symmath/core/format.hpp"
#include "symmath/numeric/value.hpp"
#include "symmath/solver/solve.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

SolutionSet solve_radicals(const Expression& eq) {
  SolveOptions opts;
  opts.closed_form = ClosedFormPolicy::Radicals;
  return solve(std::vector<Expression>{eq}, std::vector<Expression>{X()}, Assumptions(), opts);
}

std::vector<Expression> radical_roots(const Expression& eq) {
  const SolutionSet set = solve_radicals(eq);
  std::vector<Expression> roots;
  for (const auto& sol : set.solutions)
    for (const auto& r : sol) roots.push_back(r.to);
  return roots;
}

// Avaliador mínimo para as formas trig de Cardano (2·cos(arccos(-1/2)/3 + k·2π/3)):
// Rational, Add, Mul, Pow racional e Fn cos/arccos. n_value é só para trajetórias em Q.
bool eval_trig(const Expression& e, double& out) {
  if (const auto rat = e.try_rational()) {
    // Formas de Cardano usam racionais pequenos: conversão via long long.
    if (!rat->numerator().fits_long_long() || !rat->denominator().fits_long_long()) return false;
    const double den = static_cast<double>(rat->denominator().to_long_long());
    if (den == 0.0) return false;
    out = static_cast<double>(rat->numerator().to_long_long()) / den;
    return true;
  }
  switch (e.type()) {
    case NodeType::Constant: {
      const std::string name(e.symbol_identity().text());
      if (name == "pi") { out = 3.14159265358979323846; return true; }
      if (name == "e") { out = 2.71828182845904523536; return true; }
      return false;
    }
    case NodeType::Add: {
      double sum = 0.0;
      for (const auto& a : e.args()) {
        double v;
        if (!eval_trig(a, v)) return false;
        sum += v;
      }
      out = sum;
      return true;
    }
    case NodeType::Mul: {
      double prod = 1.0;
      for (const auto& a : e.args()) {
        double v;
        if (!eval_trig(a, v)) return false;
        prod *= v;
      }
      out = prod;
      return true;
    }
    case NodeType::Pow: {
      double base, exp;
      if (!eval_trig(e.args()[0], base) || !eval_trig(e.args()[1], exp)) return false;
      out = std::pow(base, exp);
      return true;
    }
    case NodeType::Fn: {
      double arg;
      if (e.args().empty() || !eval_trig(e.args()[0], arg)) return false;
      if (e.fn_kind() == FnKind::Cos) { out = std::cos(arg); return true; }
      if (e.fn_kind() == FnKind::ArcCos) { out = std::acos(arg); return true; }
      return false;
    }
    // Fora das formas de Cardano: sem avaliação (false). Rational é tratado
    // antes do switch; aqui entra só para o switch ser exaustivo.
    case NodeType::Rational:
    case NodeType::Symbol:
    case NodeType::Numeric:
    case NodeType::Lambda:
    case NodeType::Apply:
    case NodeType::Hold:
    case NodeType::List:
    case NodeType::Derivative:
    case NodeType::Extended:
    case NodeType::Piecewise:
    case NodeType::Inactive:
    case NodeType::RootOf:
    case NodeType::Complex:
    default: return false;
  }
}

void scenario_trig_tres_reais() {
  const Expression cubic =
      make_add({make_pow(X(), number(3)), make_mul({number(-3), X()}), number(1)});
  const SolutionSet set = solve_radicals(cond_equal(cubic, number(0)));
  check(set.failure == FailureKind::None && set.solutions.size() == 3,
        "[CARDANO-TRIG] x³−3x+1 (discriminante > 0) fecha com 3 raízes exatas");
  // Cada raiz avalia para um dos valores 2cos(2kπ/9) (k=1,2,4).
  const double expected[] = {0.3472963553338606, 1.532088886237956, -1.879385241571816};
  for (const auto& sol : set.solutions) {
    for (const auto& r : sol) {
      double v = 0.0;
      check(eval_trig(r.to, v), "[CARDANO-TRIG] raiz trig avaliada numericamente");
      bool near = false;
      for (double e : expected) near = near || std::fabs(v - e) <= 1e-9;
      check(near, "[CARDANO-TRIG] raiz trig é um dos 2cos(2kπ/9)");
    }
  }
}

void scenario_multipla_racional() {
  const Expression cubic = make_mul({make_pow(make_add({X(), number(-1)}), number(2)),
                                     make_add({X(), number(2)})});
  const std::vector<Expression> roots = radical_roots(cond_equal(cubic, number(0)));
  check(roots.size() == 2, "[CARDANO-MULT] (x−1)²(x+2)=0 devolve 2 valores distintos");
  bool saw_neg2 = false, saw_1 = false;
  for (const auto& r : roots) {
    if (const auto rat = r.try_rational()) {
      saw_neg2 = saw_neg2 || *rat == Rational(-2);
      saw_1 = saw_1 || *rat == Rational(1);
    }
  }
  check(saw_neg2 && saw_1, "[CARDANO-MULT] raízes −2 e 1 (raiz dupla colapsada)");
}

void scenario_raiz_unica_cubica() {
  const std::vector<Expression> roots =
      radical_roots(cond_equal(make_add({make_pow(X(), number(3)), number(-2)}), number(0)));
  check(roots.size() == 1, "[CARDANO-REAL] x³−2=0 devolve a raiz real única");
  if (roots.size() == 1) {
    double v = 0.0;
    check(eval_trig(roots.front(), v) && std::fabs(v - std::cbrt(2.0)) <= 1e-12,
          "[CARDANO-REAL] raiz de x³−2 avalia para 2^(1/3)");
  }
}

void scenario_auto_roteador() {
  // Auto: forma fechada completa quando existe; rootof completo como fallback.
  SolveOptions auto_opts; auto_opts.closed_form = ClosedFormPolicy::Auto;
  const SolutionSet trig = solve(std::vector<Expression>{cond_equal(
                                 make_add({make_pow(X(), number(3)), make_mul({number(-3), X()}), number(1)}),
                                 number(0))},
                                 std::vector<Expression>{X()}, Assumptions(), auto_opts);
  check(trig.status == SolveStatus::Complete && trig.solutions.size() == 3 &&
            !trig.solutions.front().front().to.is_null(),
        "[AUTO] x^3-3x+1: 3 raízes trig completas (não rootof)");
  // OneRealRadical sob Complex é parcial: Auto cai para rootof COMPLETO.
  const SolutionSet one_real = solve(std::vector<Expression>{cond_equal(
                                      make_add({make_pow(X(), number(3)), make_mul({number(-1), X()}), number(-1)}),
                                      number(0))},
                                      std::vector<Expression>{X()}, Assumptions(), auto_opts);
  check(one_real.status == SolveStatus::Complete && one_real.solutions.size() == 3,
        "[AUTO] x^3-x-1: parcial radical perde para enumeração rootof completa");
  // Grau >= 5: sem fechado, Auto enumera rootof (Radicals recusaria).
  const SolutionSet quintic = solve(std::vector<Expression>{cond_equal(
                                        make_add({make_pow(X(), number(5)), number(-2)}), number(0))},
                                        std::vector<Expression>{X()}, Assumptions(), auto_opts);
  check(quintic.status == SolveStatus::Complete && quintic.solutions.size() == 5,
        "[AUTO] x^5-2: 5 rootof completos (fallback Abel-Ruffini)");
  check(std::string(closed_form_policy_name(ClosedFormPolicy::Auto)) == "auto", "[AUTO] nome diagnosticável");
}

void scenario_quartica_biquadratica_irracional() {
  // x^4-4x^2+2: resolvente com y = 2±√2 (irracional) — decide_radical_sign
  // classifica o sinal de y antes de publicar ±√y. Raízes auditadas:
  // ±√(2±√2) ≈ ±1.8478, ±0.7654.
  const Expression poly =
      make_add({make_pow(X(), number(4)), make_mul({number(-4), make_pow(X(), number(2))}), number(2)});
  const SolutionSet set = solve_radicals(cond_equal(poly, number(0)));
  check(set.failure == FailureKind::None && set.solutions.size() == 4,
        "[QUARTIC-BIQUAD] x^4-4x^2+2 fecha com 4 raízes via resolvente irracional");
  const double expected[] = {1.847759065022574, -1.847759065022574, 0.7653668647301795,
                             -0.7653668647301795};
  for (const auto& sol : set.solutions) {
    for (const auto& r : sol) {
      double v = 0.0;
      check(eval_trig(r.to, v), "[QUARTIC-BIQUAD] raiz quártica avaliada numericamente");
      bool near = false;
      for (double e : expected) near = near || std::fabs(v - e) <= 1e-9;
      check(near, "[QUARTIC-BIQUAD] raiz é um dos ±√(2±√2)");
    }
  }
}

void scenario_quartica_biquadratica_racional() {
  // x^4-5x^2+4 = (x^2-1)(x^2-4): resolvente com y racional (1 e 4).
  const Expression poly =
      make_add({make_pow(X(), number(4)), make_mul({number(-5), make_pow(X(), number(2))}), number(4)});
  const std::vector<Expression> roots = radical_roots(cond_equal(poly, number(0)));
  check(roots.size() == 4, "[QUARTIC-BIQUAD-RAC] x^4-5x^2+4 devolve 4 raízes");
  int count = 0;
  for (const auto& r : roots) {
    if (const auto rat = r.try_rational())
      count += (*rat == Rational(-2) || *rat == Rational(-1) || *rat == Rational(1) ||
                *rat == Rational(2))
                   ? 1
                   : 0;
  }
  check(count == 4, "[QUARTIC-BIQUAD-RAC] raízes −2, −1, 1, 2 exatas");
}

}  // namespace

static int symmath_suite_solver_cardano() {
  std::cout << "SymMath — SOLVER-CARDANO (ramos exatos de cúbica Radicals)\n";
  scenario("trig_tres_reais", scenario_trig_tres_reais);
  scenario("multipla_racional", scenario_multipla_racional);
  scenario("raiz_unica_cubica", scenario_raiz_unica_cubica);
  scenario("auto_roteador", scenario_auto_roteador);
  scenario("quartica_biquadratica_irracional", scenario_quartica_biquadratica_irracional);
  scenario("quartica_biquadratica_racional", scenario_quartica_biquadratica_racional);
  return report("solver_cardano valida os ramos trig/múltipla/real de Cardano");
}

SYM_MATH_REGISTER("solver_cardano", "solver", symmath_suite_solver_cardano)
