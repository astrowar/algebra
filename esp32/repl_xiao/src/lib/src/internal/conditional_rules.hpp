#pragma once
// conditional_rules.hpp — regras de identidade sob hypotheses (domínio, log,
// composições função∘inversa). Extraído de trig_identities.cpp: não são
// identidades trigonométricas incondicionais.
#include <optional>

#include "internal/poly_canon.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Decompõe um logaritmo em fatores, usando apenas bases declaradas positivas.
 * @param argument Argumento do logaritmo.
 * @param assumptions Hipóteses sob as quais decompor.
 * @param budget Orçamento consumido a cada fator decomposto.
 * @return Logaritmo decomposto, ou std::nullopt quando alguma base carece de hipótese de positividade ou o orçamento se esgota.
 */
std::optional<Expression> log_decomposition(const Expression& argument,
                                            const Assumptions& assumptions,
                                            CanonBudget& budget);
/**
 * @details Avalia composições função∘inversa no ramo principal, sob hipóteses de faixa.
 * @param node Nó função∘inversa a avaliar.
 * @param assumptions Hipóteses de faixa (Greater/Less) delimitando o ramo principal.
 * @return Ângulo interno quando a composição colapsa, ou std::nullopt fora das formas cobertas.
 */
std::optional<Expression> inverse_composition_rule(const Expression& node,
                                                   const Assumptions& assumptions);
/**
 * @details Despacha regras sob hipóteses para logaritmos e composições função∘inversa.
 * @param node Nó a avaliar.
 * @param assumptions Hipóteses sob as quais aplicar as regras.
 * @return Candidata reescrita, ou std::nullopt quando nenhuma regra sob hipóteses se aplica.
 */
std::optional<Expression> conditional_rule(const Expression& node,
                                           const Assumptions& assumptions);

}  // namespace symmath
