#include "symmath/numeric/ode.hpp"

#include <string>

#include "symmath/core/trap.hpp"

namespace symmath {

const char* ode_method_name(OdeMethod method) {
  switch (method) {
    case OdeMethod::Auto: return "auto";
    case OdeMethod::Adams: return "adams";
    case OdeMethod::BDF: return "bdf";
    case OdeMethod::ExplicitRungeKutta: return "explicit-runge-kutta";
    case OdeMethod::ImplicitRungeKutta: return "implicit-runge-kutta";
    case OdeMethod::Extrapolation: return "extrapolation";
  }
  return "?";
}

OdeSolution ode_solve_numeric(const OdeSystem&, const OdeRange&, const OdeOptions&) {
  return OdeSolution{};
}

Approximation interpolate(const Interpolant& solution, long long component, const Rational& point) {
  if (solution.nodes.empty()) reject("interpolate: interpolante sem nós");
  if (component < 0 || static_cast<std::size_t>(component) >= solution.values.size())
    reject("interpolate: componente fora do alcance");
  if (point < solution.nodes.front() || point > solution.nodes.back())
    reject("interpolate: ponto fora do domínio dos nós (sem extrapolação silenciosa)");
  return Approximation{};
}

}  // namespace symmath
