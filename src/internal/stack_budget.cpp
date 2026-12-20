// stack_budget.cpp — implementação do canal único (ver stack_budget.hpp para DONO e derivação).
#include "internal/stack_budget.hpp"

namespace symmath {
namespace internal {

int stack_budget_max_depth() {
  // Teto auditado (512) vale para host E embarcado: o valor derivado de bytes-HWM (16)
  // foi MEDIDO INSUFICIENTE e a bissecao completa deu N* = 202 (201 falha em
  // module_algebra_trig_structural; 202 passa todos os sete binarios), mas N* custa
  // ~6,5-13 KB de pilha - incompativel com task 3,5-4 KB e apertado em 8 KB. DEC PENDENTE
  // de decisao humana (reduzir casos profundos legitimos vs aumentar task stack); enquanto
  // isso, o ramo embarcado usa o MESMO teto auditado do host para nao rejeitar trabalho
  // legitimo (regressao funcional disfarcada de soundness). Host: folga medida 3,4x-6x
  // pelo lote CORE-DEPTH-ABORT (docs/size_ledger.md). Os dois ramos do antigo
  // #if retornavam 512 - colapsado em um unico retorno.
  return 512;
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