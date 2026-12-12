// Módulo core-expression: construção da AST, operadores, nós especiais e pureza construtiva.
// Valida o CONTRATO do módulo (forma e imutabilidade), não matemática futura.
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_builders_operadores() {
  check_dump(add({X(), N(1)}), "add(x,1)", "add constructor direto");
  check(make_add({X(), Y()}) == add({X(), Y()}), "make_add == add");
  check(make_mul({X(), Y()}) == mul({X(), Y()}), "make_mul == mul");
  check_dump(pow(X(), 3), "pow(x,3)", "pow com expoente inteiro");
  check(((X() + 1) * (X() - 1)).type() == NodeType::Mul, "operador * produz Mul diretamente");
  check((N(1) / X()).type() == NodeType::Mul, "divisao e produto por potencia negativa");
}

void test_nos_estruturais() {
  const Expression expression = add({X(), Y()});
  check(expression.type() == NodeType::Add, "type() reporta o nó direto");
  check(expression.args().size() == 2, "args() devolve operandos diretos");
  check(count_nodes(pow(add({X(), N(1)}), 3)) == 5, "count_nodes conta a árvore completa");
  check(expression_head(add({X(), N(1)})) == NodeType::Add, "expression_head expõe o cabeçalho tipado");
  check(rebuild(NodeType::Add, expression.args()) == expression, "rebuild reconstrói o mesmo nó");
}

void test_nos_especiais() {
  check(is_list(list({X(), Y()})) && list({X(), Y()}).args().size() == 2, "list é nó próprio");
  const Expression held = hold(HoldKind::All, {X()});
  check(held.type() == NodeType::Hold && is_held(held), "hold preserva forma e é reconhecível");
  check(hold_kind_of(held) == HoldKind::All, "hold_kind_of recupera a variante");
  check(inactive(pow(X(), 2)).type() == NodeType::Inactive, "inactive é nó próprio");
  check(is_inactive(inactive(X())), "is_inactive distingue do hold");
}

void test_estendidos_e_logicos() {
  check(is_extended(positive_infinity()), "infinito estendido é nó próprio");
  check(extended_kind_of(indeterminate()) == ExtendedKind::Indeterminate, "indeterminado distinguível");
  check(std::string(extended_kind_name(ExtendedKind::PosInfinity)) != "", "kind tem diagnóstico");
  const Expression logic = cond_and({cond_equal(X(), N(0)), cond_greater(X(), N(0))});
  check(!logic.is_null() && is_conditional(logic), "cond_and monta valor lógico tipado");
  check(is_conditional(cond_not(cond_less(X(), Y()))), "negrelacional continua condicional");
  EXPECT_REJECT(piecewise({cond_greater(X(), N(0))}), "pares incompletos são recusados na construção");
  const Expression cases = piecewise({cond_greater(X(), N(0)), N(1)}, N(-1));
  check(is_piecewise(cases), "pares completos produzem nó Piecewise reconhecível");
  check(!is_held(cases) && !is_inactive(cases), "piecewise não se confunde com hold/inactive");
}

void test_funcoes_indefinidas_e_lambda() {
  const Identifier f{Identifier{"f"}};
  const Expression custom = custom_function(f, {X(), Y()});
  check(is_custom_function(custom), "custom_function é nó Fn com identidade");
  check(custom_function_name(custom) == f, "identidade recuperável por função dedicada");
  const Expression applied = apply_to_args(custom, list({X(), Y()}));
  check(applied.type() == NodeType::Apply, "apply_to_args usa os ARGUMENTOS do alvo");
  const Expression lam = lambda({Identifier{"x"}}, add({symbol(Identifier{"x"}), N(1)}));
  check(lam.type() == NodeType::Lambda, "lambda construída com parâmetros tipados");
}

void test_pureza_construtiva() {
  const Expression source = pow(add({X(), N(1)}), 3);
  const std::string before = format(source);
  for (int repeat = 0; repeat < 3; ++repeat) {
    expand(simplify(factor(source)));          // consumers não podem mutar o argumento
  }
  check(format(source) == before, "três consumer rounds deixaram a origem intacta");
  check(symbol("x") == symbol("x"), "construção é determinística (sem estado global)");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-expression\n";
  scenario("builders-e-operadores", test_builders_operadores);
  scenario("nos-estruturais", test_nos_estruturais);
  scenario("nos-especiais", test_nos_especiais);
  scenario("estendidos-e-logicos", test_estendidos_e_logicos);
  scenario("funcoes-indefinidas-e-lambda", test_funcoes_indefinidas_e_lambda);
  scenario("pureza-construtiva", test_pureza_construtiva);
  return report("core-expression valida");
}