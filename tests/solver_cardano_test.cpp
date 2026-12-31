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
#include "solver/cardano_detail.hpp"  // API interna (solver_detail): pins diretos dos ramos Ferrari/certify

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
  
    
  if (is_kind(e.type(), AtomicNodeType::Constant)) { {
      const std::string name(e.symbol_identity().text());
      if (name == "pi") { out = 3.14159265358979323846; return true; }
      if (name == "e") { out = 2.71828182845904523536; return true; }
      return false;
    }
    
  }
  else if (is_kind(e.type(), AlgebraicNodeType::Add)) { {
      double sum = 0.0;
      for (const auto& a : e.args()) {
        double v;
        if (!eval_trig(a, v)) return false;
        sum += v;
      }
      out = sum;
      return true;
    }
    
  }
  else if (is_kind(e.type(), AlgebraicNodeType::Mul)) { {
      double prod = 1.0;
      for (const auto& a : e.args()) {
        double v;
        if (!eval_trig(a, v)) return false;
        prod *= v;
      }
      out = prod;
      return true;
    }
    
  }
  else if (is_kind(e.type(), AlgebraicNodeType::Pow)) { {
// REVIEW(defect)[LIKELY]: Pow branch reads e.args()[0]/[1] without an arity check (unlike the Fn branch); expected a size==2 guard before indexing.
      double base, exp;
      if (!eval_trig(e.args()[0], base) || !eval_trig(e.args()[1], exp)) return false;
      out = std::pow(base, exp);
      return true;
    }
    
  }
  else if (is_kind(e.type(), FunctionalNodeType::Fn)) { {
      double arg;
      if (e.args().empty() || !eval_trig(e.args()[0], arg)) return false;
      if (e.fn_kind() == FnKind::Cos) { out = std::cos(arg); return true; }
      if (e.fn_kind() == FnKind::ArcCos) { out = std::acos(arg); return true; }
      return false;
    }
    // Fora das formas de Cardano: sem avaliação (false). Rational é tratado
    // antes do switch; aqui entra só para o switch ser exaustivo.
    
  }
  else if (is_any_of(e.type(), NumericNodeType::Rational, NumericNodeType::Complex)) { return false;
  
  }
  return false;
}

void scenario_trig_tres_reais() {
  const Expression cubic =
      make_add({make_pow(X(), number(3)), make_mul({number(-3), X()}), number(1)});
  const SolutionSet set = solve_radicals(cond_equal(cubic, number(0)));
  check(set.failure == FailureKind::None && set.solutions.size() == 3,
        "[CARDANO-TRIG] x³−3x+1 (discriminante > 0) fecha com 3 raízes exatas");
  // Cada raiz avalia para um dos valores 2cos(2kπ/9) (k=1,2,4).
  const double expected[] = {0.3472963553338606, 1.532088886237956, -1.879385241571816};
// REVIEW(contract)[LIKELY]: 'each root near one of expected' passes if a value is returned three times; expected distinctness (each expected value hit exactly once) pinned.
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
  check(trig.status == SolveStatus::Complete && trig.failure == FailureKind::None &&
            trig.solutions.size() == 3 && !trig.solutions.front().front().to.is_null(),
        "[AUTO] x^3-3x+1: 3 raízes trig completas (não rootof)");
  if (trig.solutions.size() == 3) {
    const double expected[] = {0.3472963553338606, 1.532088886237956, -1.879385241571816};
    for (const auto& solution : trig.solutions) {
      const std::string text = format(solution.front().to);
      check(text.find("cos(") != std::string::npos &&
                text.find("arccos(") != std::string::npos &&
                text.find("rootof") == std::string::npos,
            "[AUTO] raiz de x^3-3x+1 e' trig (cos(arccos(...))), nao rootof: " + text);
      double v = 0.0;
      check(eval_trig(solution.front().to, v),
            "[AUTO] raiz trig de x^3-3x+1 avaliada numericamente");
      bool near = false;
      for (double e : expected) near = near || std::fabs(v - e) <= 1e-9;
      check(near, "[AUTO] raiz trig de x^3-3x+1 e um dos 2cos(2k*pi/9)");
    }
    check(format(trig.solutions[0].front().to).find("arccos(-1/2)") != std::string::npos,
          "[AUTO] primeira raiz usa cos(arccos(-1/2)/3): " +
              format(trig.solutions[0].front().to));
  }
  // OneRealRadical sob Complex fecha completo via cubic_roots_one_real (real + par
  // conjugado em radicais de Cardano), sem cair para rootof.
  const SolutionSet one_real = solve(std::vector<Expression>{cond_equal(
                                      make_add({make_pow(X(), number(3)), make_mul({number(-1), X()}), number(-1)}),
                                      number(0))},
                                      std::vector<Expression>{X()}, Assumptions(), auto_opts);
  check(one_real.status == SolveStatus::Complete && one_real.failure == FailureKind::None &&
            one_real.solutions.size() == 3,
        "[AUTO] x^3-x-1: 3 raízes de Cardano completas sob Complex (real + par conjugado)");
  if (one_real.solutions.size() == 3) {
    bool any_rootof = false;
    for (const auto& solution : one_real.solutions)
      any_rootof = any_rootof || format(solution.front().to).find("rootof") != std::string::npos;
    check(!any_rootof, "[AUTO] nenhuma raiz de x^3-x-1 e' rootof (forma fechada radical)");
    check(format(one_real.solutions[0].front().to).find("1/3") != std::string::npos,
          "[AUTO] raiz real de x^3-x-1 e' soma de radicais cubicos: " +
              format(one_real.solutions[0].front().to));
    double v = 0.0;
    check(eval_trig(one_real.solutions[0].front().to, v) &&
              std::fabs(v - 1.324717957244746) <= 1e-9,
          "[AUTO] raiz real de x^3-x-1 avalia para 1.324717957244746");
    check(is_complex_number(one_real.solutions[1].front().to) &&
              is_complex_number(one_real.solutions[2].front().to) &&
              one_real.solutions[1].front().to != one_real.solutions[2].front().to &&
              expr_equal(complex_real_part(one_real.solutions[1].front().to).value_or(Expression()),
                         complex_real_part(one_real.solutions[2].front().to).value_or(Expression())),
          "[AUTO] x^3-x-1: par conjugado complexo (mesma parte real, distintos)");
  }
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

// --- Pins diretos da API interna (solver_detail) -------------------------------------------
// O caminho solve() deflaciona raízes racionais antes de Cardano/Ferrari, por isso
// ramos como cubic_multiple_roots, even_quartic_roots (y racional) e a busca de
// fatoração quadrática só aparecem aqui, com a DensePoly construída à mão.
using solver_detail::DensePoly;

DensePoly poly_int(std::initializer_list<long long> coeffs) {
  DensePoly out;
  for (long long c : coeffs) out.push_back(Rational(c));
  return out;
}

bool has_rational_root(const std::vector<Expression>& roots, long long value) {
  for (const Expression& r : roots)
    if (const auto rat = r.try_rational())
      if (*rat == Rational(value)) return true;
  return false;
}

void scenario_cardano_direct_cubic() {
  check(!solver_detail::depress_cubic(poly_int({1, 2, 3})).has_value(),
        "[DIRECT] depress_cubic grau != 3: nullopt");
  check(!solver_detail::depress_cubic(poly_int({1, 2, 3, 0})).has_value(),
        "[DIRECT] depress_cubic lider zero: nullopt");
  const auto trig = solver_detail::depress_cubic(poly_int({1, -3, 0, 1}));  // x^3-3x+1
  check(trig && trig->shift.is_zero() && trig->p == Rational(-3) && trig->q == Rational(1) &&
            trig->delta == Rational(81),
        "[DIRECT] depress x^3-3x+1: p=-3, q=1, delta=81");
  check(trig && solver_detail::classify_cubic(*trig) == solver_detail::CubicCase::ThreeRealTrig,
        "[DIRECT] delta>0 classifica ThreeRealTrig");
  check(trig && solver_detail::cubic_three_real_roots(*trig).size() == 3,
        "[DIRECT] cubic_three_real_roots devolve 3 raizes");
  const auto one = solver_detail::depress_cubic(poly_int({-2, 0, 0, 1}));  // x^3-2
  check(one && one->delta == Rational(-108) &&
            solver_detail::classify_cubic(*one) == solver_detail::CubicCase::OneRealRadical,
        "[DIRECT] delta<0 classifica OneRealRadical");
  const auto mult = solver_detail::depress_cubic(poly_int({2, -3, 0, 1}));  // (x-1)^2(x+2)
  check(mult && solver_detail::classify_cubic(*mult) == solver_detail::CubicCase::MultipleRational,
        "[DIRECT] delta==0 classifica MultipleRational");
  const std::vector<Expression> mult_roots =
      mult ? solver_detail::cubic_multiple_roots(*mult) : std::vector<Expression>{};
  check(mult_roots.size() == 2 && has_rational_root(mult_roots, -2) &&
            has_rational_root(mult_roots, 1),
        "[DIRECT] cubic_multiple_roots (x-1)^2(x+2): {-2, 1}");
  const auto triple = solver_detail::depress_cubic(poly_int({-1, 3, -3, 1}));  // (x-1)^3
  const std::vector<Expression> triple_roots =
      triple ? solver_detail::cubic_multiple_roots(*triple) : std::vector<Expression>{};
  check(triple_roots.size() == 1 && has_rational_root(triple_roots, 1),
        "[DIRECT] cubic_multiple_roots tripla (x-1)^3: {1}");
  solver_detail::DepressedCubic p_zero{Rational{0}, Rational{0}, Rational{1}, Rational{-27}};
  check(solver_detail::cubic_multiple_roots(p_zero).empty(),
        "[DIRECT] cubic_multiple_roots p=0, q!=0: vazio (sem forma racional)");
  solver_detail::DepressedCubic bad_trig{Rational{0}, Rational{1}, Rational{0}, Rational{1}};
  check(solver_detail::cubic_three_real_roots(bad_trig).empty(),
        "[DIRECT] cubic_three_real_roots p>0: vazio");
  // Cubos perfeitos exatos (incl. negativo) e deslocamento shift != 0.
  solver_detail::DepressedCubic cube8{Rational{1}, Rational{0}, Rational{-8}, Rational{-1728}};
  const auto root8 = solver_detail::cubic_one_real_root(cube8);
  double v8 = 0.0;
  check(root8 && eval_trig(*root8, v8) && std::fabs(v8 - 1.0) <= 1e-12,
        "[DIRECT] cubic_one_real_root t^3-8, shift=1: x=1 (cubo exato 8)");
  solver_detail::DepressedCubic cube_neg{Rational{0}, Rational{0}, Rational{8}, Rational{-1728}};
  const auto root_neg = solver_detail::cubic_one_real_root(cube_neg);
  check(root_neg && root_neg->try_rational() && *root_neg->try_rational() == Rational(-2),
        "[DIRECT] cubic_one_real_root t^3+8: x=-2 (cubo exato -8)");
  // x^3-x-1: radical nao quadrado (23/108) e par conjugado via omega.
  solver_detail::DepressedCubic x3x1{Rational{0}, Rational{-1}, Rational{-1}, Rational{-23}};
  const auto single = solver_detail::cubic_one_real_root(x3x1);
  double v = 0.0;
  check(single && eval_trig(*single, v) && std::fabs(v - 1.324717957244746) <= 1e-9,
        "[DIRECT] cubic_one_real_root x^3-x-1 avalia para 1.324717957244746");
  const auto all = solver_detail::cubic_roots_one_real(x3x1);
  check(all && all->size() == 3 && single && expr_equal((*all)[0], *single) &&
            is_complex_number((*all)[1]) && is_complex_number((*all)[2]),
        "[DIRECT] cubic_roots_one_real x^3-x-1: real + par conjugado");
  check(!solver_detail::cubic_roots_one_real(cube8).has_value(),
        "[DIRECT] cubic_roots_one_real com um lado zero: nullopt");
}

void scenario_probe_rational_root_direct() {
  solver_detail::RationalTriedSet tried;
  const auto zero_root = solver_detail::probe_rational_root(poly_int({0, 1, 0, 1}), tried, 100);
  check(zero_root.root && *zero_root.root == Rational(0),
        "[PROBE] constante zero: raiz 0 imediata");
  const auto capped = solver_detail::probe_rational_root(poly_int({100, 0, 1}), tried, 2);
  check(!capped.root && capped.capped,
        "[PROBE] teto de divisores (limite 2): capped sem raiz");
  solver_detail::RationalTriedSet skip_one;
  skip_one.insert({Rational(1), Rational(1)});
  const auto neg_one = solver_detail::probe_rational_root(poly_int({-1, 0, 1}), skip_one, 100);
  check(neg_one.root && *neg_one.root == Rational(-1),
        "[PROBE] raiz ja tentada (1) pulada: encontra -1");
  solver_detail::RationalTriedSet skip_zero;
  skip_zero.insert({Rational(0), Rational(0)});
  const auto skipped = solver_detail::probe_rational_root(poly_int({0, 1}), skip_zero, 100);
  check(!skipped.root && !skipped.capped, "[PROBE] zero ja tentado: sem raiz, sem capped");
  const auto none = solver_detail::probe_rational_root(poly_int({-2, 0, 0, 1}), tried, 1000);
  check(!none.root && !none.capped, "[PROBE] x^3-2: nenhuma raiz racional, exaustivo");
}

void scenario_even_quartic_direct() {
  check(!solver_detail::is_even_quartic(poly_int({1, 0, 1, 0})) &&
            solver_detail::is_even_quartic(poly_int({4, 0, -5, 0, 1})) &&
            !solver_detail::is_even_quartic(poly_int({1, 1, 0, 0, 1})),
        "[EVEN] is_even_quartic: grau 4, impares nulos");
  check(!solver_detail::even_quartic_roots(poly_int({1, 0, 1}), false).has_value(),
        "[EVEN] even_quartic_roots fora de grau 4: nullopt");
  const auto rac = solver_detail::even_quartic_roots(poly_int({4, 0, -5, 0, 1}), false);
  check(rac && rac->size() == 4 && has_rational_root(*rac, -2) && has_rational_root(*rac, -1) &&
            has_rational_root(*rac, 1) && has_rational_root(*rac, 2),
        "[EVEN] x^4-5x^2+4: {-2,-1,1,2} racionais");
  const auto irrat = solver_detail::even_quartic_roots(poly_int({2, 0, -4, 0, 1}), false);
  check(irrat && irrat->size() == 4,
        "[EVEN] x^4-4x^2+2: 4 raizes via sinal de y=2+-sqrt(2)");
  if (irrat) {
    const double expected[] = {1.847759065022574, -1.847759065022574, 0.7653668647301795,
                               -0.7653668647301795};
    for (const Expression& r : *irrat) {
      double v = 0.0;
      check(eval_trig(r, v), "[EVEN] raiz de x^4-4x^2+2 avaliada");
      bool near = false;
      for (double e : expected) near = near || std::fabs(v - e) <= 1e-9;
      check(near, "[EVEN] raiz e um dos +-sqrt(2+-sqrt(2))");
    }
  }
  const auto zero_y = solver_detail::even_quartic_roots(poly_int({0, 0, -1, 0, 1}), false);
  check(zero_y && zero_y->size() == 3 && has_rational_root(*zero_y, 0) &&
            has_rational_root(*zero_y, 1) && has_rational_root(*zero_y, -1),
        "[EVEN] x^4-x^2 (y=0,1): {0,-1,1}");
  const auto y_rational_nonsquare = solver_detail::even_quartic_roots(poly_int({2, 0, -3, 0, 1}), false);
  check(y_rational_nonsquare && y_rational_nonsquare->size() == 4 &&
            has_rational_root(*y_rational_nonsquare, 1) && has_rational_root(*y_rational_nonsquare, -1),
        "[EVEN] x^4-3x^2+2 (y=1,2): +-1 e +-sqrt(2) via signed_sqrt de y racional nao quadrado");
  if (y_rational_nonsquare) {
    int seen_plus_sqrt2 = 0, seen_minus_sqrt2 = 0;
    for (const Expression& r : *y_rational_nonsquare) {
      double v = 0.0;
      const bool evaluated = eval_trig(r, v);
      seen_plus_sqrt2 += evaluated && std::fabs(v - std::sqrt(2.0)) <= 1e-9 ? 1 : 0;
      seen_minus_sqrt2 += evaluated && std::fabs(v + std::sqrt(2.0)) <= 1e-9 ? 1 : 0;
    }
    check(seen_plus_sqrt2 == 1 && seen_minus_sqrt2 == 1,
          "[EVEN] x^4-3x^2+2: +-sqrt(2) ocorrem, cada um uma vez");
  }
  const auto neg_y = solver_detail::even_quartic_roots(poly_int({-2, 0, 1, 0, 1}), false);
  check(neg_y && neg_y->size() == 4 && has_rational_root(*neg_y, 1) && has_rational_root(*neg_y, -1),
        "[EVEN] x^4+x^2-2 (y=1,-2): +-1 e par imaginario +-i*sqrt(2)");
  const auto double_one = solver_detail::even_quartic_roots(poly_int({1, 0, 2, 0, 1}), true);
  check(double_one && double_one->empty(),
        "[EVEN] x^4+2x^2+1 sob Real: vazio (y=-1 filtrado)");
  const auto double_one_c = solver_detail::even_quartic_roots(poly_int({1, 0, 2, 0, 1}), false);
  check(double_one_c && double_one_c->size() == 2 && is_complex_number((*double_one_c)[0]) &&
            is_complex_number((*double_one_c)[1]),
        "[EVEN] x^4+2x^2+1 sob Complex: par +-i");
  const auto real_neg_irrat = solver_detail::even_quartic_roots(poly_int({-1, 0, -4, 0, 1}), true);
  check(real_neg_irrat && real_neg_irrat->size() == 2,
        "[EVEN] x^4-4x^2-1 sob Real: so y=2+sqrt(5)>0 (sinal provado)");
  if (real_neg_irrat) {
    const double expected = std::sqrt(2.0 + std::sqrt(5.0));
    int seen_plus = 0, seen_minus = 0;
    for (const Expression& r : *real_neg_irrat) {
      double v = 0.0;
      const bool evaluated = eval_trig(r, v);
      seen_plus += evaluated && std::fabs(v - expected) <= 1e-9 ? 1 : 0;
      seen_minus += evaluated && std::fabs(v + expected) <= 1e-9 ? 1 : 0;
    }
    check(seen_plus == 1 && seen_minus == 1,
          "[EVEN] x^4-4x^2-1 sob Real: +sqrt(2+sqrt(5)) e -sqrt(2+sqrt(5)), cada um uma vez");
  }
  const auto x4p1 = solver_detail::even_quartic_roots(poly_int({1, 0, 0, 0, 1}), false);
  check(x4p1 && x4p1->size() == 4 && is_complex_number((*x4p1)[0]),
        "[EVEN] x^4+1: 4 raizes complexas via y=+-i (append_complex_y_roots)");
  check(!solver_detail::even_quartic_roots(poly_int({1, 0, 0, 0, 1}), true).has_value(),
        "[EVEN] x^4+1 sob Real: nullopt (y complexo)");
  const auto non_sq_mod = solver_detail::even_quartic_roots(poly_int({5, 0, -2, 0, 1}), false);
  check(non_sq_mod && non_sq_mod->size() == 4 && is_complex_number((*non_sq_mod)[0]),
        "[EVEN] x^4-2x^2+5: y=1+-2i, mod^2=5 nao quadrado");
}

void scenario_ferrari_direct() {
  check(!solver_detail::ferrari_rational_factorization(poly_int({1, 0, 1}), 100).has_value(),
        "[FERRARI] grau != 4: nullopt");
  check(!solver_detail::ferrari_rational_factorization(poly_int({1, 0, 1, 0, 0}), 100).has_value(),
        "[FERRARI] lider zero: nullopt");
  check(!solver_detail::ferrari_rational_factorization(poly_int({4, 0, -5, 0, 1}), 100).has_value(),
        "[FERRARI] q=0 (biquadratica): nullopt");
  check(!solver_detail::ferrari_rational_factorization(poly_int({1, -3, 0, 0, 1}), 100).has_value(),
        "[FERRARI] resolvente sem raiz racional: nullopt");
  check(!solver_detail::ferrari_rational_factorization(
            DensePoly{Rational(1, 4), Rational(1), Rational(1), Rational(0), Rational(1)}, 100)
             .has_value(),
        "[FERRARI] resolvente com raiz negativa (-1): nullopt");
  check(!solver_detail::ferrari_rational_factorization(
            DensePoly{Rational(1, 2), Rational(2), Rational(0), Rational(0), Rational(1)}, 100)
             .has_value(),
        "[FERRARI] resolvente com raiz nao quadrada (2): nullopt");
  const auto ok = solver_detail::ferrari_rational_factorization(poly_int({-2, 5, -2, -2, 1}), 100);
  check(ok && ok->size() == 4, "[FERRARI] (x^2-3x+2)(x^2+x-1): 4 raizes");
  if (ok) {
    const double expected[] = {1.0, 2.0, 0.618033988749895, -1.618033988749895};
    for (const Expression& r : *ok) {
      double v = 0.0;
      check(eval_trig(r, v), "[FERRARI] raiz avaliada (shift via add_scalar)");
      bool near = false;
      for (double e : expected) near = near || std::fabs(v - e) <= 1e-9;
      check(near, "[FERRARI] raiz e uma de {1, 2, (-1+-sqrt(5))/2}");
    }
  }
}

void scenario_quartic_factor_direct() {
  check(!solver_detail::rational_quartic_factor_roots(poly_int({1, 0, 1}), 100).has_value(),
        "[QFACTOR] grau != 4: nullopt");
  check(!solver_detail::rational_quartic_factor_roots(poly_int({1, 0, 0, 0, 1}), 100).has_value(),
        "[QFACTOR] x^4+1 irredutivel: nullopt");
  const auto ok = solver_detail::rational_quartic_factor_roots(poly_int({-2, 5, -2, -2, 1}), 100);
  check(ok && ok->size() == 4 && has_rational_root(*ok, 1) && has_rational_root(*ok, 2),
        "[QFACTOR] (x^2-3x+2)(x^2+x-1): 4 raizes (fatoracao verificada)");
  const auto equal_consts =
      solver_detail::rational_quartic_factor_roots(poly_int({1, 0, -2, 0, 1}), 100);
  check(equal_consts && equal_consts->size() == 2 && has_rational_root(*equal_consts, 1) &&
            has_rational_root(*equal_consts, -1),
        "[QFACTOR] x^4-2x^2+1 (c==e em find_factor_pair): {-1,1} deduplicado");
  const auto rationals = solver_detail::rational_quartic_factor_roots(
      DensePoly{Rational(-1, 8), Rational(5, 8), Rational(-1, 2), Rational(-1), Rational(1)}, 100);
  bool saw_half = false;
  for (const Expression& r : rationals.value_or(std::vector<Expression>{}))
    if (const auto rat = r.try_rational()) saw_half = saw_half || *rat == Rational(1, 2);
  check(rationals && rationals->size() == 4 && has_rational_root(*rationals, 1) && saw_half,
        "[QFACTOR] coeficientes racionais (escala L): raizes 1, 1/2 e (-1+-sqrt(5))/4");
  const auto factors = solver_detail::rational_quartic_q_factors(poly_int({-2, 5, -2, -2, 1}), 100);
  check(factors && factors->first.size() == 3 && factors->second.size() == 3 &&
            factors->first[2] == Rational(1) && factors->second[2] == Rational(1) &&
            ((factors->first == DensePoly{Rational(2), Rational(-3), Rational(1)} &&
              factors->second == DensePoly{Rational(-1), Rational(1), Rational(1)}) ||
             (factors->second == DensePoly{Rational(2), Rational(-3), Rational(1)} &&
              factors->first == DensePoly{Rational(-1), Rational(1), Rational(1)})),
        "[QFACTOR] q_factors: {x^2-3x+2, x^2+x-1} monicas");
  check(!solver_detail::rational_quartic_q_factors(poly_int({1, 0, 0, 0, 1}), 100).has_value(),
        "[QFACTOR] q_factors irredutivel: nullopt");
}

void scenario_certify_and_dense() {
  check(solver_detail::certify_polynomial_structure(poly_int({1, 0}), 100) ==
            solver_detail::PolyStructure::UnprovenAtThisDegree,
        "[CERTIFY] grau 1: UnprovenAtThisDegree");
  check(solver_detail::certify_polynomial_structure(poly_int({1, 0, 0}), 100) ==
            solver_detail::PolyStructure::UnprovenAtThisDegree,
        "[CERTIFY] lider zero aparado para grau 1: Unproven");
  check(solver_detail::certify_polynomial_structure(poly_int({1, 0, 1}), 100) ==
            solver_detail::PolyStructure::Irreducible,
        "[CERTIFY] x^2+1: Irreducible");
  check(solver_detail::certify_polynomial_structure(poly_int({-2, 0, 0, 1}), 1000) ==
            solver_detail::PolyStructure::Irreducible,
        "[CERTIFY] x^3-2: Irreducible (sem raiz racional)");
  check(solver_detail::certify_polynomial_structure(poly_int({2, -3, 1}), 100) ==
            solver_detail::PolyStructure::HasRationalRoot,
        "[CERTIFY] x^2-3x+2: HasRationalRoot");
  check(solver_detail::certify_polynomial_structure(poly_int({2, 0, 3, 0, 1}), 100) ==
            solver_detail::PolyStructure::HasQuadraticFactor,
        "[CERTIFY] x^4+3x^2+2: HasQuadraticFactor (sem raiz racional)");
  check(solver_detail::certify_polynomial_structure(poly_int({1, 0, 0, 0, 1}), 100) ==
            solver_detail::PolyStructure::Irreducible,
        "[CERTIFY] x^4+1: Irreducible (busca exaustiva sem fator)");
  check(solver_detail::certify_polynomial_structure(poly_int({-2, 0, 0, 0, 0, 1}), 100) ==
            solver_detail::PolyStructure::UnprovenAtThisDegree,
        "[CERTIFY] x^5-2: UnprovenAtThisDegree (Abel-Ruffini)");
  check(solver_detail::certify_polynomial_structure(poly_int({100, 0, 1}), 2) ==
            solver_detail::PolyStructure::Capped,
        "[CERTIFY] teto de divisores: Capped");
  check(expr_equal(solver_detail::dense_to_expression(DensePoly{Rational(5)}, X()), number(5)),
        "[DENSE] dense_to_expression constante: 5");
  check(expr_equal(solver_detail::dense_to_expression(DensePoly{Rational(1), Rational(2)}, X()),
                   make_add({number(1), make_mul({number(2), X()})})),
        "[DENSE] dense_to_expression 1+2x");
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
  scenario("cardano_direct_cubic", scenario_cardano_direct_cubic);
  scenario("probe_rational_root_direct", scenario_probe_rational_root_direct);
  scenario("even_quartic_direct", scenario_even_quartic_direct);
  scenario("ferrari_direct", scenario_ferrari_direct);
  scenario("quartic_factor_direct", scenario_quartic_factor_direct);
  scenario("certify_and_dense", scenario_certify_and_dense);
  return report("solver_cardano valida os ramos trig/múltipla/real de Cardano");
}

SYM_MATH_REGISTER("solver_cardano", "solver", symmath_suite_solver_cardano)
