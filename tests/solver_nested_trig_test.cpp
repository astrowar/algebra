// solver_nested_trig -- trig aninhado de zeros outer(sin/cos(theta)) = 0.
//
// MEDIDO ANTES (REPL host, HEAD): solve(sin(cos(A*x))==0,x) -> "operacao nao suportada
// pelo motor", enquanto solve(sin(A*x)==0,x) e solve(cos(A*x)==0,x) fechavam Complete.
// Causa: as dobras trig so liam o argumento como afim/simbolico-linear; um argumento Fn
// (cos(A*x)) caia fora de read_affine/read_symbolic_linear => NotSupported.
//
// PINADO DEPOIS (src/solver/trig_solve.cpp, trig_nested_zero_folder):
//   Real:    sin/tan(cos(theta))=0 => theta de inner=0 (unico ramo k=0: |inner|<=1<pi*|k|);
//            cos(sin/cos(theta))=0 => vazio provado (alvo pi/2+pi*k tem |.|>=pi/2>1).
//   Complex: peeling geral em dois parametros (alvos pi*k / pi/2+pi*k), BranchLimited
//            (ramo do inverso nao provado — DEC-S1=A), nunca Complete fabricado.
#include "harness.hpp"

#include <symmath/core/expression.hpp>
#include <symmath/core/format.hpp>
#include <symmath/solver/solve.hpp>

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression A() { return symbol("A"); }

Expression fn(FnKind kind, const Expression& arg) { return make_fn(kind, {arg}); }
Expression nested(FnKind outer, FnKind inner, const Expression& theta) {
  return fn(outer, fn(inner, theta));
}
Expression affine_Ax() { return make_mul({A(), X()}); }

SolveOptions real_options() {
  SolveOptions options;
  options.domain = SolveDomain::Real;
  return options;
}

// --- Real: sin(cos(A*x)) = 0 -> cos(A*x) = 0 ---------------------------------
void scenario_sin_cos_real() {
  const SolutionSet set = solve({cond_equal(nested(FnKind::Sin, FnKind::Cos, affine_Ax()),
                                            number(0))},
                                {X()}, Assumptions(), real_options());
  check(set.status == SolveStatus::Complete && set.solutions.size() == 1,
        "[nested-real] sin(cos(A*x))=0 => Complete com uma geradora (medido: NotSupported)");
  check(set.conditions.has_integer(symbol("k")) && set.conditions.has_nonzero(A()),
        "[nested-real] sin(cos(A*x))=0 publica integer(k), nonzero(A)");
  if (!set.solutions.empty()) {
    const std::string text = format(set.solutions.front().front().to);
    // (pi/2 + pi*k)/A: o fator pow(2,-1) e o deslocamento pi/2; pow(A,-1) e a divisao por A.
    check(text.find("pow(2,-1)") != std::string::npos && text.find("mul(pi,k)") != std::string::npos &&
              text.find("pow(A,-1)") != std::string::npos,
          "[nested-real] geradora e (pi/2 + pi*k)/A: " + text);
  }
}

// --- Real: cos(sin(A*x)) = 0 -> vazio provado --------------------------------
void scenario_cos_sin_real_vazio() {
  const SolutionSet set = solve({cond_equal(nested(FnKind::Cos, FnKind::Sin, affine_Ax()),
                                            number(0))},
                                {X()}, Assumptions(), real_options());
  check(set.status == SolveStatus::Complete && set.proven_empty(),
        "[nested-real] cos(sin(A*x))=0 => Complete+vazio provado (alvo pi/2+pi*k, |.|>1)");
}

// --- Real: sin(sin(A*x)) e cos(cos(A*x)) -------------------------------------
void scenario_sin_sin_real() {
  const SolutionSet set = solve({cond_equal(nested(FnKind::Sin, FnKind::Sin, affine_Ax()),
                                            number(0))},
                                {X()}, Assumptions(), real_options());
  check(set.status == SolveStatus::Complete && set.solutions.size() == 1 &&
            set.conditions.has_integer(symbol("k")) && set.conditions.has_nonzero(A()),
        "[nested-real] sin(sin(A*x))=0 => Complete, pi*k/A com integer(k), nonzero(A)");
  if (!set.solutions.empty()) {
    const std::string text = format(set.solutions.front().front().to);
    // pi*k/A apenas: sem deslocamento pi/2 (ausente pow(2,-1)), divisao por A via pow(A,-1).
    check(text.find("mul(pi,k)") != std::string::npos &&
              text.find("pow(A,-1)") != std::string::npos &&
              text.find("pow(2,-1)") == std::string::npos,
          "[nested-real] geradora e pi*k/A (sem deslocamento pi/2): " + text);
  }
}

void scenario_cos_cos_real_vazio() {
  const SolutionSet set = solve({cond_equal(nested(FnKind::Cos, FnKind::Cos, affine_Ax()),
                                            number(0))},
                                {X()}, Assumptions(), real_options());
  check(set.status == SolveStatus::Complete && set.proven_empty(),
        "[nested-real] cos(cos(A*x))=0 => Complete+vazio provado");
}

// --- Real: tan(cos(A*x)) = 0 -> mesmo ramo k=0 de sin -------------------------
void scenario_tan_cos_real() {
  const SolutionSet set = solve({cond_equal(nested(FnKind::Tan, FnKind::Cos, affine_Ax()),
                                            number(0))},
                                {X()}, Assumptions(), real_options());
  check(set.status == SolveStatus::Complete && set.solutions.size() == 1 &&
            set.conditions.has_integer(symbol("k")) && set.conditions.has_nonzero(A()),
        "[nested-real] tan(cos(A*x))=0 => Complete via ramo k=0 (tan(u)=0 <=> u=pi*k)");
  if (!set.solutions.empty()) {
    const std::string text = format(set.solutions.front().front().to);
    check(text.find("pow(2,-1)") != std::string::npos && text.find("mul(pi,k)") != std::string::npos &&
              text.find("pow(A,-1)") != std::string::npos,
          "[nested-real] tan(cos(A*x))=0: geradora e (pi/2 + pi*k)/A: " + text);
  }
}

// --- Real: slope racional (sin(cos(2*x)) = 0) --------------------------------
void scenario_sin_cos_racional() {
  const SolutionSet set = solve(
      {cond_equal(nested(FnKind::Sin, FnKind::Cos, make_mul({number(2), X()})), number(0))},
      {X()}, Assumptions(), real_options());
  check(set.status == SolveStatus::Complete && set.solutions.size() == 1 &&
            set.conditions.has_integer(symbol("k")),
        "[nested-real] sin(cos(2*x))=0 => Complete com integer(k) (sem nonzero: slope racional)");
}

// --- Complex (padrao): peeling geral, BranchLimited, dois parametros ---------
void scenario_sin_cos_complex() {
  const SolutionSet set = solve({cond_equal(nested(FnKind::Sin, FnKind::Cos, affine_Ax()),
                                            number(0))},
                                {X()});   // SolveOptions default: Complex
  check(set.status == SolveStatus::BranchLimited && set.solutions.size() == 2,
        "[nested-complex] sin(cos(A*x))=0 sob Complex => BranchLimited, 2 ramos de arccos");
  if (set.solutions.size() == 2) {
    const std::string first = format(set.solutions[0].front().to);
    const std::string second = format(set.solutions[1].front().to);
    check(first != second, "[nested-complex] os dois ramos de arccos sao distintos");
    check(first.find("arccos(mul(pi,k))") != std::string::npos &&
              first.find("pow(A,-1)") != std::string::npos &&
              first.find("mul(2,pi)") != std::string::npos &&
              first.find("n") != std::string::npos,
          "[nested-complex] ramo (arccos(pi*k) + 2*pi*n)/A: " + first);
    check(second.find("arccos(mul(pi,k))") != std::string::npos &&
              second.find("pow(A,-1)") != std::string::npos &&
              second.find("mul(2,pi)") != std::string::npos &&
              second.find("n") != std::string::npos,
          "[nested-complex] ramo (-arccos(pi*k) + 2*pi*n)/A: " + second);
    check(first.find("mul(-1,arccos(mul(pi,k)))") != std::string::npos ||
              second.find("mul(-1,arccos(mul(pi,k)))") != std::string::npos,
          "[nested-complex] um ramo carrega -arccos(pi*k) (segundo ramo do arccos)");
  }
  check(set.conditions.has_integer(symbol("k")) && set.conditions.has_integer(symbol("n")),
        "[nested-complex] dois parametros inteiros frescos (k do alvo pi*k, n da rede 2pi*n)");
  check(set.conditions.has_nonzero(A()),
        "[nested-complex] nonzero(A) publicado (divisao pelo slope simbolico)");
}

// --- Controles negativos: fora do escopo, ausencia nomeada --------------------
void scenario_theta_nao_linear() {
  const SolutionSet set = solve(
      {cond_equal(nested(FnKind::Sin, FnKind::Cos, make_pow(X(), number(2))), number(0))},
      {X()}, Assumptions(), real_options());
  check(set.failure == FailureKind::NotSupported,
        "[nested-neg] sin(cos(x^2))=0 (theta nao-linear) => NotSupported, sem fabricar");
}

// --- Limite: soma heterogenea dentro/fora do aninhado NAO fecha em familia -----
// sin(cos(A*x)+tan(x/3))=0 reduz a cos(A*x)+tan(x/3)=pi*k e cos(A*x)+tan(x/30)=0 e
// transcendente com periodos incongruentes (2pi/A vs 3pi/60pi): nao ha familia em
// forma fechada. Recusa honesta e o desfecho correto (ausencia > palpite); estes pins
// travam o limite para que ninguem "feche" publicando uma familia fabricada.
void scenario_soma_heterogenea_aninhada() {
  const Expression theta =
      make_add({fn(FnKind::Cos, affine_Ax()), fn(FnKind::Tan, X() / number(3))});
  const SolutionSet set =
      solve({cond_equal(fn(FnKind::Sin, theta), number(0))}, {X()}, Assumptions(), real_options());
  check(set.failure == FailureKind::NotSupported,
        "[nested-limite] sin(cos(A*x)+tan(x/3))=0 => NotSupported (periodos incongruentes)");
}

void scenario_soma_heterogenea_plana() {
  const Expression theta =
      make_add({fn(FnKind::Cos, affine_Ax()), fn(FnKind::Tan, X() / number(30))});
  const SolutionSet set =
      solve({cond_equal(theta, number(0))}, {X()}, Assumptions(), real_options());
  check(set.failure == FailureKind::NotSupported,
        "[nested-limite] cos(A*x)+tan(x/30)=0 => NotSupported (fora da dobra harmonica: "
        "argumentos distintos e tan fora do par sin/cos)");
}

void scenario_rhs_nao_zero() {
  const SolutionSet set = solve({cond_equal(nested(FnKind::Sin, FnKind::Cos, affine_Ax()),
                                            number(1))},
                                {X()}, Assumptions(), real_options());
  check(set.failure == FailureKind::NotSupported,
        "[nested-neg] sin(cos(A*x))=1 (rhs != 0) => NotSupported (escopo: so zeros)");
}

}  // namespace

static int symmath_suite_solver_nested_trig() {
  std::cout << "SymMath — TRIG ANINHADO DE ZEROS (peeling outer(sin/cos(theta))=0)\n";
  scenario("sin_cos_real", scenario_sin_cos_real);
  scenario("cos_sin_real_vazio", scenario_cos_sin_real_vazio);
  scenario("sin_sin_real", scenario_sin_sin_real);
  scenario("cos_cos_real_vazio", scenario_cos_cos_real_vazio);
  scenario("tan_cos_real", scenario_tan_cos_real);
  scenario("sin_cos_racional", scenario_sin_cos_racional);
  scenario("sin_cos_complex", scenario_sin_cos_complex);
  scenario("theta_nao_linear", scenario_theta_nao_linear);
  scenario("soma_heterogenea_aninhada", scenario_soma_heterogenea_aninhada);
  scenario("soma_heterogenea_plana", scenario_soma_heterogenea_plana);
  scenario("rhs_nao_zero", scenario_rhs_nao_zero);
  return report("solver-nested-trig valida o peeling aninhado de zeros");
}

SYM_MATH_REGISTER("solver_nested_trig", "solver", symmath_suite_solver_nested_trig)
