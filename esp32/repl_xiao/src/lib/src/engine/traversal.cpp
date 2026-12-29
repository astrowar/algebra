// ESQUELETO: enderecamento de niveis e suas fabricas.
#include "symmath/engine/traversal.hpp"

namespace symmath {

bool level_spec_equal(const LevelSpec& left, const LevelSpec& right) {
  return left.depth == right.depth && left.include_self == right.include_self;
}

// LevelSpec e a unica fonte de "onde aplicar": consumedo via internal/walk.hpp por replace_all,
// replace_at_levels (engine-rewriting), composition/definitions (engine-runtime). Enderecos fora
// do alcance simplemente nao sao visitados (qualifies em walk.cpp); nao ha canal de erro porque
// LevelSpec sempre descreve um subconjunto valido de niveis.

}  // namespace symmath
