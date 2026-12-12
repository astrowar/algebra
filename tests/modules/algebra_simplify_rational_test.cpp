// Módulo algebra-simplify-rational: simplify/refine, expressões racionais e polinômios.
// O critério de complexidade é um valor INJETÁVEL (sem heurística escondida).
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_simplify_escopos() {
  const Expression source = pow(add({X(), N(1)}), 2);
  check(simplify(source) == source, "simplify é fiel enquanto for stub");
  check(full_simplify(source) == source, "full_simplify compartilha o mesmo contrato");
  check(std::string(transformation_scope_name(TransformationScope::Automatic)) == "automatic",
        "escopo tem nome diagnosticável");
  check(default_transformations(TransformationScope::Automatic).empty(),
        "lista de transformações padrão é vazia e declarada (não ocultada)");
}

void test_simplify_opcoes() {
  SimplifyOptions options;
  options.cost = leaf_count_cost();                       // critério injetável pelo usuário
  const Expression source = add({X(), Y(), N(1)});
  check(simplify(source, assumptions({}), options) == source, "opções viajam sem configuração global");
  check(candidate_forms(source, assumptions({}), options).size() == 1,
        "candidate_forms expõe exatamente a lista que o motor usaria");
  check(best_candidate(source, assumptions({}), options) == source, "best_candidate escolhe dentro dos limites");
  check(refine(source, assumptions({positive(X())})) == source, "refine propaga hipóteses sem reclamação");
}

void test_racionais() {
  const Expression fraction = (pow(X(), 2) - number(1)) / (X() - number(1));
  check(together(fraction) == fraction, "together fiel (stub)");
  check(apart(fraction) == fraction && apart(fraction, X()) == fraction,
        "apart com e sem variável devolvem a forma");
  check(cancel(fraction) == fraction, "cancel fiel até haver fatoração real");
  const GuardedExpression guarded = cancel_with_domain(fraction);
  check(!guarded.expression.is_null(), "cancel_with_domain devolve a forma guardada");
  check(guarded.conditions.empty(), "condições viajam vazias — nada de domínio inventado");
  check(domain_restrictions(fraction).empty(), "restrição de domínio ausente é declarado, não omitido");
}

void test_polinomios_consulta() {
  const Expression polynomial = add({pow(X(), 3), X()});
  check(collect(polynomial, X()) == polynomial, "collect fiel");
  check(coefficient(polynomial, X()).is_null(), "coeficiente ausente é NULL, não zero mágico");
  check(coefficient_list(polynomial, X()).empty(), "lista de coeficientes vazia declarada");
  check(monomial_list(polynomial).empty() && terms_list(polynomial).empty(), "listas auxiliares vazias");
  const DegreeResult degree_result = degree(polynomial, X());
  check(!degree_result.is_polynomial && degree_result.degree == -1,
        "degree declara 'não é polinômio' e grau inválido — nenhum grau fabricado");
  check(coefficient_rules(polynomial).empty(),
        "regras de coeficiente vazias e declaradas, não omitidas");
  check(exponent(polynomial, X()).is_null(), "exponent segue a mesma honestidade");
}

void test_divisao_polimonial() {
  const Expression numerator = pow(X(), 3);
  const Expression denominator = X();
  const Expression quotient = polynomial_quotient(numerator, denominator, X());
  const Expression remainder = polynomial_remainder(numerator, denominator, X());
  check(quotient == numerator || quotient.is_null(), "quotient devolve forma ou ausência, nunca lixo");
  check(remainder == numerator || remainder.is_null(), "remainder coerente com a ausência do quociente");
  check(polynomial_gcd(numerator, numerator) == numerator ||
        polynomial_gcd(numerator, numerator).is_null(), "gcd polinomial é executável");
  check(polynomial_quotient(numerator, denominator, X()).is_null() &&
        polynomial_remainder(numerator, denominator, X()).is_null(),
        "divisão declara AUSÊNCIA explícita: quociente plausível nunca sai do stub");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo algebra-simplify-rational\n";
  scenario("simplify-escopos", test_simplify_escopos);
  scenario("simplify-opcoes", test_simplify_opcoes);
  scenario("racionais", test_racionais);
  scenario("polinomios-consulta", test_polinomios_consulta);
  scenario("divisao-polimonial", test_divisao_polimonial);
  return report("algebra-simplify-rational valida");
}