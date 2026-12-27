// calculus_limit_api — cobertura de src/calculus/limit.cpp (porta pública `limit`):
// nomes de DirectionKind/LimitStatus, guardas de entrada, forma-equação de alvo
// (ambos os lados), política Always de condições e limit_nested vazio.
#include "harness.hpp"

#include <symmath/calculus/limit.hpp>
#include <symmath/core/assumptions.hpp>
#include <symmath/core/expression.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

void scenario_nomes() {
  check(std::string(direction_kind_name(DirectionKind::TwoSided)) == "two-sided", "[NOME] two-sided");
  check(std::string(direction_kind_name(DirectionKind::FromAbove)) == "from-above", "[NOME] from-above");
  check(std::string(direction_kind_name(DirectionKind::FromBelow)) == "from-below", "[NOME] from-below");
  check(std::string(direction_kind_name(DirectionKind::Complex)) == "complex", "[NOME] complex");
  check(std::string(direction_kind_name(DirectionKind::Angle)) == "angle", "[NOME] angle");
  check(std::string(limit_status_name(LimitStatus::Exists)) == "exists", "[NOME] exists");
  check(std::string(limit_status_name(LimitStatus::DoesNotExist)) == "does-not-exist", "[NOME] does-not-exist");
  check(std::string(limit_status_name(LimitStatus::Bounded)) == "bounded", "[NOME] bounded");
  check(std::string(limit_status_name(LimitStatus::Unknown)) == "unknown", "[NOME] unknown");
}

void scenario_guardas_de_entrada() {
  // Expressão nula ou variável não-Symbol: InvalidArgument tipado, nunca trap.
  check(limit(Expression(), limit_point(X(), number(1))).failure == FailureKind::InvalidArgument,
        "[GUARDA] limit com expressão nula => InvalidArgument");
  check(limit(X(), limit_point(number(2), number(1))).failure == FailureKind::InvalidArgument,
        "[GUARDA] limit com variável não-Symbol => InvalidArgument");
  // Aproximado (~) como entrada: contrato "nunca aproxima" é validado.
  check(limit(approximate(Numeric{1.5}), limit_point(X(), number(1))).failure ==
            FailureKind::InvalidArgument,
        "[GUARDA] limit de valor aproximado => InvalidArgument");
  // Direções Complex/Angle sem algoritmo: Unknown honesto (ausência, não palpite).
  Direction complex_dir; complex_dir.kind = DirectionKind::Complex;
  const LimitResult r_complex = limit(X(), LimitPoint{X(), number(0), complex_dir});
  check(r_complex.status == LimitStatus::Unknown && r_complex.failure == FailureKind::None,
        "[DIRECAO] Complex sem algoritmo => Unknown honesto");
  Direction angle_dir; angle_dir.kind = DirectionKind::Angle;
  const LimitResult r_angle = limit(X(), LimitPoint{X(), number(0), angle_dir});
  check(r_angle.status == LimitStatus::Unknown, "[DIRECAO] Angle sem algoritmo => Unknown honesto");
}

void scenario_forma_equacao_de_alvo() {
  const Expression poly = make_add({make_pow(X(), number(2)), number(1)});
  // x == a ≡ a (forma-equação normalizada na entrada de limit()).
  const LimitResult via_eq = limit(poly, limit_point(X(), cond_equal(X(), number(3))));
  check(via_eq.status == LimitStatus::Exists && expr_equal(via_eq.value, number(10)),
        "[EQUACAO] lim(x^2+1, x, x==3) = 10");
  // Lado trocado: a == x ≡ a.
  const LimitResult via_eq_swapped = limit(poly, limit_point(X(), cond_equal(number(3), X())));
  check(via_eq_swapped.status == LimitStatus::Exists && expr_equal(via_eq_swapped.value, number(10)),
        "[EQUACAO] lim(x^2+1, x, 3==x) = 10 (lados trocados)");
}

void scenario_politica_always_condicoes() {
  // Cancelamento com política Always registra var- != alvo como condição.
  LimitOptions always;
  always.conditions = ConditionPolicy::Always;
  const Expression ratio = make_mul({make_add({make_pow(X(), number(2)), number(-1)}),
                                     make_pow(make_add({X(), number(-1)}), number(-1))});
  const LimitResult r = limit(ratio, limit_point(X(), number(1)), Assumptions{}, always);
  check(r.status == LimitStatus::Exists && expr_equal(r.value, number(2)),
        "[ALWAYS] lim((x^2-1)/(x-1), x, 1) = 2 com política Always");
  check(!r.conditions.empty(), "[ALWAYS] cancelamento registra condição nonzero(x-1)");
}

// [C-F04] Cauda de Gamma (Stirling) + accum_bounds: publicado só com intervalo provado.
void scenario_gamma_stirling_accum_bounds() {
  const Expression inf = positive_infinity();
  // gamma(1/x+3): argumento -> 3 (finito), valor exato Gamma(3) = 2 — sem intervalo.
  const LimitResult finite = limit(gamma(make_add({number(1) / X(), number(3)})),
                                   limit_point(X(), inf));
  check(finite.status == LimitStatus::Exists && expr_equal(finite.value, number(2)),
        "[C-F04] lim gamma(1/x+3), x->+oo == 2 (valor exato, não Stirling)");
  check(!finite.accum_bounds.has_value(),
        "[C-F04] limite finito exato não publica accum_bounds");
  // Stirling: gamma(x+3) -> +∞ com faixa eventual (1, +∞) provada.
  const LimitResult stirling = limit(gamma(make_add({X(), number(3)})), limit_point(X(), inf));
  check(stirling.status == LimitStatus::Exists && expr_equal(stirling.value, inf),
        "[C-F04] lim gamma(x+3), x->+oo == +oo (cauda de Stirling)");
  check(stirling.accum_bounds.has_value() && expr_equal(stirling.accum_bounds->first, number(1)) &&
            expr_equal(stirling.accum_bounds->second, inf),
        "[C-F04] Stirling publica accum_bounds (1, +oo)");
  const LimitResult stirling_neg = limit(gamma(make_pow(X(), number(2))), limit_point(X(), negative_infinity()));
  check(stirling_neg.status == LimitStatus::Exists && expr_equal(stirling_neg.value, inf) &&
            stirling_neg.accum_bounds.has_value(),
        "[C-F04] gamma(x^2) em -oo também -> +oo (argumento -> +oo via grau par)");
  // Argumento -> -∞ atravessa polos de Gamma: ausência honesta, sem intervalo.
  const LimitResult poles = limit(gamma(make_add({make_mul({number(2), X()}), number(1)})),
                                  limit_point(X(), negative_infinity()));
  check(poles.status == LimitStatus::Unknown && !poles.accum_bounds.has_value(),
        "[C-F04] gamma(2x+1) em -oo: Unknown sem accum_bounds (polos atravessados)");
  // Oscilação sin/cos: Bounded com faixa exata [-1, 1], em ±∞ e em alvo finito.
  const LimitResult osc_inf = limit(sin(X()), limit_point(X(), inf));
  check(osc_inf.status == LimitStatus::Bounded && osc_inf.accum_bounds.has_value() &&
            expr_equal(osc_inf.accum_bounds->first, number(-1)) &&
            expr_equal(osc_inf.accum_bounds->second, number(1)),
        "[C-F04] lim sin(x), x->+oo == Bounded com accum_bounds (-1, 1)");
  const LimitResult osc_finite = limit(sin(number(1) / X()), limit_point(X(), number(0)));
  check(osc_finite.status == LimitStatus::Bounded && osc_finite.accum_bounds.has_value() &&
            expr_equal(osc_finite.accum_bounds->first, number(-1)),
        "[C-F04] lim sin(1/x), x->0 == Bounded com accum_bounds (-1, 1)");
  // Sem intervalo provado, nada é publicado: sin(x)+1 não é oscilação de topo.
  const LimitResult shifted = limit(make_add({sin(X()), number(1)}), limit_point(X(), inf));
  check(shifted.status == LimitStatus::Unknown && !shifted.accum_bounds.has_value(),
        "[C-F04] lim sin(x)+1, x->+oo: sem intervalo provado, accum_bounds vazio");
}

void scenario_limit_nested_vazio() {
  const LimitResult r = limit_nested(X(), std::vector<LimitPoint>{});
  check(r.failure == FailureKind::InvalidArgument,
        "[NESTED] limit_nested com lista vazia => InvalidArgument");
}

void scenario_limit_vector_e_nested() {
  // limit_vector: mesma ponto para todos os elementos do List, em ordem.
  const Expression vec = list({make_pow(X(), number(2)), make_mul({number(2), X()})});
  const LimitVectorResult ok_vec = limit_vector(vec, limit_point(X(), number(3)));
  check(ok_vec.failure == FailureKind::None && ok_vec.components.size() == 2,
        "[VECTOR] limit_vector([x^2, 2x], x, 3) resolve os dois componentes");
  if (ok_vec.components.size() == 2) {
    check(expr_equal(ok_vec.components[0].value, number(9)) &&
              expr_equal(ok_vec.components[1].value, number(6)),
          "[VECTOR] componentes 9 e 6");
  }
  // Entrada sem nó List: InvalidArgument nomeado.
  check(limit_vector(X(), limit_point(X(), number(3))).failure == FailureKind::InvalidArgument,
        "[VECTOR] limit_vector sem List => InvalidArgument");
  // limit_nested com dois pontos: lim(lim(x, x, 2), y, 1) — o primeiro resolve, o segundo opera.
  const LimitResult nested = limit_nested(make_add({X(), symbol("y")}),
                                          std::vector<LimitPoint>{limit_point(X(), number(2)),
                                                                  limit_point(symbol("y"), number(1))});
  check(nested.status == LimitStatus::Exists && expr_equal(nested.value, number(3)),
        "[NESTED] limit_nested(x+y, x->2, y->1) = 3");
  // limit_multivariate: GAP documentado — ausência honesta (NotSupported), nunca palpite.
  check(limit_multivariate(X(), std::vector<LimitPoint>{limit_point(X(), number(1))}).failure ==
            FailureKind::NotSupported,
        "[MULTIVARIATE] limite multivariado simultâneo => NotSupported (gap documentado)");
  // Alvo estendido não-∞ (ComplexInfinity/Indeterminate): Unknown honesto.
  check(limit(X(), limit_point(X(), complex_infinity())).status == LimitStatus::Unknown,
        "[EXTENDED] alvo ComplexInfinity => Unknown honesto");
  check(limit(X(), limit_point(X(), indeterminate())).status == LimitStatus::Unknown,
        "[EXTENDED] alvo Indeterminate => Unknown honesto");
}

}  // namespace

static int symmath_suite_calculus_limit_api() {
  std::cout << "SymMath — CALCULUS-LIMIT-API (porta pública limit)\n";
  scenario("nomes", scenario_nomes);
  scenario("guardas_de_entrada", scenario_guardas_de_entrada);
  scenario("forma_equacao_de_alvo", scenario_forma_equacao_de_alvo);
  scenario("politica_always_condicoes", scenario_politica_always_condicoes);
  scenario("limit_nested_vazio", scenario_limit_nested_vazio);
  scenario("gamma_stirling_accum_bounds", scenario_gamma_stirling_accum_bounds);
  scenario("limit_vector_e_nested", scenario_limit_vector_e_nested);
  return report("calculus_limit_api valida a porta limit");
}

SYM_MATH_REGISTER("calculus_limit_api", "calculus", symmath_suite_calculus_limit_api)
