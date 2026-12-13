// probe_depth.cpp — profundidade MÁXIMA de recursão em integrate_node (simbólica) e refine
// (numérica), medida com objetos instrumentados fora da árvore (.szwork/instr_*.cpp).
#include "symmath/calculus/integrate.hpp"
#include "symmath/numeric/integrate.hpp"
#include "symmath/core/expression.hpp"

#include <cstdio>
#include <vector>

extern "C" int sym_probe_max_integ;
extern "C" int sym_probe_cur_integ;
extern "C" int sym_probe_max_refine;

using namespace symmath;
Expression X() { return symbol("x"); }

int main() {
  struct C { const char* tag; Expression (*mk)(); };
  const std::vector<C> cases = {
      {"sin(x)*x", [] { return sin(X()) * X(); }},
      {"log(x)/x", [] { return log(X()) / X(); }},
      {"1/(x^2-1)", [] { return number(1) / (pow(X(), 2) - number(1)); }},
      {"x*exp(x)", [] { return X() * exp(X()); }},
      {"x^2*sin(x)", [] { return pow(X(), 2) * sin(X()); }},
      {"sqrt(x+1)", [] { return sqrt(X() + number(1)); }},
      {"x/(x^2+1)", [] { return X() / (pow(X(), 2) + number(1)); }},
      {"tan(x)", [] { return tan(X()); }},
      {"exp(x)*cos(x)", [] { return exp(X()) * cos(X()); }},
      {"(x^3+2x)/(x^2+1)", [] { return (pow(X(), 3) + number(2) * X()) / (pow(X(), 2) + number(1)); }},
      {"sen(x)^2*cos(x)", [] { return pow(sin(X()), 2) * cos(X()); }},
      {"x*log(x)", [] { return X() * log(X()); }},
  };
  for (const C& c : cases) {
    sym_probe_max_integ = 0;
    const IntegrationResult r = integrate(c.mk(), X());
    std::printf("%-18s resolved=%d max_depth_integrate_node=%d\n", c.tag,
                r.resolved() ? 1 : 0, sym_probe_max_integ);
  }
  // pilha numérica: profundidade de refine() (Simpson adaptativo)
  {
    sym_probe_max_refine = 0;
    const NIntegrationResult r = nintegrate(sin(X()), {IteratedRange{X(), number(0), number(1)}});
    std::printf("nintegrate sin [0,1]      status=%d max_depth_refine=%d\n",
                static_cast<int>(r.status), sym_probe_max_refine);
    sym_probe_max_refine = 0;
    const NIntegrationResult r2 =
        nintegrate(number(1) / sqrt(X()), {IteratedRange{X(), number(0), number(1)}});
    std::printf("nintegrate 1/sqrt [0,1]   status=%d max_depth_refine=%d\n",
                static_cast<int>(r2.status), sym_probe_max_refine);
    sym_probe_max_refine = 0;
    const NIntegrationResult r3 =
        nintegrate(log(X()), {IteratedRange{X(), number(0), number(1)}});
    std::printf("nintegrate log  [0,1]     status=%d max_depth_refine=%d\n",
                static_cast<int>(r3.status), sym_probe_max_refine);
  }
  return 0;
}