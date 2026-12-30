// integration_power_affine — REGRESSÃO DURA das potências afins de sen/cos/sinh/cosh.
//
// POR QUE ESTE ARQUIVO EXISTE: row_power_reduction assumia argumento exatamente x — a
// fórmula de recorrência é primitiva em u e sem o fator 1/u' a proposta era rejeitada pelo
// oráculo (recusa honesta, não erro silencioso). A célula "potência ≥2 × argumento afim"
// ficou VAZIA nos testes: a campanha testava potências só com argumento x e afins só na
// potência 1; a fronteira detectou o defeito (BUG-COB-36/42/10/13) mas como PIN VERDE de
// caracterização (recusa atual assertada). Resultado: intg(sin(x*I)^4,x) recusava e o CI
// estava verde. Este arquivo fecha a célula com asserções DURA: cada combinação do
// produto cruzado deve RESOLVER e o resíduo d/dx(F)-f deve ser PROVADO — qualquer
// regressão falha o ctest, não vira pin verde.
// Escalas: racionais (2, -1, 1/2, 3), imaginária (I) e simbólicas (a, a·x+b) — o espaço
// de escalas da varredura de fronteira era só Q; I estava fora de todo corpus.
// Metodologia (CONVENTIONS M1/M3): validade por d/dx(F)-f==0 via calc_detail::
// confirms_antiderivative — nunca comparação textual com GT.
#include "harness.hpp"

#include "expr_parser.hpp"

#include <symmath/calculus/integrate.hpp>

// Mecânica interna de verificação do módulo calculus (precedente: integration_campaign_test).
#include "calculus/calc_detail.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

const char* const kFunctions[] = {"sin", "cos", "sinh", "cosh"};
const long long kPowers[] = {2, 3, 4, 5};
// Argumentos afins u = a·x + b: identidade, escalas racionais ±, deslocado, fracionário,
// imaginário e simbólico. A redução exige u' constante (inclusive simbólica/imaginária).
const char* const kArguments[] = {"x", "2*x", "2*x+1", "-x", "x/2", "3*x-2", "x*I", "a*x",
                                  "a*x+b", "-a*x"};

void checa_potencia_afim_provada(const char* fn, long long power, const char* argument) {
  const std::string dsl = std::string(fn) + "(" + argument + ")^" + std::to_string(power);
  const Expression x = symbol("x");
  const Expression f = net::parse_expression(dsl);
  const IntegrationResult r = integrate(f, x);
  const std::string label = "intg(" + dsl + ",x)";
  if (!r.resolved()) {
    check(false, label + " deveria fechar (produto cruzado potência×afim) mas RECUSOU");
    return;
  }
  check(calc_detail::confirms_antiderivative(f, r.value, x),
        label + ": primitiva publicada com resíduo PROVADO d/dx(F)-f==0");
}

// REVIEW(unhandled)[CONFIRMED]: potencias_afins cross product -> only powers 2..5 and ten affine arguments; powers 0, 1 and negative (e.g. sin(x)^-1, all resolving in probe) are untested; expected include them or state the slice.
void potencias_afins() {
  group("potencias_afins");
  for (const char* fn : kFunctions)
    for (const long long power : kPowers)
      for (const char* argument : kArguments) checa_potencia_afim_provada(fn, power, argument);
}

// Guarda negativa: argumento NÃO-afim (u' = 2x) continua ausência honesta — nunca uma
// primitiva errada publicada. Se um dia fechar, INVERTER para checa_potencia_afim_provada.
// REVIEW(defect)[LIKELY]: nao_afim_recusa cases -> only !resolved() checked; a Divergent/BudgetExhausted outcome would pass, though claim is honest absence; expected status+failure check.
void nao_afim_recusa() {
  group("nao_afim_recusa");
  for (const char* dsl : {"sin(x^2)^2", "sin(x^2)", "cos(x^2)^3"}) {
    const IntegrationResult r = integrate(net::parse_expression(dsl), symbol("x"));
    check(!r.resolved(), std::string("intg(") + dsl + ",x): argumento não-afim recusa (ausência, não palpite)");
  }
}

}  // namespace

// Potências de expoente GERAL (simbólico/complexo, livre de x): ∫u^p dx = u^(p+1)/(jac·(p+1)).
// Antes, toda linha de potência exigia expoente racional — intg(x^I,x) recusava. A derivada
// de potência com expoente constante usa a regra direta (diff_power), não a forma logarítmica.
void potencias_expoente_geral() {
  group("potencias_expoente_geral");
  // Expoentes simbólicos entre parênteses: o parser DSL de testes só aceita dígito ou
  // expressão parentizada no expoente (x^a cru cai em parse_error → trap).
  // Produtos de potências da mesma base e torres (vizinhos da mesma lacuna: merge de
  // expoentes gerais em fold_product/tower_self_rule — antes recusavam).
  for (const char* dsl : {"x^(I)", "x^(2*I)", "x^(a)", "(2*x+1)^(a)", "x^(-1*I)", "x^(I+1)",
                          "2*x^(I)", "x^(I) + x^(2*I)", "x^(I) * x^(2*I)", "x^(a) * x^(b)",
                          "(x^(I))^2"}) {
    const Expression x = symbol("x");
    const Expression f = net::parse_expression(dsl);
    const IntegrationResult r = integrate(f, x);
    if (!r.resolved()) {
      check(false, std::string("intg(") + dsl + ",x): expoente geral deveria fechar mas RECUSOU");
      continue;
    }
    check(calc_detail::confirms_antiderivative(f, r.value, x),
          std::string("intg(") + dsl + ",x): resíduo PROVADO d/dx(F)-f==0");
  }
  // Guarda negativa: expoente dependente de x (x^x) continua ausência — a regra direta é
  // só para expoente constante; a forma logarítmica geral segue sem dobrar no oráculo.
  check(!integrate(net::parse_expression("x^(x)"), symbol("x")).resolved(),
        "intg(x^(x),x): expoente dependente de x recusa (ausência, não palpite)");
}

// Potências de SOMA com expoentes simbólicos/complexos: expansão binomial local
// ((x^I + x^(2I))^4 = x^(4I) + 4x^(5I) + 6x^(6I) + 4x^(7I) + x^(8I)); expand() só dobra
// expoentes inteiros, logo a prova de resíduo corre contra a forma expandida declarada
// aqui (coeficientes binomiais — expectativa matemática independente do motor).
void potencias_de_somas() {
  group("potencias_de_somas");
  struct CasoSoma {
    const char* dsl;
    const char* expandido;
  };
  // Expoentes simbólicos parentizados (mesma restrição do parser DSL acima).
  static const CasoSoma casos[] = {
      {"(x^(I) + x^(2*I))^2", "x^(2*I) + 2*x^(3*I) + x^(4*I)"},
      {"(x^(I) + x^(2*I))^4", "x^(4*I) + 4*x^(5*I) + 6*x^(6*I) + 4*x^(7*I) + x^(8*I)"},
      {"(x^(a) + x^(2*a))^4", "x^(4*a) + 4*x^(5*a) + 6*x^(6*a) + 4*x^(7*a) + x^(8*a)"},
      {"(x^(I) + 1)^2", "x^(2*I) + 2*x^(I) + 1"},
  };
  for (const auto& c : casos) {
    const Expression x = symbol("x");
    const IntegrationResult r = integrate(net::parse_expression(c.dsl), x);
    if (!r.resolved()) {
      check(false, std::string("intg(") + c.dsl + ",x): expansão binomial deveria fechar mas RECUSOU");
      continue;
    }
    check(calc_detail::confirms_antiderivative(net::parse_expression(c.expandido), r.value, x),
          std::string("intg(") + c.dsl + ",x): resíduo PROVADO contra a forma expandida");
  }
}

int symmath_suite_integration_power_affine() {
  potencias_afins();
  nao_afim_recusa();
  potencias_expoente_geral();
  potencias_de_somas();
  return 0;
}

SYM_MATH_REGISTER("integration_power_affine", "calculus", symmath_suite_integration_power_affine)
