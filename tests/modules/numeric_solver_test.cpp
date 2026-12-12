// Módulo numeric-solver: raízes/somas/integrais/ODE/otimização com rastreio e o solver simbólico.
// Princípio do módulo: número sem cota de erro NÃO existe — ausência é sempre declarada.
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression one() { return number(1); }
Expression diff_placeholders() { return add({X(), Y()}); }

void test_aproximacoes_rastreadas() {
  const Approximation value = n_value(pow(X(), 2), 16);
  check(!value.trustworthy(), "stub não devolve número sem rastreio");
  check(!value.exact(), "sem bound Rigorous não há 'exato' alegável");
  check(std::string(bound_kind_name(BoundKind::Unknown)) != "", "kind da cota tem diagnóstico");
  check(std::string(numeric_status_name(NumericStatus::NotConverged)) == "not-converged",
        "status de convergência estável");
}

void test_raizes_numericas() {
  const RootsResult roots = nroots(pow(X(), 2) - number(2), X());
  check(roots.roots.empty() && !roots.complete, "nenhuma raiz fabricada; completude NÃO alegada");
  check(roots.status == NumericStatus::NotConverged && is_failure(roots.failure),
        "ausência vem com status E motivo");
  const FindRootResult root = find_root({pow(X(), 2) - number(2)}, {});
  check(root.point.empty() && root.iterations == 0, "busca local nasce sem progresso simulado");
  const FindRootResult bracketed = find_root_bracketed(pow(X(), 2) - number(2), X(),
                                                       Rational{-2}, Rational{2});
  check(is_failure(bracketed.failure), "mesmo o caminho rigoroso declara a ausência hoje");
}

void test_somas_e_integrais() {
  const NSumResult sum = nsum(pow(number(2), X()), X(), number(1), number(10));
  check(!sum.convergence_verified && sum.status == NumericStatus::NotConverged,
        "soma numérica não verifica convergência fingindo");
  check(is_failure(sum.failure), "motivo estruturado presente");
  const NIntegrationResult integral = nintegrate(sin(X()), {IteratedRange{X(), number(0), number(1)}});
  check(integral.evaluations == 0 && is_failure(integral.failure), "integral numérica sem avaliações fictícias");
  const ComplexApproximation contour = nintegrate_contour(one(), X(), {number(1)}, {});
  check(!contour.re.trustworthy() && !contour.im.trustworthy(), "contorno também sem número solto");
}

void test_optimizacao_e_ode() {
  const OptimizationResult minimum = find_minimum(pow(add({X(), Y()}), 2), {});
  check(minimum.point.empty() && minimum.scope == OptimizationScope::Local,
        "otimizador nasce vazio com escopo declarado");
  check(is_failure(minimum.failure), "minimização reporta ausência");
  OdeSystem system;
  system.equations = {cond_equal(diff_placeholders(), X())};
  const OdeSolution solution = ode_solve_numeric(system, OdeRange{number(0), number(1)});
  check(solution.branches.empty() && solution.steps == 0, "ODE sem passos simulados");
  check(solution.status == NumericStatus::NotConverged, "não convergência explícita");
}

void test_interpolante_valida() {
  const Interpolant empty_interpolant;
  EXPECT_REJECT(interpolate(empty_interpolant, 0, Rational{0}),
                "interpolante sem nós é entrada inválida na fronteira");
  check(std::string(ode_method_name(OdeMethod::Auto)) != "", "método de integração nomeável");
}

void test_solver_simbolico() {
  const std::vector<Expression> equations{cond_equal(pow(X(), 2) - number(1), number(0))};
  const std::vector<Expression> unknowns{X()};
  const SolutionSet solutions = solve(equations, unknowns);
  check(solutions.failure == FailureKind::NotSupported && solutions.empty(),
        "solve declara ausência; lista vazia ≠ problema fechado");
  check(!solutions.proven_empty(), "vazio encontrado NÃO é 'provadamente sem solução'");
  check(solve_values(equations, unknowns).empty(), "projeção de valores consistente com o núcleo");
  check(!find_instance(equations, unknowns).has_value(), "FindInstance não finge testemunha");
  check(reduce_equations(equations, unknowns).status == SolveStatus::Unknown,
        "Reduce usa o mesmo vocabulário de status do Solve");
}

void test_solver_acotado() {
  const numeric::BoundedValue root = numeric::bracketed_root(cond_equal(pow(X(), 2) - number(2), number(0)),
                                                             X(), number(1));
  check(!root.converged, "testemunha nasce não convergida — nada de float solto");
  check(root.lower.is_null() && root.upper.is_null(), "cotas ausentes até haver método");
  check(numeric::bounded_roots({pow(X(), 2) - number(2)}, {}).empty(), "nenhuma raiz fabricada");
  const numeric::BoundedValue integral =
      numeric::definite_integral(sin(X()), X(), number(0), number(1));
  check(integral.converged == false, "integral acotada reportaa não convergência explicitamente");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo numeric-solver\n";
  scenario("aproximacoes-rastreadas", test_aproximacoes_rastreadas);
  scenario("raizes-numericas", test_raizes_numericas);
  scenario("somas-e-integrais", test_somas_e_integrais);
  scenario("optimizacao-e-ode", test_optimizacao_e_ode);
  scenario("interpolante-valida", test_interpolante_valida);
  scenario("solver-simbolico", test_solver_simbolico);
  scenario("solver-acotado", test_solver_acotado);
  return report("numeric-solver valida");
}