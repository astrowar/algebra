// Sistemas lineares EXATOS: eliminacao de Gauss sobre racionais com decisao provada de posto.
// Ver include/symmath/linalg/solve.hpp para o contrato (ZeroKind injetavel, consistencia em
// dois eixos, ausencia estruturada em vez de palpite). Toda aritmetica vive em canon_rat_*
// (internal/poly_canon) e a eliminacao em linalg/rat_detail.hpp — sem segunda verdade.
#include "symmath/linalg/solve.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "internal/poly_canon.hpp"
#include "internal/trace.hpp"
#include "linalg/rat_detail.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

namespace {

#if defined(SYMMATH_TRACE) && SYMMATH_TRACE
// Só no modo diagnostico: racionais -> Expression para o campo output do TraceStep.
Expression rational_list(const std::vector<Rational>& values) {
  std::vector<Expression> out;
  for (const Rational& value : values) out.push_back(internal::trace_expression(value));
  return list(out);
}
#endif

using detail::RatGrid;
using detail::RatVec;

Rational rsub(const Rational& a, const Rational& b) { return canon_rat_add(a, canon_rat_neg(b)); }

Rational rat_abs(const Rational& value) { return value.is_negative() ? canon_rat_neg(value) : value; }

bool require_square(const Matrix& matrix, const char* context) {
  if (matrix.rows() != matrix.cols()) reject(std::string(context) + ": exige matriz quadrada");
  return true;
}

LinearSolution inconsistent_solution(long long rank) {
  LinearSolution solution;
  solution.consistency = Consistency::Inconsistent;
  solution.rank = rank;
  solution.failure = FailureKind::None;   // prova, nao ausencia: a inconsistencia FECHOU o problema
  return solution;
}

LinearSolution gauss_solution(const detail::ExactGauss& gauss) {
  if (!gauss.consistent) return inconsistent_solution(gauss.rank);
  LinearSolution solution;
  solution.consistency = Consistency::Consistent;
  solution.rank = gauss.rank;
  solution.particular = detail::grid_to_vector(gauss.particular);
  for (const RatVec& basis : gauss.null_space)
    solution.null_space.push_back(detail::grid_to_vector(basis));
  solution.failure = FailureKind::None;
  return solution;
}

// Solucao unica de sistema quadrado nao singular (usada por lu_solve).
LinearSolution unique_solution(const RatVec& values) {
  LinearSolution solution;
  solution.consistency = Consistency::Consistent;
  solution.rank = static_cast<long long>(values.size());
  solution.particular = detail::grid_to_vector(values);
  solution.failure = FailureKind::None;
  return solution;
}

void swap_rows(RatGrid& grid, std::vector<long long>& permutation, std::size_t left,
               std::size_t right) {
  std::swap(grid[left], grid[right]);
  std::swap(permutation[left], permutation[right]);
}

// Um passo do Doolittle com pivotamento parcial (maior modulo): zera a coluna abaixo do pivo
// e guarda L[i][k] na posicao (i,k). Falso quando a coluna inteira e zero => SINGULAR provado.
bool eliminate_lu_column(RatGrid& grid, std::vector<long long>& permutation, std::size_t column) {
  const std::size_t n = grid.size();
  std::size_t best = column;
  for (std::size_t row = column; row < n; ++row)
    if (rat_abs(grid[row][column]) > rat_abs(grid[best][column])) best = row;
  if (grid[best][column].is_zero()) return false;
  if (best != column) swap_rows(grid, permutation, column, best);
  for (std::size_t row = column + 1; row < n; ++row) {
    const auto factor = canon_rat_div(grid[row][column], grid[column][column]);
    grid[row][column] = factor.value_or(Rational{});
    if (!factor) continue;
    for (std::size_t index = column + 1; index < n; ++index)
      grid[row][index] = rsub(grid[row][index], canon_rat_mul(*factor, grid[column][index]));
  }
  return true;
}

struct LuWork {
  RatGrid factored;                    // L unitária abaixo da diagonal, U acima
  std::vector<long long> permutation;  // 0-based: linha ORIGINAL agora na posicao i
  bool ok = false;
};

LuWork lu_decompose(RatGrid matrix) {
  LuWork work;
  work.factored = std::move(matrix);
  const std::size_t n = work.factored.size();
  work.permutation.resize(n);
  for (std::size_t index = 0; index < n; ++index) work.permutation[index] = static_cast<long long>(index);
  for (std::size_t column = 0; column < n; ++column)
    if (!eliminate_lu_column(work.factored, work.permutation, column)) return LuWork{};
  work.ok = true;
  return work;
}

RatGrid lower_triangle_of(const RatGrid& factored) {
  const std::size_t n = factored.size();
  RatGrid lower(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row) {
    lower[row][row] = Rational{1};
    for (std::size_t column = 0; column < row; ++column) lower[row][column] = factored[row][column];
  }
  return lower;
}

RatGrid upper_triangle_of(const RatGrid& factored) {
  const std::size_t n = factored.size();
  RatGrid upper(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = row; column < n; ++column) upper[row][column] = factored[row][column];
  return upper;
}

RatVec forward_substitute(const RatGrid& lower, const RatVec& rhs) {
  RatVec result(rhs.size());
  for (std::size_t row = 0; row < rhs.size(); ++row) {
    Rational accumulator = rhs[row];
    for (std::size_t column = 0; column < row; ++column)
      accumulator = rsub(accumulator, canon_rat_mul(lower[row][column], result[column]));
    result[row] = accumulator;
  }
  return result;
}

RatVec back_substitute(const RatGrid& upper, const RatVec& rhs) {
  RatVec result(rhs.size());
  for (long long row = static_cast<long long>(rhs.size()) - 1; row >= 0; --row) {
    const auto index = static_cast<std::size_t>(row);
    Rational accumulator = rhs[row];
    for (std::size_t column = index + 1; column < rhs.size(); ++column)
      accumulator = rsub(accumulator, canon_rat_mul(upper[index][column], result[column]));
    // A divisão pela diagonal vem DEPOIS da acumulação — não antes.
    const auto quotient = canon_rat_div(accumulator, upper[index][index]);
    result[index] = quotient.value_or(Rational{});
  }
  return result;
}

// --- Extracao de arrays de um sistema linear (coefficient_arrays) --------------------------

int find_unknown_column(const MonoKey& mono, const std::vector<std::optional<std::string>>& keys) {
  if (mono.size() != 1 || mono[0].second != 1) return -2;   // nao-linear:expoente ou tamanho errado
  for (std::size_t index = 0; index < keys.size(); ++index)
    if (keys[index] && mono[0].first == *keys[index]) return static_cast<int>(index);
  return -1;   // átomo desconhecido: parametrico, fora do escopo deste extrator
}

bool extract_one_equation(const Expression& equation, const std::vector<std::optional<std::string>>& keys,
                          CanonBudget& budget, RatVec& coefficients, Rational& constant) {
  if (equation.type() != NodeType::Fn || equation.fn_kind() != FnKind::EvEqual) return false;
  const Expression difference = equation.args()[0] - equation.args()[1];
  const auto poly = canon_polynomial(difference, Assumptions{}, budget);
  if (!poly) return false;
  for (const auto& [mono, coeff] : *poly) {
    if (mono.empty()) { constant = canon_rat_add(constant, coeff); continue; }
    const int column = find_unknown_column(mono, keys);
    if (column < 0) return false;
    coefficients[static_cast<std::size_t>(column)] =
        canon_rat_add(coefficients[static_cast<std::size_t>(column)], coeff);
  }
  return true;
}

LinearSystem extract_linear_system(const std::vector<Expression>& equations,
                                   const std::vector<std::optional<std::string>>& keys,
                                   CanonBudget& budget) {
  LinearSystem system;
  const std::size_t count = keys.size();
  RatGrid rows;
  RatVec rhs(equations.size(), Rational{});
  for (std::size_t index = 0; index < equations.size(); ++index) {
    RatVec coefficients(count, Rational{});
    Rational constant;
    if (!extract_one_equation(equations[index], keys, budget, coefficients, constant)) {
      system.failure = FailureKind::InvalidArgument;   // nao-linearidade é motivo estruturado
      return system;
    }
    rows.push_back(std::move(coefficients));
    rhs[index] = canon_rat_neg(constant);   // soma c_i x_i + c_0 = 0  =>  A x = -c_0
  }
  system.a = detail::grid_to_matrix(rows);
  system.b = detail::grid_to_vector(rhs);
  system.failure = FailureKind::None;
  return system;
}

bool is_linear_unknowns(const std::vector<Expression>& unknowns) {
  for (const Expression& unknown : unknowns)
    if (unknown.is_null() || unknown.type() != NodeType::Symbol) return false;
  for (std::size_t left = 0; left < unknowns.size(); ++left)
    for (std::size_t right = left + 1; right < unknowns.size(); ++right)
      if (unknowns[left] == unknowns[right]) return false;   // duplicatas: array ambiguo
  return true;
}

// --- Bloco direito de [A|I] depois da reducao completa --------------------------------------

RatGrid append_identity(RatGrid matrix) {
  const std::size_t n = matrix.size();
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = 0; column < n; ++column)
      matrix[row].push_back(column == row ? Rational{1} : Rational{});
  return matrix;
}

RatGrid extract_inverse_block(const RatGrid& reduced, std::size_t n) {
  RatGrid inverse_grid(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = 0; column < n; ++column)
      inverse_grid[row][column] = reduced[row][n + column];
  return inverse_grid;
}

// Caminho racional EXATO: Gauss-Jordan sobre [A|I]; posto completo em pivôs de COEFICIENTES é
// PROVA de invertibilidade (a unica forma que hoje merece MatrixStatus::Invertible).
InverseResult rational_inverse(const detail::RatGrid& grid) {
  InverseResult result;
  const std::size_t n = grid.size();
  const detail::RrefResult reduced = detail::rat_rref(append_identity(grid));
  // Só pivôs nas colunas de COEFICIENTES contam: um pivô no bloco direito não salva
  // matriz singular (seria pivô em linha de coeficientes nulos).
  const long long coeff_pivots = std::count_if(reduced.pivots.begin(), reduced.pivots.end(),
                                               [&](long long column) {
                                                 return column < static_cast<long long>(n);
                                               });
  if (coeff_pivots < static_cast<long long>(n)) {
    result.status = MatrixStatus::Singular;       // posto menor que n e PROVA, nao palpite
    result.failure = FailureKind::None;
    return result;
  }
  result.value = detail::grid_to_matrix(extract_inverse_block(reduced.reduced, n));
  result.status = MatrixStatus::Invertible;
  result.failure = FailureKind::None;
  return result;
}

// --- MAT-03 [DEC-05 OPCAO_C fase 2]: inversao PARAMETRICA com condicao publicada ----------
// Dominio: matriz QUADRADA cujas entradas sao literal Rational ou Symbol livre (contrato
// parametrico do MESMO espirito que MAT-05 em eigen.cpp). O determinante sai por expansao de
// cofatores canonica (unica verdade aritmetica: internal/poly_canon — sem segunda verdade).
// A forma formal adjugada/det so e publicada como ConditionallyInvertible apos PROVAR
// A·A^-1 = I entrada a entrada com canon_rat_functions_equal: o oracle prova no dominio COMUM,
// onde cada denominador sintetico carrega seu Nonzero — exatamente a fronteira det != 0 que é
// publicada na surface. Fora do dominio, orcamento esgotado ou prova falha => ausencia atual
// (Unknown/NotSupported): ausencia > palpite, sempre.

using PolyGrid = std::vector<std::vector<CanonPoly>>;

constexpr long long kMat03MaxDim = 3;   // n > 3: gap documentado (custo combinatório vs flash)
constexpr std::size_t kMat03Budget = 8192;

bool mat03_allowed_entry(const Expression& entry) {
  return entry.type() == NodeType::Symbol || entry.type() == NodeType::Rational;
}

struct Mat03Canon {
  PolyGrid cells;                 // entradas normalizadas (canon_polynomial)
  CanonAtoms atoms;               // chave-átomo -> Expressao original (para canon_render)
  CanonBudget budget{kMat03Budget};
};

std::optional<Mat03Canon> mat03_canonicalize(const Matrix& matrix) {
  const auto rows = static_cast<long long>(matrix.rows());
  if (rows < 1 || rows > kMat03MaxDim) return std::nullopt;
  Mat03Canon canon;
  for (long long row = 0; row < rows; ++row) {
    std::vector<CanonPoly> line;
    for (long long column = 0; column < rows; ++column) {
      const Expression entry = matrix.try_at(row + 1, column + 1).value_or(Expression());
      if (!mat03_allowed_entry(entry)) return std::nullopt;
      const auto cell = canon_polynomial(entry, Assumptions{}, canon.budget, &canon.atoms);
      if (!cell) return std::nullopt;
      line.push_back(std::move(*cell));
    }
    canon.cells.push_back(std::move(line));
  }
  return canon;
}

// Submatriz obtida suprimindo UMA linha e UMA coluna (bloco dos cofatores / do det).
PolyGrid mat03_minor(const PolyGrid& grid, std::size_t row, std::size_t column) {
  PolyGrid minor;
  for (std::size_t i = 0; i < grid.size(); ++i) {
    if (i == row) continue;
    std::vector<CanonPoly> line;
    for (std::size_t j = 0; j < grid.size(); ++j)
      if (j != column) line.push_back(grid[i][j]);
    minor.push_back(std::move(line));
  }
  return minor;
}

CanonPoly mat03_negated(CanonPoly poly) {
  for (auto& entry : poly) entry.second = canon_rat_neg(entry.second);
  return poly;
}

// Expansao de cofatores pela primeira linha; termina porque a submatriz encolhe a cada passo.
std::optional<CanonPoly> mat03_det(PolyGrid grid, CanonBudget& budget) {
  if (grid.size() == 1) return grid[0][0];
  CanonPoly total;
  for (std::size_t column = 0; column < grid.size(); ++column) {
    const auto rest = mat03_det(mat03_minor(grid, 0, column), budget);
    if (!rest) return std::nullopt;
    const auto product = canon_poly_mul(grid[0][column], *rest, budget);
    if (!product) return std::nullopt;
    total = canon_poly_add(total, column % 2 == 0 ? *product : mat03_negated(*product));
  }
  return total;
}

// Forma formal: inv[row][col] = cofator(col,row)/det (adjugada transposta sobre o determinante).
std::optional<Matrix> mat03_formal_inverse(Mat03Canon& canon, const Expression& det_expression) {
  const std::size_t n = canon.cells.size();
  std::vector<Vector> rows(n);
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = 0; column < n; ++column) {
      const auto minor = mat03_det(mat03_minor(canon.cells, column, row), canon.budget);
      if (!minor) return std::nullopt;
      CanonPoly cofactor = (row + column) % 2 == 0 ? *minor : mat03_negated(*minor);
      const auto numerator = canon_render(cofactor, canon.atoms, CanonRenderOrder::DegreeDesc);
      if (!numerator) return std::nullopt;
      rows[row].push_back(*numerator / det_expression);
    }
  return Matrix::from_rows(rows);
}

Expression mat03_product_entry(const Matrix& matrix, const Matrix& inverse,
                              std::size_t row, std::size_t column) {
  Expression accumulator;
  const auto width = static_cast<std::size_t>(matrix.cols());
  for (std::size_t index = 0; index < width; ++index) {
    const Expression term =
        matrix.at(static_cast<long long>(row + 1), static_cast<long long>(index + 1)) *
        inverse.at(static_cast<long long>(index + 1), static_cast<long long>(column + 1));
    accumulator = accumulator.is_null() ? term : accumulator + term;
  }
  return accumulator;
}

// PROVA da publicacao: cada entrada de A·B vale delta_ik como FUNCAO racional (oracle canonico).
// Os denominadores da forma B introduzem implicitamente Nonzero(det) — a mesma fronteira Publicada.
bool mat03_identity_proven(const Matrix& matrix, const Matrix& inverse, CanonBudget& budget) {
  const auto height = static_cast<std::size_t>(matrix.rows());
  const auto width = static_cast<std::size_t>(matrix.cols());
  for (std::size_t row = 0; row < height; ++row)
    for (std::size_t column = 0; column < width; ++column) {
      const Expression target = row == column ? number(1) : number(0);
      const Expression product = mat03_product_entry(matrix, inverse, row, column);
      if (!canon_rat_functions_equal(product, target, Assumptions{}, budget)) return false;
    }
  return true;
}

std::optional<InverseResult> parametric_inverse(const Matrix& matrix) {
  auto canon = mat03_canonicalize(matrix);
  if (!canon) return std::nullopt;                       // fora do dominio: ausencia atual mantida
  const auto det = mat03_det(canon->cells, canon->budget);
  if (!det) return std::nullopt;                        // orcamento/forma esgotada: sem palpite
  if (canon_is_zero(*det)) {                           // det identicamente nulo E' PROVA de singular
    InverseResult singular;
    singular.status = MatrixStatus::Singular;
    singular.failure = FailureKind::None;
    return singular;
  }
  const auto det_expression = canon_render(*det, canon->atoms, CanonRenderOrder::DegreeDesc);
  if (!det_expression) return std::nullopt;
  const auto value = mat03_formal_inverse(*canon, *det_expression);
  if (!value || !mat03_identity_proven(matrix, *value, canon->budget)) return std::nullopt;
  InverseResult result;
  result.value = std::move(*value);
  result.status = MatrixStatus::ConditionallyInvertible;
  result.conditions = cond_not_equal(*det_expression, number(0));   // det != 0, canal Expression
  result.failure = FailureKind::None;
  return result;
}

// --- SLD-05 [parametric_audit linhas matmul/linear]: eliminacao PARAMETRICA sobre Q(atomos) -----
//
// Dominio efetivo: entradas Rational literal ou Symbol livre (mesma fronteira de MAT-03/MAT-05).
// A eliminacao roda sobre o CORPO DE FUNCOES RACIONAIS representado por pares num/den de
// CanonPoly (internal/poly_canon — unica verdade aritmetica): Zero tem PROVA estrutural
// (canon_is_zero); pivo "formalmente nao-nulo" NAO afirma nonzero incondicional — carrega a
// condicao publicada Nonzero(pivô). Ausencia > palpite: orcamento esgotado, render falho,
// det == 0 ou decisao de posto (MAT-04) => ausencia estruturada.
// Fronteiras que SEGUEM barradas (e por que):
//   * linear_solve retangular: consistencia/posto exigem comparar linhas cujos pivôs sao
//     polinomios — decisão que vive em MAT-04 (pivô simbólico decidível pleno);
//   * lu_factor: pivotamento parcial exige ORDEM por modulo entre simbolos (indecidivel);
//   * linear_solve com n > kMat03MaxDim: custo combinatorio de Cramer vs flash (gap declarado);
//   * determinant/LP: Bareiss/simplex exigem racionais exatos (contrato vigente).

struct SymForm {                 // num/den sobre Q(atomos); den nunca e formalmente zero
  CanonPoly num;
  CanonPoly den;
};

using SymRow = std::vector<SymForm>;

constexpr std::size_t kSld05Limit = 65536;   // teto de operacoes canonicas (ausencia, nao travamento)

CanonPoly sld05_one() { return CanonPoly{{MonoKey{}, Rational{1}}}; }

bool sld05_form_is_zero(const SymForm& form) { return canon_is_zero(form.num); }

std::optional<SymForm> sld05_form_product(const SymForm& left, const SymForm& right,
                                          CanonBudget& budget) {
  auto num = canon_poly_mul(left.num, right.num, budget);
  auto den = canon_poly_mul(left.den, right.den, budget);
  if (!num || !den) return std::nullopt;
  return SymForm{*num, *den};
}

std::optional<SymForm> sld05_form_quotient(const SymForm& left, const SymForm& right,
                                           CanonBudget& budget) {
  if (sld05_form_is_zero(right)) return std::nullopt;   // divisao por zero: ausencia
  auto num = canon_poly_mul(left.num, right.den, budget);
  auto den = canon_poly_mul(left.den, right.num, budget);
  if (!num || !den) return std::nullopt;
  return SymForm{*num, *den};
}

std::optional<SymForm> sld05_form_difference(const SymForm& left, const SymForm& right,
                                             CanonBudget& budget) {
  auto first = canon_poly_mul(left.num, right.den, budget);    // L − R sobre denominador comum
  auto second = canon_poly_mul(right.num, left.den, budget);
  auto den = canon_poly_mul(left.den, right.den, budget);
  if (!first || !second || !den) return std::nullopt;
  return SymForm{canon_poly_sub(*first, *second), *den};
}

struct ParametricRref {
  std::vector<SymRow> rows;
  std::vector<long long> pivots;            // colunas-pivo, 0-based
  std::vector<CanonPoly> pivot_numerators;  // material das condicoes: Numerador(pivo) != 0
  CanonAtoms atoms;                         // chave-atom -> Expressao original (render)
  CanonBudget budget;
};

std::optional<SymForm> sld05_form_of(const Expression& entry, CanonAtoms& atoms,
                                     CanonBudget& budget) {
  const auto poly = canon_polynomial(entry, Assumptions{}, budget, &atoms);
  if (!poly) return std::nullopt;
  return SymForm{*poly, sld05_one()};
}

std::optional<std::vector<SymRow>> sld05_symbolic_rows(const Matrix& matrix, ParametricRref& work) {
  std::vector<SymRow> rows;
  for (long long row = 1; row <= matrix.rows(); ++row) {
    SymRow line;
    for (long long column = 1; column <= matrix.cols(); ++column) {
      const Expression entry = matrix.at(row, column);
      if (!mat03_allowed_entry(entry)) return std::nullopt;
      const auto form = sld05_form_of(entry, work.atoms, work.budget);
      if (!form) return std::nullopt;
      line.push_back(std::move(*form));
    }
    rows.push_back(std::move(line));
  }
  return rows;
}

// Zera a coluna-pivô da linha-alvo: target -= target[pivot_column]·source (source tem pivo 1).
bool sld05_clear_row(SymRow& target, const SymRow& source, std::size_t pivot_column,
                     CanonBudget& budget) {
  const SymForm coefficient = target[pivot_column];
  if (sld05_form_is_zero(coefficient)) return true;   // linha ja limpa nesta coluna
  for (std::size_t index = 0; index < target.size(); ++index) {
    auto scaled = sld05_form_product(coefficient, source[index], budget);
    std::optional<SymForm> reduced;
    if (scaled) reduced = sld05_form_difference(target[index], *scaled, budget);
    if (!reduced) return false;
    target[index] = *reduced;
  }
  return true;
}

// Um passo de Gauss-Jordan sobre formas: normaliza a linha-pivô (pivo vira 1) e limpa a coluna
// nas demais linhas. Cada pivo registra seu Nonzero(numerador) como condicao publicada.
bool sld05_pivot_step(ParametricRref& work, std::size_t column, std::size_t pivot_row) {
  SymRow& source = work.rows[pivot_row];
  const SymForm pivot = source[column];
  for (SymForm& entry : source) {
    auto normalized = sld05_form_quotient(entry, pivot, work.budget);
    if (!normalized) return false;
    entry = *normalized;
  }
  work.pivots.push_back(static_cast<long long>(column));
  work.pivot_numerators.push_back(pivot.num);
  for (std::size_t row = 0; row < work.rows.size(); ++row)
    if (row != pivot_row && !sld05_clear_row(work.rows[row], source, column, work.budget))
      return false;
  return true;
}

std::optional<ParametricRref> sld05_rref(ParametricRref work) {
  if (work.rows.empty()) return work;
  const std::size_t columns = work.rows[0].size();
  std::size_t pivot_row = 0;
  for (std::size_t column = 0; column < columns && pivot_row < work.rows.size(); ++column) {
    long long pivot = -1;
    for (std::size_t row = pivot_row; row < work.rows.size(); ++row)
      if (!sld05_form_is_zero(work.rows[row][column])) { pivot = static_cast<long long>(row); break; }
    if (pivot < 0) continue;   // coluna livre: nenhum witness formal de nonzero abaixo
    if (static_cast<std::size_t>(pivot) != pivot_row)
      std::swap(work.rows[pivot_row], work.rows[static_cast<std::size_t>(pivot)]);
    if (!sld05_pivot_step(work, column, pivot_row)) return std::nullopt;
    ++pivot_row;
  }
  return work;
}

std::optional<Expression> sld05_render_form(const SymForm& form, const CanonAtoms& atoms) {
  if (sld05_form_is_zero(form)) return number(0);
  if (canon_is_zero(canon_poly_sub(form.num, form.den))) return number(1);   // x/x vale 1
  const auto numerator = canon_render(form.num, atoms, CanonRenderOrder::DegreeDesc);
  const auto denominator = canon_render(form.den, atoms, CanonRenderOrder::DegreeDesc);
  if (!numerator || !denominator) return std::nullopt;
  return *numerator / *denominator;
}

std::optional<Expression> sld05_conditions(const ParametricRref& work) {
  Expression combined;
  for (const CanonPoly& numerator : work.pivot_numerators) {
    const auto subject = canon_render(numerator, work.atoms, CanonRenderOrder::DegreeDesc);
    if (!subject) return std::nullopt;
    const auto fact = cond_not_equal(*subject, number(0));
    combined = combined.is_null() ? fact : cond_and({combined, fact});
  }
  return combined;
}

std::optional<RowReduceResult> sld05_publish(const ParametricRref& work) {
  std::vector<Vector> rows;
  for (const SymRow& line : work.rows) {
    Vector entries;
    for (const SymForm& form : line) {
      const auto rendered = sld05_render_form(form, work.atoms);
      if (!rendered) return std::nullopt;
      entries.push_back(*rendered);
    }
    rows.push_back(std::move(entries));
  }
  auto conditions = sld05_conditions(work);
  if (!conditions) return std::nullopt;
  RowReduceResult result;
  result.rref = Matrix::from_rows(rows);
  result.conditions = *conditions;
  for (const long long column : work.pivots)
    result.pivot_columns.push_back(column + 1);   // 1-based, coerente com o caminho racional
  result.failure = FailureKind::None;
  return result;
}

std::optional<RowReduceResult> parametric_row_reduce(const Matrix& matrix) {
  ParametricRref work;
  work.budget.limit = kSld05Limit;
  const auto rows = sld05_symbolic_rows(matrix, work);
  if (!rows) return std::nullopt;
  work.rows = std::move(*rows);
  auto reduced = sld05_rref(std::move(work));
  if (!reduced) return std::nullopt;
  return sld05_publish(*reduced);
}

std::optional<std::vector<CanonPoly>> sld05_sides(const Vector& rhs, Mat03Canon& canon) {
  std::vector<CanonPoly> sides;
  for (const Expression& entry : rhs) {
    const auto poly = canon_polynomial(entry, Assumptions{}, canon.budget, &canon.atoms);
    if (!poly) return std::nullopt;
    sides.push_back(std::move(*poly));
  }
  return sides;
}

// Cramer sobre o kernel canonico: x_i = det(A com coluna i trocada por b) / det(A).
std::optional<Vector> sld05_cramer(Mat03Canon& canon, const std::vector<CanonPoly>& sides,
                                   const Expression& det_expression) {
  Vector values;
  for (std::size_t column = 0; column < sides.size(); ++column) {
    PolyGrid replaced = canon.cells;
    for (std::size_t row = 0; row < replaced.size(); ++row) replaced[row][column] = sides[row];
    const auto numerator = mat03_det(replaced, canon.budget);
    if (!numerator) return std::nullopt;
    const auto rendered = canon_render(*numerator, canon.atoms, CanonRenderOrder::DegreeDesc);
    if (!rendered) return std::nullopt;
    values.push_back(*rendered / det_expression);
  }
  return values;
}

// Prova de publicacao: A·x − b == 0 como FUNCAO racional (oracle canonico, entrada a entrada).
bool sld05_solution_proven(const Matrix& matrix, const Vector& particular, const Vector& rhs,
                           CanonBudget& budget) {
  std::vector<Vector> column(rhs.size(), Vector(1));
  for (std::size_t row = 0; row < rhs.size(); ++row) column[row][0] = particular[row];
  const Matrix candidates = Matrix::from_rows(column);
  for (std::size_t row = 0; row < rhs.size(); ++row) {
    const Expression product =
        mat03_product_entry(matrix, candidates, static_cast<long long>(row), 0);
    if (!canon_rat_functions_equal(product, rhs[row], Assumptions{}, budget)) return false;
  }
  return true;
}

std::optional<LinearSolution> parametric_linear_system(const Matrix& matrix, const Vector& rhs) {
  if (matrix.rows() != matrix.cols()) return std::nullopt;   // retangular: fronteira MAT-04
  auto canon = mat03_canonicalize(matrix);
  if (!canon) return std::nullopt;
  canon->budget.limit = kSld05Limit;   // Cramer + prova precisam de headroom alem da inversao pura
  const auto sides = sld05_sides(rhs, *canon);
  if (!sides) return std::nullopt;
  const auto determinant = mat03_det(canon->cells, canon->budget);
  if (!determinant || canon_is_zero(*determinant)) return std::nullopt;   // det == 0: posto é MAT-04
  const auto det_expression = canon_render(*determinant, canon->atoms, CanonRenderOrder::DegreeDesc);
  if (!det_expression) return std::nullopt;
  const auto particular = sld05_cramer(*canon, *sides, *det_expression);
  if (!particular) return std::nullopt;
  if (!sld05_solution_proven(matrix, *particular, rhs, canon->budget)) return std::nullopt;
  LinearSolution solution;
  solution.particular = std::move(*particular);
  solution.rank = static_cast<long long>(rhs.size());
  solution.consistency = Consistency::Consistent;
  solution.conditions = cond_not_equal(*det_expression, number(0));
  solution.failure = FailureKind::None;
  return solution;
}

}  // namespace

const char* zero_kind_name(ZeroKind kind) {
  switch (kind) {
    case ZeroKind::Zero: return "zero";
    case ZeroKind::NonZero: return "non-zero";
    case ZeroKind::Unknown: return "unknown";
  }
  return "?";
}

ZeroKind default_zero_test(const Expression& value) {
  // Só literal decide. Símbolo exige prova, e prova vive em equivalent() — que hoje é igualdade
  // estrutural, logo devolve Unknown em vez de afirmar nonzero.
  const auto rational = detail::try_rational_entry(value);
  if (!rational) return ZeroKind::Unknown;
  return rational->is_zero() ? ZeroKind::Zero : ZeroKind::NonZero;
}

const char* consistency_name(Consistency consistency) {
  switch (consistency) {
    case Consistency::Consistent: return "consistent";
    case Consistency::Inconsistent: return "inconsistent";
    case Consistency::Unknown: return "unknown";
  }
  return "?";
}

LinearSolution linear_solve(const Matrix& matrix, const Vector& rhs, const LinalgOptions&) {
  if (static_cast<long long>(rhs.size()) != matrix.cols())
    reject("linear_solve: tamanho do lado direito precisa igualar o numero de colunas");
  const auto coefficients = detail::try_rational_grid(matrix);
  const auto values = detail::try_rational_vector(rhs);
  if (!coefficients || !values)
    return parametric_linear_system(matrix, rhs).value_or(LinearSolution{});   // SLD-05: condicional ou ausencia
  const detail::ExactGauss gauss = detail::rat_gauss_solve(*coefficients, *values);
  TRACE_STEP("linalg/gauss_verdict", to_expression(matrix),
             gauss.consistent ? rational_list(gauss.particular) : Expression(),
             std::string("posto=") + std::to_string(gauss.rank) +
                 (gauss.consistent ? ", consistente (particular publicada)"
                                   : ", INCONSISTENTE (sem solucao)") +
                 ", nucleo=" + std::to_string(gauss.null_space.size()) + " vetores");
  return gauss_solution(gauss);
}

bool LinearSolution::unique() const {
  // F8: sem calculo concluido (failure!=None ou consistencia nao provada) nao ha unicidade a
  // alegar — um solution-set default com null_space vazio signfica "nada foi resolvido".
  // SLD-05: solucao PUBLICADA SOB CONDICAO não alega unicidade incondicional — vale apenas no
  // dominio onde conditions se sustentam (mesmo espirito de ConditionallyInvertible em MAT-03).
  return failure == FailureKind::None && consistency == Consistency::Consistent &&
         null_space.empty() && conditions.is_null();
}

RowReduceResult row_reduce(const Matrix& matrix, const LinalgOptions&) {
  RowReduceResult result;
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid)
    return parametric_row_reduce(matrix).value_or(result);   // SLD-05: eliminacao sob condicao, senao ausencia
  const detail::RrefResult reduced = detail::rat_rref(*grid);
  result.rref = detail::grid_to_matrix(reduced.reduced);
  for (const long long column : reduced.pivots)
    result.pivot_columns.push_back(column + 1);   // 1-based, coerente com Index e Matrix::at
  result.failure = FailureKind::None;
  return result;
}

LUFactors lu_factor(const Matrix& matrix, const LinalgOptions&) {
  require_square(matrix, "lu_factor");
  LUFactors factors;
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) {
    factors.failure = FailureKind::NotSupported;   // entrada simbolica: pivô indecidível aqui
    return factors;
  }
  const LuWork work = lu_decompose(*grid);
  if (!work.ok) {
    factors.failure = FailureKind::InvalidArgument;   // coluna singular: fatoracao inexistente
    return factors;
  }
  factors.lower = detail::grid_to_matrix(lower_triangle_of(work.factored));
  factors.upper = detail::grid_to_matrix(upper_triangle_of(work.factored));
  for (const long long original : work.permutation)
    factors.permutation.push_back(original + 1);   // 1-based, como Index
  factors.failure = FailureKind::None;
  return factors;
}

LinearSolution lu_solve(const LUFactors& factors, const Vector& rhs) {
  if (factors.failure != FailureKind::None || factors.upper.empty())
    return LinearSolution{};   // propaga a ausencia da fatoracao, sem reprocessar
  const auto values = detail::try_rational_vector(rhs);
  if (!values || static_cast<long long>(values->size()) != factors.upper.rows())
    reject("lu_solve: lado direito incompativel com a dimensao da fatoracao");
  RatVec permuted(values->size());
  for (std::size_t index = 0; index < values->size(); ++index)
    permuted[index] = (*values)[static_cast<std::size_t>(factors.permutation[index] - 1)];
  const auto lower = detail::try_rational_grid(factors.lower);
  const auto upper = detail::try_rational_grid(factors.upper);
  if (!lower || !upper) return LinearSolution{};
  return unique_solution(back_substitute(*upper, forward_substitute(*lower, permuted)));
}

LinearSystem coefficient_arrays(const std::vector<Expression>& equations,
                                const std::vector<Expression>& unknowns) {
  LinearSystem system;
  if (unknowns.empty() || !is_linear_unknowns(unknowns)) {
    system.failure = FailureKind::InvalidArgument;
    return system;
  }
  CanonBudget budget{4096};
  std::vector<std::optional<std::string>> keys;
  for (const Expression& unknown : unknowns) {
    auto key = canon_atom_key(unknown, budget);
    if (!key) { system.failure = FailureKind::InvalidArgument; return system; }
    keys.push_back(std::move(key));
  }
  return extract_linear_system(equations, keys, budget);
}

const char* matrix_status_name(MatrixStatus status) {
  switch (status) {
    case MatrixStatus::Invertible: return "invertible";
    case MatrixStatus::ConditionallyInvertible: return "conditionally-invertible";
    case MatrixStatus::Singular: return "singular";
    case MatrixStatus::Unknown: return "unknown";
  }
  return "?";
}

InverseResult inverse(const Matrix& matrix, const LinalgOptions&) {
  require_square(matrix, "inverse");
  const auto grid = detail::try_rational_grid(matrix);
  if (grid) return rational_inverse(*grid);
  // MAT-03 [DEC-05/OPCAO_C fase 2]: entradas Racional|Symbol podem publicar a inversao
  // FORMAL sob a condicao det != 0 (prova A·A^-1 = I ja embutida). Sem prova: ausencia.
  return parametric_inverse(matrix).value_or(InverseResult{});
}

DetResult determinant(const Matrix& matrix, const LinalgOptions&) {
  require_square(matrix, "determinant");
  DetResult result;
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) {
    result.failure = FailureKind::NotSupported;   // Bareiss exige inteiros/racionais arbitrarios
    return result;
  }
  const auto value = detail::rat_determinant(*grid);
  if (!value) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  TRACE_STEP("linalg/bareiss_determinant", to_expression(matrix), internal::trace_expression(*value),
             "determinante por Bareiss com escala pelo MMC dos denominadores (sem fracao intermediaria)");
  result.value = canon_rat_expr(*value);
  result.failure = FailureKind::None;
  return result;
}

}  // namespace symmath