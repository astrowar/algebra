// Paridade NDSolve-parity: tolerâncias NOMEADAS (AccuracyGoal/PrecisionGoal ≡ goals.*) alimentando
// o controlador adaptativo + rótulos de trajetória (origin/witness append-only em OdeSolution).
// Alvo de referência: docs/reference/ndsolve_spec.md (spec colada pelo dono) + matriz medida em
// docs/reference/gap_ode_ndsolve.md. GT dos casos medidos calculado INDEPENDENTEMENTE do produto
// (mpmath 40 dígitos / séries à mão) — comparação SEMPRE numérica dentro das bandas rotuladas,
// jamais textual. Disciplina: defaults byte-a-byte (goldens estruturais pinados aqui também).
#include "harness.hpp"

#include <symmath/symmath.hpp>

namespace symmath::testing {
namespace {

using symmath::Approximation;
using symmath::Expression;
using symmath::Integer;
using symmath::OdeOptions;
using symmath::OdeRange;
using symmath::OdeSolution;
using symmath::OdeSystem;
using symmath::Rational;

Expression var_x() { return symbol("x"); }

Rational pow10(unsigned n) { return Rational(Integer(1), Integer(10).pow(n)); }

// |v − target| ≤ band com aritmética INTEIRA EXATA (sem double: sem segunda verdade).
// Denominadores são positivos por normalização canônica; banda positiva por contrato.
bool within_band(const Rational& value, const Rational& target, const Rational& band) {
  Integer diff = value.numerator() * target.denominator() - target.numerator() * value.denominator();
  if (diff.is_negative()) diff = -diff;
  return diff * band.denominator() <= band.numerator() * value.denominator() * target.denominator();
}

// GT fora do produto (mpmath 40 dps; truncado a 15 casas — erro ~1e-15 << banda usada):
//   e^-2 = 0.135335283236612691..., cos(1) = 0.540302305868139717..., sin(1) = 0.841470984807896506...
const Rational GT_EXP_M2(135335283236613LL, 1000000000000000LL);
const Rational GT_COS_1(540302305868140LL, 1000000000000000LL);
const Rational GT_NEG_SIN_1(-841470984807897LL, 1000000000000000LL);

OdeSystem decay_system() {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}),
                                 mul({number(-2), custom_function(y.symbol_identity(), {var_x()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1))};
  system.unknowns = {y};
  system.variable = var_x();
  return system;
}

OdeSystem rotation_system() {
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {
      cond_equal(derivative_term(x, {1}), custom_function(y.symbol_identity(), {var_x()})),
      cond_equal(derivative_term(y, {1}), mul({number(-1), custom_function(x.symbol_identity(), {var_x()})}))};
  system.conditions = {cond_equal(custom_function(x.symbol_identity(), {number(0)}), number(1)),
                       cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(0))};
  system.unknowns = {x, y};
  system.variable = var_x();
  return system;
}

// GOLDEN ESTRUTURAL (byte-a-byte): RK4 Auto default em y'=-2y [0,1] — medido PRE-mudança
// (probe tmp/ndsol_design_probe.cpp): converged, steps=10, evaluations=40, reached=1. Este pin
// existe para GRITAR se qualquer intervenção desta frente tocar o caminho default.
void test_golden_defaults_preservados() {
  group("ndsp01_golden_defaults_preservados");
  const OdeSolution solution = n_ode_solve(decay_system(), OdeRange{number(0), number(1)});
  check(solution.status == NumericStatus::Converged && solution.failure == FailureKind::None,
        "[CHARACTERIZATION] Auto/RK4 default converge em y'=-2y [0,1]");
  check(solution.steps == 10 && solution.evaluations == 40,
        "[CONTRACT] golden estrutural: steps=10 evals=40 inalterados pela frente NDSolve-parity");
  check(solution.reached == Rational(1), "[CONTRACT] reached=1 exato na borda do intervalo");
  const Approximation endpoint = interpolate(solution.branches[0], 0, Rational(1));
  check(endpoint.bound == BoundKind::Unknown,
        "[CONTRACT] nós continuam BoundKind::Unknown — integração amostral não é prova");
  check(within_band(endpoint.value, GT_EXP_M2, pow10(5)),
        "[CONTRACT] y(1) dentro da banda 1e-5 ao redor do GT independente e^-2");
}

// PARIDADE F6/F5 (explicit tol já honrada hoje): DP5 com abs/rel=1e-8 explícitas na rotação
// x'=y, y'=-x em [0,1] → x(1)=cos(1), y(1)=-sin(1) DENTRO da banda 1e-8 vs GT mpmath.
void test_gt_bands_com_tolerancias_explicitas() {
  group("ndsp02_gt_bands_com_tolerancias_explicitas");
  OdeOptions options;
  options.method = OdeMethod::AdaptiveRungeKutta;
  options.abs_tol = pow10(8);
  options.rel_tol = pow10(8);
  const OdeSolution solution =
      n_ode_solve(rotation_system(), OdeRange{number(0), number(1)}, options);
  check(solution.status == NumericStatus::Converged, "[CONTRACT] rotação convergida com tol 1e-8");
  check(solution.steps == 41,
        "[CHARACTERIZATION] golden estrutural do adaptativo explícito: steps=41 preservados");
  const Approximation x_end = interpolate(solution.branches[0], 0, Rational(1));
  const Approximation y_end = interpolate(solution.branches[0], 1, Rational(1));
  check(within_band(x_end.value, GT_COS_1, pow10(8)),
        "[CONTRACT] x(1)=cos(1) dentro de 1e-8 do GT independente (mpmath)");
  check(within_band(y_end.value, GT_NEG_SIN_1, pow10(8)),
        "[CONTRACT] y(1)=-sin(1) dentro de 1e-8 do GT independente (mpmath)");
}

// PARIDADE AccuracyGoal nomeado: goals.accuracy_digits=6 ⇒ erro ABSOLUTO buscado ~1e-6; a banda
// pública é folga honesta (1e-5) sobre o GT — nunca comparação textual. Passa pré E pós-mudança
// (pin de paridade de comportamento, não de mecanismo interno).
void test_accuracy_goal_named_parity() {
  group("ndsp03_accuracy_goal_named_parity");
  OdeOptions options;
  options.method = OdeMethod::AdaptiveRungeKutta;
  options.goals.accuracy_digits = 6;
  options.goals.precision_digits = 6;
  const OdeSolution solution =
      n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, options);
  check(solution.status == NumericStatus::Converged,
        "[CONTRACT] goals nomeados (acc=prec=6) produzem solução convergida");
  const Approximation endpoint = interpolate(solution.branches[0], 0, Rational(1));
  check(within_band(endpoint.value, GT_EXP_M2, pow10(5)),
        "[CONTRACT] y(1) dentro de 1e-5 do GT e^-2 com AccuracyGoal=6 (dígitos ABSOLUTOS)");
}

// RED-FIRST (G1): PrecisionGoal nomeado tem de ALIMENTAR o controlador adaptativo como
// tolerância RELATIVA (10^-precision_digits). Hoje precision_digits é INERTE (medido: probe P06 —
// resultado bit-idêntico ao run sem goal); logo este check FALHA até a implementação: rel=1e-4
// afrouxa o controle e o número de passos ACEITOS cai abaixo do run com tolerâncias derivadas.
void test_red_precision_goal_alimenta_controlador() {
  group("ndsp04_red_precision_goal_alimenta_controlador");
  OdeOptions derived;
  derived.method = OdeMethod::AdaptiveRungeKutta;   // sem goals: tolerâncias derivadas dos dígitos
  OdeOptions loose_goal = derived;
  loose_goal.goals.precision_digits = 4;            // PrecisionGoal=4 ⇒ rel=1e-4 declarada
  const OdeSolution tight = n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, derived);
  const OdeSolution relaxed = n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, loose_goal);
  check(relaxed.steps < tight.steps,
        "[CONTRACT] PrecisionGoal=4 afrouxa o controle relativo: passos aceitos CAEM "
        "(hoje inert => steps iguais => RED esperado)");
  check(relaxed.status == NumericStatus::Converged,
        "[CONTRACT] goal frouxo continua convergindo (paridade, não regressão de qualidade)");
}

}  // namespace

int symmath_suite_ndsolve_parity() {
  scenario("golden_defaults_preservados", test_golden_defaults_preservados);
  scenario("gt_bands_com_tolerancias_explicitas", test_gt_bands_com_tolerancias_explicitas);
  scenario("accuracy_goal_named_parity", test_accuracy_goal_named_parity);
  scenario("red_precision_goal_alimenta_controlador", test_red_precision_goal_alimenta_controlador);
  return report("paridade NDSolve (tolerâncias nomeadas + GT bands) valido");
}

SYM_MATH_REGISTER("ndsolve_parity", "numeric", symmath_suite_ndsolve_parity)

}  // namespace symmath::testing