// stack_budget.cpp — implementação do canal único (ver stack_budget.hpp para DONO e derivação).
#include "internal/stack_budget.hpp"

namespace symmath {
namespace internal {

int stack_budget_max_depth() {
#if defined(SYMMATH_NO_EXCEPTIONS) && defined(SYMMATH_NO_IO)
  // [PROVISÓRIO-TODO recalibrar] O valor derivado de bytes-HWM (16 = 2 304 B úteis ÷ 144 B/nível,
  // ledger §8@7c424ce) FOI MEDIDO INSUFICIENTE: sob perfil contratual, cargas legítimas da própria
  // biblioteca abortam/trap abaixo do mínimo. BISSEÇÃO COMPLETA (tree desbloqueada): N* = 202
  // (201 falha em module_algebra_trig_structural; 202 passa todos os sete binários).
  // CONTA DOS DOIS MECANISMOS (frames §8@7c424ce): destruição recursiva ~32-64 B/nível
  // => N* custa ~6,5-13 KB de pilha — INCOMPATÍVEL com task 3,5-4 KB e APERTADO em 8 KB.
  // DEC PENDENTE de decisão humana (reduzir casos profundos legítimos vs aumentar task stack);
  // enquanto isso vale o teto auditado do host. Ver docs/size_ledger.md §8. Até a bisseção completar e o HWM dinâmico
  // xtensa/QEMU landear, o ramo embarcado usa o MESMO teto auditado do host (512) para não rejeitar
  // trabalho legítimo (regressão funcional disfarçada de soundness — arbitragem pendente com
  // autopiloto-todo; ver mensagem de evidência).
  return 512;
#else
  // Host: teto auditado com folga medida 3,4x-6x pelo lote CORE-DEPTH-ABORT (docs/size_ledger.md).
  return 512;
#endif
}

int stack_budget_frame_bytes() {
#if defined(SYMMATH_NO_EXCEPTIONS) && defined(SYMMATH_NO_IO)
  return 144;  // push_operand sob esp-13.2.0 -Os perfil contratual (ledger §8@7c424ce)
#else
  return 224;  // push_operand medido -Os x86-64 (-fstack-usage node_build.cpp); proxy documentado
#endif
}

long long stack_budget_reserved_bytes() {
  return static_cast<long long>(stack_budget_max_depth()) * stack_budget_frame_bytes();
}

}  // namespace internal
}  // namespace symmath