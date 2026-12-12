// Módulo core-integrity: igualdade/ordem estrutural, invariantes de nó, cabeçalhos, índices,
// motivos de falha e o mecanismo de trap (rejeição na construção).
#include "../harness.hpp"

#include <stdexcept>
#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_igualdade_estavel() {
  const Expression left = pow(X(), 2), right = mul({X(), X()});
  const bool first = expr_equal(left, right);
  const bool second = expr_equal(left, right);
  check(first == second && !left.is_null() && !right.is_null(),
        "expr_equal é estável e não consome operandos");
  check(equivalent(left, left), "equivalent aceita forma idêntica");
  check(!equivalent(pow(add({X(), N(1)}), 2), add({pow(X(), 2), mul({number(2), X()}), N(1)})),
        "sem normalização, formas diferentes NÃO são equivalentes (stub honesto)");
}

void test_ordem_de_valores() {
  check(compare_values(number(1), number(2)) == OrderResult::Less, "racionais ordenam com precisão exata");
  check(compare_values(number(2), number(1)) == OrderResult::Greater, "ordem reversa coerente");
  check(compare_values(number(3), number(3)) == OrderResult::Equal, "empate declarado");
  check(compare_values(complex_number(number(1), number(2)), number(1)) == OrderResult::NotComparable,
        "complexo devolve NotComparable em vez de ordem mentirosa");
  check(std::string(order_result_name(OrderResult::NotComparable)) == "not-comparable",
        "motivo tem diagnóstico próprio");
}

void test_ordem_estrutural() {
  check(structural_order(Expression(), Expression()) == 0, "ausência empata com ausência");
  check(structural_order(Expression(), X()) < 0 && structural_order(X(), Expression()) > 0,
        "ausência tem posição única (nem sempre empate)");
  check(structural_less(X(), Y()) != structural_less(Y(), X()), "ordem antissimétrica nos símbolos");
  check(structural_order(X(), X()) == 0, "um nó compara consigo mesmo em zero");
}

void test_invariantes() {
  check(node_invariants_hold(add({X(), Y()})) && node_invariants_hold(pow(X(), 2)),
        "nós construídos pelo núcleo satisfazem invariantes");
  check(node_invariants_hold(Expression()), "ausência satisfai trivialmente");
  check(invariant_violation(add({X(), Y()})) == nullptr ||
        std::string(invariant_violation(add({X(), Y()}))) != "",
        "diagnóstico de violação existe e é consultável");
}

void test_cabecalhos() {
  const Head structural = head(add({X(), Y()}));
  check(structural.kind() == HeadKind::Structural &&
        structural.structural_type() == NodeType::Add, "cabeçalho estrutural carrega o tipo");
  const Head symbolic = head(X());
  check(symbolic.kind() == HeadKind::Symbolic && symbolic.symbolic_name().text() == "x",
        "cabeçalho simbólico carrega a identidade");
  const Identifier f{Identifier{"f"}};
  const Head functional = head(custom_function(f, {X()}));
  check(functional.kind() == HeadKind::Functional && !functional.functional_term().is_null(),
        "cabeçalho funcional carrega o termo");
  // head_kind_name devolve string_view: comparar pelo KIND estável, nunca com nullptr
  // (string_view != nullptr construiria view sobre ponteiro nulo — UB observável em teste).
  check(head_kind_name(HeadKind::Structural) == "structural", "kind nomeável para diagnóstico");
}

void test_indices_e_traps() {
  EXPECT_REJECT(position(0), "índice base 1: posição zero é ambígua e lança na fábrica");
  EXPECT_REJECT(from_end(-2), "from_end exige n >= 1");
  check(index_equal(position(1), position(1)) && !index_equal(position(1), from_end(1)),
        "espécies de índice nunca se confundem");
  check(!index_equal(span(5, 2), position(5)), "span permissivo continua distinguível de Position");
  check(std::string(index_kind_name(IndexKind::Span)) != "", "kind de índice diagnosticável");
}

void test_motivos_de_falha() {
  check(!is_failure(FailureKind::None), "conclusão dentro dos limites NÃO é falha");
  check(is_failure(FailureKind::NotSupported) && is_failure(FailureKind::ResourceLimit),
        "ausência de implementação e teto de recurso são falhas explícitas");
  check(std::string(failure_kind_name(FailureKind::InvalidArgument)) != "",
        "argumento inválido tem nome próprio");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-integrity\n";
  scenario("igualdade-estavel", test_igualdade_estavel);
  scenario("ordem-de-valores", test_ordem_de_valores);
  scenario("ordem-estrutural", test_ordem_estrutural);
  scenario("invariantes", test_invariantes);
  scenario("cabecalhos", test_cabecalhos);
  scenario("indices-e-traps", test_indices_e_traps);
  scenario("motivos-de-falha", test_motivos_de_falha);
  return report("core-integrity valida");
}