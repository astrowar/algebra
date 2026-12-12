// ESQUELETO: enumeracao de motivos de falha. Sem politicas de erro executadas aqui.
#include "symmath/core/failure.hpp"

namespace symmath {

const char* failure_kind_name(FailureKind kind) {
  switch (kind) {
    case FailureKind::None: return "none";
    case FailureKind::NotSupported: return "not-supported";
    case FailureKind::InvalidArgument: return "invalid-argument";
    case FailureKind::ResourceLimit: return "resource-limit";
  }
  return "?";
}

bool is_failure(FailureKind kind) { return kind != FailureKind::None; }

// TODO(Rule Engine/Algebra Engine): operações de topo devem reportar NotSupported
// enquanto forem stub e ResourceLimit quando o orcamento as interromper, em vez de
// devolver silenciosamente a expressao de entrada.

}  // namespace symmath
