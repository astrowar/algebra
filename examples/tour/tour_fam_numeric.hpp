// Seções da família "numeric" do tour da superfície pública SymMath.
// Extraídas VERBATIM do monólito examples/api_tour.cpp (commit 22081aa) — o monólito continua
// sendo a referência byte-a-byte da saída; este cabeçalho permite construir um binário POR
// FAMÍLIA que caiba no orçamento de flash do ESP32 (medição: docs/size_ledger.md §exemplos).
// Requer tour_out.hpp antes; incluído UMA vez por TU (namespace anônimo).
#ifndef SYMMATH_EXAMPLES_TOUR_FAM_NUMERIC_HPP
#define SYMMATH_EXAMPLES_TOUR_FAM_NUMERIC_HPP

#include "tour_out.hpp"

namespace {

void sec_numeric_valores() {
  section("eixo numerico — o TIPO diz quanto se sabe (DEC-07=B: ausencia antes de precisao fingida)");
  const Approximation irracional = n_value(sqrt(number(2)), 20);
  say("  n_value sqrt2   => exato=" + yes_no(irracional.exact()) + " confiavel=" + yes_no(irracional.trustworthy()) +
      " cota=" + std::string(bound_kind_name(irracional.bound)) + " (sem politica double: AUSENCIA declarada)");
  const Approximation racional = n_value(add({number(1), rational(1, 3)}), 16);
  say("  n_value 1+1/3   => " + rat(racional.value) + " exato=" + yes_no(racional.exact()) + " cota=" + std::string(bound_kind_name(racional.bound)));
  const FindRootResult bissecao = find_root_bracketed(pow(x, number(2)) - number(2), x, Rational{1}, Rational{2});
  say("  bissecao sqrt2  => st=" + std::string(numeric_status_name(bissecao.status)) + " iters=" + std::to_string(bissecao.iterations) +
      " cota=" + std::string(bound_kind_name(bissecao.point[0].re.bound)) + " val=" + rat(bissecao.point[0].re.value) +
      " erro<=" + rat(bissecao.point[0].re.error));
  const RootsResult cúbicas = nroots(pow(x, number(3)) - x, x);
  std::string linha = "  nroots x^3-x   => completo=" + yes_no(cúbicas.complete) + " st=" + numeric_status_name(cúbicas.status);
  for (const ComplexApproximation& raiz : cúbicas.roots) linha += " (" + rat(raiz.re.value) + "," + rat(raiz.im.value) + ")";
  say(linha + " mult=" + std::to_string(cúbicas.multiplicities.size()));
}
// saída real:
//   n_value sqrt2   => exato=nao confiavel=nao cota=unknown (sem politica double: AUSENCIA declarada)
//   n_value 1+1/3   => 4/3 exato=sim cota=rigorous
//   bissecao sqrt2  => st=converged iters=50 cota=rigorous val=3184525836262887/2251799813685248 erro<=1/2251799813685248
//   nroots x^3-x   => completo=sim st=converged (-1/1,0/1) (0/1,0/1) (1/1,0/1) mult=3

void sec_numeric_integral_sum() {
  section("numeric integral/sum — convergencia COM witnesses (avaliacoes, warnings); intervalos infinitos = ausencia");
  const NIntegrationResult finito = nintegrate(exp(-pow(x, number(2))), {IteratedRange{x, number(0), number(1)}});
  std::string linha = "  nintegrate [0,1] => " + rat(finito.value.value) + " st=" + numeric_status_name(finito.status) +
                      " avaliacoes=" + std::to_string(finito.evaluations);
  for (const NumericWarning aviso : finito.warnings) { linha += " warn="; linha += numeric_warning_name(aviso); }
  say(linha + " falta=" + failure_kind_name(finito.failure));
  const NIntegrationResult infinito = nintegrate(exp(-pow(x, number(2))), {IteratedRange{x, negative_infinity(), positive_infinity()}});
  say("  nintegrate R     => st=" + std::string(numeric_status_name(infinito.status)) + " falta=" + std::string(failure_kind_name(infinito.failure)) +
      " (intervalo infinito fora do estagio atual: AUSENCIA com motivo)");
}

void sec_numeric_sumas() {
  const NSumResult parcial = nsum(number(1) / pow(symbol("k"), number(2)), symbol("k"), number(1), number(100));
  say("  nsum Basel@100   => st=" + std::string(numeric_status_name(parcial.status)) + " converg_verificada=" +
      yes_no(parcial.convergence_verified) + " metodo=" + std::string(sum_method_name(parcial.method_used)) +
      " val Numer=/Denom= " + parcial.value.value.numerator().to_decimal().substr(0, 12) + "... (fração exata de 97 dígitos)");
  const NSumResult produto = nproduct(rational(1, 2), symbol("k"), number(1), number(10));
  say("  nproduct (1/2)^k => " + rat(produto.value.value) + " (=1/1024 exato) st=" + std::string(numeric_status_name(produto.status)));
  const NIntegrationResult caixa_preto = nintegrate_black_box([](const std::vector<Numeric>& amostra) { return amostra[0] * amostra[0]; },
                                                             {IteratedRange{x, number(0), number(1)}});
  say("  black_box x^2    => " + rat(caixa_preto.value.value) + " (≈1/3) st=" + std::string(numeric_status_name(caixa_preto.status)));
}
// saída real:
//   nintegrate [0,1] => 186706033203107/250000000000000 st=converged avaliacoes=3657 warn=goal-above-working-precision falta=none
//   nintegrate R     => st=not-converged falta=not-supported (intervalo infinito fora do estagio atual: AUSENCIA com motivo)
//   nsum Basel@100   => st=converged converg_verificada=sim metodo=direct val Numer=/Denom= 158950869413... (fração exata de 97 dígitos)
//   nproduct (1/2)^k => 1/1024 (=1/1024 exato) st=converged
//   black_box x^2    => 333333333333333/1000000000000000 (≈1/3) st=converged

void sec_numeric_ode() {
  section("ODE vetorial RK4 (NUM-03) — nos RACIONAIS, interpolante, reached exato");
  OdeSystem sistema;
  const Expression ys = symbol("y");
  sistema.equations = {cond_equal(derivative_term(ys, {1}), custom_function(ys.symbol_identity(), {x}))};
  sistema.conditions = {cond_equal(custom_function(ys.symbol_identity(), {number(0)}), number(1))};
  sistema.unknowns = {ys};
  sistema.variable = x;
  OdeOptions opcoes;
  opcoes.starting_step = Rational(1, 50);
  const OdeSolution solucao = ode_solve_numeric(sistema, OdeRange{number(0), number(1)}, opcoes);
  say("  y'=y y(0)=1    => st=" + std::string(numeric_status_name(solucao.status)) + " passos=" + std::to_string(solucao.steps) +
      " alcancou=" + rat(solucao.reached) + " nos=" + std::to_string(solucao.branches[0].nodes.size()));
  const Approximation em_um = interpolate(solucao.branches[0], 0, Rational{1});
  say("  y(1)           => " + rat(em_um.value) + " (≈ e=2.718281828... dentro de 1e-9) cota=" + std::string(bound_kind_name(em_um.bound)));
  say("  metodo         => " + std::string(ode_method_name(OdeMethod::ExplicitRungeKutta)));
}
// saída real:
//   y'=y y(0)=1    => st=converged passos=50 alcancou=1/1 nos=51
//   y(1)           => 2718281824894561/1000000000000000 (≈ e=2.718281828... dentro de 1e-9) cota=unknown
//   metodo         => explicit-runge-kutta

void sec_numeric_otimizacao() {
  section("otimizacao — escopo LOCAL declarado; optimalidade nao se prova por amostragem");
  const OptimizationResult minimo = n_minimize(pow(x - number(3), number(2)), {x});
  say("  min (x-3)^2   => val=" + rat(minimo.value.value) + " st=" + std::string(numeric_status_name(minimo.status)) +
      " escopo=" + std::string(optimization_scope_name(minimo.scope)));
  const OptimizationResult por_ponto = find_minimum(pow(x - number(3), number(2)), {StartPoint{x, number(0)}});
  say("  find_minimum  => val=" + rat(por_ponto.value.value) + " st=" + std::string(numeric_status_name(por_ponto.status)) +
      " pt=" + rat(por_ponto.point[0].re.value));
  // Parametro livre: o minimizador RECUSA descartar b como neutro — ausencia structurada.
  const OptimizationResult parametrico = find_minimum(pow(x, number(2)) - symbol("b") * x, {StartPoint{x, number(1)}});
  say("  parametrico   => st=" + std::string(numeric_status_name(parametrico.status)) + " is_failure=" +
      yes_no(is_failure(parametrico.failure)) + " pontos=" + std::to_string(parametrico.point.size()));
}
// saída real:
//   min (x-3)^2   => val=0/1 st=converged escopo=local
//   find_minimum  => val=0/1 st=converged pt=3/1
//   parametrico   => st=not-converged is_failure=sim pontos=0

}  // namespace

#endif  // SYMMATH_EXAMPLES_TOUR_FAM_NUMERIC_HPP
