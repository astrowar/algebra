// folly_vec.cpp — instancia EXPLÍCITA única do small_vector<Expression,4> (padrão ROM-02 de
// docs/size_ledger.md §10.2: os TUs consumidores param de materializar os corpos dos membros na
// própria unidade; um único copy é linkado). Ver extern template em internal/poly_canon.hpp.
#include "internal/folly_vec.hpp"

#include "symmath/core/expression.hpp"

namespace symmath::internal {

template class small_vector<symmath::Expression, 4>;

}  // namespace symmath::internal