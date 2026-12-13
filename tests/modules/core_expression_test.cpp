// Módulo core-expression: construção da AST, operadores, nós especiais e pureza construtiva.
// Valida o CONTRATO do módulo (forma e imutabilidade), não matemática futura.
#include "../harness.hpp"

#include <cmath>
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

// ============ Cenários dourados da missão de inter-módulos (achados F*) ============

// F1 (CRÍTICO): operator==/expr_equal deve ler os payloads discriminantes que
// structural_order já usa; +∞ nunca pode conflagrar com Indeterminate.
void test_gr_f1_estendidos_e_payloads() {
  check(positive_infinity() != indeterminate(), "gr-F1: +inf != Indeterminate");
  check(negative_infinity() != positive_infinity(), "gr-F1: -inf != +inf");
  check(complex_infinity() != positive_infinity(), "gr-F1: complex-inf != +inf");
  check(positive_infinity() == positive_infinity(), "gr-F1: +inf é igual a si mesmo");
  const Expression half = approximate(Numeric{0.5});
  const Expression quarter = approximate(Numeric{0.25});
  check(half != quarter, "gr-F1: approx(0.5) != approx(0.25)");
  check(half == approximate(Numeric{0.5}), "gr-F1: payload idêntico permanece igual (roundtrip)");
  check(add({half}) != add({quarter}), "gr-F1: payload discrimina dentro de nó composto");
  const double nan_value = std::nan("");
  check(approximate(Numeric{nan_value}) == approximate(Numeric{nan_value}),
        "gr-F1: NaN com bits idênticos é igual (reflexiva, contrato de equivalence.hpp)");
  check(approximate(Numeric{nan_value}) != approximate(Numeric{0.0}), "gr-F1: NaN != zero");
}

void test_gr_f1_fn_identity() {
  const Identifier f{"f"}, g{"g"};
  check(custom_function(f, {X()}) != custom_function(g, {X()}), "gr-F1: f[x] != g[x]");
  check(custom_function(f, {X()}) == custom_function(f, {X()}), "gr-F1: f[x] == f[x] (roundtrip)");
  check(custom_function(f, {X()}) != custom_function(f, {Y()}), "gr-F1: argumentos seguem comparados");
  // A igualdade agora ACOMPANHA structural_order nos casos adversariais do finding.
  const Expression half = approximate(Numeric{0.5});
  const Expression quarter = approximate(Numeric{0.25});
  check(structural_order(positive_infinity(), indeterminate()) != 0,
        "structural_order sempre distinguiu extendeds");
  check((structural_order(half, quarter) == 0) == (half == quarter),
        "gr-F1: order==0 ⇔ == sobre payloads Numeric");
  check((structural_order(custom_function(f, {X()}), custom_function(g, {X()})) == 0) ==
            (custom_function(f, {X()}) == custom_function(g, {X()})),
        "gr-F1: order==0 ⇔ == sobre fn_identity");
}

void test_gr_f1_contrato_try_fn_kind() {
  const Identifier f{"f"};
  // Contrato try_fn_kind (nota secundária do F1): função custom É Fn com kind None explícito;
  // quem trata None como "catalogo desconhecido" confunde com nó malformado — aqui fica fixo.
  check(custom_function(f, {X()}).try_fn_kind().has_value() &&
            custom_function(f, {X()}).fn_kind() == FnKind::None,
        "contrato F1b: custom fn é Fn com FnKind::None explícito");
  check(!X().try_fn_kind().has_value(), "try_fn_kind ausente em não-Fn (distingue malformed)");
  check(sin(X()).try_fn_kind().has_value() && sin(X()).fn_kind() == FnKind::Sin,
        "fn nativa reporta seu kind de catálogo");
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
  scenario("gr-F1-estendidos-e-payloads", test_gr_f1_estendidos_e_payloads);
  scenario("gr-F1-fn-identity", test_gr_f1_fn_identity);
  scenario("gr-F1-contrato-try-fn-kind", test_gr_f1_contrato_try_fn_kind);
  return report("core-expression valida");
}