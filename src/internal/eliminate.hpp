// internal/eliminate.hpp — kernel de eliminação Gauss-Jordan: dona única do passo.
// Antes: normalize_pivot_row/eliminate_column (internal/rat_detail), sld05_pivot_step/
// sld05_clear_row e pivot do simplex (linalg/solve.cpp, linalg/lp_detail.cpp) repetiam
// "normaliza a linha-pivô (pivô vira 1) e zera a coluna nas demais linhas".
// O que fica por chamador (política): seleção de pivô (primeiro-não-zero em RREF,
// max-modulus em LU, diagonal em Doolittle, ratio test no simplex), tetos, trace e
// registro de condições. LU/Doolittle eliminam só ABAIXO da diagonal — forma distinta,
// fora deste kernel. Ver docs/audit_duplicidade_unificacao.md, §1.1.
#pragma once

#include <optional>

namespace symmath::internal {

// Normaliza `row` pelo pivô em pivot_column: cada entrada vira normalize(entrada, pivô).
// Devolve false se normalize recusar (ex.: divisão por pivô zero ou orçamento esgotado).
template <typename Row, typename Normalize>
bool normalize_pivot_row(Row& row, std::size_t pivot_column, Normalize&& normalize) {
  const auto pivot = row[pivot_column];
  for (auto& entry : row) {
    auto normalized = normalize(entry, pivot);
    if (!normalized) return false;
    entry = std::move(*normalized);
  }
  return true;
}

// Zera a coluna pivot_column nas linhas != pivot_row: linha -= fator * linha-pivô, com
// fator = entrada atual da coluna. Linhas já zeradas na coluna são puladas.
// Devolve false se eliminate recusar alguma entrada.
template <typename Grid, typename IsZero, typename Eliminate>
bool clear_column(Grid& grid, std::size_t pivot_column, std::size_t pivot_row, IsZero&& is_zero,
                  Eliminate&& eliminate) {
  for (std::size_t row = 0; row < grid.size(); ++row) {
    if (row == pivot_row || is_zero(grid[row][pivot_column])) continue;
    const auto factor = grid[row][pivot_column];
    for (std::size_t column = 0; column < grid[row].size(); ++column) {
      auto reduced = eliminate(grid[row][column], factor, grid[pivot_row][column]);
      if (!reduced) return false;
      grid[row][column] = std::move(*reduced);
    }
  }
  return true;
}

}  // namespace symmath::internal
