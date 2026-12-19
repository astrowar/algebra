// stack_budget.hpp — canal ÚNICO do teto de profundidade defensiva (D4 / SYMMATH_STACK_BUDGET).
//
// DONO: frente de otimização de tamanho (lotes docs/size_ledger.md §8 e docs/TODO.md §MED). Consumidores:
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
//   * embarcado: task FreeRTOS típica 3 584 B menos margem kernel/interrupção ~1 280 B deixa
//     ~2 304 B úteis; CONVERSÃO bytes/nível: 2 304 ÷ 144 (push_operand = pior frame das famílias
//     rasas de construção/destruição) = 16 níveis. As famílias mais pesadas (integração simbólica
//     ~0,9-1,2 KB/nível, ledger §8) já têm teto próprio kMaxDepth=16 e não dependem deste.
// PROVISÓRIO: valores recalibráveis no lote posterior de UNIFICAÇÃO em bytes-HWM quando o HWM
// dinâmico xtensa/QEMU landear (condicionado a sudo libsdl2 / hardware físico — ver ledger §8);
// aí a conversão passa ao frame real da família dominante, citando hash recalibrado.
//
// RETOMADA PÓS-VIA-D (f1ec91c, bisseção NOVA tools/probe_nstar.cpp): destruição iterativa
// colapsou o gargalo antigo (~32–64 B/nível); fronteira física medida no host MinGW sob perfil
// contratual = N* 509/510 com dominador migrou para CONSTRUÇÃO/canon Add-com-transcendental
// (xtensa esp-13.2.0: rat_of 352 B + canon_polynomial 240 B por nível; ~Node fixo 560 B).
// O teto 512 PERMANECE INTACTO documentando a fronteira (margem efetiva ~2–3 níveis neste
// workload); lowering é decisão humana registrada em docs/size_ledger.md §8 — jamais committer
// teto que rejeite carga legítima nem inventar meio-termo. Opção-b interina vive AQUI.
int stack_budget_max_depth();

// Frame por nível usado na derivação acima (B). Embarcado: 144 = push_operand sob esp-13.2.0 (§8).
// Host: 224 = push_operand medido -Os x86-64 (-fstack-usage node_build.cpp; proxy documentado,
// NÃO substitui medição xtensa). Consumidores futuros de HWM leem daqui sem refazer conta.
int stack_budget_frame_bytes();

// Orçamento reservado estimado (max_depth × frame por nível), em bytes — leitura pronta para
// consumidores de high-water-mark; mesma TU, zero superfície pública, zero dependência externa.
long long stack_budget_reserved_bytes();

}  // namespace internal
}  // namespace symmath