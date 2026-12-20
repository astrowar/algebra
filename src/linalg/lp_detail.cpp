// lp_detail.cpp — implementacao do simplex exato. Ver lp_detail.hpp para o contrato.
#include "linalg/lp_detail.hpp"

#include <algorithm>
#include <optional>

#include "internal/eliminate.hpp"  // kernel Gauss-Jordan (dona unica)
#include "internal/poly_canon.hpp"

namespace symmath {
namespace detail {

namespace {


RatVec negated_row(const RatVec& row) {
  RatVec result;
  result.reserve(row.size());
  for (const Rational& entry : row) result.push_back(canon_rat_neg(entry));
  return result;
}

ConstraintSense flip_sense(ConstraintSense sense) {
  if (sense == ConstraintSense::AtMost) return ConstraintSense::AtLeast;
  if (sense == ConstraintSense::AtLeast) return ConstraintSense::AtMost;
  return sense;
}

// Custo reduzido de `column` na base atual: c_j - c_B . B^-1 A_j (identidade do tableau).
Rational reduced_cost(const SimplexTableau& tableau, const RatVec& objective, std::size_t column) {
  Rational accumulator = objective[column];
  for (std::size_t row = 0; row < tableau.rows.size(); ++row) {
    const Rational weight = objective[tableau.basis[row]];
    if (!weight.is_zero())
      accumulator = detail::rat_sub(accumulator, canon_rat_mul(weight, tableau.rows[row][column]));
  }
  return accumulator;
}

bool is_basic(const SimplexTableau& tableau, std::size_t column) {
  return std::find(tableau.basis.begin(), tableau.basis.end(), column) != tableau.basis.end();
}

// Regra de Bland: menor indice nao-basico com custo reduzido negativo (entrada).
// Artificiais NUNCA reentram na base: depois de sair valem zero para sempre —
// deixar-nas elegiveis e o ciclo clássico entre folga e artificial.
long long choose_entering(const SimplexTableau& tableau, const RatVec& objective) {
  for (std::size_t column = 0; column < objective.size(); ++column) {
    if (column >= tableau.first_artificial || is_basic(tableau, column)) continue;
    if (reduced_cost(tableau, objective, column).is_negative())
      return static_cast<long long>(column);
  }
  return -1;
}

// Teste da razao minima com desempate por menor indice basico (segunda regra de Bland).
long long choose_leaving(const SimplexTableau& tableau, std::size_t entering) {
  long long chosen = -1;
  Rational best_ratio;
  for (std::size_t row = 0; row < tableau.rows.size(); ++row) {
    const Rational coefficient = tableau.rows[row][entering];
    if (!(coefficient > Rational{0})) continue;   // só pivo POSITIVO participa do teste da razão
    const auto ratio = canon_rat_div(tableau.rows[row].back(), coefficient);
    if (!ratio) continue;
    const bool better = chosen < 0 || *ratio < best_ratio ||
                        (*ratio == best_ratio &&
                         tableau.basis[row] < tableau.basis[static_cast<std::size_t>(chosen)]);
    if (better) {
      chosen = static_cast<long long>(row);
      best_ratio = *ratio;
    }
  }
  return chosen;
}

void pivot(SimplexTableau& tableau, std::size_t pivot_row, std::size_t entering) {
  // Kernel compartilhado (internal/eliminate.hpp): normaliza e limpa a coluna.
  // Pivô zero nunca é escolhido; defesa local preservada (normalize recusaria).
  const auto inverse = canon_rat_div(Rational{1}, tableau.rows[pivot_row][entering]);
  if (!inverse) return;
  internal::normalize_pivot_row(tableau.rows[pivot_row], entering,
                                [&](const Rational& entry, const Rational&) {
                                  return std::optional<Rational>(canon_rat_mul(entry, *inverse));
                                });
  internal::clear_column(tableau.rows, entering, pivot_row,
                         [](const Rational& value) { return value.is_zero(); },
                         [](const Rational& entry, const Rational& factor, const Rational& source) {
                           return std::optional<Rational>(
                               detail::rat_sub(entry, canon_rat_mul(factor, source)));
                         });
  tableau.basis[pivot_row] = entering;
}

// Acrescenta as colunas artificiais (identidade nas linhas que precisam de base inicial) e
// monta o vetor basico na ordem das linhas.
void install_artificial_columns(SimplexTableau& tableau, const std::vector<bool>& needs_artificial,
                                std::size_t n, std::size_t m) {
  const std::size_t artificials =
      std::count(needs_artificial.begin(), needs_artificial.end(), true);
  if (artificials != 0)
    for (auto& line : tableau.rows) line.insert(line.end() - 1, artificials, Rational{});
  std::size_t slot = n + m;
  for (std::size_t row = 0; row < m; ++row) {
    if (!needs_artificial[row]) continue;
    for (std::size_t other = 0; other < m; ++other)
      tableau.rows[other][slot] = (other == row) ? Rational{1} : Rational{};
    ++slot;
  }
  std::size_t next_artificial = n + m;
  for (std::size_t row = 0; row < m; ++row)
    tableau.basis.push_back(needs_artificial[row] ? next_artificial++ : n + row);
}

bool row_has_artificial(const SimplexTableau& tableau, std::size_t row) {
  return tableau.basis[row] >= tableau.first_artificial;
}

long long find_exit_column(const SimplexTableau& tableau, std::size_t row) {
  for (std::size_t column = 0; column < tableau.first_artificial; ++column)
    if (!tableau.rows[row][column].is_zero()) return static_cast<long long>(column);
  return -1;   // linha toda zero fora das artificiais: restricao redundante
}

}  // namespace

SimplexTableau build_standard_form(const RatGrid& a, const RatVec& rhs,
                                   const std::vector<ConstraintSense>& senses) {
  SimplexTableau tableau;
  const std::size_t n = a.empty() ? 0 : a[0].size();
  const std::size_t m = a.size();
  std::vector<bool> needs_artificial(m, false);
  for (std::size_t row = 0; row < m; ++row) {
    const bool flipped = rhs[row].is_negative();
    RatVec line = flipped ? negated_row(a[row]) : a[row];
    const ConstraintSense sense = flipped ? flip_sense(senses[row]) : senses[row];
    // Largura completa desde o início: colunas de folga [n, n+m), uma por linha.
    for (std::size_t other = 0; other < m; ++other) {
      Rational slack;
      if (other == row && sense == ConstraintSense::AtMost) slack = Rational{1};
      if (other == row && sense == ConstraintSense::AtLeast) slack = Rational{-1};
      line.push_back(slack);
    }
    needs_artificial[row] = !(sense == ConstraintSense::AtMost && !flipped);
    line.push_back(flipped ? canon_rat_neg(rhs[row]) : rhs[row]);
    tableau.rows.push_back(std::move(line));
  }
  install_artificial_columns(tableau, needs_artificial, n, m);
  tableau.first_artificial = n + m;
  tableau.n_original = n;
  return tableau;
}

LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective) {
  while (true) {
    const long long entering = choose_entering(tableau, objective);
    if (entering < 0) return LpOutcome::Optimal;
    const long long leaving = choose_leaving(tableau, static_cast<std::size_t>(entering));
    if (leaving < 0) return LpOutcome::Unbounded;   // coluna melhorante sem limite superior
    pivot(tableau, static_cast<std::size_t>(leaving), static_cast<std::size_t>(entering));
  }
}

void remove_artificials(SimplexTableau& tableau) {
  std::vector<RatVec> kept_rows;
  std::vector<std::size_t> kept_basis;
  for (std::size_t row = 0; row < tableau.rows.size(); ++row) {
    if (!row_has_artificial(tableau, row)) {
      kept_rows.push_back(tableau.rows[row]);
      kept_basis.push_back(tableau.basis[row]);
      continue;
    }
    const long long exit_column = find_exit_column(tableau, row);
    if (exit_column < 0) continue;   // redundante: descartada, sem inventar base
    pivot(tableau, row, static_cast<std::size_t>(exit_column));
    kept_rows.push_back(tableau.rows[row]);
    kept_basis.push_back(tableau.basis[row]);
  }
  tableau.rows = std::move(kept_rows);
  tableau.basis = std::move(kept_basis);
}

std::optional<RatVec> read_solution(const SimplexTableau& tableau) {
  RatVec solution(tableau.n_original, Rational{});
  for (std::size_t row = 0; row < tableau.rows.size(); ++row) {
    const std::size_t basic = tableau.basis[row];
    if (basic < tableau.n_original) solution[basic] = tableau.rows[row].back();
  }
  return solution;
}

Rational evaluate_objective(const SimplexTableau& tableau, const RatVec& cost) {
  const auto solution = read_solution(tableau);
  if (!solution) return Rational{};
  Rational total;
  for (std::size_t index = 0; index < tableau.n_original; ++index)
    total = canon_rat_add(total, canon_rat_mul(cost[index], (*solution)[index]));
  return total;
}

}  // namespace detail
}  // namespace symmath