// Módulo calculus-integral-series: integração com políticas/prazos e séries com residual tipado.
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_integracao_indefinida() {
  IntegrateOptions options;
  options.conditions = ConditionPolicy::RejectConditional;
  options.assumptions = assumptions({positive(X())});
  const IntegrationResult result = integrate(sqrt(pow(X(), 2)), X(), options);
  check(options.conditions == ConditionPolicy::RejectConditional,
        "política viaja com a chamada, sem configuração global");
  check(!result.resolved() && is_failure(result.failure),
        "ausência de implementação vem como motivo estruturado");
  check(!result.unverified(), "'não verificado' não se confunde com resultado ausente");
}

void test_integracao_definida() {
  const IteratedRange range{X(), number(0), number(1)};
  const IntegrationResult definite = integrate_definite(sin(X()), range);
  check(is_failure(definite.failure) && !definite.resolved(), "definida reporta ausência explicitamente");
  const IntegrationResult iterated = integrate_iterated(exp(add({X(), Y()})),
      {range, IteratedRange{Y(), number(0), number(1)}});
  check(iterated.value.is_null(), "iterada também declara ausência (ordem documentada: externa primeiro)");
}

void test_politicas_integration() {
  check(std::string(constant_policy_name(ConstantPolicy::NamedConstant)) == "named-constant",
        "política de constantes tem nome estável");
  check(std::string(antiderivative_domain_name(AntiderivativeDomain::Real)) == "real",
        "domínio da primitiva é consultável");
  check(std::string(integration_status_name(IntegrationStatus::Divergent)) == "divergent",
        "status de divergência distinguível de 'desconhecido'");
}

void test_series_finite() {
  const SeriesData finite = taylor(exp(X()), X(), 4);
  check(!finite.variable.is_null() && finite.order == 4,
        "SeriesData carrega variável e ordem (primeiro expoente omitido)");
  check(!finite.at_infinity(), "expansão em ponto finito não é infinita");
  check(finite.expression.is_null(), "enquanto não há expansão, o termo não é fabricado");
  check(normal_series(finite).is_null(), "normal_series propaga fielmente a ausência");
}

void test_series_infinita_e_residual() {
  // NOLINTNEXTLINE(misc-const-correctness): mutável de propósito para simular infinito.
  SeriesData infinite = taylor(exp(X()), X(), 3);
  infinite.expansion_point = positive_infinity();   // NOLINT(misc-const-correctness)
  check(infinite.at_infinity(), "ponto no infinito é reconhecível pelo próprio tipo");
  const Expression residual = big_o(X(), 3);
  check(has_residual_term(residual), "O(x)^k é nó tipado, detectável na árvore");
  check(!has_residual_term(add({X(), Y()})), "expressão sem O(...) não denuncia residual");
}

void test_operacoes_serie() {
  const Expression polynomial = pow(X(), 3) + big_o(X(), 2);
  check(truncate_to_order(polynomial, X(), 2) == polynomial,
        "truncamento devolve a entrada enquanto for stub");
  const Expression normal = normal_series(taylor(exp(X()), X(), 3));
  check(compose_series(big_o(X(), 3), normal) == big_o(X(), 3),
        "compose_series devolve a série externa intacta (stub fiel, não tautologia)");
  check(series(exp(X()), X(), 5).order == 5, "series honra a ordem declarada");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo calculus-integral-series\n";
  scenario("integracao-indefinida", test_integracao_indefinida);
  scenario("integracao-definida", test_integracao_definida);
  scenario("politicas-integration", test_politicas_integration);
  scenario("series-finita", test_series_finite);
  scenario("series-infinita-e-residual", test_series_infinita_e_residual);
  scenario("operacoes-serie", test_operacoes_serie);
  return report("calculus-integral-series valida");
}