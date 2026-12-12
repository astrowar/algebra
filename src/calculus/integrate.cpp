// ESQUELETO: integracao ainda nao existe.
#include "symmath/calculus/integrate.hpp"

namespace symmath {

IntegralResult integrate(const Expression&, const Expression&) { return {}; }

IntegralResult integrate_definite(const Expression&, const Expression&, const Expression&,
                                  const Expression&) {
  return {};
}

// TODO(Algebra Engine): tabelas + reducoes (partes, substituicao, fracoes parciais);
// reportar has_free_constant na indeterminada e as condicoes exigidas na definida.

}  // namespace symmath
