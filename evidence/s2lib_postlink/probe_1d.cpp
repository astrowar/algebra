// Sonda de CONSUMIDOR MÍNIMO (gate pós-link gc-sections, metodologia §14/§19 do ledger).
// Variável: usa APENAS caminhos 1D (integrate_definite + n_integrate com UMA faixa).
// Linkada contra o MESMO libsymmath.a do perfil embed; o delta probe_nd - probe_1d isola os bytes
// que o motor N-dim/e6 adiciona a um consumidor que NÃO o chama (precedente §19: tour Δ0B).
#include <symmath/calculus/integrate.hpp>
#include <symmath/numeric/integrate.hpp>

#include <cstdio>

using namespace symmath;

namespace {
Expression x_sym() { return symbol("x"); }
}

int main() {
  const Expression x = x_sym();
  // Caminho simbólico 1D (primitiva verificada).
  const IntegrationResult prim = integrate(pow(x, 2), x);
  // Caminho definido 1D (borda racional exata).
  const IntegrationResult def = integrate_definite(x, IteratedRange{x, number(0), number(1)});
  // Caminho numérico 1D (Simpson adaptativo, uma faixa — código vigente desde SPRINT-0).
  const NIntegrationResult num = n_integrate(sin(x), {IteratedRange{x, number(0), number(1)}});
  const NIntegrationResult bb = n_integrate_black_box(
      [](const std::vector<Numeric>& p) -> Numeric { return Numeric(p[0].value()); },
      {IteratedRange{x, number(0), number(1)}});
  if (!prim.resolved() || !def.resolved() || !num.value.trustworthy() || !bb.value.trustworthy())
    return 1;
  std::printf("probe_1d ok\n");
  return 0;
}
