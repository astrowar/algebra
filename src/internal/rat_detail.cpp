// rat_detail.cpp — implementacao das primitivas exatas. Ver rat_detail.hpp para o contrato.
#include "internal/rat_detail.hpp"

#include <algorithm>
#include <utility>

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"
#include "internal/trace.hpp"
#include "numeric/num_detail.hpp"   // num_detail::exact_power

namespace symmath {
namespace detail {

namespace {

// Normaliza a linha pelo pivo: pivo vira 1 (aritmetica canonica canon_rat_* — sem segunda verdade).
void normalize_pivot_row(RatVec& row, std::size_t pivot_column) {
  const auto inverse = canon_rat_div(Rational{1}, row[pivot_column]);
  if (!inverse) return;   // pivo zero nunca é normalizado (chamador garante nonzero)
  for (Rational& entry : row) entry = canon_rat_mul(entry, *inverse);
}

// Zera a coluna-pivô nas demais linhas usando a linha `source` (ja com pivo unitario).
void eliminate_column(RatGrid& matrix, std::size_t pivot_column, std::size_t source) {
  for (std::size_t row = 0; row < matrix.size(); ++row) {
    if (row == source || matrix[row][pivot_column].is_zero()) continue;
    const Rational factor = matrix[row][pivot_column];
    for (std::size_t column = 0; column < matrix[row].size(); ++column)
      matrix[row][column] = rat_sub(matrix[row][column], canon_rat_mul(factor, matrix[source][column]));
  }
}

long long find_pivot_row(const RatGrid& matrix, std::size_t from_row, std::size_t column) {
  for (std::size_t row = from_row; row < matrix.size(); ++row)
    if (!matrix[row][column].is_zero()) return static_cast<long long>(row);
  return -1;
}

// Particular + base do nucleo a partir da Echelon reduzida [A'|d]: pivôs de coeficiente em
// ordem; livres recebem 1 um por vetor, cada pivô cobre o seu livre com o negativo do coeficiente.
void fill_solution_and_nullspace(ExactGauss& result, const RrefResult& reduced, std::size_t columns) {
  std::vector<long long> coeff_pivots;
  for (const long long column : reduced.pivots)
    if (column < static_cast<long long>(columns)) coeff_pivots.push_back(column);
  // PARTICULAR é indexado por COLUNA: livres recebem zero, cada pivô recebe o RHS da sua linha.
  RatVec particular(columns, Rational{});
  for (std::size_t r = 0; r < coeff_pivots.size(); ++r)
    particular[static_cast<std::size_t>(coeff_pivots[r])] = reduced.reduced[r][columns];
  result.particular = std::move(particular);
  for (std::size_t column = 0; column < columns; ++column) {
    if (std::find(coeff_pivots.begin(), coeff_pivots.end(), static_cast<long long>(column))
        != coeff_pivots.end()) continue;
    RatVec basis(columns, Rational{});
    basis[column] = Rational{1};
    for (std::size_t r = 0; r < coeff_pivots.size(); ++r)
      basis[static_cast<std::size_t>(coeff_pivots[r])] =
          canon_rat_neg(reduced.reduced[r][column]);
    result.null_space.push_back(std::move(basis));
  }
}

}  // namespace

std::optional<Rational> try_rational_entry(const Expression& value) {
  if (value.is_null() || value.type() != NodeType::Rational) return std::nullopt;
  return value.rational_value();
}

std::optional<Rational> literal_rational_of(const Expression& expr) {
  if (const auto value = expr.try_rational()) return value;
  if (expr.type() == NodeType::Add || expr.type() == NodeType::Mul) {
    Rational acc{expr.type() == NodeType::Add ? 1 : 0};
    bool first = true;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = literal_rational_of(ast_arg_at(expr, i));
      if (!part) return std::nullopt;
      acc = first ? *part
                  : expr.type() == NodeType::Add ? canon_rat_add(acc, *part)
                                                 : canon_rat_mul(acc, *part);
      first = false;
    }
    return acc;
  }
  if (expr.type() == NodeType::Pow && ast_arg_count(expr) == 2) {
    const auto base = literal_rational_of(ast_arg_at(expr, 0));
    const auto power = literal_rational_of(ast_arg_at(expr, 1));
    if (!base || !power || !power->is_integer() ||
        !power->numerator().fits_long_long())
      return std::nullopt;
    return num_detail::exact_power(*base, power->numerator().to_long_long());
  }
  return std::nullopt;
}

std::optional<Integer> integer_nth_root(const Integer& value, unsigned degree, long long budget) {
  if (value.is_zero()) return Integer{0};
  if (value.is_negative() || degree < 2) return std::nullopt;
  Integer low{1}, high = value;
  for (long long spent = 0; low <= high && spent <= budget; ++spent) {
    const Integer mid = (low + high) / Integer{2};
    const Integer power = mid.pow(degree);
    if (power == value) return mid;
    if (power < value) low = mid + Integer{1};
    else high = mid - Integer{1};
  }
  return std::nullopt;   // orcamento esgotado ou raiz nao-exata: ausencia honesta, nao truncamento
}

std::optional<Rational> rational_nth_root(const Rational& value, unsigned degree, long long budget) {
  if (value.is_negative()) return std::nullopt;   // defensivo: caller so passa c^q com c>=0
  const auto num = integer_nth_root(value.numerator(), degree, budget);
  const auto den = integer_nth_root(value.denominator(), degree, budget);
  if (!num || !den) return std::nullopt;
  return Rational(*num, *den);
}

std::optional<RatVec> try_rational_vector(const Vector& vector) {
  RatVec values;
  values.reserve(vector.size());
  for (const Expression& entry : vector) {
    const auto rational = try_rational_entry(entry);
    if (!rational) return std::nullopt;
    values.push_back(*rational);
  }
  return values;
}

std::optional<RatGrid> try_rational_grid(const Matrix& matrix) {
  RatGrid grid;
  grid.reserve(static_cast<std::size_t>(matrix.rows()));
  for (long long row = 1; row <= matrix.rows(); ++row) {
    RatVec line;
    for (long long column = 1; column <= matrix.cols(); ++column) {
      const auto rational = try_rational_entry(value_of(matrix.at(row, column)));
      if (!rational) return std::nullopt;
      line.push_back(*rational);
    }
    grid.push_back(std::move(line));
  }
  return grid;
}

Matrix grid_to_matrix(const RatGrid& grid) {
  std::vector<Vector> rows;
  rows.reserve(grid.size());
  for (const RatVec& line : grid) rows.push_back(grid_to_vector(line));
  return value_of(Matrix::from_rows(rows));
}

Vector grid_to_vector(const RatVec& values) {
  Vector result;
  result.reserve(values.size());
  for (const Rational& value : values) result.push_back(canon_rat_expr(value));
  return result;
}

Rational rat_sub(const Rational& a, const Rational& b) { return canon_rat_sub(a, b); }

Rational rat_half(const Rational& value) {
  return canon_rat_div(value, Rational(2)).value_or(value);
}

Integer integer_lcm(const std::vector<Integer>& values) {
  Integer result{1};
  for (const Integer& value : values)
    result = (result / igcd(result, value)) * value;   // denominadores sao positivos por normalizacao
  return result;
}

RrefResult rat_rref(RatGrid matrix) {
  RrefResult result;
  result.reduced = std::move(matrix);
  if (result.reduced.empty()) return result;
  const std::size_t columns = result.reduced[0].size();
  long long pivot_row = 0;
  for (std::size_t column = 0; column < columns &&
       pivot_row < static_cast<long long>(result.reduced.size()); ++column) {
    const long long pivot = find_pivot_row(result.reduced, static_cast<std::size_t>(pivot_row), column);
    if (pivot < 0) {
      TRACE_STEP("linalg/no_pivot", Expression(), Expression(),
                 "coluna sem pivo nao-nulo a partir da linha corrente: variavel livre / posto menor");
      continue;
    }
    TRACE_STEP("linalg/pivot", internal::trace_expression(result.reduced[static_cast<std::size_t>(pivot)][column]),
               Expression(),
               "pivo escolhido por prova de nonzero: linha trocada para cima, normalizada e coluna eliminada");
    std::swap(result.reduced[static_cast<std::size_t>(pivot_row)],
              result.reduced[static_cast<std::size_t>(pivot)]);
    normalize_pivot_row(result.reduced[static_cast<std::size_t>(pivot_row)], column);
    eliminate_column(result.reduced, column, static_cast<std::size_t>(pivot_row));
    result.pivots.push_back(static_cast<long long>(column));
    ++pivot_row;
  }
  result.rank = static_cast<long long>(result.pivots.size());
  TRACE_STEP("linalg/rank_proof", Expression(), Expression(),
             "posto final da eliminacao: " + std::to_string(result.rank) +
                 " pivots em colunas decididas (proof-of-rank auditavel)");
  return result;
}

ExactGauss rat_gauss_solve(const RatGrid& a, const RatVec& rhs) {
  ExactGauss result;
  result.decided = true;
  result.consistent = true;
  if (a.empty() || a[0].empty()) return result;
  const std::size_t columns = a[0].size();
  RatGrid augmented;
  for (std::size_t row = 0; row < a.size(); ++row) {
    RatVec line = a[row];
    line.push_back(rhs[row]);
    augmented.push_back(std::move(line));
  }
  const RrefResult reduced = rat_rref(std::move(augmented));
  const bool rhs_pivoted = std::any_of(reduced.pivots.begin(), reduced.pivots.end(),
                                       [&](long long column) {
                                         return column == static_cast<long long>(columns);
                                       });
  result.consistent = !rhs_pivoted;
  result.rank = std::count_if(reduced.pivots.begin(), reduced.pivots.end(),
                              [&](long long column) {
                                return column < static_cast<long long>(columns);
                              });
  if (rhs_pivoted) return result;   // linha 0 = nonzero: PROVA de inconsistencia
  fill_solution_and_nullspace(result, reduced, columns);
  return result;
}

namespace {

// Um passo de Bareiss na coluna k: troca de linha quando o pivo e zero e elimina o restante
// com a identidade fracionaria exata (divisao por `prev` nunca deixa resto). Falso = singular.
bool bareiss_step(std::vector<std::vector<Integer>>& matrix, std::size_t k, const Integer& prev,
                  int& sign) {
  const std::size_t n = matrix.size();
  if (matrix[k][k].is_zero()) {
    long long replacement = -1;
    for (std::size_t row = k + 1; row < n; ++row)
      if (!matrix[row][k].is_zero()) { replacement = static_cast<long long>(row); break; }
    if (replacement < 0) return false;
    std::swap(matrix[k], matrix[static_cast<std::size_t>(replacement)]);
    sign = -sign;
  }
  for (std::size_t row = k + 1; row < n; ++row) {
    for (std::size_t column = k + 1; column < n; ++column) {
      const Integer product = matrix[row][k] * matrix[k][column];
      matrix[row][column] = (matrix[row][column] * matrix[k][k] - product) / prev;
    }
  }
  return true;
}

}  // namespace

Integer bareiss_determinant(std::vector<std::vector<Integer>> matrix) {
  if (matrix.empty()) return Integer{1};
  const std::size_t n = matrix.size();
  Integer previous{1};
  int sign = 1;
  for (std::size_t k = 0; k < n; ++k) {
    if (!bareiss_step(matrix, k, previous, sign)) return Integer{0};   // coluna singular => det = 0
    previous = matrix[k][k];
  }
  return sign > 0 ? matrix[n - 1][n - 1] : -matrix[n - 1][n - 1];
}

std::optional<Rational> rat_determinant(const RatGrid& matrix) {
  if (matrix.empty()) return Rational{1};
  if (matrix.size() != matrix[0].size()) return std::nullopt;
  std::vector<Integer> denominators;
  for (const RatVec& row : matrix)
    for (const Rational& entry : row) denominators.push_back(entry.denominator());
  const Integer scale = integer_lcm(denominators);
  std::vector<std::vector<Integer>> integers;
  for (const RatVec& row : matrix) {
    std::vector<Integer> line;
    for (const Rational& entry : row)
      line.push_back(entry.numerator() * (scale / entry.denominator()));
    integers.push_back(std::move(line));
  }
  const Integer numerator = bareiss_determinant(std::move(integers));
  return Rational(numerator, scale.pow(static_cast<unsigned>(matrix.size())));
}

namespace {

// Multiplica o polinômio (coeficientes em grau crescente) por (x - root).
RatVec multiply_by_linear_factor(const RatVec& poly, const Rational& root) {
  RatVec product(poly.size() + 1, Rational{});
  for (std::size_t index = 0; index < poly.size(); ++index) {
    product[index + 1] = canon_rat_add(product[index + 1], poly[index]);
    product[index] = rat_sub(product[index], canon_rat_mul(root, poly[index]));
  }
  return product;
}

}  // namespace

std::vector<Rational> lagrange_coefficients(const RatVec& xs, const RatVec& ys) {
  std::vector<Rational> total(xs.size(), Rational{});
  for (std::size_t i = 0; i < xs.size(); ++i) {
    RatVec basis{Rational{1}};
    Rational denominator{1};
    for (std::size_t j = 0; j < xs.size(); ++j) {
      if (i == j) continue;
      basis = multiply_by_linear_factor(basis, xs[j]);
      denominator = canon_rat_mul(denominator, rat_sub(xs[i], xs[j]));
    }
    const auto weight = canon_rat_div(Rational{1}, denominator);
    if (!weight) continue;   // pontos distintos garantem denominador nao-nulo; defesa local
    const Rational weighted = canon_rat_mul(*weight, ys[i]);   // y_i escala a base de Lagrange
    for (std::size_t index = 0; index < basis.size(); ++index)
      total[index] = canon_rat_add(total[index], canon_rat_mul(weighted, basis[index]));
  }
  return total;
}

}  // namespace detail

// --- corpos inline extraídos do header (declarações ficam no .hpp) ---
namespace detail {

Rational rat_abs(const Rational& value) {
  return value.is_negative() ? canon_rat_neg(value) : value;
}

}  // namespace detail
}  // namespace symmath