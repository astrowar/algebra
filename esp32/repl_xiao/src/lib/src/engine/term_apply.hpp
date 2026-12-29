// Unidade PRIVADA de engine-runtime: reducao beta com substituicao capture-avoiding simples.
// Nao e API publica (nao entra em include/); consumida apenas por src/engine/composition.cpp.
//
// SEMANTICA implementada (contrato documentado no relatorio da missao):
//   * lambda([p1..pn], corpo)[a1..an] so reduz quando a contagem de argumentos bate com a
//     dos parametros (Lambda carrega params+corpo sem delimitador explicito na arvore);
//     aplicacao parcial permanece como no Apply — limitacao registrada como gap;
//   * captura evitada por RENOMEACAO ALFA deterministica (IdentifierGenerator, D2): um parametro
//     e renomeado quando colide com simbolo livre do que esta sendo inserido e aparece livre
//     no corpo sob analise;
//   * Hold e Inactive nunca avaliam: term_apply devolve a aplicacao construida sem reduzir.
#pragma once

#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Reduz uma aplicação beta até estabilizar ou até o teto interno de rodadas.
 * @param application Aplicação a reduzir.
 * @return Forma reduzida ou última forma observável; acima do teto, a redução retorna a forma parcial.
 * @note Aplicação parcial permanece como está; Hold e Inactive nunca avaliam.
 */
Expression beta_reduce(const Expression& application);

/**
 * @details Aplica um termo funcional a um argumento e reduz o que for reduzível.
 * @param function_term Termo funcional a aplicar.
 * @param argument Único argumento da aplicação.
 * @return Forma aplicada e reduzida, ou nullopt para termo nulo ou teto beta excedido.
 * @note Hold e Inactive devolvem a aplicação construída sem reduzir.
 */
std::optional<Expression> term_apply(const Expression& function_term, const Expression& argument);

// [BATCH-engine-diag / SHC-205] Outcome channel with a NAMED exceedance signal. Measured defect class:
// the private round ceiling used to leak silent partial residuals through the public functor — callers
// could not distinguish "reduced" from "stopped at the internal ceiling". The pure face now answers with
// honest absence (null) on ceiling exceedance; this sibling names the stop for consumers that need the
// observable form plus the reason. Public wrapper: apply_term_report reuses CompositionOutcome
// (no parallel enum, no second truth — same convention as the composition *_report family).
struct TermApplyOutcome {
  Expression expression;        // last observable form (equals the pure result below the ceiling)
  bool converged = false;       // true <=> reduction stabilized before the internal ceiling
  long long rounds_used = 0;    // beta rounds consumed
};

/**
 * @details Aplica um termo funcional a um argumento com canal nomeado de teto beta.
 * @param function_term Termo funcional a aplicar.
 * @param argument Único argumento da aplicação.
 * @return TermApplyOutcome com a última forma observável, convergência e rodadas usadas.
 * @note converged é falso somente quando o teto interno de rodadas é excedido sem estabilizar.
 */
TermApplyOutcome term_apply_outcome(const Expression& function_term, const Expression& argument);

}  // namespace symmath