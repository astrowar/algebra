// ESQUELETO: enderecos de partes como valores.
#include "symmath/core/index.hpp"

namespace symmath {

const char* index_kind_name(IndexKind kind) {
  switch (kind) {
    case IndexKind::Position: return "position";
    case IndexKind::FromEnd: return "from-end";
    case IndexKind::All: return "all";
    case IndexKind::Span: return "span";
  }
  return "?";
}

bool index_equal(const Index& left, const Index& right) {
  return left.kind == right.kind && left.start == right.start && left.stop == right.stop;
}

// TODO(Algebra Engine/structural): extrair de verdade respeitando o tipo de endereco
// e devolvendo Expression nula quando fora de alcance.

}  // namespace symmath
