// solver_linear_pairs — pins de `solve_linear` (face pareada de solve_linear_system, C-F05):
// pares (incógnita, valor) na ordem das incógnitas; recusa estruturada propaga.
#include "harness.hpp"

#include <symmath/core/expression.hpp>
#include <symmath/solver/solve.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }

bool pair_is(const std::pair<Expression, Expression>& p, const Expression& from,
             const Expression& to) {
  return expr_equal(p.first, from) && equivalent(p.second, to);
}

void test_unique_pairs() {
  group("solve_linear_pares_unicos");
  // 2x + y = 5; x + 3y = 6  =>  x = 9/5, y = 7/5.
  const LinearPairSolution r =
      solve_linear({cond_equal(make_add({make_mul({number(2), X()}), Y()}), number(5)),
                    cond_equal(make_add({X(), make_mul({number(3), Y()})}), number(6))},
                   {X(), Y()});
  check(r.unique && r.failure == FailureKind::None && r.pairs.size() == 2,
        "solve_linear 2x2: solução única com 2 pares");
  check(r.pairs.size() == 2 && pair_is(r.pairs[0], X(), rational(9, 5)) &&
            pair_is(r.pairs[1], Y(), rational(7, 5)),
        "solve_linear 2x2: pares (x, 9/5), (y, 7/5) na ordem das incógnitas");
}

void test_report_first_projections() {
  group("solve_values_report_primario");
  // T-05: *_report é a face primária; a legada é projeção dela (mesmos valores,
  // procedência descartada). Sistema 2x + y = 5; x + 3y = 6 ⇒ x = 9/5, y = 7/5.
  const std::vector<Expression> equations{
      cond_equal(make_add({make_mul({number(2), X()}), Y()}), number(5)),
      cond_equal(make_add({X(), make_mul({number(3), Y()})}), number(6))};
  const std::vector<Expression> unknowns{X(), Y()};
  SolveProvenance provenance;
  const auto reported = solve_values_report(equations, unknowns, {}, {}, provenance);
  const auto legacy = solve_values(equations, unknowns);
  // project_values: um valor por SOLUÇÃO (o primeiro binding), não por incógnita.
  check(reported.size() == 1 && reported[0].size() == 1 &&
            equivalent(reported[0].front(), rational(9, 5)) &&
            provenance.status == ProjectionStatus::Values &&
            provenance.failure == FailureKind::None,
        "solve_values_report: valor publicado com procedência Values");
  check(legacy.size() == reported.size() && legacy.size() == 1 &&
            equivalent(legacy[0].front(), rational(9, 5)),
        "solve_values (legado): mesma projeção do valor de solve_values_report");
  SolveProvenance instance_provenance;
  const auto instance_report = find_instance_report(equations, unknowns, {}, {}, instance_provenance);
  const auto instance = find_instance(equations, unknowns);
// REVIEW(contract)[LIKELY]: find_instance probe claim is x=9/5 and y=7/5, but only front() is checked; expected the second binding (y, 7/5) also pinned.
  check(instance.has_value() && instance_report.has_value() &&
            instance_provenance.status == ProjectionStatus::Values &&
            instance->size() == 2 && equivalent(instance->front().to, rational(9, 5)),
        "find_instance_report: testemunha com procedência Values; legado projeta a mesma");
  // Prova de ausência: a procedência distingue o que o vetor vazio/nullopt não diz.
  const std::vector<Expression> inconsistent{
      cond_equal(make_add({X(), Y()}), number(1)), cond_equal(make_add({X(), Y()}), number(2))};
  SolveProvenance empty_provenance;
  check(solve_values_report(inconsistent, unknowns, {}, {}, empty_provenance).empty() &&
            empty_provenance.status == ProjectionStatus::ProvenEmpty &&
            solve_values(inconsistent, unknowns).empty() &&
            !find_instance(inconsistent, unknowns).has_value(),
        "inconsistente: report prova ausência (ProvenEmpty); legados devolvem vazio/nullopt");
}

void test_inconsistent_and_nonlinear() {
  group("solve_linear_recusas");
  // x + y = 1; x + y = 2: inconsistente — prova de ausência, sem falha.
  const LinearPairSolution inconsistent =
      solve_linear({cond_equal(make_add({X(), Y()}), number(1)),
                    cond_equal(make_add({X(), Y()}), number(2))},
                   {X(), Y()});
  check(!inconsistent.unique && inconsistent.pairs.empty() &&
            inconsistent.failure == FailureKind::None,
        "solve_linear inconsistente: unique=false, sem pares, sem falha");
  // x*y = 1 fora da fatia linear: recusa tipada propaga.
  const LinearPairSolution nonlinear =
      solve_linear({cond_equal(make_mul({X(), Y()}), number(1))}, {X(), Y()});
// REVIEW(contract)[CONFIRMED]: solve_linear(x*y=1) probe -> unique=false, pairs empty, refusal NonlinearSystemOutsideSlice, failure InvalidArgument; this check omits failure; expected failure also pinned.
  check(!nonlinear.unique && nonlinear.pairs.empty() &&
            nonlinear.refusal == SolveRefusal::NonlinearSystemOutsideSlice,
        "solve_linear não-linear: refusal NonlinearSystemOutsideSlice");
}

}  // namespace

int symmath_suite_solver_linear_pairs() {
  test_unique_pairs();
  test_report_first_projections();
  test_inconsistent_and_nonlinear();
  return report("solver_linear_pairs OK");
}

SYM_MATH_REGISTER("solver_linear_pairs", "solver", symmath_suite_solver_linear_pairs)
