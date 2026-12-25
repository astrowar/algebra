// lp_detail.hpp — nucleo do simplex EXATO (aritmética canon_rat_* sobre Racionais; sem float).
//
// Unidade privada interna do modulo linalg, consumida por src/linalg/linear_programming.cpp.
// REGRA DE ESCOPO (MAT-01): esta unidade e AGNOSTICA DE DOMINIO — recebe forma padronizada com
// decisoes ja nao-negativas. Variaveis limitadas (VariableBounds) sao resolvidas NO DRIVER por
// substitucao de bounded variable (shift x = l + y; split x = p - q para livres; upper bound como
// linha AtMost extra) antes de alcancar build_standard_form — ver fronteira documentada no topo de
// linear_programming.cpp. O simplex aqui continua cobrindo exatamente y >= 0 sem limites proprios.
// Regra de selecao de pivo: BLAND (indice minimo em ambos os eixos) — garantia de terminação
// sem anticycling extra. Status distingue Optimal / Infeasible / Unbounded como no header público.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "internal/rat_detail.hpp"
#include "symmath/linalg/linear_programming.hpp"

namespace symmath {
namespace detail {

enum class LpOutcome { Optimal, Infeasible, Unbounded };

struct SimplexTableau {
  std::vector<RatVec> rows;              // cada linha: ncols + 1 entradas (ultima = rhs >= 0 na base)
  std::vector<std::size_t> basis;        // coluna basica por linha
  std::size_t first_artificial = 0;      // colunas >= aqui sao artificiais (fase 1)
  std::size_t n_original = 0;            // colunas de decisao originais [0, n_original)
};

/**
 * @details Monta a forma padronizada do simplex (Ax ⋛ b) com folgas e artificiais.
 * @param a Matriz de coeficientes.
 * @param rhs Lado direito.
 * @param senses Sentidos por linha.
 * @return Tableau com rhs >= 0 e base inicial.
 * @note Decisões já não-negativas; artificial quando não há folga unitária inicial.
 */
SimplexTableau build_standard_form(const RatGrid& a, const RatVec& rhs,
                                   const std::vector<ConstraintSense>& senses);

/**
 * @details Minimiza objective·x no tableau até o ótimo de Bland.
 * @param objective Custo por coluna.
 * @return LpOutcome Optimal, Infeasible ou Unbounded.
 * @note A fase 1 minimiza a soma das artificiais.
 */
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective);

/**
 * @details Remove artificiais da base quando possível e descarta linhas redundantes.
 */
void remove_artificials(SimplexTableau& tableau);

/**
 * @details Lê a solução de decisão das colunas originais na base final.
 * @return Vetor de decisão lido da base final.
 */
std::optional<RatVec> read_solution(const SimplexTableau& tableau);
/**
 * @details Avalia o objetivo c·x na solução da base atual.
 * @return Valor do objetivo.
 */
Rational evaluate_objective(const SimplexTableau& tableau, const RatVec& cost);

}  // namespace detail
}  // namespace symmath
