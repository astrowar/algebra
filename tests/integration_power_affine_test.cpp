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

void potencias_afins() {
  group("potencias_afins");
  for (const char* fn : kFunctions)
    for (const long long power : kPowers)
      for (const char* argument : kArguments) checa_potencia_afim_provada(fn, power, argument);
}

// Guarda negativa: argumento NÃO-afim (u' = 2x) continua ausência honesta — nunca uma
// primitiva errada publicada. Se um dia fechar, INVERTER para checa_potencia_afim_provada.
void nao_afim_recusa() {
  group("nao_afim_recusa");
  for (const char* dsl : {"sin(x^2)^2", "sin(x^2)", "cos(x^2)^3"}) {
    const IntegrationResult r = integrate(net::parse_expression(dsl), symbol("x"));
    check(!r.resolved(), std::string("intg(") + dsl + ",x): argumento não-afim recusa (ausência, não palpite)");
  }
}

}  // namespace

int symmath_suite_integration_power_affine() {
  potencias_afins();
  nao_afim_recusa();
  return 0;
}

SYM_MATH_REGISTER("integration_power_affine", "calculus", symmath_suite_integration_power_affine)
