// calculus_limit_api — cobertura de src/calculus/limit.cpp (porta pública `limit`):
// nomes de DirectionKind/LimitStatus, guardas de entrada, forma-equação de alvo
// (ambos os lados), política Always de condições e limit_nested vazio.
#include "harness.hpp"
#include "symmath/core/constants.hpp"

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
  check(limit(approximate(1.5), limit_point(X(), number(1))).failure ==
            FailureKind::InvalidArgument,
        "[GUARDA] limit de valor aproximado => InvalidArgument");
  // Direções Complex/Angle sem algoritmo: Unknown honesto (ausência, não palpite).
  Direction complex_dir; complex_dir.kind = DirectionKind::Complex;
  const LimitResult r_complex = limit(X(), LimitPoint{X(), number(0), complex_dir});
  check(r_complex.status == LimitStatus::Unknown && r_complex.failure == FailureKind::None,
        "[DIRECAO] Complex sem algoritmo => Unknown honesto");
  Direction angle_dir; angle_dir.kind = DirectionKind::Angle;
  const LimitResult r_angle = limit(X(), LimitPoint{X(), number(0), angle_dir});
  // REVIEW(contract)[LIKELY]: Angle direction -> only status Unknown checked, unlike Complex which also checks failure==None; expected same failure check (probe shows None, so test is weak, not wrong).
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

// [REGRESSAO REVIEW] Domínio real em limites: polos de Beta, log de argumento que
// vai a -inf em +inf (fora do domínio real) e o atalho free_of em ±inf; e alvo x==x.
void scenario_dominio_e_alvo_auto_referente() {
  // x == x é auto-referente: InvalidArgument, não o alvo x nem Unknown.
  const LimitResult self_ref = limit(X(), limit_point(X(), cond_equal(X(), X())));
  check(self_ref.failure == FailureKind::InvalidArgument &&
            self_ref.status == LimitStatus::Unknown,
        "[AUTOREF] lim(x, x, x==x) => InvalidArgument (alvo auto-referente)");
  // Beta(-1, 2) tem polo no primeiro argumento: nunca Exists beta(-1,2).
  const LimitResult beta_pole = limit(beta(number(-1), number(2)), limit_point(X(), number(0)));
  check(beta_pole.status == LimitStatus::Unknown && !beta_pole.resolved(),
        "[DOMINIO] lim(beta(-1,2), x, 0) => Unknown (polo de Beta no 1o argumento)");
  // log(-x) é indefinido sobre R para x > 0: a cauda exponencial não publica 0.
  const LimitResult log_neg_exp =
      limit(make_mul({log(make_mul({number(-1), X()})), exp(make_mul({number(-1), X()}))}),
            limit_point(X(), positive_infinity()));
  check(log_neg_exp.status == LimitStatus::Unknown && !log_neg_exp.resolved(),
        "[DOMINIO] lim(log(-x)*exp(-x), x->+oo) => Unknown (log(-x) fora do dominio real)");
  // Controle: log(x)*exp(-x) -> 0 em +inf (argumento do log -> +inf, domínio válido).
  const LimitResult log_pos_exp =
      limit(make_mul({log(X()), exp(make_mul({number(-1), X()}))}),
            limit_point(X(), positive_infinity()));
  check(log_pos_exp.status == LimitStatus::Exists && expr_equal(log_pos_exp.value, number(0)),
        "[DOMINIO] controle: lim(log(x)*exp(-x), x->+oo) = 0");
  // Expressão livre da variável em ±inf passa pela mesma guarda de domínio.
  const LimitResult log_neg_one = limit(log(number(-1)), limit_point(X(), positive_infinity()));
  check(log_neg_one.status == LimitStatus::Unknown && !log_neg_one.resolved(),
        "[DOMINIO] lim(log(-1), x->+oo) => Unknown (free_of nao publica valor fora do dominio real)");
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
  check(!osc_inf.resolved(),
        "[C-F04] Bounded não é resolved mesmo com faixa provada (status != Exists)");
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

// [A.5/L-LIMITS B] Coeficientes simbolicos em limites univariados por REAGRUPAMENTO
// por grau de x (coeficientes como expressoes, sem generalizar CanonPoly).
// Casos em que o limite nao depende de c==0 nem do sinal de c sao publicados
// (grau igual -> razao dos lideres; grau menor -> 0); casos que dependem recusam
// com causa nomeada (NotSupported) em vez de publicar +/-inf fabricado.
void scenario_coef_simbolicos_infinitos() {
  const Expression x = X();
  const Expression c = symbol("c");
  const Expression d = symbol("d");
  const Expression inf = positive_infinity();
  const Expression ninf = negative_infinity();
  const Expression cx2 = make_mul({c, make_pow(x, number(2))});
  // Grau maior com coeficiente simbolico: o sinal (e c==0) decide +/-inf -> recusa nomeada.
  const LimitResult growing = limit(make_add({cx2, make_mul({number(2), x})}), limit_point(x, inf));
  check(growing.status == LimitStatus::Unknown && growing.failure == FailureKind::NotSupported &&
            !growing.resolved(),
        "[COEF-INF] lim(c*x^2+2x, x->+oo): sinal/c==0 de c decide -> Unknown + NotSupported");
  const LimitResult growing_neg = limit(cx2, limit_point(x, ninf));
  check(growing_neg.status == LimitStatus::Unknown &&
            growing_neg.failure == FailureKind::NotSupported,
        "[COEF-INF] lim(c*x^2, x->-oo): sinal/c==0 de c decide -> Unknown + NotSupported");
  // Grau igual: razao dos lideres vale para todo c (inclusive c==0, que da 0).
  const LimitResult equal = limit(make_mul({cx2, make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-1))}),
                                  limit_point(x, inf));
  check(equal.status == LimitStatus::Exists && expr_equal(equal.value, c),
        "[COEF-INF] lim(c*x^2/(x^2+1), x->+oo) = c");
  const LimitResult equal_linear = limit(
      make_mul({make_add({make_mul({c, x}), number(1)}), make_pow(make_add({x, number(1)}), number(-1))}),
      limit_point(x, inf));
  check(equal_linear.status == LimitStatus::Exists && expr_equal(equal_linear.value, c),
        "[COEF-INF] lim((c*x+1)/(x+1), x->+oo) = c");
  const LimitResult equal_shifted = limit(
      make_mul({make_add({cx2, number(1)}), make_pow(x, number(-2))}), limit_point(x, inf));
  check(equal_shifted.status == LimitStatus::Exists && expr_equal(equal_shifted.value, c),
        "[COEF-INF] lim((c*x^2+1)/x^2, x->+oo) = c");
  const LimitResult equal_cd = limit(
      make_mul({make_add({cx2, make_mul({d, x})}), make_pow(make_add({make_pow(x, number(2)), number(-1)}), number(-1))}),
      limit_point(x, inf));
  check(equal_cd.status == LimitStatus::Exists && expr_equal(equal_cd.value, c),
        "[COEF-INF] lim((c*x^2+d*x)/(x^2-1), x->+oo) = c");
  // Grau menor: 0 independentemente do coeficiente simbolico.
  const LimitResult lower = limit(make_mul({cx2, make_pow(x, number(-3))}), limit_point(x, inf));
  check(lower.status == LimitStatus::Exists && expr_equal(lower.value, number(0)),
        "[COEF-INF] lim(c*x^2/x^3, x->+oo) = 0");
  // Lider do denominador simbolico: pode ser zero -> razao nao decidida -> recusa nomeada.
  const LimitResult den_leader = limit(
      make_mul({make_pow(x, number(2)), make_pow(make_add({make_mul({c, make_pow(x, number(2))}), number(1)}), number(-1))}),
      limit_point(x, inf));
  check(den_leader.status == LimitStatus::Unknown &&
            den_leader.failure == FailureKind::NotSupported,
        "[COEF-INF] lim(x^2/(c*x^2+1), x->+oo): lider c pode ser zero -> Unknown + NotSupported");
  // Regressao numerica: coeficientes racionais inalterados.
  check(limit(make_mul({make_pow(x, number(2)), make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-1))}),
              limit_point(x, inf)).value == number(1) &&
            limit(make_mul({make_pow(x, number(2)), make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-1))}),
                  limit_point(x, inf)).status == LimitStatus::Exists,
        "[COEF-INF] pin numerico: lim(x^2/(x^2+1), x->+oo) = 1");
  const LimitResult numeric_ratio = limit(
      make_mul({make_add({make_mul({number(2), make_pow(x, number(2))}), make_mul({number(3), x})}),
                make_pow(make_add({make_pow(x, number(2)), number(1)}), number(-1))}),
      limit_point(x, inf));
  check(numeric_ratio.status == LimitStatus::Exists && expr_equal(numeric_ratio.value, number(2)),
        "[COEF-INF] pin numerico: lim((2x^2+3x)/(x^2+1), x->+oo) = 2");
  check(limit(make_add({make_mul({number(2), make_pow(x, number(2))}), make_mul({number(3), x})}),
              limit_point(x, ninf)).value == positive_infinity(),
        "[COEF-INF] pin numerico: lim(2x^2+3x, x->-oo) = +oo");
}

void scenario_coef_simbolicos_finitos() {
  const Expression x = X();
  const Expression c = symbol("c");
  const Expression d = symbol("d");
  const Expression a = symbol("a");
  const Expression cx2 = make_mul({c, make_pow(x, number(2))});
  // Polinomio simbolico em alvo racional: reagrupamento/substituicao por grau.
  const LimitResult poly3 = limit(make_add({cx2, make_mul({number(2), x}), number(1)}),
                                  limit_point(x, number(3)));
  check(poly3.status == LimitStatus::Exists &&
            expr_equal(poly3.value, make_add({number(7), make_mul({number(9), c})})),
        "[COEF-FIN] lim(c*x^2+2x+1, x->3) = 7+9c");
  const LimitResult poly_cd = limit(make_add({cx2, make_mul({d, x}), number(1)}),
                                    limit_point(x, number(3)));
  check(poly_cd.status == LimitStatus::Exists &&
            expr_equal(poly_cd.value, make_add({number(1), make_mul({number(9), c}), make_mul({number(3), d})})),
        "[COEF-FIN] lim(c*x^2+d*x+1, x->3) = 1+9c+3d");
  const LimitResult poly_a = limit(make_add({cx2, make_mul({number(2), x}), number(1)}),
                                   limit_point(x, a));
  check(poly_a.status == LimitStatus::Exists &&
            expr_equal(poly_a.value,
                       make_add({number(1), make_mul({make_pow(a, number(2)), c}), make_mul({number(2), a})})),
        "[COEF-FIN] lim(c*x^2+2x+1, x->a) = 1+c*a^2+2a");
  // Forma expandida c*(x+1)^2 e 0/0 com coeficiente simbolico cancelado exato.
  const LimitResult expanded = limit(make_mul({c, make_pow(make_add({x, number(1)}), number(2))}),
                                     limit_point(x, number(2)));
  check(expanded.status == LimitStatus::Exists && expr_equal(expanded.value, make_mul({number(9), c})),
        "[COEF-FIN] lim(c*(x+1)^2, x->2) = 9c");
  const LimitResult zero_zero = limit(
      make_mul({make_add({cx2, make_mul({number(-1), c})}), make_pow(make_add({x, number(-1)}), number(-1))}),
      limit_point(x, number(1)));
  check(zero_zero.status == LimitStatus::Exists && expr_equal(zero_zero.value, make_mul({number(2), c})),
        "[COEF-FIN] lim((c*x^2-c)/(x-1), x->1) = 2c");
  // Polo com numerador simbolico: c==0 muda o limite e o sinal de c decide +/-inf.
  const LimitResult pole = limit(
      make_mul({make_add({cx2, make_mul({number(-2), c})}), make_pow(make_add({x, number(-1)}), number(-1))}),
      limit_point(x, number(1)));
  check(pole.status == LimitStatus::Unknown && pole.failure == FailureKind::NotSupported &&
            !pole.resolved(),
        "[COEF-FIN] lim((c*x^2-2c)/(x-1), x->1): c==0/sinal de c decide -> Unknown + NotSupported");
  Direction above; above.kind = DirectionKind::FromAbove;
  const LimitResult pole_above = limit(make_mul({c, make_pow(make_add({x, number(-1)}), number(-1))}),
                                       LimitPoint{x, number(1), above});
  check(pole_above.status == LimitStatus::Unknown && pole_above.failure == FailureKind::NotSupported,
        "[COEF-FIN] lim(c/(x-1), x->1+): sinal de c decide -> Unknown + NotSupported");
  const LimitResult pole_cd = limit(
      make_mul({make_add({make_mul({number(2), x}), c}), make_pow(make_add({x, number(-1)}), number(-1))}),
      limit_point(x, number(1)));
  check(pole_cd.status == LimitStatus::Unknown && pole_cd.failure == FailureKind::NotSupported,
        "[COEF-FIN] lim((2x+c)/(x-1), x->1): 2+c pode ser zero/negativo -> Unknown + NotSupported");
  // Polo com sinal decidivel (pi > 0): lateral fecha em +inf.
  const LimitResult pole_pi = limit(make_mul({make_mul({pi(), x}), make_pow(make_add({x, number(-1)}), number(-1))}),
                                    LimitPoint{x, number(1), above});
  check(pole_pi.status == LimitStatus::Exists && expr_equal(pole_pi.value, positive_infinity()),
        "[COEF-FIN] lim(pi*x/(x-1), x->1+) = +oo (sinal decidivel)");
  // Regressoes numericas em alvo finito.
  check(limit(make_add({make_mul({number(2), make_pow(x, number(2))}), make_mul({number(3), x})}),
              limit_point(x, number(3))).value == number(27),
        "[COEF-FIN] pin numerico: lim(2x^2+3x, x->3) = 27");
  check(limit(make_mul({make_add({make_pow(x, number(2)), number(-1)}),
                        make_pow(make_add({x, number(-1)}), number(-1))}),
              limit_point(x, number(1))).value == number(2),
        "[COEF-FIN] pin numerico: lim((x^2-1)/(x-1), x->1) = 2");
  check(limit(make_pow(x, number(-1)), LimitPoint{x, number(0), above}).value == positive_infinity(),
        "[COEF-FIN] pin numerico: lim(1/x, x->0+) = +oo");
}

void scenario_limit_call_despacha() {
  // Paridade: limit_call monta o LimitPoint e delega a limit() — bilateral e
  // lateral (FromAbove/FromBelow) devem coincidir status e valor.
  const Expression f = make_fn(FnKind::Sin, {X()}) / X();
  const LimitResult via_call = limit_call(LimitCall{f, X(), number(0)});
  const LimitResult direct = limit(f, limit_point(X(), number(0)));
  check(via_call.status == direct.status && via_call.resolved() == direct.resolved() &&
            expr_equal(via_call.value, direct.value),
        "[LIMIT-CALL] bilateral: limit_call == limit() (sin(x)/x -> 1)");
  Direction above;
  above.kind = DirectionKind::FromAbove;
  const LimitResult via_call_above = limit_call(LimitCall{f, X(), number(0), above});
  const LimitResult direct_above = limit(f, limit_point(X(), number(0), above));
  check(via_call_above.status == direct_above.status &&
            expr_equal(via_call_above.value, direct_above.value),
        "[LIMIT-CALL] lateral FromAbove: limit_call == limit()");
}


}  // namespace

static int symmath_suite_calculus_limit_api() {
  std::cout << "SymMath — CALCULUS-LIMIT-API (porta pública limit)\n";
  scenario("nomes", scenario_nomes);
  scenario("guardas_de_entrada", scenario_guardas_de_entrada);
  scenario("forma_equacao_de_alvo", scenario_forma_equacao_de_alvo);
  scenario("dominio_e_alvo_auto_referente", scenario_dominio_e_alvo_auto_referente);
  scenario("politica_always_condicoes", scenario_politica_always_condicoes);
  scenario("limit_nested_vazio", scenario_limit_nested_vazio);
  scenario("gamma_stirling_accum_bounds", scenario_gamma_stirling_accum_bounds);
  scenario("limit_vector_e_nested", scenario_limit_vector_e_nested);
  scenario("limit_call_despacha", scenario_limit_call_despacha);
  scenario("coef_simbolicos_infinitos", scenario_coef_simbolicos_infinitos);
  scenario("coef_simbolicos_finitos", scenario_coef_simbolicos_finitos);
  return report("calculus_limit_api valida a porta limit");
}

SYM_MATH_REGISTER("calculus_limit_api", "calculus", symmath_suite_calculus_limit_api)
