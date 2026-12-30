// ESQUELETO: classificacao de nos por tipo — funcoes puras, sem estado nem texto.
#include "symmath/core/symbol.hpp"
#include "symmath/core/expression.hpp"  // Expression completo + tipos de no (o header publico usa fwd.hpp)

namespace symmath {

bool is_symbol(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(AtomicNodeType::Symbol);
}

Identifier symbol_of(const Expression& expression) {
  return is_symbol(expression) ? expression.symbol_identity() : Identifier();
}

}  // namespace symmath
