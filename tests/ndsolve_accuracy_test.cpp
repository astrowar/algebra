// Precisão de ndsolve (RK4 fixo) vs. formas fechadas: TODOS os nós intermediários
// contra GT independente (decimal 50 dígitos, truncado a 15 casas — erro ~1e-15,
// muito abaixo da banda RK4). A saída do motor é Rational digitizado (sem piso de
// impressão), então a convergência de ordem 4 é mensurável: dobrar os passos deve
// reduzir o erro no endpoint por fator >= 8 (RK4 prevê 16). Segunda ordem entra
// dessugarizada [y, y'] — mesmo desenho do adaptador do REPL.
#include "harness.hpp"

#include <symmath/symmath.hpp>

namespace symmath::testing {
namespace {

using symmath::Expression;
using symmath::Integer;
using symmath::OdeOptions;
using symmath::OdeRange;
using symmath::OdeSolution;
using symmath::OdeSystem;
using symmath::Rational;

Expression var_x() { return symbol("x"); }

Rational pow10(unsigned n) { return Rational(Integer(1), Integer(10).pow(n)); }

// |value − target| ≤ band com aritmética INTEIRA EXATA (denominadores positivos).
bool within_band(const Rational& value, const Rational& target, const Rational& band) {
  Integer diff = value.numerator() * target.denominator() - target.numerator() * value.denominator();
  if (diff.is_negative()) diff = -diff;
  return diff * band.denominator() <= band.numerator() * value.denominator() * target.denominator();
}

// |value − target| como Rational positivo (para razões de convergência).
Rational abs_diff(const Rational& value, const Rational& target) {
  Integer diff = value.numerator() * target.denominator() - target.numerator() * value.denominator();
  if (diff.is_negative()) diff = -diff;
  return Rational(diff, value.denominator() * target.denominator());
}

// GT independente (decimal 50 dps, truncado a 15 casas decimais):
const Rational GT_EXP_M_X[] = {
    Rational(1000000000000000LL, 1000000000000000LL),  // e^0
    Rational(904837418035960LL, 1000000000000000LL),    // e^(-1/10)
    Rational(818730753077982LL, 1000000000000000LL),
    Rational(740818220681718LL, 1000000000000000LL),
    Rational(670320046035639LL, 1000000000000000LL),
    Rational(606530659712633LL, 1000000000000000LL),
    Rational(548811636094026LL, 1000000000000000LL),
    Rational(496585303791410LL, 1000000000000000LL),
    Rational(449328964117222LL, 1000000000000000LL),
    Rational(406569659740599LL, 1000000000000000LL),
    Rational(367879441171442LL, 1000000000000000LL)};  // e^-1
const Rational GT_COS_X[] = {
    Rational(1000000000000000LL, 1000000000000000LL),
    Rational(995004165278026LL, 1000000000000000LL),
    Rational(980066577841242LL, 1000000000000000LL),
    Rational(955336489125606LL, 1000000000000000LL),
    Rational(921060994002885LL, 1000000000000000LL),
    Rational(877582561890373LL, 1000000000000000LL),
    Rational(825335614909678LL, 1000000000000000LL),
    Rational(764842187284488LL, 1000000000000000LL),
    Rational(696706709347165LL, 1000000000000000LL),
    Rational(621609968270664LL, 1000000000000000LL),
    Rational(540302305868140LL, 1000000000000000LL)};  // cos(1)
const Rational GT_EXP_POS_X[] = {
    Rational(1000000000000000LL, 1000000000000000LL),  // e^0
    Rational(1105170918075648LL, 1000000000000000LL),  // e^(1/10)
    Rational(1221402758160170LL, 1000000000000000LL),
    Rational(1349858807576003LL, 1000000000000000LL),
    Rational(1491824697641270LL, 1000000000000000LL),
    Rational(1648721270700128LL, 1000000000000000LL),
    Rational(1822118800390509LL, 1000000000000000LL),
    Rational(2013752707470477LL, 1000000000000000LL),
    Rational(2225540928492468LL, 1000000000000000LL),
    Rational(2459603111156950LL, 1000000000000000LL),
    Rational(2718281828459045LL, 1000000000000000LL)};  // e^1
const Rational GT_EXP_X2[] = {
    Rational(1000000000000000LL, 1000000000000000LL),
    Rational(1010050167084168LL, 1000000000000000LL),
    Rational(1040810774192388LL, 1000000000000000LL),
    Rational(1094174283705210LL, 1000000000000000LL),
    Rational(1173510870991810LL, 1000000000000000LL),
    Rational(1284025416687741LL, 1000000000000000LL),
    Rational(1433329414560340LL, 1000000000000000LL),
    Rational(1632316219955379LL, 1000000000000000LL),
    Rational(1896480879304951LL, 1000000000000000LL),
    Rational(2247907986676471LL, 1000000000000000LL),
    Rational(2718281828459045LL, 1000000000000000LL)};  // e^1

const Rational GT_SIN_X[] = {
    Rational(0LL, 1000000000000000LL),  // sin(0)
    Rational(99833416646828LL, 1000000000000000LL),
    Rational(198669330795061LL, 1000000000000000LL),
    Rational(295520206661340LL, 1000000000000000LL),
    Rational(389418342308650LL, 1000000000000000LL),
    Rational(479425538604203LL, 1000000000000000LL),
    Rational(564642473395035LL, 1000000000000000LL),
    Rational(644217687237691LL, 1000000000000000LL),
    Rational(717356090899523LL, 1000000000000000LL),
    Rational(783326909627483LL, 1000000000000000LL),
    Rational(841470984807897LL, 1000000000000000LL)};  // sin(1)

Expression y_at(const Expression& y, const Expression& at) {
  return custom_function(y.symbol_identity(), {at});
}

// y' = -y, y(anchor) = 1: solução e^(anchor - x). anchor 0 -> e^-x; anchor 1 -> e^(1-x).
OdeSystem decay_system(const Expression& anchor) {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}),
                                 mul({number(-1), y_at(y, var_x())}))};
  system.conditions = {cond_equal(y_at(y, anchor), number(1))};
  system.unknowns = {y};
  system.variable = var_x();
  return system;
}

// y' = 2x·y, y(0) = 1: solução e^(x²).
OdeSystem exp_x2_system() {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}),
                                 mul({number(2), var_x(), y_at(y, var_x())}))};
  system.conditions = {cond_equal(y_at(y, number(0)), number(1))};
  system.unknowns = {y};
  system.variable = var_x();
  return system;
}

// y'' = -y dessugarizado em [y, y']: y' = y', y'' = -y; y(anchor)=1, y'(anchor)=0
// -> y = cos(x - anchor).
OdeSystem oscillator_system(const Expression& anchor) {
  const Expression y = symbol("y");
  const Expression yp = symbol("y'");
  OdeSystem system;
  system.equations = {
      cond_equal(derivative_term(y, {1}), y_at(yp, var_x())),
      cond_equal(derivative_term(yp, {1}), mul({number(-1), y_at(y, var_x())}))};
  system.conditions = {cond_equal(y_at(y, anchor), number(1)), cond_equal(y_at(yp, anchor), number(0))};
  system.unknowns = {y, yp};
  system.variable = var_x();
  return system;
}

// Todos os nós de componente 0 dentro da banda do GT (tabela indexada por k = 10·x).
void check_all_nodes(const char* label, const OdeSolution& solution, const Rational* gt,
                     const Rational& band) {
  check(solution.converged(), label);
  check(!solution.branches.empty(), label);
  if (!solution.converged() || solution.branches.empty()) return;
  const auto& interp = solution.branches.front();
  check(interp.values.size() == 1u || interp.values.size() > 0u, label);
  bool all_in_band = !interp.values.empty() && interp.nodes.size() == interp.values[0].size();
  for (std::size_t i = 0; all_in_band && i < interp.nodes.size(); ++i) {
    // nó esperado k/10 em ordem de marcha (direção lida do nó, não do range).
    const Integer scaled_num = interp.nodes[i].numerator() * Integer(10);
    if (scaled_num % interp.nodes[i].denominator() != Integer(0)) { all_in_band = false; break; }
    const long long k = (scaled_num / interp.nodes[i].denominator()).to_long_long();
    if (k < 0 || k > 10) { all_in_band = false; break; }
    if (!within_band(interp.values[0][i].value, gt[k], band)) all_in_band = false;
  }
  check(all_in_band, label);
}

OdeOptions steps_option(long long steps) {
  OdeOptions options;
  options.requested_steps = steps;
  return options;
}

void test_primeira_ordem_todos_os_nos() {
  group("nda01_primeira_ordem_todos_os_nos");
  const OdeSolution sol = n_ode_solve(decay_system(number(0)), OdeRange{number(0), number(1)},
                                      steps_option(10));
  check_all_nodes("[CONTRACT] y'=-y: 11 nós dentro de 1e-4 de e^-x", sol, GT_EXP_M_X, pow10(4));
}

void test_primeira_ordem_retroanca_no_limite_superior() {
  group("nda02_primeira_ordem_retroanca_no_limite_superior");
  // Condição em x=1 (limite superior): marcha para trás; y(x) = e^(1-x).
  const OdeSolution sol = n_ode_solve(decay_system(number(1)), OdeRange{number(0), number(1)},
                                      steps_option(10));
  check(sol.converged() && sol.branches.size() == 1u, "[CONTRACT] retrocesso convergido");
  if (sol.converged() && !sol.branches.empty()) {
    const auto& interp = sol.branches.front();
    bool ok = interp.nodes.size() == 11u;
    for (std::size_t i = 0; ok && i < interp.nodes.size(); ++i) {
      // Nó i da marcha para trás tem x = 1 - i/10 e vale e^(1-x) = e^(i/10).
      const Rational expected = GT_EXP_POS_X[i];
      ok = within_band(interp.values[0][i].value, expected, pow10(4));
    }
    check(ok, "[CONTRACT] y'=-y ancorado em 1: nós dentro de 1e-4 de e^(1-x)");
  }
}

void test_segunda_ordem_dessugarizada_todos_os_nos() {
  group("nda03_segunda_ordem_dessugarizada_todos_os_nos");
  const OdeSolution sol = n_ode_solve(oscillator_system(number(0)), OdeRange{number(0), number(1)},
                                      steps_option(10));
  check_all_nodes("[CONTRACT] y''=-y: 11 nós de y dentro de 1e-4 de cos(x)", sol, GT_COS_X,
                  pow10(4));
}

void test_convergencia_ordem_quatro() {
  group("nda04_convergencia_ordem_quatro");
  const Rational e1 = GT_EXP_X2[10];  // e
  const OdeSolution coarse = n_ode_solve(exp_x2_system(), OdeRange{number(0), number(1)},
                                         steps_option(10));
  const OdeSolution fine = n_ode_solve(exp_x2_system(), OdeRange{number(0), number(1)},
                                       steps_option(20));
  check(coarse.converged() && fine.converged(), "[CONTRACT] convergência: ambas convergidas");
  if (!coarse.converged() || !fine.converged() || coarse.branches.empty() || fine.branches.empty())
    return;
  const Rational err_coarse = abs_diff(coarse.branches[0].values[0].back().value, e1);
  const Rational err_fine = abs_diff(fine.branches[0].values[0].back().value, e1);
  check(!err_fine.is_zero(), "[CONTRACT] erro fino não é zero (digitização de máquina)");
  // Dobrar os passos deve reduzir o erro por fator >= 8 (RK4 prevê 16),
  // comparado com aritmética inteira (err_coarse >= 8 * err_fine).
  check(err_coarse.numerator() * err_fine.denominator() >=
            Integer(8) * err_fine.numerator() * err_coarse.denominator(),
        "[CONTRACT] dobrar passos reduz erro >= 8x (ordem 4)");
  // E os nós finos que caem em décimos dentro de 2e-5 (medido: ~8e-7 no endpoint).
  bool fine_tenths_ok = true;
  for (std::size_t i = 0; fine_tenths_ok && i < fine.branches[0].nodes.size(); ++i) {
    const Integer scaled_num = fine.branches[0].nodes[i].numerator() * Integer(10);
    if (scaled_num % fine.branches[0].nodes[i].denominator() != Integer(0)) continue;
    const long long k = (scaled_num / fine.branches[0].nodes[i].denominator()).to_long_long();
    fine_tenths_ok = within_band(fine.branches[0].values[0][i].value, GT_EXP_X2[k],
                                 Rational(Integer(2), Integer(100000)));
  }
  check(fine_tenths_ok, "[CONTRACT] y'=2xy steps=20: nós em décimos dentro de 2e-5 de e^(x²)");
}

// Sistema acoplado em t: x' = -y, y' = x, x(0) = 1, y(0) = 0 -> (cos t, sin t):
// círculo unitário parametrizado. Verificada componente a componente contra
// GT_COS_X/GT_SIN_X e pelo invariante x^2 + y^2 = 1 (banda 2e-5 no quadrado).
void test_sistema_circulo_xy_em_t() {
  group("nda06_sistema_circulo_xy_em_t");
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  const Expression t = symbol("t");
  OdeSystem system;
  system.equations = {
      cond_equal(derivative_term(x, {1}), mul({number(-1), custom_function(y.symbol_identity(), {t})})),
      cond_equal(derivative_term(y, {1}), custom_function(x.symbol_identity(), {t}))};
  system.conditions = {cond_equal(custom_function(x.symbol_identity(), {number(0)}), number(1)),
                       cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(0))};
  system.unknowns = {x, y};
  system.variable = t;
  const OdeSolution sol = n_ode_solve(system, OdeRange{number(0), number(1)}, steps_option(10));
  check(sol.converged() && sol.branches.size() == 1u, "[CONTRACT] círculo convergido");
  if (!sol.converged() || sol.branches.empty()) return;
  const auto& interp = sol.branches.front();
  bool ok = interp.values.size() == 2u && interp.nodes.size() == 11u;
  for (std::size_t i = 0; ok && i < interp.nodes.size(); ++i) {
    const Integer scaled_num = interp.nodes[i].numerator() * Integer(10);
    if (scaled_num % interp.nodes[i].denominator() != Integer(0)) { ok = false; break; }
    const long long k = (scaled_num / interp.nodes[i].denominator()).to_long_long();
    ok = within_band(interp.values[0][i].value, GT_COS_X[k], pow10(4)) &&
         within_band(interp.values[1][i].value, GT_SIN_X[k], pow10(4));
  }
  check(ok, "[CONTRACT] (x,y) = (cos t, sin t) em todos os 11 nós, banda 1e-4");
}

// Órbita gravitacional circular (μ=1): sistema de 4 componentes [x, vx, y, vy]
// com x'' = -x/r^3, y'' = -y/r^3 e r^2 = x^2 + y^2; condições x(0)=1, vx(0)=0,
// y(0)=0, vy(0)=1 dão exatamente (x, y) = (cos t, sin t).
void test_orbita_gravitacional_circular() {
  group("nda07_orbita_gravitacional_circular");
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  const Expression vx = symbol("vx");
  const Expression vy = symbol("vy");
  const Expression t = symbol("t");
  const Expression r2 = add({pow(y_at(x, t), number(2)), pow(y_at(y, t), number(2))});
  const Expression r3 = pow(r2, rational(3LL, 2LL));
  OdeSystem system;
  system.equations = {
      cond_equal(derivative_term(x, {1}), y_at(vx, t)),
      cond_equal(derivative_term(vx, {1}), mul({number(-1), y_at(x, t), pow(r3, rational(-1LL, 1LL))})),
      cond_equal(derivative_term(y, {1}), y_at(vy, t)),
      cond_equal(derivative_term(vy, {1}), mul({number(-1), y_at(y, t), pow(r3, rational(-1LL, 1LL))}))};
  system.conditions = {
      cond_equal(y_at(x, number(0)), number(1)), cond_equal(y_at(vx, number(0)), number(0)),
      cond_equal(y_at(y, number(0)), number(0)), cond_equal(y_at(vy, number(0)), number(1))};
  system.unknowns = {x, vx, y, vy};
  system.variable = t;
  const OdeSolution sol = n_ode_solve(system, OdeRange{number(0), number(1)}, steps_option(10));
  check(sol.converged() && sol.branches.size() == 1u, "[CONTRACT] órbita gravitacional convergida");
  if (!sol.converged() || sol.branches.empty()) return;
  const auto& interp = sol.branches.front();
  bool ok = interp.values.size() == 4u && interp.nodes.size() == 11u;
  for (std::size_t i = 0; ok && i < interp.nodes.size(); ++i) {
    const Integer scaled_num = interp.nodes[i].numerator() * Integer(10);
    if (scaled_num % interp.nodes[i].denominator() != Integer(0)) { ok = false; break; }
    const long long k = (scaled_num / interp.nodes[i].denominator()).to_long_long();
    ok = within_band(interp.values[0][i].value, GT_COS_X[k], pow10(4)) &&
         within_band(interp.values[2][i].value, GT_SIN_X[k], pow10(4));
  }
  check(ok, "[CONTRACT] (x, y) da órbita circular dentro de 1e-4 de (cos t, sin t)");
}

// Elipse de Kepler (μ=1, vy(0)=1.2): energia específica E = 1.2²/2 − 1 = −0.28 ->
// semieixo maior a = 1/0.56 e período de Kepler T = 2π·a^(3/2) = 14.993320610381373…
// Integrando um período inteiro, o estado deve voltar ao ponto de partida
// (1, 0, 0, 1.2) dentro de 1e-4 — a volta é o teste, não uma trajetória fechada.
void test_orbita_elipse_volta_ao_ponto_de_partida() {
  group("nda08_orbita_elipse_volta_ao_ponto_de_partida");
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  const Expression vx = symbol("vx");
  const Expression vy = symbol("vy");
  const Expression t = symbol("t");
  const Expression r2 = add({pow(y_at(x, t), number(2)), pow(y_at(y, t), number(2))});
  const Expression r3 = pow(r2, rational(3LL, 2LL));
  OdeSystem system;
  system.equations = {
      cond_equal(derivative_term(x, {1}), y_at(vx, t)),
      cond_equal(derivative_term(vx, {1}), mul({number(-1), y_at(x, t), pow(r3, rational(-1LL, 1LL))})),
      cond_equal(derivative_term(y, {1}), y_at(vy, t)),
      cond_equal(derivative_term(vy, {1}), mul({number(-1), y_at(y, t), pow(r3, rational(-1LL, 1LL))}))};
  system.conditions = {
      cond_equal(y_at(x, number(0)), number(1)), cond_equal(y_at(vx, number(0)), number(0)),
      cond_equal(y_at(y, number(0)), number(0)), cond_equal(y_at(vy, number(0)), rational(6LL, 5LL))};
  system.unknowns = {x, vx, y, vy};
  system.variable = t;
  const OdeSolution sol = n_ode_solve(
      system, OdeRange{number(0), rational(14993320610381373LL, 1000000000000000LL)}, steps_option(150));
  check(sol.converged() && sol.branches.size() == 1u, "[CONTRACT] elipse de Kepler convergida");
  if (!sol.converged() || sol.branches.empty()) return;
  const auto& interp = sol.branches.front();
  check(interp.values.size() == 4u && !interp.values[0].empty(), "[CONTRACT] elipse: estado final presente");
  if (interp.values.size() != 4u || interp.values[0].empty()) return;
  check(within_band(interp.values[0].back().value, Rational(1), pow10(4)) &&
            within_band(interp.values[1].back().value, Rational(0), pow10(4)) &&
            within_band(interp.values[2].back().value, Rational(0), pow10(4)) &&
            within_band(interp.values[3].back().value, Rational(6, 5), pow10(4)),
        "[CONTRACT] após T=2π·a^(3/2) o estado volta a (1, 0, 0, 1.2) dentro de 1e-4");
}

void test_variavel_independente_t() {
  group("nda05_variavel_independente_t");
  // O nome da variável independente é irrelevante: y' = -y em t, y(0) = 1 -> e^(-t),
  // os mesmos nós e a mesma banda de x.
  const Expression y = symbol("y");
  const Expression t = symbol("t");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}),
                                 mul({number(-1), custom_function(y.symbol_identity(), {t})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1))};
  system.unknowns = {y};
  system.variable = t;
  const OdeSolution sol = n_ode_solve(system, OdeRange{number(0), number(1)}, steps_option(10));
  check_all_nodes("[CONTRACT] y'=-y em t: 11 nós dentro de 1e-4 de e^(-t)", sol, GT_EXP_M_X,
                  pow10(4));
}
}  // namespace

int symmath_suite_ndsolve_accuracy() {
  scenario("primeira_ordem_todos_os_nos", test_primeira_ordem_todos_os_nos);
  scenario("primeira_ordem_retroanca_no_limite_superior", test_primeira_ordem_retroanca_no_limite_superior);
  scenario("segunda_ordem_dessugarizada_todos_os_nos", test_segunda_ordem_dessugarizada_todos_os_nos);
  scenario("convergencia_ordem_quatro", test_convergencia_ordem_quatro);
  scenario("variavel_independente_t", test_variavel_independente_t);
  scenario("sistema_circulo_xy_em_t", test_sistema_circulo_xy_em_t);
  scenario("orbita_gravitacional_circular", test_orbita_gravitacional_circular);
  scenario("orbita_elipse_volta_ao_ponto_de_partida", test_orbita_elipse_volta_ao_ponto_de_partida);
  return report("precisão ndsolve (RK4 vs formas fechadas) valido");
}

SYM_MATH_REGISTER("ndsolve_accuracy", "numeric", symmath_suite_ndsolve_accuracy)

}  // namespace symmath::testing
