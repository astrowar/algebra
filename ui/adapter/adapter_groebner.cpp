/* adapter_groebner.cpp - wrapper fino do fallback Groebner de solve (P0).
 *
 * O motor (base LEX + substituicao retroativa + simplify de limpeza) vive na lib:
 * symmath::groebner_solve_system (include/symmath/algebra/groebner.hpp). Este TU so
 * adapta o GroebnerSolveResult tipado para a fronteira historica do adapter
 * (SolutionSet* + const char** refusal), preservando byte-a-byte o comportamento:
 * sucesso (inclusive proven_empty) preenche *out_set com status Complete; recusa
 * nomeada vira *refusal; recusa sem literal (ex.: entrada invalida) deixa *refusal
 * nulo para o chamador publicar a recusa original do motor. */
#include "adapter_common.h"

#include "symmath/algebra/groebner.hpp"

bool groebner_solve_system(const std::vector<Expression>& equations,
                           const std::vector<Expression>& unknowns, SolutionSet* out_set,
                           const char** refusal) {
  *refusal = nullptr;
  if (out_set == nullptr) return false;
  GroebnerSolveResult result = symmath::groebner_solve_system(equations, unknowns);
  if (result.failure == FailureKind::None) {
    out_set->solutions = std::move(result.solutions);
    out_set->status = SolveStatus::Complete;
    out_set->failure = FailureKind::None;
    out_set->refusal = SolveRefusal::None;
    return true;
  }
  if (result.reason != FailureDetail::None) *refusal = failure_detail_name(result.reason);
  return false;
}
