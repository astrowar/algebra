// stack_budget.hpp — canal ÚNICO do teto de profundidade defensiva (D4 / SYMMATH_STACK_BUDGET).
//
// DONO: frente de otimização de tamanho (lotes docs/size_ledger.md §8 e size_report). Consumidores:
// limite defensivo LOCAL nó-a-nó do lote CORE-DEPTH-ABORT (node_build.cpp) e futuras unificações em
// bytes-HWM. Forma acordada com autopiloto-todo: ACCESSOR SEM ARGUMENTOS com ramificação
// COMPILE-TIME por macros JÁ existentes do build (nenhuma flag global nova — regra §2.10 da missão).
// ZERO superfície pública: namespace interno, sem header público correspondente.
#pragma once

namespace symmath {
namespace internal {

// Teto defensivamente seguro de ANINHAMENTO/RECURSÃO sobre nós owned, em NÍVEIS.
// Valor único por modo (não dois números espalhados): quem chama lê sempre daqui.
// Derivação (docs/size_ledger.md §8, commit 7c424ce; frames toolchain esp-13.2.0 -Os perfil contratual):
//   * host: auditoria do CORE-DEPTH-ABORT mediu folga 3,4× abortando >=~1859 e 6× na destruição
//     (faixa 3127-3218); teto atual 512 está auditado contra essas folgas -> mantido.
//   * embarcado: task FreeRTOS típica 3 584-8 192 B; CONVERSÃO bytes/nível: 2 304 B úteis menos
//     margem de kernel/interrupção ÷ 144 B (push_operand = pior frame das famílias rasas de
//     construção/destruição) ≈ 16 níveis. As famílias mais pesadas (integração simbólica
//     ~0,9-1,2 KB/nível, ledger §8) já têm teto próprio kMaxDepth=16 e não dependem deste.
// PROVISÓRIO: valores recalibráveis no lote posterior de UNIFICAÇÃO em bytes-HWM (conversão
// bytes/nível escrita no código, citando §8). Quem altera aqui muda o teto GLOBAL de um só lugar.
int stack_budget_max_depth();

}  // namespace internal
}  // namespace symmath