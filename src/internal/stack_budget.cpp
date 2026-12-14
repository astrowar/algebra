// stack_budget.cpp — implementação do canal único (ver stack_budget.hpp para DONO e derivação).
#include "internal/stack_budget.hpp"

namespace symmath {
namespace internal {

int stack_budget_max_depth() {
#if defined(SYMMATH_NO_EXCEPTIONS) && defined(SYMMATH_NO_IO)
  // Perfil contratual embarcado: task FreeRTOS típica, frames de 144 B/nível (ledger §8).
  return 16;
#else
  // Host: teto auditado com folga medida (3,4x-6x) pelo lote CORE-DEPTH-ABORT.
  return 512;
#endif
}

}  // namespace internal
}  // namespace symmath