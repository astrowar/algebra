// ESQUELETO: series ainda nao existem.
#include "symmath/calculus/series.hpp"

namespace symmath {

SeriesData series(const Expression&, const Expression&, long long, long long) { return {}; }

Expression truncate_to_order(const Expression& expression, const Expression&, long long) {
  return expression;
}

Expression big_o(const Expression& term, long long order) {
  // Construcao tipada do residual: O(termo)^ordem eh no Fn, nunca texto.
  return make_fn(FnKind::BigO, {make_pow(term, number(order))});
}

// TODO(Algebra Engine): expansoes de Taylor/Maclaurin a partir das derivadas formais e
// truncamento coerente com o termo residual.

}  // namespace symmath
