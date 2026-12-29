// stack_budget.hpp — canal ÚNICO do teto de profundidade defensiva (D4 / SYMMATH_STACK_BUDGET).
//
// DONO: frente de otimização de tamanho (lotes docs/size_ledger.md §8 e §MED). Consumidores:
// limite defensivo LOCAL nó-a-nó do lote CORE-DEPTH-ABORT (node_build.cpp) e futuras unificações em
// bytes-HWM. Forma acordada com autopiloto-todo: ACCESSOR SEM ARGUMENTOS com ramificação
// COMPILE-TIME por macros JÁ existentes do build (nenhuma flag global nova — regra §2.10 da missão).
// ZERO superfície pública: namespace interno, sem header público correspondente.
//
// [L-CORE-DEC — decisão adotada 2026-12-27, Decisoes.md §9] O teto NÃO é um número
// mágico: é derivado, por construção, de `frame_bytes × depth <= HWM auditado`:
//     stack_budget_max_depth() == floor(stack_budget_hwm_bytes() / stack_budget_frame_bytes_value())
// Recalibrar o teto é mudar APENAS a constante de HWM auditado deste header. Os valores
// de HWM aqui são os orçamentos auditados já medidos (512 níveis × frame medido de
// cada modo), logo o teto numérico permanece 512 nos dois modos nesta fatia; uma nova
// medição de HWM dinâmico xtensa (bisseção ainda aberta) só entra trocando a constante.
// O frame por nível é medido em -Os: 144 B embarcado (esp-13.2.0, ledger §8@7c424ce),
// 224 B host (x86-64 -fstack-usage de node_build.cpp; proxy documentado).
#pragma once

namespace symmath {
namespace internal {

/**
 * @details Frame por nível (em bytes) usado na derivação do teto, constante de compilação.
 * @return Frame por nível para o modo de build atual (144 embarcado, 224 host).
 */
#if defined(SYMMATH_NO_EXCEPTIONS) && defined(SYMMATH_NO_IO)
constexpr int stack_budget_frame_bytes_value() { return 144; }
#else
constexpr int stack_budget_frame_bytes_value() { return 224; }
#endif

/**
 * @details Orçamento HWM auditado (em bytes) que o teto deve respeitar.
 * @return HWM auditado para o modo de build atual (512 níveis × frame medido).
 * @note ÚNICO lugar onde um HWM é declarado: recalibrar = trocar esta constante.
 */
#if defined(SYMMATH_NO_EXCEPTIONS) && defined(SYMMATH_NO_IO)
constexpr long long stack_budget_hwm_bytes() { return 73728LL; }   // 512 × 144
#else
constexpr long long stack_budget_hwm_bytes() { return 114688LL; }  // 512 × 224
#endif

/**
 * @details Devolve o teto defensivo de aninhamento/recursão sobre nós owned, em níveis.
 * @return floor(HWM auditado / frame por nível) — derivado, nunca um literal espelhado.
 * [PERF] constexpr: chamado a cada push_operand (operand_at_depth_ceiling);
 * a função em stack_budget.cpp era uma chamada por operando.
 */
constexpr int stack_budget_max_depth() {
  return static_cast<int>(stack_budget_hwm_bytes() / stack_budget_frame_bytes_value());
}

/**
 * @details Devolve o tamanho de frame por nível usado na derivação do teto de profundidade.
 * @return Frame por nível, em bytes, para o modo de build atual.
 */
int stack_budget_frame_bytes();

/**
 * @details Estima o orçamento reservado de pilha do teto de profundidade.
 * @return max_depth × frame por nível, em bytes (<= HWM auditado por construção).
 */
long long stack_budget_reserved_bytes();

}  // namespace internal
}  // namespace symmath
