// Módulo algebra-trig-structural: trigometria/complexos como transformações e a camada
// estrutural (numerator/denominator/part/substitute/evaluate_numeric).
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_transformacoes_trig() {
  const Expression angle = sin(add({X(), Y()}));
  check(trig_expand(angle) == angle, "trig_expand fiel enquanto for stub");
  check(trig_factor(angle) == angle && trig_reduce(angle) == angle, "factor/reduce preservam a forma");
  check(trig_to_exp(sin(X())) == sin(X()), "conversão para exponencial é executável");
  check(exp_to_trig(exp(X())) == exp(X()), "conversão inversa também");
  check(function_expand(gamma(X())) == gamma(X()), "function_expand cobre especiais sem reclamação");
}

void test_power_e_complex() {
  const Expression root = sqrt(pow(X(), 2));
  check(power_expand(root, assumptions({})) == root, "power_expand aceita hipóteses");
  check(power_expand(root, false) == root, "variante booleana recusa condicional por padrão");
  const Expression value = complex_number(number(3), number(4));
  check(complex_expand(value) == value, "complex_expand fiel");
  check(complex_expand(value, assumptions({real(X())})) == value, "hipóteses viajam sem efeito colateral");
}

void test_partes_estruturais() {
  const Expression expression = add({X(), Y()});
  check(numerator(expression) == expression && denominator(expression) == expression,
        "numerator/denominator devolvem a entrada fora de contexto fracionário");
  check(part(expression, position(1)).is_null(), "part fora do alcance devolve AUSÊNCIA");
  check(first(expression).is_null() && last(expression).is_null(),
        "first/last herdam a honestidade do part");
  EXPECT_REJECT(part(expression, position(0)), "índice inválido lança na fábrica, não no uso");
  check(part_path(expression, {position(1), position(1)}).is_null(), "caminho aninhado é executável");
}

void test_comprimento_e_substituicao() {
  const Expression list_node = list({X(), Y()});
  check(length(list_node) == 2, "length conta os operandos diretos");
  check(length(X()) == 0, "nó atômico tem comprimento zero");
  const Expression source = add({X(), N(1)});
  check(substitute(source, X(), Y()) == source, "substitute é fiel enquanto for stub");
  const Replacement replacement{X(), Y()};
  check(substitute(source, {replacement}) == source, "forma com lista de Replacement executável");
}

void test_avaliacao_inerte() {
  const Expression wrapped = hold(HoldKind::All, {X()});
  check(evaluate_numeric(wrapped) == wrapped, "avaliação não atravessa a forma inerte");
  check(evaluate_numeric(add({X(), N(1)})) == add({X(), N(1)}),
        "símbolos livres permanecem simbólicos (sem estado global puxando valores)");
  check(evaluate_numeric(add({X(), N(1)}), assumptions({real(X())})) == add({X(), N(1)}),
        "hipóteses não mutam o comportamento observável do stub");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo algebra-trig-structural\n";
  scenario("transformacoes-trig", test_transformacoes_trig);
  scenario("power-e-complex", test_power_e_complex);
  scenario("partes-estruturais", test_partes_estruturais);
  scenario("comprimento-e-substituicao", test_comprimento_e_substituicao);
  scenario("avaliacao-inerte", test_avaliacao_inerte);
  return report("algebra-trig-structural valida");
}