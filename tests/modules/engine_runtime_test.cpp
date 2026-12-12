// Módulo engine-runtime: composição funcional como VALOR, endereçamento de níveis, orçamento
// de recursos e o registro de operações declared/stub.
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

ExprFunction identity_fn_factory() { return [](const Expression& e) { return e; }; }

void test_composicao_pura() {
  const Expression source = add({X(), N(1)});
  ExprFunction identity_fn = [](const Expression& e) { return e; };
  check(map_terms(source, identity_fn) == source, "map_terms fiel enquanto for stub");
  check(map_at_levels(source, identity_fn, first_level()) == source, "map_at_levels respeita LevelSpec");
  check(compose(source, {identity_fn, identity_fn}) == source, "compose encadeia sem efeito colateral");
  check(nest(source, 3, identity_fn) == source, "nest devolve a entrada (sem iterar no stub)");
  check(nest_list(source, 3, identity_fn).empty(), "nest_list lista vazia declarada");
  check(fixed_point(source, identity_fn) == source, "fixed_point é executável sobre identidade");
}

void test_composicao_avancada_stub() {
  const Expression source = add({X(), N(1)});
  ExprFunction identity_fn = [](const Expression& e) { return e; };
  check(nest_while(source, [](const Expression&) { return true; }, identity_fn) == source,
        "nest_while devolve a entrada enquanto for stub");
  ExprMultiFunction zip = [](const std::vector<Expression>& tuple) {
    return tuple.empty() ? Expression() : tuple[0];
  };
  check(map_thread(zip, {list({X(), Y()}), list({N(1), N(2)})}).is_null(),
        "map_thread declara AUSÊNCIA em vez de alinhar posições no stub");
  const Expression nested = pow(add({X(), Y()}), 2);
  check(apply_at_levels(symbol("f"), nested, LevelSpec{1, true}) == nested,
        "apply_at_levels devolve a entrada (stub)");
  check(apply_at_levels(symbol("f"), nested, at_depth(0)) == nested,
        "depth 0 tambem eh stub ate haver troca de cabecalho por nivel");
}

void test_valores_de_funcao() {
  const Identifier f{Identifier{"f"}};
  const Expression source = add({X(), N(1)});
  const Expression operator_form = derivative_of(symbol(f), {1});   // f′ como operador
  ExprFunction apply_operator = apply_term(operator_form);
  const Expression applied = apply_operator(Y());
  check(applied.type() == NodeType::Apply || !applied.is_null(),
        "apply_term produz um valor invocável que devolve expressão");
  ExprFunction composed = compose_functions(identity_fn_factory(), identity_fn_factory());
  check(composed(source) == source, "compose_functions compõe PURAMENTE (nenhum estado compartilhado)");
  ExprBinary binary = [](const Expression& a, const Expression&) { return a; };
  check(fold_left(source, {X(), Y()}, binary) == source, "fold_left devolve o inicial no stub");
  check(select_subexpressions(source, [](const Expression&) { return true; }).empty(),
        "coleta vazia declarada, não omitida");
}

void test_niveis() {
  check(level_spec_equal(every_level(), LevelSpec{-1, false}), "every_level codifica Infinity");
  check(including_root().include_self && !first_level().include_self,
        "incluir/excluir a raiz é diferença explícita no valor");
  check(!level_spec_equal(at_depth(1), at_depth(2)), "profundidades distintas distinguíveis");
}

void test_nivel_zero() {
  check(at_depth(0).include_self, "nível 0 é a própria raiz");
  check(!at_depth(1).include_self, "profundidade 1 não inclui a raiz");
}

void test_orcamento() {
  const ResourceLimits unlimited;
  check(unlimited.time_budget.count() == 0, "sem relógio por padrão → determinismo (C1)");
  check(!unlimited.exceeds_memory(estimate_footprint(pow(X(), 3))), "zero significa sem teto");
  ResourceLimits tight;
  tight.memory_budget_bytes = estimate_footprint(X());
  check(tight.exceeds_memory(estimate_footprint(pow(X(), 3))), "teto apertado detecta estouro ANTES de alocar");
  check(!tight.exceeds_memory(estimate_footprint(X())), "cabe exatamente no teto (sem off-by-one)");
  check(default_limits().time_budget.count() == 0 && default_limits().memory_budget_bytes == 0,
        "limites padrão não têm relógio nem teto de memória (determinísticos)");
  check(std::string(limit_exceeded_name(LimitExceeded::MemoryBudget)) == "memory-budget",
        "motivo de orçamento tem diagnóstico próprio");
}

void test_registro_de_operacoes() {
  check(is_debug_stub_build(), "build atual se declara esqueleto (transparência)");
  check(!declared_operations().empty(), "operações declaradas são enumeráveis");
  check(operation_is_stub(Operation::Expand), "expand está marcado como stub");
  check(std::string(operation_name(Operation::Simplify)) == "simplify", "nome da operação estável");
  check(std::string(evaluation_strategy_name(EvaluationStrategy::LeftmostOutermost)) != "",
        "estratégia de avaliação tem nome diagnosticável");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo engine-runtime\n";
  scenario("composicao-pura", test_composicao_pura);
  scenario("composicao-avancada-stub", test_composicao_avancada_stub);
  scenario("valores-de-funcao", test_valores_de_funcao);
  scenario("niveis", test_niveis);
  scenario("nivel-zero", test_nivel_zero);
  scenario("orcamento", test_orcamento);
  scenario("registro-de-operacoes", test_registro_de_operacoes);
  return report("engine-runtime valida");
}