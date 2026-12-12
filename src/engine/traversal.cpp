// ESQUELETO: enderecamento de niveis e suas fabricas.
#include "symmath/engine/traversal.hpp"

namespace symmath {

bool level_spec_equal(const LevelSpec& left, const LevelSpec& right) {
  return left.depth == right.depth && left.include_self == right.include_self;
}

// TODO(Rule Engine): usar LevelSpec como unica fonte de "onde aplicar" em Map,
// Apply, replace_all, transform e rewrite, reportando Enderecos fora do alcance.

}  // namespace symmath
