// Limites de recursos — ESQUELETO (tipado, sem strings).
//
// traduz $RecursionLimit / $IterationLimit e os limites de custo ja usados pelas
// opcoes de transformacao. Centralizar aqui evita que cada modulo invente o seu
// proprio par de contadores, e mantem a diagnostica enumerada.
#pragma once

#include <chrono>
#include <cstddef>

namespace symmath {

struct ResourceLimits {
  long long recursion_depth = 256;   // analogous a $RecursionLimit
  long long iterations = 32;         // analogous a $IterationLimit
  std::size_t max_nodes = 1024;      // teto de crescimento da AST
  std::chrono::milliseconds time_budget{0};  // 0 => sem limite temporal

  bool exceeds(std::size_t nodes) const { return nodes > max_nodes; }
};

enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget };

const char* limit_exceeded_name(LimitExceeded reason);  // diagnostico

ResourceLimits default_limits();

}  // namespace symmath
