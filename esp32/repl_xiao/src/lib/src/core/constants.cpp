// ESQUELETO: constantes identificadas por token atomico. Sem aritmetica.
#include "symmath/core/constants.hpp"

namespace symmath {

bool is_constant_named(const Expression& expression, std::string_view name) {
  if (expression.is_null() || expression.type() != identity_of(AtomicNodeType::Constant)) return false;
  return expression.symbol_identity().text() == std::string_view(name);
}

}  // namespace symmath
