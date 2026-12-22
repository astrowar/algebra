// Limites de recursos — ESQUELETO (tipado, sem strings).
//
// traduz $RecursionLimit / $IterationLimit e os limites de custo ja usados pelas
// opcoes de transformacao. Centralizar aqui evita que cada modulo invente o seu
// proprio par de contadores, e mantem a diagnostica enumerada.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/complexity.hpp"   // estimate_footprint (cobrança pré-alocação R4(1))

#include <chrono>
#include <cstddef>

namespace symmath {

// [MEM-BUDGET/R4] Orçamento de memória LIGADO por default conforme a arbitragem do dono
// (docs/arbitragem_rodada_consolidacao.md, item "Memory budget 256 KB — Aprovar"). O valor zero
// PERMANECE como desligamento explícito documentado ("sem teto de memória"), preservando o
// comportamento histórico desktop a critério do chamador.
inline constexpr std::size_t kDefaultMemoryBudgetBytes = 256 * 1024;

// Fator de segurança sobre estimate_footprint() — requisito R4(4). Medido (sonda de pico com
// override de operator new/delete, docs/memoria_embarcada_es32.md §Conclusões): a estimativa
// SUBESTIMA o heap real em ~1,6× no caso pesado; o fator inteiro conservativo 2 cobre essa
// subestimação e contabiliza de forma consistente tanto buffers temporários quanto nós
// permanentes dentro da mesma cobrança pré-alocação. A sonda de medição NÃO entra na lib.
inline constexpr std::size_t kFootprintSafetyFactor = 2;

// Cobrança PRÉ-ALOCAÇÃO única por Expression: footprint × fator de segurança contra o
// orçamento em bytes (0 = desligado). Antes vivia como três cópias (engine/composition,
// engine/rules, engine/definitions) com as mesmas constantes.
inline bool over_memory_estimate(const Expression& form, std::size_t memory_budget_bytes) {
  return memory_budget_bytes != 0 &&
         estimate_footprint(form) * kFootprintSafetyFactor > memory_budget_bytes;
}

struct ResourceLimits {
  long long recursion_depth = 256;   // analogous a $RecursionLimit
  long long iterations = 32;         // analogous a $IterationLimit
  std::size_t max_nodes = 1024;      // teto de crescimento da AST
  std::chrono::milliseconds time_budget{0};  // 0 => sem limite temporal

  // Orçamento em BYTES (D25). Contar nós não basta em alvo embarcado: sizeof(Node) medido é 192
  // bytes em x86-64, e cada nó ainda aloca buffers filhos. Zero significa "sem teto de memória"
  // (desligamento EXPLÍCITO documentado); o default ligado é kDefaultMemoryBudgetBytes (R4(5)).
  std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes;

  SYMMATH_API bool exceeds(std::size_t nodes) const { return nodes > max_nodes; }

  // Checagem única para os dois tetos, com o motivo estruturado: quem aplica limites devolve
  // LimitExceeded + FailureKind::ResourceLimit em vez de decidir internamente qual estourou.
  SYMMATH_API bool exceeds_memory(std::size_t estimated_bytes) const {
    return memory_budget_bytes != 0 && estimated_bytes > memory_budget_bytes;
  }

  // Entrada canônica da cobrança PRÉ-ALOCAÇÃO (R4(1)): quem tem um Expression em mãos cobra
  // estimate_footprint(form) × kFootprintSafetyFactor contra o orçamento ANTES de alocar.
  SYMMATH_API bool exceeds_memory_estimate(std::size_t footprint_bytes) const {
    return exceeds_memory(footprint_bytes * kFootprintSafetyFactor);
  }
};

enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget, MemoryBudget };

SYMMATH_API const char* limit_exceeded_name(LimitExceeded reason);  // diagnostico

SYMMATH_API ResourceLimits default_limits();

// [MEM-BUDGET/R4(3)(5)] Configuração GLOBAL sem lock: o contrato single-thread da casa
// (commit 902a475) dispensa sincronização — chamada única de configuração, leitura por cópia em
// default_limits(). Desligar explicitamente = campos a zero (0 em tetos numéricos = ilimitado).
SYMMATH_API void set_default_limits(const ResourceLimits& limits);

}  // namespace symmath
