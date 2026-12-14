// Seções da família "algebra" do tour da superfície pública SymMath.
// Extraídas VERBATIM do monólito examples/api_tour.cpp (commit 22081aa) — o monólito continua
// sendo a referência byte-a-byte da saída; este cabeçalho permite construir um binário POR
// FAMÍLIA que caiba no orçamento de flash do ESP32 (medição: docs/size_ledger.md §exemplos).
// Requer tour_out.hpp antes; incluído UMA vez por TU (namespace anônimo).
#ifndef SYMMATH_EXAMPLES_TOUR_FAM_ALGEBRA_HPP
#define SYMMATH_EXAMPLES_TOUR_FAM_ALGEBRA_HPP

#include "tour_out.hpp"

namespace {

void sec_polinomios() {
  section("polynomials — expand/factor/collect/coefficient_list/degree/álgebras de Z[x]");
  const Expression cubo = pow(x + number(1), number(3));
  say("  expand         => " +  format(expand(cubo)));
  say("  factor         => " +  format(factor(cubo)));
  const FactorTermsResult primitivo = factor_terms_list(mul({number(6), add({mul({number(3), x}), mul({number(2), y})})}));
  say("  fator_terms    => conteudo=" + format(primitivo.content) + " primitiva=" + format(primitivo.primitive_part));
}

void sec_polinomios_coef() {
  const Expression quad = expand(pow(x + number(1), number(2)));
  std::string lista_coeficientes;
  for (const Expression& c : coefficient_list(quad, x)) lista_coeficientes += format(c) + " ";
  say("  collect/coef   => " + format(collect(quad, x)) + " coef=" + lista_coeficientes +
      "| grau=" + std::to_string(degree(quad, x).degree));
  say("  quot/gcd       => " + format(polynomial_quotient(pow(x, number(3)) - number(1), x - number(1), x)) +
      " gcd=" + format(polynomial_gcd(pow(x, number(2)) - number(1), pow(x, number(2)) - number(1))));
  std::string monomios;
  for (const Expression& m : monomial_list(add({mul({number(2), x}), mul({number(3), pow(y, number(2))})}))) monomios += format(m) + " ";
  say("  terms/monomios => " + monomios);
}
// saída real:
//   expand         => add(1,mul(3,x),mul(3,pow(x,2)),pow(x,3))
//   factor         => pow(add(1,x),3)
//   fator_terms    => conteudo=6 primitiva=add(mul(3,x),mul(2,y))
//   collect/coef   => add(pow(x,2),mul(2,x),1) coef=1 2 1 | grau=2
//   quot/gcd       => add(pow(x,2),x,1) gcd=add(pow(x,2),-1)
//   terms/monomios => x pow(y,2) 

void sec_trigonometria() {
  section("trigonometria — reducao/fatoracao fiéis; fora do escopo o motor PERMANECE FIEL");
  say("  reduce sin^2   => " + format(trig_reduce(pow(sin(x), number(2)))) + " (=sen²x→(1−cos2x)/2)");
  say("  reduce sen x   => " + format(trig_reduce(sin(x))) + " (fiel: fora do escopo de potencias pares)");
  say("  factor 2sc     => " + format(trig_factor(add({mul({sin(x), cos(x)}), mul({cos(x), sin(x)})}))));
  say("  expand soma    => " + format(trig_expand(sin(x + y))));
  say("  to/exp         => " + format(trig_to_exp(cos(x))));
  // exp_to_trig sobre e^{ix}: forma ja canonica → saida fiel (sem inventar transformacao).
  say("  exp_to_trig    => " + format(exp_to_trig(exp(imaginary_unit() * x))) + " (fiel)");
  say("  power_expand   => " + format(power_expand(sqrt(x * y), assumptions({positive(x), positive(y)}))));
}
// saída real:
//   reduce sin^2   => mul(1/2,add(1,mul(-1,cos(mul(2,x))))) (=sen²x→(1−cos2x)/2)
//   reduce sen x   => sin(x) (fiel: fora do escopo de potencias pares)
//   factor 2sc     => mul(2,mul(sin(x),cos(x)))
//   expand soma    => add(mul(sin(x),cos(y)),mul(cos(x),sin(y)))
//   to/exp         => mul(1/2,add(exp(mul(i,x)),exp(mul(-1,mul(i,x)))))
//   exp_to_trig    => exp(mul(i,x)) (fiel)
//   power_expand   => mul(pow(x,1/2),pow(y,1/2))

void sec_simplificacao() {
  section("simplificacao auditavel — custo declarado, escopo, candidatas ordenadas");
  say("  simplify s/hip => " + format(simplify(sqrt(x * x))) + " (NAO vale x: dominio indeterminado)");
  say("  refine c/R     => " + format(refine(sqrt(x * x), assumptions({positive(x)}))));
  say("  full_simplify  => " + format(full_simplify(sin(x) / cos(x))));
  SimplifyOptions opcoes;
  // penalidade EXPLICITA no custo (nao heuristica escondida): Pow custa +8 para o seletor.
  opcoes.cost = with_penalty(node_count_cost(), [](const Expression& e) { return e.type() == NodeType::Pow ? 8 : 0; });
  opcoes.scope = TransformationScope::Extended;
  const Expression cubo = pow(x + number(1), number(3));
  say("  candidatas     => " + std::to_string(candidate_forms(cubo, Assumptions{}, opcoes).size()) +
      " melhor==entrada? " + yes_no(best_candidate(cubo, Assumptions{}, opcoes) == cubo) +
      " escopo=" + std::string(transformation_scope_name(opcoes.scope)));
}
// saída real:
//   simplify s/hip => pow(mul(x,x),1/2) (NAO vale x: dominio indeterminado)
//   refine c/R     => pow(mul(x,x),1/2)
//   full_simplify  => mul(sin(x),pow(cos(x),-1))
//   candidatas     => 4 melhor==entrada? sim escopo=extended

}  // namespace

#endif  // SYMMATH_EXAMPLES_TOUR_FAM_ALGEBRA_HPP
