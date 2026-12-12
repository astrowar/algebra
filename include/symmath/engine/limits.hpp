// Limites de recursos — ESQUELETO (tipado, sem strings).
//
// traduz $RecursionLimit / $IterationLimit e os limites de custo ja usados pelas
// opcoes de transformacao. Centralizar aqui evita que cada modulo invente o seu
// proprio par de contadores, e mantem a diagnostica enumerada.
#pragma once
#include "symmath/core/api.hpp"

#include <chrono>
#include <cstddef>

namespace symmath {

struct ResourceLimits {
  long long recursion_depth = 256;   // analogous a $RecursionLimit
  long long iterations = 32;         // analogous a $IterationLimit
  std::size_t max_nodes = 1024;      // teto de crescimento da AST
  std::chrono::milliseconds time_budget{0};  // 0 => sem limite temporal

  // Orçamento em BYTES (D25). Contar nós não basta em alvo embarcado: sizeof(Node) medido é 192
  // bytes em x86-64, e cada nó ainda aloca buffers filhos. Zero significa "sem teto de memória",
  // mantendo o comportamento histórico para uso desktop.
  std::size_t memory_budget_bytes = 0;

  SYMMATH_API bool exceeds(std::size_t nodes) const { return nodes > max_nodes; }

  // Checagem única para os dois tetos, com o motivo estruturado: quem aplica limites devolve
  // LimitExceeded + FailureKind::ResourceLimit em vez de decidir internamente qual estourou.
  SYMMATH_API bool exceeds_memory(std::size_t estimated_bytes) const {
    return memory_budget_bytes != 0 && estimated_bytes > memory_budget_bytes;
  }
};

enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget, MemoryBudget };

SYMMATH_API const char* limit_exceeded_name(LimitExceeded reason);  // diagnostico

SYMMATH_API ResourceLimits default_limits();

}  // namespace symmath
