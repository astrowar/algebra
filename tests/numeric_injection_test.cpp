// numeric_injection — Arbitragem do dono: os testes unitários passam a INJETAR Numerics (payload
// double; raízes e transcendentes "complicados") nos recursos da biblioteca em vez de só racionais —
// "a maioria dos recursos deve funcionar com Numeric e Real". Este arquivo MEDE o estado hoje e
// pina cada face em duas rótulas:
//   [CONTRACT]         comportamento prometido ao usuário — não pode regredir;
//   [CHARACTERIZATION] retrato do estado medido hoje (podável por correção de capacidade).
// Constantes: √2, π e φ (razão áurea) como payloads IEEE-754 vivos (std::sqrt / literals exatos) —
// sem aproximação decimal própria; comparações usam tol_numeric/tol_decimal do harness (M2).
#include "harness.hpp"

#include <symmath/core/expression.hpp>
#include <symmath/core/equivalence.hpp>
#include <symmath/core/failure.hpp>
#include <symmath/algebra/structural.hpp>
#include <symmath/algebra/simplify.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>
#include <symmath/linalg/solve.hpp>
#include <symmath/solver/ode_exact.hpp>

#include <cmath>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression approx_sqrt2() { return approximate(Numeric{std::sqrt(2.0)}); }
Expression approx_pi()    { return approximate(Numeric{3.1415926535897931}); }
Expression approx_phi()   { return approximate(Numeric{(1.0 + std::sqrt(5.0)) / 2.0}); }

Expression X() { return symbol("x"); }

double payload_of(const Expression& e) {
  const auto tp = e.try_numeric_payload();
  return tp.has_value() ? *tp : std::nan("");
}

// ---- Ilha NUMERIC: n_evaluate dobra aritmética/trig/potência sobre payloads ---------------
void scenario_numeric_aritmetica() {
  const Expression soma = n_evaluate(make_add({approx_sqrt2(), approx_sqrt2()}));
  check(soma.type() == identity_of(NumericNodeType::Approximate) &&
            std::fabs(payload_of(soma) - 2.0 * std::sqrt(2.0)) <= tol_numeric,
        "[CONTRACT] n_evaluate(~raiz2 + ~raiz2) dobra para ~2.828427");
  const Expression quadrado = n_evaluate(pow(approx_sqrt2(), number(2)));
  check(quadrado.type() == identity_of(NumericNodeType::Approximate) &&
            std::fabs(payload_of(quadrado) - 2.0) <= tol_numeric,
        "[CONTRACT] n_evaluate((~raiz2)^2) fecha em ~2");
  const Expression seno = n_evaluate(make_fn(FnKind::Sin, {approx_pi()}));
  check(seno.type() == identity_of(NumericNodeType::Approximate) && std::fabs(payload_of(seno)) <= tol_decimal,
        "[CONTRACT] n_evaluate(sin(~pi)) fecha em ~0");
  const Expression phi_quadrado = n_evaluate(pow(approx_phi(), number(2)));
  check(phi_quadrado.type() == identity_of(NumericNodeType::Approximate) &&
            std::fabs(payload_of(phi_quadrado) - 2.6180339887498949) <= tol_numeric,
        "[CONTRACT] n_evaluate(phi^2) fecha em ~2.618034 (phi^2 = phi+1)");
}

// ---- SIMBÓLICA com Numeric: prova falha-FECHADA (double opaco nao prova identidade) -------
void scenario_numeric_prova_fechada() {
  // [CHARACTERIZATION] equivalent NAO liga ~raiz2·~raiz2 a 2: o payload é um double, nao ha prova
  // simbolica — recusa honesta (ausencia != palpite), nunca falso-positivo. Se um dia uma rota
  // radical-numerica provar isto, este pin vira CONTRACT invertido.
  check(!equivalent(make_mul({approx_sqrt2(), approx_sqrt2()}), number(2)),
        "[CHARACTERIZATION] equivalent(~raiz2·~raiz2, 2) recusa — double nao prova identidade");
  check(!equivalent(make_fn(FnKind::Sin, {approx_pi()}), number(0)),
        "[CHARACTERIZATION] equivalent(sin(~pi), 0) recusa — pi aproximado nao e pi");
  // Controle POSITIVO: equivalencia continua decidindo iguais exatos.
  check(equivalent(number(2), number(2)), "[CONTRACT] equivalence decide iguais exatos");
}

// ---- differentiate: linearity NAO depende do coeficiente ser racional ----------------------
void scenario_numeric_derivacao() {
  // [CONTRACT] Arbitragem do dono: API generica — DIFFUSE-propagation estrutural sobre qualquer
  // tipo de nó. d/dx(c·x²)=c·2x é LINEARIDADE e a derivada de constante é ZERO para QUALQUER
  // constante (Numeric incluso); antes deste conserto o nó Numeric caía no default de diff_core
  // e devolvia null silencioso (gap medido e pinado como CHARACTERIZATION em 06840aa).
  const Expression d = differentiate(make_mul({approx_sqrt2(), pow(X(), number(2))}), X());
  check(!d.is_null(), "[CONTRACT] diff(~raiz2·x^2,x) nao devolve mais null (API generica)");
  check(expr_equal(full_simplify(d),
                   full_simplify(make_mul({approx_sqrt2(), make_mul({number(2), X()})}))),
        "[CONTRACT] diff(~raiz2·x^2,x) = ~raiz2·2x (linearity sobre payload Numeric)");
  const Expression dc = differentiate(approx_sqrt2(), X());
  check(expr_equal(dc, number(0)), "[CONTRACT] diff(~raiz2,x) = 0 (constante derivada, todo tipo)");
  // Controle POSITIVO: o mesmo polinomio com coeficiente RACIONAL deriva normalmente — a barreira
  // é o no Numeric, nao a forma.
  const Expression d_ok = differentiate(make_mul({rational(3, 2), pow(X(), number(2))}), X());
  check(expr_equal(full_simplify(d_ok), full_simplify(make_mul({rational(3, 2), make_mul({number(2), X()})}))),
        "[CONTRACT] diff((3/2)x^2,x) deriva normalmente (controle racional)");
}

// ---- integrate: linearity destravada junto com diff_core (VERIFICAÇÃO usa derivada) --------
void scenario_numeric_integracao() {
  // [CONTRACT] Medido após DIFF-GENERIC: integrate(~raiz2·x dx) FECHA em ½·~raiz2·x²+C com prova —
  // a verificação de primitiva deriva o resultado, e diff_core passou a aceitar constantes Numeric.
  // Antes deste conserto o oráculo recusava not-supported porque a PROVA caía em null silencioso:
  // um choke point derrubava dois recursos, não um.
  IntegrationResult r = integrate(make_mul({approx_sqrt2(), X()}), X(), Assumptions{}, IntegrateOptions{});
  // REVIEW(defect)[confirmed]: integrate(~sqrt2*x) -> 1/2*~sqrt2*x^2+C, but only failure/!is_null/resolved are asserted; expected the primitive form (or its derivative) to be checked.
  check(r.failure == FailureKind::None && !r.value.is_null() && r.resolved(),
        "[CONTRACT] integrate(~raiz2·x dx) fecha com prova (linearity genérica)");
  IntegrationResult ok = integrate(make_mul({rational(3, 2), X()}), X(), Assumptions{}, IntegrateOptions{});
  check(ok.failure == FailureKind::None && !ok.value.is_null(),
        "[CONTRACT] integrate((3/2)x dx) fecha (controle racional)");
}

// ---- solve: aceita coeficiente NUMERIC e publica a formula quadratica ----------------------
void scenario_numeric_solve() {
  const Expression quad = cond_equal(make_add({make_mul({approx_sqrt2(), pow(X(), number(2))}), number(-2)}),
                                     number(0));
  const SolutionSet ss = solve({quad}, {X()});
  // REVIEW(defect)[confirmed]: solve(~sqrt2*x^2-2=0) -> two symbolic roots, but only status/size/non-null are asserted; expected each root to evaluate to +/-sqrt2.
  check(ss.status != SolveStatus::Unknown && ss.solutions.size() == 2u,
        "[CONTRACT] solve(~raiz2·x^2-2=0) publica DUAS solucoes com coeficiente Numeric");
  bool estruturais = true;
  for (const auto& sol : ss.solutions)
    if (sol.size() != 1u || sol[0].to.is_null()) estruturais = false;
  check(estruturais, "[CONTRACT] as duas solucoes sao estruturais (nao ruido vazio)");
}

// ---- ODE constcoef: coeficiente fora de Q é RECUSA NOMEADA (InvalidArgument) --------------
void scenario_numeric_ode() {
  OdeSpec spec;
  spec.kind = OdeClass::ConstantCoefficients;
  spec.order = 2;
  spec.coeffs.assign({approx_sqrt2(), number(0), number(1)});   // y'' + ~raiz2·y = 0
  const SymbolicOdeResult r = ode_solve_exact(spec);
  check(r.failure == FailureKind::InvalidArgument && r.family.is_null(),
        "[CHARACTERIZATION] dsolve y''+~raiz2·y=0 recusa invalid-argument (coef nao-racional)");
  // Controle POSITIVO: mesmo corpo com raiz2 substituída por racional fecha — o oráculo decide.
  OdeSpec spec_ok;
  spec_ok.kind = OdeClass::ConstantCoefficients;
  spec_ok.order = 2;
  spec_ok.coeffs.assign({rational(3, 2), number(0), number(1)});
  const SymbolicOdeResult ok = ode_solve_exact(spec_ok);
  check(ok.failure == FailureKind::None && ok.residual_verified,
        "[CONTRACT] dsolve y''+(3/2)y=0 fecha com prova (controle racional do mesmo corpo)");
}

int symmath_suite_numeric_injection() {
  std::cout << "SymMath — numeric injection (recursos vs Numeric/Real)\n";
  scenario("numeric_aritmetica", scenario_numeric_aritmetica);
  scenario("numeric_prova_fechada", scenario_numeric_prova_fechada);
  scenario("numeric_derivacao", scenario_numeric_derivacao);
  scenario("numeric_integracao", scenario_numeric_integracao);
  scenario("numeric_solve", scenario_numeric_solve);
  scenario("numeric_ode", scenario_numeric_ode);
  return report("numeric-injection valida o retrato medido");
}

}  // namespace

SYM_MATH_REGISTER("numeric_injection", "core", symmath_suite_numeric_injection)