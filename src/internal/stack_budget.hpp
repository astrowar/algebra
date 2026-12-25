// stack_budget.hpp — canal ÚNICO do teto de profundidade defensiva (D4 / SYMMATH_STACK_BUDGET).
//
// DONO: frente de otimização de tamanho (lotes docs/size_ledger.md §8 e §MED). Consumidores:
// limite defensivo LOCAL nó-a-nó do lote CORE-DEPTH-ABORT (node_build.cpp) e futuras unificações em
// bytes-HWM. Forma acordada com autopiloto-todo: ACCESSOR SEM ARGUMENTOS com ramificação
// COMPILE-TIME por macros JÁ existentes do build (nenhuma flag global nova — regra §2.10 da missão).
// ZERO superfície pública: namespace interno, sem header público correspondente.
#pragma once

namespace symmath {
namespace internal {

/**
 * @details Devolve o teto defensivo de aninhamento/recursão sobre nós owned, em níveis.
 * @return Teto em níveis para o modo de build atual.
 */
int stack_budget_max_depth();

/**
 * @details Devolve o tamanho de frame por nível usado na derivação do teto de profundidade.
 * @return Frame por nível, em bytes, para o modo de build atual.
 */
int stack_budget_frame_bytes();

/**
 * @details Estima o orçamento reservado de pilha do teto de profundidade.
 * @return max_depth × frame por nível, em bytes.
 */
long long stack_budget_reserved_bytes();

}  // namespace internal
}  // namespace symmath
