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

// Forma padronizada: Ax ⋛ b com rhs corrigido para >= 0, slack/surplus por linha e artificial
// sempre que nao existe slack unitario inicial. Sentido vem do enum público (nunca codigo numerico).
SimplexTableau build_standard_form(const RatGrid& a, const RatVec& rhs,
                                   const std::vector<ConstraintSense>& senses);

// Minimiza objective . x no tableau atual ate otimo de Bland. Infeasible/Unbounded sao respostas,
// nao excecoes; phase 1 (objetivo das artificiais) é limitado inferiormente por 0.
LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective);

// Remove artificiais da base quando possivel (pivô fora delas) e descarta linhas redundantes.
void remove_artificials(SimplexTableau& tableau);

// Solucao de decisao (colunas originais) lida da base final; valor objetivo exato.
std::optional<RatVec> read_solution(const SimplexTableau& tableau);
Rational evaluate_objective(const SimplexTableau& tableau, const RatVec& cost);

}  // namespace detail
}  // namespace symmath