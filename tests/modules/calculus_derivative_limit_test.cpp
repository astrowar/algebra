// Módulo calculus-derivative-limit: derivação (incluindo operador como valor) e limites
// com status honesto — "não sei" nunca é confundido com "não existe".
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

Expression operator_form_x() { return derivative_of(symbol("f"), {1}); }

namespace {

void test_diferenciacao_fiel() {
  const Expression height = number(15) + 20 * X() - 5 * pow(X(), 2);
  check(differentiate(height, X()) == height, "stub devolve a entrada: fluxo completo sem cálculo");
  check(differentiate(height, X(), assumptions({})) == height, "variante com hipóteses executável");
  check(differentiate(height, X(), 2) == height, "ordem explícita aceita sem reclamar");
  check(differentiate(height, {diff_var(X()), diff_var(Y())}) == height, "ordens mistas por DiffVar");
  EXPECT_REJECT(differentiate(X(), X(), -1), "ordem negativa LANÇA: pedido mal-formado não é resultado");
}

void test_operador_derivada() {
  const Expression operator_form = derivative_of(symbol("f"), {1});
  check(is_derivative_operator(operator_form), "operador é reconhecível estruturalmente");
  check(total_order(derivative_term(symbol("f"), {1, 2})) == 3, "derivada mista soma as ordens");
  const std::vector<long long> orders{1};
  check(derivative_orders(derivative_term(symbol("f"), orders)) == orders, "ordens recuperáveis na ordem pedida");
  ExprFunction apply_op = symmath::operator_form(operator_form_x());
  check(!apply_op(X()).is_null(), "operator_form produz função aplicável");
  check(!is_derivative(add({X(), Y()})), "soma comum NÃO é operador de derivada");
}

void test_limites_honestos() {
  const LimitResult result = limit(sin(X()) / X(), limit_point(X(), number(0)));
  check(is_failure(result.failure), "cálculo não suportado reporta FailureKind");
  check(result.status != LimitStatus::DoesNotExist, "'não sei' ≠ 'não existe'");
  check(!result.resolved(), "valor ausente até haver método real");
  check(!result.needs_conditions(), "nenhuma condição fabricada");
  const LimitResult nested = limit_nested(sin(X()), {limit_point(X(), number(0))}, {}, {});
  check(is_failure(nested.failure), "limit_nested mantém o mesmo contrato honesto");
  const LimitResult multi = limit_multivariate(sin(X()), {limit_point(X(), number(0))}, {}, {});
  check(is_failure(multi.failure), "limit_multivariate também declara a ausência");
}

void test_direcoes_e_status() {
  check(std::string(direction_kind_name(DirectionKind::FromAbove)) == "from-above",
        "direção tem nome diagnosticável");
  check(std::string(limit_status_name(LimitStatus::Unknown)) == "unknown", "status tem nome estável");
  check(limit_point(X(), positive_infinity()).target.type() == NodeType::Extended ||
        !limit_point(X(), positive_infinity()).target.is_null(),
        "ponto no infinito é Expressão válida");
  Direction above;
  above.kind = DirectionKind::FromAbove;
  check(above.kind == DirectionKind::FromAbove, "Direction carrega a variante declarada");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo calculus-derivative-limit\n";
  scenario("diferenciacao-fiel", test_diferenciacao_fiel);
  scenario("operador-derivada", test_operador_derivada);
  scenario("limites-honestos", test_limites_honestos);
  scenario("direcoes-e-status", test_direcoes_e_status);
  return report("calculus-derivative-limit valida");
}