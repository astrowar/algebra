// Seções da família "calculus" do tour da superfície pública SymMath.
// Extraídas VERBATIM do monólito examples/api_tour.cpp (commit 22081aa) — o monólito continua
// sendo a referência byte-a-byte da saída; este cabeçalho permite construir um binário POR
// FAMÍLIA que caiba no orçamento de flash do ESP32 (medição: docs/size_ledger.md §exemplos).
// Requer tour_out.hpp antes; incluído UMA vez por TU (namespace anônimo).
#ifndef SYMMATH_EXAMPLES_TOUR_FAM_CALCULUS_HPP
#define SYMMATH_EXAMPLES_TOUR_FAM_CALCULUS_HPP

#include "tour_out.hpp"

namespace {

void sec_derivadas() {
  section("differentiate — operador FIRST-CLASS: derivada e no da arvore, nao string");
  say("  d/dx sin(x^2)  => " + format(differentiate(sin(pow(x, number(2))), x)));
  say("  3a derivada    => " + format(differentiate(sin(x), x, 3LL)));
  say("  mixed DiffVar  => " + format(differentiate(pow(x, number(2)) + sin(y * x), {diff_var(x), diff_var(y, number(2))})));
  const DerivativeVectorResult vetor = derive_vector(list({pow(x, number(2)), x * y}), x);
  std::string linha = "  derive_vector  => ";
  for (const Expression& d : vetor.derivatives) linha += format(d) + " ";
  say(linha + "| completa=" + yes_no(vetor.complete()) + " falta=" + failure_kind_name(vetor.failure));
  const Expression termo = derivative_term(sin(x), {1});
  say("  operador no   => " + format(termo) + " eh_derivada?=" + yes_no(is_derivative(termo)) +
      " ordens=" + std::to_string(derivative_orders(termo)[0]) + " total=" + std::to_string(total_order(termo)));
  say("  operator_form => " + format(operator_form(termo)(cos(x))));
}
// saída real:
//   d/dx sin(x^2)  => mul(cos(pow(x,2)),mul(2,x))
//   3a derivada    => mul(-1,cos(x))
//   mixed DiffVar  => add(add(mul(mul(-1,mul(mul(cos(mul(y,x)),x),x)),y),mul(-1,mul(sin(mul(y,x)),x))),mul(-1,mul(sin(mul(y,x)),x)))
//   derive_vector  => mul(2,x) y | completa=sim falta=none
//   operador no   => derivative(sin(x),list(1)) eh_derivada?=sim ordens=1 total=1
//   operator_form => apply(derivative(sin(x),list(1)),cos(x))

void sec_integrais_indefinidas() {
  section("integrate — primitivas FECHADAS com política de constante C e condicoes de dominio");
  const IntegrationResult seno = integrate(sin(x), x);
  say("  int sin        => " + format(seno.value) + " status=" + std::string(integration_status_name(seno.status)) +
      " livre_const=" + yes_no(seno.has_free_constant));
  const IntegrationResult recip = integrate(number(1) / x, x);
  say("  int 1/x        => " + format(recip.value) + " cond=" + format(recip.conditions) +
      " precisa_cond=" + yes_no(recip.needs_conditions()));
  const IntegrationResult tg = integrate(tan(x), x);
  say("  int tan        => " + format(tg.value) + " cond=" + format(tg.conditions) + " (DEC-11A: polos publicados como cond)");
  // AUSENCA HONESTA: e^{x^2} nao tem primitiva elementar — o modulo diz, nao fabrica.
  const IntegrationResult gauss = integrate(exp(x * x), x);
  say("  int e^(x^2)    => status=" + std::string(integration_status_name(gauss.status)) + " falta=" +
      std::string(failure_kind_name(gauss.failure)) + " (ausencia nomeada, PROVEN_NONELEMENTARY reservado p/ prova formal)");
}
// saída real:
//   int sin        => add(mul(-1,cos(x)),C) status=closed livre_const=sim
//   int 1/x        => add(log(x),C) cond=nonzero(add(x,0)) precisa_cond=sim
//   int tan        => add(mul(-1,log(cos(x))),C) cond=nonzero(cos(x)) (DEC-11A: polos publicados como cond)
//   int e^(x^2)    => status=unevaluated falta=not-supported (ausencia nomeada, PROVEN_NONELEMENTARY reservado p/ prova formal)

void sec_integrais_definidas() {
  // [XDO-07] QV2 item 6 (docs/TODO.md §DEC §APÊNDICE): o gap ux1 está FECHADO — polo simples
  // interior na fatia c/(a·x+b) publica PrincipalValueOnly + valor exato; política C cobre também
  // o pedido geral sem flag. Borda/ordem-par seguem Divergent (CAL-001).
  section("integrate_definite — DIVERGENCIA declarada (CAL-001) e PV de polo simples interior [XDO-07]");
  const IntegrationResult bordo = integrate_definite(number(1) / pow(x, number(2)), {IteratedRange{x, number(0), number(1)}});
  say("  int_0^1 1/x^2  => status=" + std::string(integration_status_name(bordo.status)) + " falta=" +
      std::string(failure_kind_name(bordo.failure)) + " (polo na borda: DIVERGE, declarado)");
  IntegrateOptions pv;
  pv.principal_value = true;
  const IntegrationResult simetrica = integrate_definite(number(1) / x, {IteratedRange{x, number(-1), number(1)}}, pv);
  say("  PV pedido [-1,1] 1/x => status=" + std::string(integration_status_name(simetrica.status)) +
      " resolvida=" + yes_no(simetrica.resolved()) + " valor=" + format(simetrica.value) +
      " (gap ux1 FECHADO via QV2 item 6: vale apenas como valor principal de Cauchy)");
  const IntegrationResult iterada = integrate_iterated(x * y, {IteratedRange{x, number(0), number(1)}, IteratedRange{y, number(0), number(1)}});
  say("  iterada x*y    => " + format(iterada.value) + " status=" + std::string(integration_status_name(iterada.status)));
  const IntegrationResult arco = integrate(number(1) / (pow(x, number(2)) + number(1)), x);
  say("  int 1/(1+x^2)  => " + format(arco.value) + " status=" + std::string(integration_status_name(arco.status)));
}
// saída real:
//   int_0^1 1/x^2  => status=divergent falta=none (polo na borda: DIVERGE, declarado)
//   PV pedido [-1,1] 1/x => status=principal-value-only resolvida=sim valor=0 (gap ux1 FECHADO via QV2 item 6: vale apenas como valor principal de Cauchy)
//   iterada x*y    => 1/4 status=closed
//   int 1/(1+x^2)  => add(arctan(x),C) status=closed

void sec_limites() {
  section("limit — Direction tipada e a CONVENCAO DEC-10=C pinada como golden");
  const LimitResult sinc = limit(sin(x) / x, limit_point(x, number(0)));
  say("  lim sin(x)/x   => " + format(sinc.value) + " " + std::string(limit_status_name(sinc.status)));
  const LimitResult lateral = limit(number(1) / x, limit_point(x, number(0), Direction{DirectionKind::FromAbove, Expression()}));
  say("  lim 1/x 0+     => " + format(lateral.value) + " " + std::string(limit_status_name(lateral.status)) +
      " dir=" + std::string(direction_kind_name(DirectionKind::FromAbove)));
  // DEC-10=C: ramo principal complexo assume; bilateral sqrt→0 devolve Exists=0 e ISSO e a
  // convencao temporária pinada — quando DEC-10=A chegar, este golden muda (e avisa).
  const LimitResult raiz = limit(sqrt(x), limit_point(x, number(0)));
  say("  lim sqrt 0 bilat=> " + format(raiz.value) + " " + std::string(limit_status_name(raiz.status)) + " <- DEC-10=C pin (convencao temporaria)");
  const LimitResult oscil = limit(sin(x), limit_point(x, positive_infinity()));
  say("  lim sin(+oo)   => status=" + std::string(limit_status_name(oscil.status)) + " (oscila: UNKNOWN honesto, nao 0)");
}

void sec_limites_vetorial() {
  const LimitVectorResult vetor = limit_vector(list({sin(x) / x, number(1) / x}), limit_point(x, number(0)));
  say("  vetorial       => completa=" + yes_no(vetor.complete()) + " bloqueada_em=" +
      std::to_string(vetor.blocked_at.value_or(0)) + " comp0=" + format(vetor.components[0].value) +
      " comp1=" + std::string(limit_status_name(vetor.components[1].status)));
}
// saída real:
//   lim sin(x)/x   => 1 exists
//   lim 1/x 0+     => +infinity exists dir=from-above
//   lim sqrt 0 bilat=> 0 exists <- DEC-10=C pin (convencao temporaria)
//   lim sin(+oo)   => status=unknown (oscila: UNKNOWN honesto, nao 0)
//   vetorial       => completa=nao bloqueada_em=1 comp0=1 comp1=does-not-exist

void sec_series() {
  section("series — residual O(x^n) e NO TIPADO (FnKind::BigO, CPL-10), truncamento Auditavel");
  const SeriesData seno = series(sin(x), x, 8);
  say("  series sin@0   => " + format(seno.expression) + " at_inf=" + yes_no(seno.at_infinity()));
  say("  taylor e^x     => " + format(taylor(exp(x), x, 5).expression));
  say("  truncate       => " + format(truncate_to_order(sin(x), x, 3)) + " residual?=" +
      yes_no(has_residual_term(truncate_to_order(sin(x), x, 3))));
  say("  normal_series  => " + format(normal_series(taylor(sin(x), x, 7))) + " (descarta o O(x^7))");
  say("  compose_series => " + format(compose_series(add({x, big_o(x, 3)}), add({pow(x, number(2)), big_o(x, 5)}))) +
      " (propaga o residual minimo)");
  // Laurent 1/sin em torno de 0 AINDA nao e produzido: ausencia null, nao serie errada.
  const SeriesData laurent = series(number(1) / sin(x), x, 3);
  say("  Laurent 1/sin  => " + format(laurent.expression) + " null?=" + yes_no(laurent.expression.is_null()) + " (ausencia honesta)");
  say("  ponto 1/no-inf => expansion_point=1: " + format(series(exp(x), x, 3, number(1)).expression) +
      " | at_inf(inf)=" + yes_no(series(exp(x), x, 4, positive_infinity()).at_infinity()));
}
// saída real:
//   series sin@0   => add(x,mul(-1/6,pow(x,3)),mul(1/120,pow(x,5)),mul(-1/5040,pow(x,7)),O(pow(x,8))) at_inf=nao
//   taylor e^x     => add(1,x,mul(1/2,pow(x,2)),mul(1/6,pow(x,3)),mul(1/24,pow(x,4)),O(pow(x,5)))
//   truncate       => add(x,O(pow(x,3))) residual?=sim
//   normal_series  => add(x,mul(-1/6,pow(x,3)),mul(1/120,pow(x,5))) (descarta o O(x^7))
//   compose_series => add(pow(x,2),O(pow(x,3))) (propaga o residual minimo)
//   Laurent 1/sin  => <null> null?=sim (ausencia honesta)
//   ponto 1/no-inf => expansion_point=1: <null> | at_inf(inf)=sim

}  // namespace

#endif  // SYMMATH_EXAMPLES_TOUR_FAM_CALCULUS_HPP
