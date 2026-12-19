// Sonda de CONSUMIDOR SIMBOLICO PURO (gate pós-link gc-sections, metodologia §14/§19 do ledger).
// NÃO chama nenhuma porta numérica: mede se um consumidor que só usa intg/intg_definite/intg
// iterado paga algum byte da fatia SPRINT-2 (precedente §19:tour Δ0B por gc-sections).
#include <symmath/calculus/integrate.hpp>

#include <cstdio>

using namespace symmath;

namespace {
Expression x_sym() { return symbol("x"); }
}

int main() {
  const Expression x = x_sym();
  const IntegrationResult prim = integrate(sin(x), x);
  const IntegrationResult def = integrate_definite(pow(x, 2), IteratedRange{x, number(0), number(1)});
  if (!prim.resolved() || !def.resolved()) return 1;
  std::printf("probe_sym ok\n");
  return 0;
}
