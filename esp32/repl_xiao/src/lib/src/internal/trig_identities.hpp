// trig_identities.hpp — MOTOR DE IDENTIDADES transcendentes (unidade privada interna).
//
// Por que vive em src/internal/ e NÃO em src/algebra/: o consumidor principal é core/equivalence.cpp
// (equivalent() precisa provar tan ≡ sin/cos ANTES de declarar diferenças). O core nunca desce a
// dependência para src/algebra (mesma regra do comentário de equivalence.cpp); internal/ é a camada
// compartilhada com precedência explícita (internal/poly_canon.*, internal/text.*, internal/walk.*).
// Mantém-se autocontida quanto a dependências (usa apenas core: Expression/Rational/Assumptions).
//
// SEMÂNTICA DE PROVA (D3 — ausência ≠ palpite):
//   * trig_id_rewrite aplica identidade que vale UNCONDITIONALMENTE sempre; regras condicionais
//     (domínio de log, |x|<=1 de inversas) só disparam quando as hypotheses cobrem o domínio.
//     Sem hypothesis a forma é preservada — honestidade antes de beleza.
//   * trig_id_equal prova equivalência por forma racional exata sobre átomos Fn reescritos:
//     l ≡ r  ⟺  num_l·den_r − num_r·den_l é identicamente nulo (algebra exata de Rational).
//   * trig_id_candidate produz formas MENORES para o simplify (custo de nós decide depois).
// TUDO é puro e determinístico (C1); nenhum estado global, nenhum cache.
#pragma once

#include <optional>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "internal/poly_canon.hpp"   // CanonBudget / canon_budget_spend

namespace symmath {

/**
 * @details Testa se alguma folha da expressão é uma função transcendental coberta pelo motor de identidades.
 * @return Verdadeiro quando há um nó Fn de uma família coberta, em qualquer profundidade.
 */
bool has_identity_surface(const Expression& expression);

/**
 * @details Reescreve um nó e seus descendentes pelas identidades incondicionais e, sob hipóteses, pelas condicionais.
 * @param assumptions Hipóteses sob as quais as regras condicionais disparam.
 * @param budget Orçamento consumido por visita; esgotado devolve a entrada intacta.
 * @return Expressão reescrita.
 */
Expression trig_id_rewrite(const Expression& expression, const Assumptions& assumptions,
                           CanonBudget& budget);

/**
 * @details Aplica a tabela de identidades a um único nó, sem recursão nos filhos.
 * @param assumptions Hipóteses sob as quais as regras condicionais disparam.
 * @param budget Orçamento consumido pela aplicação.
 * @return Candidata reescrita, ou std::nullopt quando nenhuma regra se aplica ao nó.
 */
std::optional<Expression> trig_id_node_rule(const Expression& node, const Assumptions& assumptions,
                                            CanonBudget& budget);

/**
 * @details Prova a equivalência de duas expressões por normalização racional exata sobre átomos reescritos.
 * @param assumptions Hipóteses sob as quais as regras condicionais disparam.
 * @param budget Orçamento consumido pela prova.
 * @return Verdadeiro quando a diferença normalizada é identicamente nula; falso quando não provado (nunca um palpite).
 */
bool trig_id_equal(const Expression& left, const Expression& right, const Assumptions& assumptions,
                   CanonBudget& budget);

/**
 * @details Devolve a candidata menor para o simplify, colapsando combinações piragráficas e valores especiais.
 * @param expression Expressão a avaliar.
 * @param budget Orçamento consumido pela avaliação.
 * @return Candidata menor, ou std::nullopt quando nenhuma regra se aplica.
 */
std::optional<Expression> trig_id_candidate(const Expression& expression, CanonBudget& budget);

}  // namespace symmath
