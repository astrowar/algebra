// Enderecamento de niveis — valor tipado, sem strings.
//
// Concentra a especificacao de "onde aplicar" usada por Map, Apply, replace_all,
// transform e rewrite. Antes cada modulo tinha sua propria nocao de nivel; agora ha
// um unico valor compartilhado, imutavel e comparavel estruturalmente.
#pragma once
#include "symmath/core/api.hpp"

namespace symmath {

struct LevelSpec {
  // -1 representa "todos os niveis" (Infinity do Wolfram).
  long long depth = -1;
  bool include_self = false;  // nivel 0 (o proprio no)
};

// Fabricas explicitas: deixam a intencao legivel na chamada.
SYMMATH_API inline LevelSpec every_level() { return LevelSpec{-1, false}; }
SYMMATH_API inline LevelSpec including_root() { return LevelSpec{-1, true}; }
SYMMATH_API inline LevelSpec at_depth(long long depth) { return LevelSpec{depth, depth == 0}; }
SYMMATH_API inline LevelSpec first_level() { return LevelSpec{1, false}; }  // padrao de Map

/// Igualdade estrutural de especificações de nível (comparável/determinística — C1).
/// Ex.: `level_spec_equal(every_level(), LevelSpec{-1, false})` é true.
SYMMATH_API bool level_spec_equal(const LevelSpec& left, const LevelSpec& right);

}  // namespace symmath
