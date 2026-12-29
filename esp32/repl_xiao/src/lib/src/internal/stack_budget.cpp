// stack_budget.cpp — implementação do canal único (ver stack_budget.hpp para DONO e derivação).
// [L-CORE-DEC] Nenhum número vive aqui: frame e teto são derivados das constantes
// constexpr do header (HWM auditado / frame medido); recalibrar é trocar o HWM lá.
#include "internal/stack_budget.hpp"

namespace symmath {
namespace internal {

/**
 * @details Devolve o tamanho de frame por nível usado na derivação do teto de profundidade.
 * @return Frame por nível, em bytes, para o modo de build atual.
 */
int stack_budget_frame_bytes() { return stack_budget_frame_bytes_value(); }

/**
 * @details Estima o orçamento reservado de pilha do teto de profundidade.
 * @return max_depth × frame por nível, em bytes.
 */
long long stack_budget_reserved_bytes() {
  return static_cast<long long>(stack_budget_max_depth()) * stack_budget_frame_bytes();
}

}  // namespace internal
}  // namespace symmath
