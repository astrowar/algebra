// integ_trigpow.hpp — normalizador de BASE DE POTÊNCIAS para o oráculo de integração (UNIDADE 5).
//
// Por que existe: as potências pares/ímpares de sen/cos/sinh/cosh exigem IDENTIDADES piragráficas
// na PROVA (d[(sinh·cosh)/2 − x/2] = sinh² só fecha usando cosh² = 1 + sinh², G&R 2.414 família;
// análogo trig em 2.511/2.512). O motor de identidades geral reescreve sinh/cosh via exp antes
// de qualquer colapso piragráfico (e e^x·e^{−x} não funde como monômio), então uma normalização
// LOCAL e determinística é necessária aqui — mesmas regras mecânicas da tabela, sem forma
// específica casada:
//   * pow(cosh u, 2) → 1 + pow(sinh u, 2);   pow(cos u, 2) → 1 − pow(sin u, 2);
//   * peel de expoente ÍMPAR k ≥ 3:           pow(f u, k) → f·pow(f u, k−1)  (f ∈ {sin, sinh}),
//     expondo a identidade piragráfica no fator par restante (recursivo);
//   * depois expand/fold e comparação por canon_rat_functions_equal (camada compartilhada — nada
//     de segunda verdade aritmética aqui).
// Ausência honesta: qualquer forma fora do padrão devolve a entrada intacta (false na comparação).
#pragma once

#include <optional>

#include "symmath/core/expression.hpp"
#include "internal/poly_canon.hpp"

namespace symmath {
namespace calc_integ {

/**
 * @details Reescreve potências de sen/cos/sinh/cosh na base piragráfica (recursivo, bottom-up, puro C1).
 * @return Expression produzido pela operação.
 */
Expression power_basis_normalize(const Expression& expression);

/**
 * @details [7d] Conversao definicional hiperbolica sinh/cosh -> exponenciais (definicoes puras, com fold+expand nas reconstrucoes: denominadores colapsam, ex. cosh-sinh = e^(-x)).
 * @return Expression produzido pela operação.
 */
Expression hyperbolic_definition_pass(const Expression& node);

/**
 * @details Prova left ≡ right após normalização de base + expand/fold (expr_equal OU produto cruzado racional canônico). false = "não provado" — nunca palpite.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool power_basis_equal(const Expression& left, const Expression& right, CanonBudget& budget);

}  // namespace calc_integ
}  // namespace symmath