// Seções da família "solver" do tour da superfície pública SymMath.
// Extraídas VERBATIM do monólito examples/api_tour.cpp (commit 22081aa) — o monólito continua
// sendo a referência byte-a-byte da saída; este cabeçalho permite construir um binário POR
// FAMÍLIA que caiba no orçamento de flash do ESP32 (medição: docs/size_ledger.md §exemplos).
// Requer tour_out.hpp antes; incluído UMA vez por TU (namespace anônimo).
#ifndef SYMMATH_EXAMPLES_TOUR_FAM_SOLVER_HPP
#define SYMMATH_EXAMPLES_TOUR_FAM_SOLVER_HPP

#include "tour_out.hpp"

namespace {

void sec_solver_raizes_fechadas() {
  section("solver polinomios — Complete/RootObjects default, Radicals sob dominio Real");
  const SolutionSet simples = solve({cond_equal(pow(x, number(2)), number(1))}, {x});
  std::string linha = "  x^2=1        => tamanho=" + std::to_string(simples.size()) + " st=" + solve_status_name(simples.status);
  for (const std::vector<Replacement>& rep : simples.solutions)
    for (const Replacement& r : rep) linha += " " + format(r.from) + "=" + format(r.to);
  say(linha);
  SolveOptions radicais;
  radicais.domain = SolveDomain::Real;
  radicais.closed_form = ClosedFormPolicy::Radicals;
  const SolutionSet raizes = solve({cond_equal(pow(x, number(2)), number(2))}, {x}, Assumptions{}, radicais);
  std::string radicais_txt = "  x^2=2 Real/Rad => ";
  for (const std::vector<Replacement>& rep : raizes.solutions)
    for (const Replacement& r : rep) radicais_txt += format(r.to) + " ";
  say(radicais_txt + "(±sqrt(2) canonicos, ALG-03)");
}

void sec_solver_solve_values() {
  const auto valores = solve_values({cond_equal(pow(x, number(2)), number(1))}, {x});
  std::string valores_txt = "  solve_values => ";
  for (auto& familia : valores)
    for (const Expression& v : familia) valores_txt += format(v) + " ";
  say(valores_txt);
}

void sec_solver_rootof_familias() {
  // Quinticos e paramétricas: RootOf monicizado (SLD-03) + Bhaskara simbólica (SLD-02).
  const SolutionSet parametrica = solve({cond_equal(symbol("a") * pow(x, number(2)) + symbol("b") * x + symbol("c"), number(0))}, {x});
  say("  ax^2+bx+c     => tamanho=" + std::to_string(parametrica.size()) + " st=" + std::string(solve_status_name(parametrica.status)) +
      " (Bhaskara SIMBOLICA SLD-02, sem casus inventado)");
  std::string raizes_txt = "    raizes: ";
  for (const std::vector<Replacement>& rep : parametrica.solutions)
    for (const Replacement& r : rep) raizes_txt += format(r.to) + " ; ";
  say(raizes_txt);
  const SolutionSet quintico = solve({cond_equal(pow(x, number(5)) - x - number(1), number(0))}, {x});
  std::string familia_txt = "  x^5-x-1     => tamanho=" + std::to_string(quintico.size()) +
                            " st=" + solve_status_name(quintico.status) + " family: ";
  for (const std::vector<Replacement>& rep : quintico.solutions)
    for (const Replacement& r : rep) familia_txt += format(r.to) + " ";
  say(familia_txt);
  say("  root_of node  => " + format(root_of(pow(x, number(5)) - x - number(1), 1)) +
      " eh_root?=" + yes_no(is_root_object(root_of(pow(x, number(5)) - x - number(1), 1))));
}

void sec_solver_familias() {
  section("familias trig n∈Z (F2/DES-09) — Complete SOB completude PROVADA; BranchLimited e diagnostico");
  SolveOptions reais;
  reais.domain = SolveDomain::Real;
  const SolutionSet meia = solve({cond_equal(sin(x), rational(1, 2))}, {x}, Assumptions{}, reais);
  std::string geradores = "  sin(x)=1/2 Real => tamanho=" + std::to_string(meia.size()) + " st=" +
                          solve_status_name(meia.status) + " cond=" + format(meia.conditions) + " geradores:";
  for (const std::vector<Replacement>& rep : meia.solutions)
    for (const Replacement& r : rep) geradores += " " + format(r.to);
  say(geradores);
  const SolutionSet fora = solve({cond_equal(sin(x), number(2))}, {x}, Assumptions{}, reais);
  say("  sin(x)=2 Real   => proven_empty=" + yes_no(fora.proven_empty()) + " st=" + std::string(solve_status_name(fora.status)) +
      " (|2|>1 EM Q exato: vazio PROVADO, anti-overclaim)");
}

void sec_solver_familias_diag() {
  const SolutionSet diagnostico = solve({cond_equal(sin(x), number(0))}, {x});
  say("  sin(x)=0 Compl. => st=" + std::string(solve_status_name(diagnostico.status)) + " tamanho=" + std::to_string(diagnostico.size()) +
      " (DEC-04=B: conjunto VAZIO = ausencia != prova de vazias)");
  const SolutionSet racional = solve({cond_equal((x * x - number(1)) / (x - number(1)), rational(3, 2))}, {x});
  say("  eq racional     => tamanho=" + std::to_string(racional.size()) + " st=" + std::string(solve_status_name(racional.status)) +
      " cond=" + format(racional.conditions) + " (x≠1 publicado, COR-05)");
  const ReductionResult reducao = reduce_equations({cond_equal(add({mul({number(2), x}), mul({number(-2), x})}), number(0))}, {x});
  say("  reduce_equations=> " + format(reducao.statement) + " st=" + std::string(solve_status_name(reducao.status)) +
      " resolved=" + yes_no(reducao.resolved()) + " (ausencia honesta enquanto o reducer nao implementa)");
  const auto instancia = find_instance({cond_equal(pow(x, number(2)), number(2))}, {x});
  say("  find_instance   => tem=" + yes_no(instancia.has_value()) + (instancia ? " -> " + format((*instancia)[0].to) : ""));
}
// saída real:
//   sin(x)=1/2 Real => tamanho=2 st=complete cond=integer(k) geradores: add(arcsin(1/2),mul(mul(2,pi),k)) add(add(pi,mul(-1,arcsin(1/2))),mul(mul(2,pi),k))
//   sin(x)=2 Real   => proven_empty=sim st=complete (|2|>1 EM Q exato: vazio PROVADO, anti-overclaim)
//   sin(x)=0 Compl. => st=branch-limited tamanho=0 (DEC-04=B: conjunto VAZIO = ausencia != prova de vazias)
//   eq racional     => tamanho=1 st=complete cond=nonzero(add(x,mul(-1,1))) (x≠1 publicado, COR-05)
//   reduce_equations=> <null> st=unknown resolved=nao (ausencia honesta enquanto o reducer nao implementa)
//   find_instance   => tem=sim -> mul(-1,pow(2,1/2))

void sec_solver_canal_numerico() {
  section("solver↔numeric — BoundedValue com cota TIPADA, conversao canonica p/ Approximation");
  const numeric::BoundedValue caixa = numeric::bracketed_root(cond_equal(pow(x, number(2)), number(2)), x, number(1));
  say("  bracketed_root => mid=" + format(caixa.midpoint) + " [" + format(caixa.lower) + "," + format(caixa.upper) +
      "] conv=" + yes_no(caixa.converged) + " cota=" + std::string(bound_kind_name(caixa.bound)));
  const Approximation canonica = numeric::approximation_of(caixa);
  say("  approx_of      => " + rat(canonica.value) + " confiavel=" + yes_no(canonica.trustworthy()) +
      " exato=" + yes_no(canonica.exact()) + " (F10: canal BoundedValue→Approximation)");
  const numeric::BoundedRootsOutcome varredura = numeric::bounded_roots_outcome({cond_equal(pow(x, number(2)), number(2))}, {x});
  say("  bounded_roots  => n=" + std::to_string(varredura.roots.size()) + " st=" + std::string(numeric_status_name(varredura.status)) +
      " falta=" + std::string(failure_kind_name(varredura.failure)));
  const numeric::BoundedValue definida = numeric::definite_integral(exp(-pow(x, number(2))), x, number(0), number(1));
  say("  def_integral   => mid=" + format(definida.midpoint) + " st=" + std::string(numeric_status_name(definida.status)) +
      " cota=" + std::string(bound_kind_name(definida.bound)) + " (Estimated ≠ Rigorous: o tipo distingue)");
  say("  nomes          => dominio=" + std::string(solve_domain_name(SolveDomain::Integer)) + " closed_form=" +
      std::string(closed_form_policy_name(ClosedFormPolicy::RootObjects)));
}
// saída real:
//   bracketed_root => mid=3184525836262887/2251799813685248 [1592262918131443/1125899906842624,398065729532861/281474976710656] conv=sim cota=rigorous
//   approx_of      => 3184525836262887/2251799813685248 confiavel=sim exato=nao (F10: canal BoundedValue→Approximation)
//   bounded_roots  => n=2 st=converged falta=none
//   def_integral   => mid=186706033203107/250000000000000 st=converged cota=estimated (Estimated ≠ Rigorous: o tipo distingue)
//   nomes          => dominio=integer closed_form=root-objects

}  // namespace

#endif  // SYMMATH_EXAMPLES_TOUR_FAM_SOLVER_HPP
