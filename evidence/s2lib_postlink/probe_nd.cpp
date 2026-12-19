// Sonda de CONSUMIDOR MÍNIMO (gate pós-link gc-sections, metodologia §14/§19 do ledger).
// Variável: MESMA base do probe_1d MAIS as duas portas da fatia SPRINT-2 — integrate_iterated com
// ranges-lista (E6) e n_integrate/n_integrate_black_box com ranges.size() >= 2. O delta medido
// contra probe_1d é o custo pós-link marginal da fatia para quem REALMENTE a consome.
#include <symmath/calculus/integrate.hpp>
#include <symmath/numeric/integrate.hpp>

#include <cstdio>
#include <vector>

using namespace symmath;

namespace {
Expression x_sym() { return symbol("x"); }
Expression y_sym() { return symbol("y"); }
}

int main() {
  const Expression x = x_sym();
  const Expression y = y_sym();
  // Caminho simbólico 1D (primitiva verificada) — presente nos DOIS sondas de propósito.
  const IntegrationResult prim = integrate(pow(x, 2), x);
  // E6: faixas encadeadas dependem uma da outra ({y∈[0,x]}), GT Wolfram = 1/8.
  const IntegrationResult iter = integrate_iterated(
      mul({x, y}), {IteratedRange{x, number(0), number(1)}, IteratedRange{y, number(0), x}});
  // n_integrate multidimensional expressional (mesmo domínio).
  const NIntegrationResult num = n_integrate(
      mul({x, y}), {IteratedRange{x, number(0), number(1)}, IteratedRange{y, number(0), x}});
  // n_integrate_black_box multidimensional (callback recebe o ponto completo).
  const NIntegrationResult bb = n_integrate_black_box(
      [](const std::vector<Numeric>& p) -> Numeric { return Numeric(p[0].value() * p[1].value()); },
      {IteratedRange{x, number(0), number(1)}, IteratedRange{y, number(0), x}});
  if (!prim.resolved() || !iter.resolved() || !num.value.trustworthy() || !bb.value.trustworthy())
    return 1;
  std::printf("probe_nd ok\n");
  return 0;
}
