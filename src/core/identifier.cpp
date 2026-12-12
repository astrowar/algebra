// Identifier: token atomico; o conteudo existe apenas para impressao.
#include "symmath/core/identifier.hpp"

#include <ostream>

namespace symmath {

std::ostream& operator<<(std::ostream& os, const Identifier& id) {
  return os << id.debug_text();
}

}  // namespace symmath
