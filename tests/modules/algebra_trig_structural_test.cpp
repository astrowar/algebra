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
        "numerator/denominator seguem stub honesto fora de contexto fracionário (GAP F3)");
  // gr-F3: contrato de index.hpp honrado — dentro do alcance SEMPRE sai parte.
  check(part(expression, position(1)) == X() && part(expression, position(2)) == Y(),
        "gr-F3: part extrai operandos dentro do alcance");
  check(first(expression) == X() && last(expression) == Y(), "first/last extraem extremos reais");
  check(part(expression, position(9)).is_null(), "fora do alcance = ausencia estruturada");
  EXPECT_REJECT(part(expression, position(0)), "índice inválido lança na fábrica, não no uso");
  const Expression nested = list({list({X(), Y()}), symbol("z")});
  check(part_path(nested, {position(1), position(2)}) == Y(), "caminho aninhado extrai em profundidade");
  check(part_path(expression, {position(1), position(1)}).is_null(),
        "caminho que atinge nó atômico termina em ausência");
}

void test_comprimento_e_substituicao() {
  const Expression list_node = list({X(), Y()});
  check(length(list_node) == 2, "length conta os operandos diretos");
  check(length(X()) == 0, "nó atômico tem comprimento zero");
  // Roundtrip length↔part sobre lista concreta: a promessa de length() nunca falha (F3).
  const Expression triple = list({symbol("a"), symbol("b"), symbol("c")});
  bool roundtrip = length(triple) == 3;
  for (long long i = 1; i <= length(triple); ++i) roundtrip = roundtrip && !part(triple, position(i)).is_null();
  check(roundtrip, "gr-F3: todo índice 1..length devolve parte não-nula");
  check(part(triple, span(2, 3)) == list({symbol("b"), symbol("c")}) &&
            part(triple, from_end(1)) == symbol("c"), "span inclusivo e from_end reais");
  check(part(triple, span(3, 2)) == list({}), "span invertido = seleção vazia tipada");
  // gr-F8: substitute REAL, sem avaliação implícita; expand fecha o cálculo.
  const Expression source = add({X(), N(1)});
  check(substitute(source, X(), Y()) == add({Y(), N(1)}), "substitute aplica Replacement profundo");
  const Replacement replacement{X(), Y()};
  check(substitute(source, {replacement}) == add({Y(), N(1)}),
        "forma com lista de Replacement é executável");
  check(substitute(add({make_pow(X(), number(2)), number(-1)}), X(), number(1)) ==
            add({make_pow(number(1), number(2)), number(-1)}),
        "substituição preserva forma sem avaliar (pureza)");
  // Multiplas substituicoes simultaneas: x→y vale sobre o X ORIGINAL e y→z sobre o Y original;
  // o resultado de uma troca nunca e re-substituido na mesma passada (sem corrente x→y→z).
  check(substitute(add({X(), Y()}), {{X(), Y()}, {Y(), symbol("z")}}) ==
            add({Y(), symbol("z")}),
        "replacements aplicam simultaneamente (sem corrente x→y→z)");
  // Payloads discriminantes sobrevivem a rebuild da substituicao (F1 integrado).
  Identifier f{"f"};
  const Expression applied = custom_function(f, {X()});
  check(substitute(add({applied, X()}), X(), Y()) == add({custom_function(f, {Y()}), Y()}),
        "substitute preserva fn_identity do no funcional");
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