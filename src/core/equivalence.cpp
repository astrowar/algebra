// ESQUELETO: equivalencia reduzida a igualdade estrutural (prova trivial).
#include "symmath/core/equivalence.hpp"

namespace symmath {

bool equivalent(const Expression& left, const Expression& right) {
  return expr_equal(left, right);
}

bool equivalent(const Expression& left, const Expression& right, const Assumptions&) {
  return expr_equal(left, right);
}

bool equivalent(const Expression& left, const Expression& right, const EquivalenceQuery& query) {
  if (expr_equal(left, right)) return true;
  if (count_nodes(left) > query.max_nodes || count_nodes(right) > query.max_nodes) return false;
  // TODO(Algebra Engine): normalizar ambos os lados para a forma canonica e provar a
  // diferenca nula sob as hipoteses do EquivalenceQuery.
  return false;
}

}  // namespace symmath
