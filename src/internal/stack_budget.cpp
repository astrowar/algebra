// stack_budget.cpp — implementação do canal único (ver stack_budget.hpp para DONO e derivação).
#include "internal/stack_budget.hpp"

namespace symmath {
namespace internal {

/**
 * @details Devolve o tamanho de frame por nível usado na derivação do teto de profundidade.
 * @return Frame por nível, em bytes, para o modo de build atual.
 */
int stack_budget_frame_bytes() {
#if defined(SYMMATH_NO_EXCEPTIONS) && defined(SYMMATH_NO_IO)
  return 144;  // push_operand sob esp-13.2.0 -Os perfil contratual (ledger §8@7c424ce)
#else
  return 224;  // push_operand medido -Os x86-64 (-fstack-usage node_build.cpp); proxy documentado
#endif
}

/**
 * @details Estima o orçamento reservado de pilha do teto de profundidade.
 * @return max_depth × frame por nível, em bytes.
 */
long long stack_budget_reserved_bytes() {
  return static_cast<long long>(stack_budget_max_depth()) * stack_budget_frame_bytes();
}

}  // namespace internal
}  // namespace symmath
