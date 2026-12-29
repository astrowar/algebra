// hold_scope.hpp — escopo de avaliação de Hold (NI-15).
//
// Estrutura de Hold: filho 0 é o literal de modo (HoldKind), filhos 1+ são os
// argumentos. HoldAll/None: nenhum argumento é avaliado. HoldFirst: só o
// primeiro argumento. HoldRest: todos exceto o primeiro. Inactive é inerte:
// nenhum argumento (tratado nos chamadores, não aqui).
#pragma once

#include "symmath/core/expression.hpp"

namespace symmath {

// Verdadeiro quando o filho `child_index` (índice em ast_arg_at) de um nó Hold
// é posição avaliada. Pré-condição: node é Hold com aridade >= 1.
inline bool hold_child_evaluated(const Expression& hold, std::size_t child_index) {
  if (child_index == 0) return false;  // literal de modo, nunca avaliado
  switch (hold_kind_of(hold)) {
    case HoldKind::First: return child_index == 1;
    case HoldKind::Rest: return child_index >= 2;
    case HoldKind::All:
    case HoldKind::None: return false;
  }
  return false;
}

}  // namespace symmath
