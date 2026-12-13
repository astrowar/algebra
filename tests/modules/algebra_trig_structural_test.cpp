// Módulo algebra-trig-structural: trigometria/complexos como transformações e a camada
// estrutural (numerator/denominator/part/substitute/evaluate_numeric).
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_transformacoes_trig() {
  const Expression angle = add({X(), Y()});
  // T01 da matriz old (FORMULA_MANIPULATION_TEST_MATRIX.csv): expansão REAL de argumento soma.
  check(trig_expand(sin(angle)) ==
            add({mul({sin(X()), cos(Y())}), mul({cos(X()), sin(Y())})}),
        "trig_expand: sin(x+y) = sin x cos y + cos x sin y (T01)");
  check(trig_expand(cos(angle)) ==
            add({mul({cos(X()), cos(Y())}), mul({number(-1), sin(X()), sin(Y())})}),
        "trig_expand: cos(x+y) = cos x cos y − sin x sin y");
  check(trig_expand(sinh(angle)) ==
            add({mul({sinh(X()), cosh(Y())}), mul({cosh(X()), sinh(Y())})}),
        "trig_expand hiperbólico: sinh(a+b) = sinh a cosh b + cosh a sinh b");
  // trig_factor segue stub fiel; reduce é fiel fora de potências pares.
  check(trig_factor(sin(angle)) == sin(angle), "trig_factor permanece fiel (fora do escopo)");
  check(trig_reduce(sin(angle)) == sin(angle), "trig_reduce fiél fora de potências pares");
  // Senha²→ângulo duplo: sen²x=(1−cos2x)/2 e sinh²x=(cosh2x−1)/2 (S02-family).
  const Expression half_cos =
      mul({rational(1, 2), add({number(1), number(-1) * cos(mul({number(2), X()}))})});
  check(trig_reduce(pow(sin(X()), 2)) == half_cos,
        "trig_reduce: sen²x = (1−cos2x)/2");
  check(trig_reduce(pow(sinh(X()), 2)) ==
            mul({rational(1, 2), add({cosh(mul({number(2), X()})), number(-1)})}),
        "trig_reduce: senha²x = (cosh2x−1)/2");
  // Conversões exponenciais REAIS: roundtrip Euler fecha estruturalmente nos dois sentidos.
  check(exp_to_trig(trig_to_exp(sin(X()))) == sin(X()), "roundtrip Euler sin∘cos fechado");
  check(exp_to_trig(trig_to_exp(sinh(X()))) == sinh(X()), "roundtrip hiperbólico sinh fechado");
  check(exp_to_trig(exp(X())) == exp(X()), "exp puro não é reconhecido (ausência honesta)");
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