#pragma once
// simplify_candidate.hpp — despachante de candidatas do simplify: recursão
// bottom-up + despacho ordenado por família de regra (complex, exp, power,
// valores especiais, re-expansão, colapso de quadrados). Extraído de
// trig_identities.cpp; o nome trig_id_candidate é mantido (entry point).
#include <optional>

#include "internal/poly_canon.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Devolve a candidata menor para simplificação de uma expressão, ou std::nullopt quando nenhuma regra redutora se aplica.
 * @param expression Expressão a avaliar.
 * @param budget Orçamento consumido pela recursão e pelas regras.
 */
std::optional<Expression> trig_id_candidate(const Expression& expression, CanonBudget& budget);

/**
 * @details Dobra um nó Pow/Mul/Add de literais gaussianos em Q(i) (partes racionais),
 * e, por último, racionaliza por conjugado o residual simbólico Pow(Add(u, Mul(I, v)), -1)
 * com u/v livres de I/Conj/Complex (gaussian_conjugate_candidate em simplify_candidate.cpp).
 * @param expression Nó a avaliar (filhos já dobrados).
 * @return Candidata dobrada, ou std::nullopt fora de Q(i) literal / residual simbólico /
 * DEC-13 (0^0, 0^neg, u=v=0).
 * @note Também usado como post-pass em simplify_recursive: o critério de custo de
 * apply_choice rejeita empates (ex.: Pow(I,-1) e Mul(-1,I) têm 3 nós), mas a dobra
 * gaussiana é exata e incondicional, como denest/gamma — ver simplify.cpp.
 */
std::optional<Expression> gaussian_literal_candidate(const Expression& expression);

/**
 * @details Funde pares c·log|P| e −c·log|Q| (coeficientes exatamente opostos)
 * de um Add num único c·log|P/Q|: log|P/Q| = log|P| − log|Q| vale para
 * P,Q ≠ 0. Post-pass incondicional de simplify_recursive (mesma disciplina
 * de denest/gamma). A opostosidade é decidida por extração de sinal do
 * coeficiente — NUNCA por recursão em simplify (a fusão vive uma única
 * vez, neste módulo; integrate e o adapter não simplificam nada).
 * @param add Nó Add a avaliar (filhos já canônicos).
 * @return Add com os pares fundidos, ou std::nullopt quando nenhum par casa.
 */
std::optional<Expression> merge_log_pairs(const Expression& add);

}  // namespace symmath
