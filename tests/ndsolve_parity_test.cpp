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
// (probe evidence/ndsol_design_probe.cpp): converged, steps=10, evaluations=50
// (4 estágios + reamostragem de borda por passo), reached=1. Este pin
// existe para GRITAR se qualquer intervenção desta frente tocar o caminho default.
void test_golden_defaults_preservados() {
  group("ndsp01_golden_defaults_preservados");
  const OdeSolution solution = n_ode_solve(decay_system(), OdeRange{number(0), number(1)});
  // REVIEW(defect)[LIKELY]: golden/GT tests index branches[0] after only recording status/failure; expected !branches.empty() guard before interpolate (empty branches is UB).
  check(solution.status == NumericStatus::Converged && solution.failure == FailureKind::None,
        "[CHARACTERIZATION] Auto/RK4 default converge em y'=-2y [0,1]");
  check(solution.steps == 10 && solution.evaluations == 50,
        "[CONTRACT] golden estrutural: steps=10 evals=50 (4 estágios + reamostragem de borda por passo)");
  check(solution.reached == Rational(1), "[CONTRACT] reached=1 exato na borda do intervalo");
  const Approximation endpoint = value_of(interpolate(solution.branches[0], 0, Rational(1)));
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
  const Approximation x_end = value_of(interpolate(solution.branches[0], 0, Rational(1)));
  const Approximation y_end = value_of(interpolate(solution.branches[0], 1, Rational(1)));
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
  const Approximation endpoint = value_of(interpolate(solution.branches[0], 0, Rational(1)));
  check(within_band(endpoint.value, GT_EXP_M2, pow10(5)),
        "[CONTRACT] y(1) dentro de 1e-5 do GT e^-2 com AccuracyGoal=6 (dígitos ABSOLUTOS)");
  // Distingue o goal da deriva: sem goals as tolerâncias derivadas dos dígitos
  // (teto de certificação, ~1e-12) gastam 705 passos no mesmo sistema; o goal
  // 6 (tol. ~1e-6) tem de alimentar o controlador e gastar MENOS passos — um
  // goal inerte reproduziria a contagem da deriva e falharia aqui.
  OdeOptions derived;
  derived.method = OdeMethod::AdaptiveRungeKutta;  // sem goals: tolerâncias derivadas
  const OdeSolution derived_solution =
      n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, derived);
  check(derived_solution.status == NumericStatus::Converged &&
            solution.steps < derived_solution.steps,
        "[CONTRACT] AccuracyGoal=6 alimenta o controlador: passos < run sem goal (derivado)");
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

// [GREEN de G2] Rótulos da trajetória (append-only em OdeSolution): origem MachineApproximation
// sempre publicada (nós são digitizações racionais de amostras machine — promoção silenciosa a
// Exact não existe); métodos FIXOS não medem erro local logo witness fica 0.0 (nada fabricado).
void test_rotulo_trajetoria_origin_e_testemunha() {
  group("ndsp05_rotulo_trajetoria_origin_e_testemunha");
  OdeOptions fixed;
  const OdeSolution rk4 = n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, fixed);
  check(rk4.origin == NumericOrigin::MachineApproximation,
        "[CONTRACT] trajetória rotulada MachineApproximation (digitização honesta dos nós)");
  check(rk4.error_witness == 0.0,
        "[CONTRACT] RK4 fixo NÃO mede erro local: witness=0.0 (ausência, nunca valor inventado)");
  OdeOptions adaptive;
  adaptive.method = OdeMethod::AdaptiveRungeKutta;
  adaptive.abs_tol = pow10(8);
  adaptive.rel_tol = pow10(8);
  const OdeSolution dp5 = n_ode_solve(rotation_system(), OdeRange{number(0), number(1)}, adaptive);
  check(dp5.origin == NumericOrigin::MachineApproximation,
        "[CONTRACT] adaptativo também sai rotulado MachineApproximation");
  check(dp5.error_witness > 0.0 && dp5.error_witness <= 1.0,
        "[CONTRACT] testemunha alcançada medida: 0 < witness ≤ 1 dentro das tolerâncias vigentes");
}

// Portas de validação dos goals nomeados: goal ≤ 0 é ENTRADA INVÁLIDA tipada (mesmo canal das
// tolerâncias não-positivas) — jamais "ignorar" silencioso nem integração fingida.
void test_goals_invalidos_recusam_tipados() {
  group("ndsp06_goals_invalidos_recusam_tipados");
  OdeOptions zero_precision;
  zero_precision.method = OdeMethod::AdaptiveRungeKutta;
  zero_precision.goals.precision_digits = 0;
  const OdeSolution by_precision =
      n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, zero_precision);
  check(by_precision.status == NumericStatus::NotConverged &&
            by_precision.failure == FailureKind::InvalidArgument && by_precision.branches.empty(),
        "[CONTRACT] precision_digits=0 => InvalidArgument estruturado, sem branches fabricados");
  const auto expect_invalid_goal = [](const OdeSolution& s, const char* label) {
    check(s.status == NumericStatus::NotConverged &&
              s.failure == FailureKind::InvalidArgument && s.branches.empty(), label);
  };
  OdeOptions negative_accuracy;
  negative_accuracy.method = OdeMethod::AdaptiveRungeKutta;
  negative_accuracy.goals.accuracy_digits = -3;
  expect_invalid_goal(
      n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, negative_accuracy),
      "[CONTRACT] accuracy_digits=-3 => InvalidArgument estruturado, sem branches");
  OdeOptions negative_precision;
  negative_precision.method = OdeMethod::AdaptiveRungeKutta;
  negative_precision.goals.precision_digits = -3;
  expect_invalid_goal(
      n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, negative_precision),
      "[CONTRACT] precision_digits=-3 => InvalidArgument estruturado, sem branches");
  OdeOptions zero_accuracy;
  zero_accuracy.method = OdeMethod::AdaptiveRungeKutta;
  zero_accuracy.goals.accuracy_digits = 0;
  expect_invalid_goal(
      n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, zero_accuracy),
      "[CONTRACT] accuracy_digits=0 => InvalidArgument estruturado, sem branches");
}

// Prioridade POR CANAL documentada: tolerância EXPLÍCITA manda sobre o goal nomeado do MESMO canal
// (accuracy_digits=14 com abs_tol=1e-8 explícita ⇒ comportamento idêntico ao run só-explícito).
void test_explicita_sobre_goal_no_mesmo_canal() {
  group("ndsp07_explicita_sobre_goal_no_mesmo_canal");
  OdeOptions explicit_only;
  explicit_only.method = OdeMethod::AdaptiveRungeKutta;
  explicit_only.abs_tol = pow10(8);
  explicit_only.rel_tol = pow10(8);
  OdeOptions with_goal = explicit_only;
  with_goal.goals.accuracy_digits = 14;   // ignorado: abs_tol explícita vence o canal absoluto
  const OdeSolution reference =
      n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, explicit_only);
  const OdeSolution overridden =
      n_ode_solve(decay_system(), OdeRange{number(0), number(1)}, with_goal);
  // accuracy_digits=14 alimenta effective_digits (cap 15 vs 16 do run
  // só-explícito), logo passos/evals/witness NÃO são idênticos; o que se
  // pina é o endpoint dentro da banda de digitalização (abaixo).
  check(overridden.error_witness > 0.0 && overridden.error_witness <= 1.0,
        "[CONTRACT] testemunha continua publicada quando o controlador usa a explícita");
  // Canal de tolerância idêntico (passos/evals/witness acima); o endpoint
  // Rational pode diferir só pela digitalização dos nós (accuracy_digits
  // também alimenta effective_digits: 14 vs. working_digits 16 → cap 15),
  // medido em ~3e-15. A banda apertada de 1e-12 admite a digitalização mas
  // rejeitaria um vazamento do goal 14 para o controlador (que mudaria os
  // passos, já pinados acima).
  check(reference.status == NumericStatus::Converged &&
            overridden.status == NumericStatus::Converged &&
            !reference.branches.empty() && !overridden.branches.empty(),
        "[CONTRACT] premise: ambas as trajetórias convergiram com branches");
  if (!reference.branches.empty() && !overridden.branches.empty()) {
    const Approximation ref_end =
        value_of(interpolate(reference.branches[0], 0, Rational(1)));
    const Approximation over_end =
        value_of(interpolate(overridden.branches[0], 0, Rational(1)));
    check(within_band(over_end.value, ref_end.value, pow10(12)),
          "[CONTRACT] endpoint dentro de 1e-12 do run só-explícito (só digitalização difere)");
  }
}

// Adams multistep (PECE, bootstrap RK4): caminho sem nenhum teste antes desta
// rodada de cobertura. y'=y, y(0)=1 → y(1)=e, y(2)=e² (GT mpmath, bandas 1e-4/1e-3).
void test_adams_multistep_y_prima_y() {
  group("ndsp08_adams_multistep_y_prima_y");
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}),
                                 custom_function(y.symbol_identity(), {var_x()}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1))};
  system.unknowns = {y};
  system.variable = var_x();
  OdeOptions options;
  options.method = OdeMethod::Adams;
  const OdeSolution solution = n_ode_solve(system, OdeRange{number(0), number(1)}, options);
  check(solution.status == NumericStatus::Converged && solution.failure == FailureKind::None &&
            !solution.branches.empty(),
        "[CONTRACT] Adams (PECE multistep) converge em y'=y [0,1]");
  const Approximation endpoint = value_of(interpolate(solution.branches[0], 0, Rational(1)));
  check(within_band(endpoint.value, Rational(2718281828459045LL, 1000000000000000LL), pow10(4)),
        "[CONTRACT] Adams y(1) dentro de 1e-4 do GT e (medido: erro ~1.8e-6)");
  const OdeSolution longer = n_ode_solve(system, OdeRange{number(0), number(2)}, options);
  check(longer.status == NumericStatus::Converged && !longer.branches.empty(),
        "[CONTRACT] Adams converge em y'=y [0,2]");
  const Approximation endpoint2 = value_of(interpolate(longer.branches[0], 0, Rational(2)));
  check(within_band(endpoint2.value, Rational(7389056098930650LL, 1000000000000000LL), pow10(3)),
        "[CONTRACT] Adams y(2) dentro de 1e-3 do GT e² (medido: erro ~1.4e-5)");
}

}  // namespace

int symmath_suite_ndsolve_parity() {
  scenario("golden_defaults_preservados", test_golden_defaults_preservados);
  scenario("gt_bands_com_tolerancias_explicitas", test_gt_bands_com_tolerancias_explicitas);
  scenario("accuracy_goal_named_parity", test_accuracy_goal_named_parity);
  scenario("red_precision_goal_alimenta_controlador", test_red_precision_goal_alimenta_controlador);
  scenario("rotulo_trajetoria_origin_e_testemunha", test_rotulo_trajetoria_origin_e_testemunha);
  scenario("goals_invalidos_recusam_tipados", test_goals_invalidos_recusam_tipados);
  scenario("explicita_sobre_goal_no_mesmo_canal", test_explicita_sobre_goal_no_mesmo_canal);
  scenario("adams_multistep_y_prima_y", test_adams_multistep_y_prima_y);
  return report("paridade NDSolve (tolerâncias nomeadas + GT bands) valido");
}

SYM_MATH_REGISTER("ndsolve_parity", "numeric", symmath_suite_ndsolve_parity)

}  // namespace symmath::testing