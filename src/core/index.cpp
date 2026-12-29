// ESQUELETO: enderecos de partes como valores.
#include "symmath/core/index.hpp"

namespace symmath {

bool index_equal(const Index& left, const Index& right) {
  return left.kind == right.kind && left.start == right.start && left.stop == right.stop;
}

// A extracao de partes REAL vive em algebra/structural.cpp (contrato deste header);
// Indices fora de alcance devolvem Expression nula la.

}  // namespace symmath
