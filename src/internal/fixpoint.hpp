// internal/fixpoint.hpp — primitivas compartilhadas dos laços de ponto fixo do motor.
// Escopo deliberado: SOMENTE o que é idêntico entre os 4 laços (definitions::run_rewrites,
// rules::transform, composition::fixed_point_core, patterns::rewrite_to_stable):
//   * detecção de forma já vista (ciclo estrutural);
//   * cobrança de orçamento de memória (footprint × fator de segurança, R4).
// O LAÇO em si NÃO foi fundido: as paradas diferem por contrato (ciclo é FailureKind em
// definitions/rules, mas converged=false sem failure em composition; patterns usa trap e
// não detecta ciclo; cada um tem ordem própria de checagem de nós/memória/iterações).
// Unificar o laço mudaria semântica observável — ver docs/audit_duplicidade_unificacao.md, F8.
#pragma once

#include <algorithm>
#include <vector>

#include "symmath/core/complexity.hpp"  // estimate_footprint
#include "symmath/core/expression.hpp"
#include "symmath/engine/limits.hpp"    // kFootprintSafetyFactor

namespace symmath::internal {

// true se `form` já aparece em `seen` (igualdade estrutural).
inline bool form_seen(const std::vector<Expression>& seen, const Expression& form) {
  return std::any_of(seen.begin(), seen.end(),
                     [&](const Expression& known) { return known == form; });
}

// Cobrança pré-alocação R4: orçamento 0 = ilimitado; senão footprint × fator > orçamento.
// (composition usa ResourceLimits::exceeds_memory_estimate — mesma receita, canal próprio.)
inline bool memory_budget_exceeded(std::size_t budget_bytes, const Expression& form) {
  return budget_bytes != 0 &&
         estimate_footprint(form) * kFootprintSafetyFactor > budget_bytes;
}

}  // namespace symmath::internal
