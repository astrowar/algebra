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

// Beta-reducao de uma aplicacao: se a cabeca for Lambda com arity compativel, reduce
// iteradamente ate estabilizar (com teto interno contra redexes pathologicos); caso
// contrario devolve a propria aplicacao (forma final observavel).
Expression beta_reduce(const Expression& application);

// apply_term materializado: aplica `function_term` ao argumento e reduz o que for reduzivel.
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

TermApplyOutcome term_apply_outcome(const Expression& function_term, const Expression& argument);

}  // namespace symmath