/* adapter_ineq.cpp - desigualdades no REPL: wrapper fino sobre a API pública
 * da lib (symmath/inequalities/inequality_solve.hpp, reduce_inequality).
 *
 * O motor (~700 linhas: amostragem exata entre críticos, isolamento Sturm
 * certificado, funções racionais com fronteiras de descontinuidade) foi
 * movido para src/inequalities/inequality_solve.cpp na migração para a API
 * pública — aqui NÃO há cópia duplicada. Este TU só traduz o canal tipado
 * da lib (FailureKind + reason) para o contrato histórico do adaptador
 * (bool + const char** refusal), preservando byte-a-byte a publicação em
 * adapter_ops.cpp / adapter_expr_ops.cpp: todo failure vira `false` com o
 * mesmo literal de recusa; sucesso copia pieces/empty_proven. */
#include "adapter_common.h"

#include "symmath/inequalities/inequality_solve.hpp"

bool solve_inequality_core(const Expression& relation_node, const Expression& variable,
                           InequalitySolution* out_sol, const char** refusal) {
  *refusal = nullptr;
  // REVIEW(defect)[LIKELY]: out_sol == nullptr -> dereferenced before any null check (callers currently always pass an address); expected a null guard like the groebner wrapper.
  out_sol->pieces.clear();
  out_sol->empty_proven = false;

  InequalityReductionResult result = reduce_inequality(relation_node, variable);
  if (result.failure != FailureKind::None) {
    /* O impl da lib sempre nomeia um literal sob recusa; o fallback é
     * defensivo e inalcançável (nunca publica recusa sem token). */
    *refusal = result.reason != FailureDetail::None ? failure_detail_name(result.reason) : "inequality_solve_refused";
    return false;
  }
  out_sol->pieces = std::move(result.pieces);
  out_sol->empty_proven = result.empty_proven;
  return true;
}
