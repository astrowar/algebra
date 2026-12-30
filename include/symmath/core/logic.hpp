// L-VALIDATE — fragmento proposicional sobre os nós lógicos EXISTENTES.
//
// Fatia contida (C++ primeiro, sem tocar no parser nem em novos nós de
// `Expression`): `validate_formula` avalia uma fórmula já construída com
// `cond_and`/`cond_or`/`cond_not` e folhas `Relation` (`cond_equal`, `cond_less`,
// ...) e `boolean_literal`. Cada `Relation` distinta é um átomo proposicional
// (nunca se avalia a relação aritmética); `cond_and`/`cond_or` são
// variádicos (>= 2 operandos) e `cond_not` é unário, como no invariante
// de nó. Implicação não é um nó: codifica-se `a -> b` como
// `cond_or({cond_not(a), b})` (ver `cond_implies`).
//
// A validação é enumeração exaustiva de todas as 2^n atribuições, em ordem
// de máscara crescente (o átomo 0 é o bit menos significativo), com
// orçamento explícito. Sem prova completa, nada é alegado: orçamento
// estourado ou fórmula não-proposicional devolvem recusa nomeada
// (`reason`) com `origin == Unverified` e todos os vereditos false
// (não-deciso, não falso). Decidida, a origem é
// `ProofOrigin::ExhaustiveEnumeration`.
//
// Fora desta fatia (segunda onda, PENDENCIAS): `FormulaNode` local e
// gramática `taut(...)` no REPL. Nenhum token/nó novo é introduzido aqui.
#pragma once

#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure_enums.hpp"
#include "symmath/core/proof_origin.hpp"

#include <cstddef>
#include <vector>

namespace symmath {

/**
 * @details Resultado de `validate_formula`: vereditos decididos por
 * enumeração exaustiva, com testemunhas e orçamento gasto visíveis.
 * @note `contradiction` é `true` somente quando a enumeração completa
 * decidiu e nenhuma atribuição satisfaz a fórmula (implica
 * `falsifiable == true`). `counterexample` é a primeira atribuição que
 * falsifica (vazia se tautologia ou se não decidida); `witness` é a
 * primeira que satisfaz (vazia se contradição ou se não decidida).
 * Em recusa, `reason` é um literal nomeado: "assignment_budget_exceeded",
 * "not_propositional" ou "empty_formula".
 */
struct ValidityResult {
  bool tautology = false;       ///< todas as 2^n atribuições satisfazem
  bool falsifiable = false;     ///< existe atribuição que falsifica
  bool satisfiable = false;     ///< existe atribuição que satisfaz
  bool contradiction = false;   ///< decidido e nenhuma atribuição satisfaz
  std::vector<bool> counterexample;  ///< primeira falsificação (ordem dos átomos)
  std::vector<bool> witness;         ///< primeira satisfação (ordem dos átomos)
  long long assignments_checked = 0;  ///< atribuições enumeradas (0 em recusa)
  long long variables_used = 0;       ///< átomos `Relation` distintos
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;       ///< literal nomeado de recusa, ou nullptr
  ProofOrigin origin = ProofOrigin::Unverified;

  /**
   * @details Testa se o resultado carrega uma recusa nomeada.
   * @return true quando `failure` difere de `FailureKind::None`.
   */
  bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Valida uma fórmula proposicional por enumeração exaustiva de
 * atribuições aos átomos `Relation` distintos, em ordem de primeira
 * aparição (pré-ordem).
 * @param formula Fórmula em nós `cond_and`/`cond_or`/`cond_not` com
 * folhas `Relation`/`boolean_literal`.
 * @param assignment_budget Máximo de atribuições permitido; quando
 * 2^`variables_used` excede o orçamento, recusa
 * `ResourceLimit`/`"assignment_budget_exceeded"` sem enumerar.
 * @return `ValidityResult` decidido por enumeração completa, ou recusa
 * nomeada (`InvalidArgument`/`"not_propositional"` para qualquer outro
 * nó, aridade lógica inválida ou fórmula nula via `"empty_formula"`).
 */
SYMMATH_API ValidityResult validate_formula(const Expression& formula,
                                            std::size_t assignment_budget = 1u << 16);

/**
 * @details Codifica implicação sem nó novo: `a -> b` é `¬a ∨ b` sobre os
 * nós lógicos existentes.
 * @param antecedent Antecedente.
 * @param consequent Consequente.
 * @return `cond_or({cond_not(antecedent), consequent})`.
 */
SYMMATH_API Expression cond_implies(const Expression& antecedent, const Expression& consequent);

}  // namespace symmath
