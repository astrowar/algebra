// Módulo core-context: hipóteses (Assumptions), atributos de símbolo e função de complexidade.
// Tudo é valor imutável: with() devolve cópia, jamais muta o original.
#include "../harness.hpp"

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_assumptions_consulta() {
  const Assumptions context = assumptions({positive(X()), nonzero(X())});
  check(!context.empty(), "hipótese é valor consultável");
  check(context.has_positive(X()) && context.has_nonzero(X()), "consultas por predicado específicas");
  check(!context.has_real(X()), "predicados ausentes respondem false, não lixo");
  check(std::string(predicate_kind_name(PredicateKind::Positive)) == "positive",
        "kind do predicado tem diagnóstico estável");
}

void test_assumptions_imutaveis() {
  const Assumptions base = assumptions({real(X())});
  const Assumptions extended = base.with(positive(X()));
  check(base.size() == 1 && extended.size() == 2, "with() devolve NOVO valor, original intacto");
  check(!base.has_positive(X()) && extended.has_positive(X()), "隔离 entre os dois valores");
  const Assumptions joined = base && assumptions({nonzero(X())});
  check(joined.size() == 2 && conjunction(base, assumptions({integer(N(1))})).size() == 2,
        "operador&& e conjunction produzem conjunção por valor");
}

void test_assumptions_derivacao() {
  // COR-07: unica inferencia sound — greater(x, c) com c racional >= 0 prova positive(x).
  const Assumptions declared = assumptions({positive(X())});
  check(declared.implies_positive(X()), "positivo declarado implica positivo (consulta direta)");
  const Assumptions ordered = assumptions({greater(X(), N(0))});
  check(ordered.implies_positive(X()) && ordered.has_positive(X()),
        "greater(x,0) alimenta a guarda de positivity (inferência sound)");
  const Assumptions ordered_positive_bound = assumptions({greater(X(), rational(3, 2))});
  check(ordered_positive_bound.has_positive(X()), "greater(x, 3/2) tambem prova positive(x)");
  const Assumptions negative_bound = assumptions({greater(X(), N(-1))});
  check(!negative_bound.has_positive(X()) && !negative_bound.implies_positive(X()),
        "adversarial: greater(x,-1) nao prova positivity");
  const Assumptions symbolic_bound = assumptions({greater(X(), Y())});
  check(!symbolic_bound.has_positive(X()), "cota não-racional nada prova (ausência honesta)");
  const Assumptions eq = assumptions({equal(X(), N(2))});
  check(eq.has_equal(X(), N(2)), "igualdade parametrizada é consultável");
  check(!eq.has_positive(X()), "equal(nao-related) permanece intacto");
  check(!format(less(X(), Y())).empty(),
        "impressão de hipótese existe (forma é contrato do formatador)");
}

void test_power_expand_inferencia_golden() {
  // Golden COR-07: Greater(x,0) agora alimenta a guarda do power_expand.
  const Expression result =
      power_expand(pow(mul({X(), Y()}), rational(1, 2)),
                   assumptions({greater(X(), N(0)), positive(Y())}));
  check(result == mul({sqrt(X()), sqrt(Y())}),
        "power_expand: (x·y)^½=√x·√y sob greater(x,0)&&positive(y)");
  check(power_expand(pow(mul({X(), Y()}), rational(1, 2)),
                     assumptions({greater(X(), N(-1)), positive(Y())})) ==
            pow(mul({X(), Y()}), rational(1, 2)),
        "adversarial: greater(x,-1) deixa power_expand fiel à entrada");
}

void test_politicas() {
  check(std::string(condition_policy_name(ConditionPolicy::RejectConditional)) == "reject-conditional",
        "política de condições tem nome diagnosticável");
}

void test_atributos_simbolo() {
  const SymbolAttributes attrs = attributes({Attribute::Orderless, Attribute::Flat});
  check(attrs.has(Attribute::Orderless) && attrs.has(Attribute::Flat), "atributos declarados reconhecidos");
  check(!attrs.has(Attribute::Listable), "atributo ausente responde false");
  const SymbolAttributes narrowed = attrs.without(Attribute::Flat);
  check(narrowed.has(Attribute::Orderless) && !narrowed.has(Attribute::Flat),
        "without() devolve valor novo com um atributo a menos");
  check(std::string(attribute_name(Attribute::Orderless)) != "", "nome do atributo para relatório");
}

void test_complexidade() {
  const ComplexityFunction by_nodes = node_count_cost();
  const ComplexityFunction by_leaves = leaf_count_cost();
  const Expression flat = add({X(), Y(), N(1)});
  const Expression nested = pow(add({X(), Y()}), 3);
  check(evaluate_cost(by_nodes, flat) > evaluate_cost(by_nodes, X()), "custo cresce com a árvore");
  check(evaluate_cost(by_nodes, nested) == evaluate_cost(by_leaves, nested),
        "hoje os dois critérios equivalem — folha/cabeçalho ainda não distingue (declarado no código)");
  const ComplexityFunction penalized = with_penalty(by_nodes,
      [](const Expression& e) { return e.type() == NodeType::Pow ? 100 : 0; });
  check(evaluate_cost(penalized, nested) > evaluate_cost(by_nodes, nested),
        "with_penalty compõe de forma injetável (sem heurística escondida)");
  check(evaluate_cost(by_nodes, X()) == evaluate_cost(by_nodes, X()),
        "avaliação de custo é determinística (contrato funcional C1)");
}

}  // namespace

static int symmath_suite_core_context() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-context\n";
  scenario("assumptions_consulta", test_assumptions_consulta);
  scenario("assumptions_imutaveis", test_assumptions_imutaveis);
  scenario("assumptions_derivacao", test_assumptions_derivacao);
  scenario("power_expand_inferencia", test_power_expand_inferencia_golden);
  scenario("politicas", test_politicas);
  scenario("atributos_simbolo", test_atributos_simbolo);
  scenario("complexidade", test_complexidade);
  return report("core-context valida");
}

SYM_MATH_REGISTER("core_context", "core", symmath_suite_core_context)
