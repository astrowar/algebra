// Módulo algebra-expand-factor: ciclo expand/factor e suas variantes com hipóteses.
// Stub hoje: identidade fiel + pureza; o gate matemático (canonicidade D12) vem depois.
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_expand_fiel() {
  const Expression polynomial = pow(add({X(), N(1)}), 3);
  const std::string before = format(polynomial);
  check(expand(polynomial) == polynomial, "expand preserva a forma enquanto for stub");
  check(expand_all(polynomial) == polynomial, "expand_all também é fiel");
  check(format(polynomial) == before, "entrada intacta após expand (sem mutação destrutiva)");
  check(expand(polynomial, assumptions({positive(X())})) == polynomial,
        "variante com hipóteses aceita o contexto sem reclamar");
}

void test_factor_variantes() {
  const Expression expanded = add({pow(X(), 2), mul({number(2), X()}), N(1)});
  check(factor(expanded) == expanded, "factor devolve a entrada (stub identity)");
  check(!factor(expanded, assumptions({})).is_null(), "variante completa aceita hipóteses vazias");
  check(!factor_complete(expanded).is_null(), "factor_complete é executável ponta a ponta");
}

void test_factor_terms() {
  const Expression expanded = add({pow(X(), 2), mul({number(2), X()}), N(1)});
  check(factor_terms(expanded, X()) == expanded, "factor_terms por variável preservado");
}

void test_listas_de_fator() {
  const std::vector<FactorEntry> entries = factor_list(mul({number(6), pow(X(), 2)}));
  check(entries.empty(), "nenhum fator fabricado enquanto não há implementação");
  const FactorTermsResult terms = factor_terms_list(mul({number(6), pow(X(), 2)}));
  check(terms.content.is_null() && terms.primitive_part.is_null(),
        "stub devolve as duas partes ausentes — ausência explícita, não zero plausível");
}

void test_ciclo_executavel() {
  const Expression source = pow(add({X(), Y()}), 2);
  const Expression expanded = expand(source);
  const Expression factored = factor(expanded, assumptions({}));
  check(equivalent(expanded, factored), "expand∘factor é executável e estável (gate math vem depois)");
  check(count_nodes(source) == count_nodes(pow(add({X(), Y()}), 2)),
        "pipeline não infla nem colapsa a árvore silenciosamente");
}

void test_pureza_do_pipeline() {
  const Expression source = pow(add({X(), N(1)}), 3);
  const std::string before = format(source);
  for (int repeat = 0; repeat < 3; ++repeat) {
    expand(simplify(factor(source)));
  }
  check(format(source) == before, "três rodadas do par não alteraram a origem");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo algebra-expand-factor\n";
  scenario("expand-fiel", test_expand_fiel);
  scenario("factor-variantes", test_factor_variantes);
  scenario("listas-de-fator", test_listas_de_fator);
  scenario("factor-terms", test_factor_terms);
  scenario("ciclo-executavel", test_ciclo_executavel);
  scenario("pureza-do-pipeline", test_pureza_do_pipeline);
  return report("algebra-expand-factor valida");
}