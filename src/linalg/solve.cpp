// Sistemas lineares EXATOS: eliminacao de Gauss sobre racionais com decisao provada de posto.
// Ver include/symmath/linalg/solve.hpp para o contrato (ZeroKind injetavel, consistencia em
// dois eixos, ausencia estruturada em vez de palpite). Toda aritmetica vive em canon_rat_*
// (internal/poly_canon) e a eliminacao em linalg/rat_detail.hpp — sem segunda verdade.
#include "internal/ast_args.hpp"
#include "symmath/linalg/solve.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "internal/poly_canon.hpp"
#include "internal/trace.hpp"
#include "internal/rat_detail.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

namespace {

#if defined(SYMMATH_TRACE) && SYMMATH_TRACE
/**
 * @details Converte uma lista de racionais em Expression para um TraceStep (diagnóstico).
 * @return List de expressões.
 */
Expression rational_list(const std::vector<Rational>& values) {
  std::vector<Expression> out;
  for (const Rational& value : values) out.push_back(internal::trace_expression(value));
  return list(out);
}
#endif

using detail::RatGrid;
using detail::RatVec;

/**
 * @details Indica se a matriz é quadrada.
 * @return true se rows == cols.
 */
bool require_square(const Matrix& matrix) {
  return matrix.rows() == matrix.cols();
}

/**
 * @details Monta um LinearSolution inconsistente com o posto dado.
 * @return Solução com consistency Inconsistent e failure None.
 */
LinearSolution inconsistent_solution(long long rank) {
  LinearSolution solution;
  solution.consistency = Consistency::Inconsistent;
  solution.rank = rank;
  solution.failure = FailureKind::None;   // prova, nao ausencia: a inconsistencia FECHOU o problema
  return solution;
}

/**
 * @details Converte um resultado ExactGauss em LinearSolution.
 * @return Solução inconsistente se gauss inconsistente; senão consistente com particular e núcleo.
 */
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

/**
 * @details Monta um LinearSolution único de sistema quadrado não singular.
 * @return Solução consistente com posto igual ao tamanho.
 */
LinearSolution unique_solution(const RatVec& values) {
  LinearSolution solution;
  solution.consistency = Consistency::Consistent;
  solution.rank = static_cast<long long>(values.size());
  solution.particular = detail::grid_to_vector(values);
  solution.failure = FailureKind::None;
  return solution;
}

struct LuColumnState {
  RatGrid grid;
  std::vector<long long> permutation;  // 0-based: linha ORIGINAL agora na posicao i
};

/**
 * @details Elimina uma coluna LU com pivoteamento parcial (maior módulo).
 * @param column Coluna a eliminar.
 * @return Estado atualizado, ou nullopt se a coluna inteira é zero (singular provado).
 */
std::optional<LuColumnState> eliminate_lu_column(LuColumnState state, std::size_t column) {
  const std::size_t n = state.grid.size();
  std::size_t best = column;
  for (std::size_t row = column; row < n; ++row)
    if (detail::rat_abs(state.grid[row][column]) > detail::rat_abs(state.grid[best][column])) best = row;
  if (state.grid[best][column].is_zero()) return std::nullopt;
  if (best != column) {
    std::swap(state.grid[best], state.grid[column]);
    std::swap(state.permutation[best], state.permutation[column]);
  }
  for (std::size_t row = column + 1; row < n; ++row) {
    const auto factor = canon_rat_div(state.grid[row][column], state.grid[column][column]);
    state.grid[row][column] = factor.value_or(Rational{});
    if (!factor) continue;
    for (std::size_t index = column + 1; index < n; ++index)
      state.grid[row][index] =
          detail::rat_sub(state.grid[row][index], canon_rat_mul(*factor, state.grid[column][index]));
  }
  return state;
}

struct LuWork {
  RatGrid factored;                    // L unitária abaixo da diagonal, U acima
  std::vector<long long> permutation;  // 0-based: linha ORIGINAL agora na posicao i
  bool ok = false;
};

/**
 * @details Decompõe uma matriz racional em LU com pivoteamento parcial.
 * @return LuWork com ok = true, ou LuWork{} se uma coluna for singular.
 */
LuWork lu_decompose(RatGrid matrix) {
  LuColumnState state;
  state.grid = std::move(matrix);
  const std::size_t n = state.grid.size();
  state.permutation.resize(n);
  for (std::size_t index = 0; index < n; ++index) state.permutation[index] = static_cast<long long>(index);
  for (std::size_t column = 0; column < n; ++column) {
    auto next = eliminate_lu_column(std::move(state), column);
    if (!next) return LuWork{};
    state = std::move(*next);
  }
  LuWork work;
  work.factored = std::move(state.grid);
  work.permutation = std::move(state.permutation);
  work.ok = true;
  return work;
}

/**
 * @details Extrai a matriz L unitária de uma matriz fatorada.
 * @return Matriz L (1 na diagonal, multiplicadores abaixo).
 */
RatGrid lower_triangle_of(const RatGrid& factored) {
  const std::size_t n = factored.size();
  RatGrid lower(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row) {
    lower[row][row] = Rational{1};
    for (std::size_t column = 0; column < row; ++column) lower[row][column] = factored[row][column];
  }
  return lower;
}

/**
 * @details Extrai a matriz U de uma matriz fatorada.
 * @return Matriz U (parte triangular superior).
 */
RatGrid upper_triangle_of(const RatGrid& factored) {
  const std::size_t n = factored.size();
  RatGrid upper(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = row; column < n; ++column) upper[row][column] = factored[row][column];
  return upper;
}

/**
 * @details Resolve Lx = rhs por substituição direta.
 * @return Solução x.
 */
RatVec forward_substitute(const RatGrid& lower, const RatVec& rhs) {
  RatVec result(rhs.size());
  for (std::size_t row = 0; row < rhs.size(); ++row) {
    Rational accumulator = rhs[row];
    for (std::size_t column = 0; column < row; ++column)
      accumulator = detail::rat_sub(accumulator, canon_rat_mul(lower[row][column], result[column]));
    result[row] = accumulator;
  }
  return result;
}

/**
 * @details Resolve Ux = rhs por substituição retroativa.
 * @return Solução x.
 */
RatVec back_substitute(const RatGrid& upper, const RatVec& rhs) {
  RatVec result(rhs.size());
  for (long long row = static_cast<long long>(rhs.size()) - 1; row >= 0; --row) {
    const auto index = static_cast<std::size_t>(row);
    Rational accumulator = rhs[row];
    for (std::size_t column = index + 1; column < rhs.size(); ++column)
      accumulator = detail::rat_sub(accumulator, canon_rat_mul(upper[index][column], result[column]));
    // A divisão pela diagonal vem DEPOIS da acumulação — não antes.
    const auto quotient = canon_rat_div(accumulator, upper[index][index]);
    result[index] = quotient.value_or(Rational{});
  }
  return result;
}

// --- Extracao de arrays de um sistema linear (coefficient_arrays) --------------------------

/**
 * @details Localiza a incógnita de um monômio linear.
 * @return Índice da incógnita, −1 se átomo desconhecido e −2 se não linear.
 */
int find_unknown_column(const MonoKey& mono, const std::vector<std::optional<std::string>>& keys) {
  if (mono.size() != 1 || mono[0].second != 1u)
    return -2;   // nao-linear:expoente ou tamanho errado   // [ALLOC-R1] u32 na chave
  for (std::size_t index = 0; index < keys.size(); ++index)
    // [ALLOC-R1] borda string<->id via tabela inversa do interner.
    if (keys[index] && atom_key_text(mono[0].first) == *keys[index]) return static_cast<int>(index);
  return -1;   // átomo desconhecido: parametrico, fora do escopo deste extrator
}

struct ExtractedEquation {
  RatVec coefficients;
  Rational constant;
};

/**
 * @details Extrai coeficientes e constante de uma equação do tipo EvEqual.
 * @return Coeficientes e constante, ou nullopt se não EvEqual, não polynomializável ou átomo fora das chaves.
 */
std::optional<ExtractedEquation> extract_one_equation(
    const Expression& equation, const std::vector<std::optional<std::string>>& keys,
    CanonBudget& budget) {
  if (relation_kind_of(equation) != RelationKind::Equal) return std::nullopt;
  const Expression difference = ast_arg_at(equation, 0) - ast_arg_at(equation, 1);
  const auto poly = canon_polynomial(difference, Assumptions{}, budget);
  if (!poly) return std::nullopt;
  ExtractedEquation extracted;
  extracted.coefficients.assign(keys.size(), Rational{});
  for (const auto& [mono, coeff] : *poly) {
    if (mono.empty()) { extracted.constant = canon_rat_add(extracted.constant, coeff); continue; }
    const int column = find_unknown_column(mono, keys);
    if (column < 0) return std::nullopt;
    extracted.coefficients[static_cast<std::size_t>(column)] =
        canon_rat_add(extracted.coefficients[static_cast<std::size_t>(column)], coeff);
  }
  return extracted;
}

/**
 * @details Extrai o sistema linear completo a partir das equações.
 * @return LinearSystem, ou failure InvalidArgument se alguma equação é não linear.
 */
LinearSystem extract_linear_system(const std::vector<Expression>& equations,
                                   const std::vector<std::optional<std::string>>& keys,
                                   CanonBudget& budget) {
  LinearSystem system;
  RatGrid rows;
  RatVec rhs(equations.size(), Rational{});
  for (std::size_t index = 0; index < equations.size(); ++index) {
    const auto extracted = extract_one_equation(equations[index], keys, budget);
    if (!extracted) {
      system.failure = FailureKind::InvalidArgument;   // nao-linearidade é motivo estruturado
      return system;
    }
    rows.push_back(std::move(extracted->coefficients));
    rhs[index] = canon_rat_neg(extracted->constant);   // soma c_i x_i + c_0 = 0  =>  A x = -c_0
  }
  system.a = detail::grid_to_matrix(rows);
  system.b = detail::grid_to_vector(rhs);
  system.failure = FailureKind::None;
  return system;
}

/**
 * @details Testa se as incógnitas são símbolos não nulos e distintos.
 * @return true se todas são Symbol e sem duplicatas.
 */
bool is_linear_unknowns(const std::vector<Expression>& unknowns) {
  for (const Expression& unknown : unknowns)
    if (unknown.is_null() || unknown.type() != identity_of(AtomicNodeType::Symbol)) return false;
  for (std::size_t left = 0; left < unknowns.size(); ++left)
    for (std::size_t right = left + 1; right < unknowns.size(); ++right)
      if (unknowns[left] == unknowns[right]) return false;   // duplicatas: array ambiguo
  return true;
}

// --- Bloco direito de [A|I] depois da reducao completa --------------------------------------

/**
 * @details Anexa a identidade à direita, formando [A|I].
 * @return Matriz aumentada.
 */
RatGrid append_identity(RatGrid matrix) {
  const std::size_t n = matrix.size();
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = 0; column < n; ++column)
      matrix[row].push_back(column == row ? Rational{1} : Rational{});
  return matrix;
}

/**
 * @details Extrai o bloco n×n de inversa de uma matriz reduzida.
 * @return Bloco de inversa.
 */
RatGrid extract_inverse_block(const RatGrid& reduced, std::size_t n) {
  RatGrid inverse_grid(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = 0; column < n; ++column)
      inverse_grid[row][column] = reduced[row][n + column];
  return inverse_grid;
}

/**
 * @details Inverte uma matriz racional por Gauss-Jordan sobre [A|I].
 * @return InverseResult Invertible com valor, ou Singular se os pivôs de coeficientes forem menores que n.
 * @note Só pivôs de coeficientes provam invertibilidade.
 */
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

constexpr long long kMat03MaxDim = 7;   // expansao de cofatores: ordem > 7 fora; ordem 5+ densa
                                        // esgota o orcamento e recusa honestamente (nunca palpite)
constexpr std::size_t kMat03Budget = 8192;

/**
 * @details Indica se uma entrada é símbolo ou racional.
 * @return true se a entrada é Symbol ou Rational.
 */
bool mat03_allowed_entry(const Expression& entry) {
  return entry.type() == identity_of(AtomicNodeType::Symbol) || entry.type() == identity_of(NumericNodeType::Rational);
}

struct Mat03Canon {
  PolyGrid cells;                 // entradas normalizadas (canon_polynomial)
  CanonAtoms atoms;               // chave-átomo -> Expressao original (para canon_render)
  CanonBudget budget{kMat03Budget};
};

/**
 * @details Canonicaliza uma matriz quadrada de ordem 1..kMat03MaxDim com entradas Rational|Symbol.
 * @return Mat03Canon, ou nullopt fora do domínio ou do teto.
 */
std::optional<Mat03Canon> mat03_canonicalize(const Matrix& matrix) {
  const auto rows = static_cast<long long>(matrix.rows());
  if (rows < 1 || rows > kMat03MaxDim) return std::nullopt;
  Mat03Canon canon;
  for (long long row = 0; row < rows; ++row) {
    std::vector<CanonPoly> line;
    for (long long column = 0; column < rows; ++column) {
      const auto entry = matrix.try_at(row + 1, column + 1);
      if (!entry || !mat03_allowed_entry(*entry)) return std::nullopt;
      const auto cell = canon_polynomial(*entry, Assumptions{}, canon.budget, &canon.atoms);
      if (!cell) return std::nullopt;
      line.push_back(std::move(*cell));
    }
    canon.cells.push_back(std::move(line));
  }
  return canon;
}

/**
 * @details Suprime uma linha e uma coluna de uma grade de CanonPoly.
 * @return Subgrade.
 */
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

/**
 * @details Negra os coeficientes de um polinômio.
 * @return Polinômio negado.
 */
CanonPoly mat03_negated(CanonPoly poly) {
  for (auto& entry : poly) entry.second = canon_rat_neg(entry.second);
  return poly;
}

/**
 * @details Calcula o determinante por expansão de cofatores da primeira linha.
 * @return Determinante, ou nullopt se orçamento ou forma falhar.
 */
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

/**
 * @details Monta a inversa formal adjugada/det.
 * @return Matriz, ou nullopt se cofator ou render falhar.
 */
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
  return value_of(Matrix::from_rows(rows));
}

/**
 * @details Calcula a entrada 0-based (row, column) de matrix·inverse.
 * @param row Linha, base 0.
 * @param column Coluna, base 0.
 * @return Entrada do produto.
 */
Expression mat03_product_entry(const Matrix& matrix, const Matrix& inverse,
                              std::size_t row, std::size_t column) {
  std::optional<Expression> accumulator;   // vazio = nenhum termo somado ainda (não Expression() nula)
  const auto width = static_cast<std::size_t>(matrix.cols());
  for (std::size_t index = 0; index < width; ++index) {
    const Expression term =
        value_of(matrix.at(static_cast<long long>(row + 1), static_cast<long long>(index + 1))) *
        value_of(inverse.at(static_cast<long long>(index + 1), static_cast<long long>(column + 1)));
    accumulator = accumulator ? *accumulator + term : term;
  }
  return accumulator.value_or(number(0));   // largura 0: soma vazia é zero exato, não nula
}

/**
 * @details Prova que A·B = I entrada a entrada como função racional.
 * @return true se todas as entradas provam delta_ik.
 */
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

/**
 * @details Inverte uma matriz paramétrica (Rational|Symbol, ordem <= 3) sob condição det ≠ 0.
 * @return ConditionallyInvertible com prova, Singular se det identicamente zero, ou nullopt fora do domínio ou sem prova.
 */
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

// --- SLD-05 [auditoria paramétrica §INT-PAR]: eliminacao PARAMETRICA sobre Q(atomos) -----
//
// Dominio efetivo: entradas Rational literal ou Symbol livre (mesma fronteira de MAT-03/MAT-05).
// A eliminacao roda sobre o CORPO DE FUNCOES RACIONAIS CanonRatForm (num/den de CanonPoly) e
// suas operacoes canonicas canon_rat_form_* — DONO UNICO em internal/poly_canon (CONS-01: a
// duplicacao local SymForm foi removida). Zero tem PROVA estrutural
// (canon_rat_form_is_zero); pivo "formalmente nao-nulo" NAO afirma nonzero incondicional —
// carrega a condicao publicada Nonzero(pivô). Ausencia > palpite: orcamento esgotado, render
// falho, det == 0 ou decisao de posto (MAT-04) => ausencia estruturada.
// Fronteiras que SEGUEM barradas (e por que):
//   * linear_solve retangular: consistencia/posto exigem comparar linhas cujos pivôs sao
//     polinomios — decisão que vive em MAT-04 (pivô simbólico decidível pleno);
//   * lu_factor: pivotamento parcial exige ORDEM por modulo entre simbolos (indecidivel);
//   * linear_solve com n > kMat03MaxDim: custo combinatorio de Cramer vs flash (gap declarado);
//   * determinant/LP: Bareiss/simplex exigem racionais exatos (contrato vigente).

using SymRow = std::vector<CanonRatForm>;   // linha de formas canonicas (dono: poly_canon)

constexpr std::size_t kSld05Limit = 65536;   // teto de operacoes canonicas (ausencia, nao travamento)

struct ParametricRref {
  std::vector<SymRow> rows;
  std::vector<long long> pivots;            // colunas-pivo, 0-based
  std::vector<CanonPoly> pivot_numerators;  // material das condicoes: Numerador(pivo) != 0
  CanonAtoms atoms;                         // chave-atom -> Expressao original (render)
  CanonBudget budget;
};

/**
 * @details Converte as linhas da matriz em formas CanonRatForm.
 * @return Linhas, ou nullopt se entrada fora do domínio ou canonicalização falhar.
 */
std::optional<std::vector<SymRow>> sld05_symbolic_rows(const Matrix& matrix, ParametricRref& work) {
  std::vector<SymRow> rows;
  for (long long row = 1; row <= matrix.rows(); ++row) {
    SymRow line;
    for (long long column = 1; column <= matrix.cols(); ++column) {
      const Expression entry = value_of(matrix.at(row, column));
      if (!mat03_allowed_entry(entry)) return std::nullopt;
      const auto poly = canon_polynomial(entry, Assumptions{}, work.budget, &work.atoms);
      if (!poly) return std::nullopt;
      line.push_back(canon_rat_form_from_poly(*poly));
    }
    rows.push_back(std::move(line));
  }
  return rows;
}

/**
 * @details Zera a coluna-pivô da linha-alvo usando a linha-pivô normalizada.
 * @param pivot_column Coluna-pivô.
 * @param budget Orçamento canônico, por referência.
 * @return Linha limpa, ou nullopt se uma operação canônica falhar.
 */
std::optional<SymRow> sld05_clear_row(const SymRow& target, const SymRow& source,
                                      std::size_t pivot_column, CanonBudget& budget) {
  const CanonRatForm coefficient = target[pivot_column];
  if (canon_rat_form_is_zero(coefficient)) return target;   // linha ja limpa nesta coluna
  SymRow cleared = target;
  for (std::size_t index = 0; index < cleared.size(); ++index) {
    auto scaled = canon_rat_form_product(coefficient, source[index], budget);
    std::optional<CanonRatForm> reduced;
    if (scaled) reduced = canon_rat_form_difference(cleared[index], *scaled, budget);
    if (!reduced) return std::nullopt;
    cleared[index] = *reduced;
  }
  return cleared;
}

/**
 * @details Normaliza a linha-pivô e limpa a coluna nas demais linhas.
 * @return Estado atualizado, ou nullopt se normalização ou limpeza falhar.
 * @note Registra a coluna-pivô e o numerador para a condição Nonzero.
 */
std::optional<ParametricRref> sld05_pivot_step(ParametricRref work, std::size_t column,
                                               std::size_t pivot_row) {
  SymRow& source = work.rows[pivot_row];
  const CanonRatForm pivot = source[column];
  for (CanonRatForm& entry : source) {
    auto normalized = canon_rat_form_quotient(entry, pivot, work.budget);
    if (!normalized) return std::nullopt;
    entry = *normalized;
  }
  work.pivots.push_back(static_cast<long long>(column));
  work.pivot_numerators.push_back(pivot.num);
  for (std::size_t row = 0; row < work.rows.size(); ++row) {
    if (row == pivot_row) continue;
    auto cleared = sld05_clear_row(work.rows[row], source, column, work.budget);
    if (!cleared) return std::nullopt;
    work.rows[row] = std::move(*cleared);
  }
  return work;
}

/**
 * @details Executa Gauss-Jordan sobre formas racionais até a RREF.
 * @return Forma reduzida, ou nullopt se uma operação canônica falhar.
 */
std::optional<ParametricRref> sld05_rref(ParametricRref work) {
  if (work.rows.empty()) return work;
  const std::size_t columns = work.rows[0].size();
  std::size_t pivot_row = 0;
  for (std::size_t column = 0; column < columns && pivot_row < work.rows.size(); ++column) {
    long long pivot = -1;
    for (std::size_t row = pivot_row; row < work.rows.size(); ++row)
      if (!canon_rat_form_is_zero(work.rows[row][column])) { pivot = static_cast<long long>(row); break; }
    if (pivot < 0) continue;   // coluna livre: nenhum witness formal de nonzero abaixo
    if (static_cast<std::size_t>(pivot) != pivot_row)
      std::swap(work.rows[pivot_row], work.rows[static_cast<std::size_t>(pivot)]);
    auto stepped = sld05_pivot_step(std::move(work), column, pivot_row);
    if (!stepped) return std::nullopt;
    work = std::move(*stepped);
    ++pivot_row;
  }
  return work;
}

/**
 * @details Renderiza uma forma racional como Expression.
 * @return 0 se zero, 1 se num = den, senão num/den; nullopt se o render falhar.
 */
std::optional<Expression> sld05_render_form(const CanonRatForm& form, const CanonAtoms& atoms) {
  if (canon_rat_form_is_zero(form)) return number(0);
  if (canon_is_zero(canon_poly_sub(form.num, form.den))) return number(1);   // x/x vale 1
  const auto numerator = canon_render(form.num, atoms, CanonRenderOrder::DegreeDesc);
  const auto denominator = canon_render(form.den, atoms, CanonRenderOrder::DegreeDesc);
  if (!numerator || !denominator) return std::nullopt;
  return *numerator / *denominator;
}

/**
 * @details Acrescenta um fato Nonzero(render(numerador)) à condição acumulada.
 * @return Condição atualizada, ou nullopt se o render falhar.
 */
std::optional<Expression> append_nonzero_fact(const Expression& combined, const CanonPoly& numerator,
                                              const CanonAtoms& atoms) {
  const auto subject = canon_render(numerator, atoms, CanonRenderOrder::DegreeDesc);
  if (!subject) return std::nullopt;
  const auto fact = cond_not_equal(*subject, number(0));
  return combined.is_null() ? fact : cond_and({combined, fact});
}

/**
 * @details Junta fatos Nonzero de numeradores simbólicos em uma condição única.
 * @return Condição conjunta, ou nullopt se o render falhar.
 * @note Pivôs constantes não geram fato.
 */
std::optional<Expression> mat04_join_nonzero(const std::vector<CanonPoly>& numerators,
                                             const CanonAtoms& atoms) {
  Expression combined;
  for (const CanonPoly& numerator : numerators) {
    bool has_symbol_content = false;
    for (const auto& term : numerator)
      if (!term.first.empty()) has_symbol_content = true;
    if (!has_symbol_content) continue;
    auto next = append_nonzero_fact(combined, numerator, atoms);
    if (!next) return std::nullopt;
    combined = std::move(*next);
  }
  return combined;
}

/**
 * @details Coleta as condições Nonzero dos numeradores de pivô.
 * @return Condição conjunta, ou nullopt se o render falhar.
 */
std::optional<Expression> sld05_conditions(const ParametricRref& work) {
  return mat04_join_nonzero(work.pivot_numerators, work.atoms);
}

/**
 * @details Publica um RowReduceResult a partir da RREF paramétrica.
 * @return Resultado com rref, pivôs 1-based e condições, ou nullopt se o render falhar.
 */
std::optional<RowReduceResult> sld05_publish(const ParametricRref& work) {
  std::vector<Vector> rows;
  for (const SymRow& line : work.rows) {
    Vector entries;
    for (const CanonRatForm& form : line) {
      const auto rendered = sld05_render_form(form, work.atoms);
      if (!rendered) return std::nullopt;
      entries.push_back(*rendered);
    }
    rows.push_back(std::move(entries));
  }
  auto conditions = sld05_conditions(work);
  if (!conditions) return std::nullopt;
  RowReduceResult result;
  result.rref = value_of(Matrix::from_rows(rows));
  result.conditions = *conditions;
  for (const long long column : work.pivots)
    result.pivot_columns.push_back(column + 1);   // 1-based, coerente com o caminho racional
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details Reduz uma matriz paramétrica à RREF sob condições de pivô.
 * @return RowReduceResult, ou nullopt fora do domínio ou do orçamento.
 */
std::optional<RowReduceResult> parametric_row_reduce(const Matrix& matrix) {
  ParametricRref work;
  work.budget.set_limit(kSld05Limit);
  const auto rows = sld05_symbolic_rows(matrix, work);
  if (!rows) return std::nullopt;
  work.rows = std::move(*rows);
  auto reduced = sld05_rref(std::move(work));
  if (!reduced) return std::nullopt;
  return sld05_publish(*reduced);
}

/**
 * @details Canonicaliza o lado direito como polinômios.
 * @return Vetor de CanonPoly, ou nullopt se canonicalização falhar.
 */
std::optional<std::vector<CanonPoly>> sld05_sides(const Vector& rhs, Mat03Canon& canon) {
  std::vector<CanonPoly> sides;
  for (const Expression& entry : rhs) {
    const auto poly = canon_polynomial(entry, Assumptions{}, canon.budget, &canon.atoms);
    if (!poly) return std::nullopt;
    sides.push_back(std::move(*poly));
  }
  return sides;
}

/**
 * @details Calcula a solução por Cramer (det com coluna trocada por b dividido por det(A)).
 * @return Vetor, ou nullopt se determinante ou render falhar.
 */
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

/**
 * @details Prova que A·x − b == 0 entrada a entrada como função racional.
 * @return true se todas as entradas provam zero.
 */
bool sld05_solution_proven(const Matrix& matrix, const Vector& particular, const Vector& rhs,
                           CanonBudget& budget) {
  // Candidato é coluna n×1 (n = colunas de A), não m×1: no quadrado coincidem, mas o
  // retangular (A.14) indexaria candidates fora de bounds se usasse rhs.size().
  if (particular.size() != static_cast<std::size_t>(matrix.cols()) ||
      rhs.size() != static_cast<std::size_t>(matrix.rows()))
    return false;
  std::vector<Vector> column(particular.size(), Vector(1));
  for (std::size_t row = 0; row < particular.size(); ++row) column[row][0] = particular[row];
  const Matrix candidates = value_of(Matrix::from_rows(column));
  for (std::size_t row = 0; row < rhs.size(); ++row) {
    const Expression product =
        mat03_product_entry(matrix, candidates, static_cast<long long>(row), 0);
    if (!canon_rat_functions_equal(product, rhs[row], Assumptions{}, budget)) return false;
  }
  return true;
}

// --- MAT-04: decisão PLENA sobre o corpo K = Frac(Q(S)) de funções racionais ------------------
// CRITÉRIO (por que é prova e não heurística): as entradas vivem no CORPO DE FUNÇÕES RACIONAIS
// sobre os símbolos livres; a eliminação de Gauss-Jordan computa a RREF canônica de K e o teste de
// zero FORMAL (canon_rat_form_is_zero sobre par num/den) é um teste de IDENTIDADE POLINOMIAL —
// decidível por canonicalização exata, sem nenhuma ordem/módulo entre símbolos. Cada bifurcação
// da eliminação (qual coluna pivoteja, se surge linha 0 = nonzero) coincide com a verdade no corpo,
// e cada denominador introduzido vira condição publicada Nonzero(numerador). Nenhum palpite de
// escolha existe no caminho: ausência estruturada ocorre só fora do domínio (forma opaca, orçamento,
// dimensão além do teto documentado).

/**
 * @details Converte uma entrada polynomializável em forma racional canônica.
 * @return Forma, ou nullopt se não polynomializável.
 */
std::optional<CanonRatForm> mat04_cell(const Expression& entry, ParametricRref& work) {
  const auto poly = canon_polynomial(entry, Assumptions{}, work.budget, &work.atoms);
  if (!poly) return std::nullopt;
  return canon_rat_form_from_poly(*poly);
}

/**
 * @details Reduz a matriz aumentada [A|b] à RREF sobre funções racionais.
 * @return Forma reduzida, ou nullopt fora do domínio ou do orçamento.
 */
std::optional<ParametricRref> mat04_augmented_rref(const Matrix& matrix, const Vector& rhs) {
  ParametricRref work;
  work.budget.set_limit(kSld05Limit);
  for (long long row = 1; row <= matrix.rows(); ++row) {
    SymRow line;
    for (long long column = 1; column <= matrix.cols(); ++column) {
      const auto cell = mat04_cell(value_of(matrix.at(row, column)), work);
      if (!cell) return std::nullopt;
      line.push_back(*cell);
    }
    const auto side = mat04_cell(rhs[static_cast<std::size_t>(row - 1)], work);
    if (!side) return std::nullopt;
    line.push_back(*side);
    work.rows.push_back(std::move(line));
  }
  return sld05_rref(std::move(work));
}

/**
 * @details Lê a solução particular da RREF (pivôs com valor, livres zero).
 * @return Vetor, ou nullopt se o render falhar.
 */
std::optional<Vector> mat04_particular(const ParametricRref& work, std::size_t cols) {
  Vector values(cols, number(0));
  for (std::size_t pivot_index = 0; pivot_index < work.pivots.size(); ++pivot_index) {
    const auto rendered = sld05_render_form(work.rows[pivot_index][cols], work.atoms);
    if (!rendered) return std::nullopt;
    values[static_cast<std::size_t>(work.pivots[pivot_index])] = *rendered;
  }
  return values;
}

/**
 * @details Monta a base do núcleo a partir das colunas livres da RREF.
 * @return Base, ou nullopt se o render falhar.
 */
std::optional<std::vector<Vector>> mat04_nullspace(const ParametricRref& work, std::size_t cols) {
  std::vector<bool> is_pivot(cols, false);
  for (const long long column : work.pivots) is_pivot[static_cast<std::size_t>(column)] = true;
  std::vector<Vector> basis;
  for (std::size_t free_column = 0; free_column < cols; ++free_column) {
    if (is_pivot[free_column]) continue;
    Vector vector(cols, number(0));
    vector[free_column] = number(1);
    for (std::size_t pivot_index = 0; pivot_index < work.pivots.size(); ++pivot_index) {
      const CanonPoly negated = mat03_negated(work.rows[pivot_index][free_column].num);
      CanonRatForm flipped{negated, work.rows[pivot_index][free_column].den};
      const auto rendered = sld05_render_form(flipped, work.atoms);
      if (!rendered) return std::nullopt;
      vector[static_cast<std::size_t>(work.pivots[pivot_index])] = *rendered;
    }
    basis.push_back(std::move(vector));
  }
  return basis;
}

/**
 * @details Decide posto, consistência e família geral por RREF aumentada no corpo de funções racionais.
 * @return LinearSolution provada, ou nullopt fora do domínio ou sem prova.
 * @note Pivô na coluna de b prova inconsistência.
 */
std::optional<LinearSolution> mat04_degenerate_verdict(const Matrix& matrix, const Vector& rhs) {
  auto reduced = mat04_augmented_rref(matrix, rhs);
  if (!reduced) return std::nullopt;
  const std::size_t cols = static_cast<std::size_t>(matrix.cols());
  auto conditions = sld05_conditions(*reduced);
  if (!conditions) return std::nullopt;
  bool rhs_pivoted = false;
  LinearSolution solution;
  solution.conditions = *conditions;
  for (const long long column : reduced->pivots) {
    if (column >= static_cast<long long>(cols)) rhs_pivoted = true;
    else ++solution.rank;
  }
  if (rhs_pivoted) {
    solution.consistency = Consistency::Inconsistent;   // linha 0 = nonzero: PROVA pela eliminação
    solution.failure = FailureKind::None;
    return solution;
  }
  CanonBudget budget{kSld05Limit};
  const auto particular = mat04_particular(*reduced, cols);
  const auto basis = mat04_nullspace(*reduced, cols);
  if (!particular || !basis) return std::nullopt;
  const Vector zeros(static_cast<std::size_t>(matrix.rows()), number(0));  // A·v tem m entradas
  for (const Vector& vector : *basis)
    if (!sld05_solution_proven(matrix, vector, zeros, budget)) return std::nullopt;
  if (!sld05_solution_proven(matrix, *particular, rhs, budget)) return std::nullopt;
  solution.particular = std::move(*particular);
  solution.null_space = std::move(*basis);
  solution.consistency = Consistency::Consistent;
  solution.failure = FailureKind::None;
  return solution;
}

/**
 * @details Renderiza uma forma.
 * @return Expressão renderizada, ou nullopt se o render falhar.
 */
std::optional<Expression> assign_rendered(const CanonRatForm& form, const ParametricRref& work) {
  return sld05_render_form(form, work.atoms);
}

struct LuRowLines {
  Vector lower;
  Vector upper;
};

/**
 * @details Renderiza uma linha de L e U.
 * @return Linhas renderizadas, ou nullopt se algum render falhar.
 * @note A diagonal de L é 1; U usa as linhas reduzidas.
 */
std::optional<LuRowLines> mat04_render_lu_row(
    const ParametricRref& work,
    const std::vector<std::vector<CanonRatForm>>& multipliers, std::size_t row, std::size_t n) {
  LuRowLines lines;
  lines.lower.assign(n, number(0));
  lines.upper.assign(n, number(0));
  lines.lower[row] = number(1);
  for (std::size_t column = 0; column < row; ++column) {
    const auto rendered = assign_rendered(multipliers[row][column], work);
    if (!rendered) return std::nullopt;
    lines.lower[column] = *rendered;
  }
  for (std::size_t column = row; column < n; ++column) {
    const auto rendered = assign_rendered(work.rows[row][column], work);
    if (!rendered) return std::nullopt;
    lines.upper[column] = *rendered;
  }
  return lines;
}

struct LuRows {
  std::vector<Vector> lower;
  std::vector<Vector> upper;
};

/**
 * @details Renderiza todas as linhas de L e U.
 * @return Linhas renderizadas, ou nullopt se alguma linha falhar.
 */
std::optional<LuRows> mat04_render_lu(const ParametricRref& work,
                                      const std::vector<std::vector<CanonRatForm>>& multipliers,
                                      long long n) {
  LuRows rows;
  for (long long row = 0; row < n; ++row) {
    const auto line = mat04_render_lu_row(work, multipliers, static_cast<std::size_t>(row),
                                          static_cast<std::size_t>(n));
    if (!line) return std::nullopt;
    rows.lower.push_back(std::move(line->lower));
    rows.upper.push_back(std::move(line->upper));
  }
  return rows;
}

/**
 * @details Prova que L·U == A entrada a entrada como função racional.
 * @return true se todas as entradas provam igualdade.
 */
bool mat04_lu_proven(const Matrix& matrix, const LUFactors& factors, CanonBudget& budget) {
  for (long long row = 1; row <= matrix.rows(); ++row)
    for (long long column = 1; column <= matrix.cols(); ++column) {
      std::vector<Vector> u_column;
      for (long long source_row = 1; source_row <= matrix.rows(); ++source_row)
        u_column.push_back(Vector{value_of(factors.upper.at(source_row, column))});   // MATRIZ COLUNA n×1
      const Expression product =
          mat03_product_entry(factors.lower, value_of(Matrix::from_rows(u_column)), row - 1, 0);
      if (!canon_rat_functions_equal(product, value_of(matrix.at(row, column)), Assumptions{}, budget))
        return false;
    }
  return true;
}

/**
 * @details Publica LUFactors com condições e prova L·U == A.
 * @return Fatores, ou nullopt se condições, render ou prova falharem.
 */
std::optional<LUFactors> mat04_publish_lu(const Matrix& matrix, const ParametricRref& work,
                                          const std::vector<CanonPoly>& conditions_material,
                                          const std::vector<std::vector<CanonRatForm>>& multipliers,
                                          long long n) {
  const auto conditions = mat04_join_nonzero(conditions_material, work.atoms);
  if (!conditions) return std::nullopt;
  const auto rendered = mat04_render_lu(work, multipliers, n);
  if (!rendered) return std::nullopt;
  LUFactors factors;
  factors.lower = value_of(Matrix::from_rows(std::move(rendered->lower)));
  factors.upper = value_of(Matrix::from_rows(std::move(rendered->upper)));
  for (long long index = 1; index <= n; ++index) factors.permutation.push_back(index);
  factors.conditions = *conditions;
  CanonBudget proof_budget{kSld05Limit};   // oracle consome orcamento mutavel
  if (!mat04_lu_proven(matrix, factors, proof_budget)) return std::nullopt;
  factors.status = FactorizationStatus::Factored;
  factors.failure = FailureKind::None;
  return factors;
}

struct DoolittleSweep {
  ParametricRref work;
  std::vector<CanonPoly> conditions_material;
  std::vector<std::vector<CanonRatForm>> multipliers;
};

/**
 * @details Executa Doolittle sem permutação registrando multiplicadores e condições.
 * @return Estado atualizado com multiplicadores e condições, ou nullopt se pivô diagonal zero
 *         ou operação canônica falhar.
 */
std::optional<DoolittleSweep> mat04_doolittle_sweep(ParametricRref work, long long n) {
  DoolittleSweep sweep;
  sweep.multipliers.resize(static_cast<std::size_t>(n));
  for (long long index = 0; index < n; ++index) {
    const auto i = static_cast<std::size_t>(index);
    const CanonRatForm pivot = work.rows[i][i];
    if (canon_rat_form_is_zero(pivot)) return std::nullopt;   // troca exigiria ordem por modulo: ausencia
    sweep.conditions_material.push_back(pivot.num);
    for (long long below = index + 1; below < n; ++below) {
      const auto j = static_cast<std::size_t>(below);
      auto factor = canon_rat_form_quotient(work.rows[j][i], pivot, work.budget);
      if (!factor) return std::nullopt;
      sweep.multipliers[j].push_back(*factor);
      for (std::size_t column = i; column < work.rows[i].size(); ++column) {
        auto product = canon_rat_form_product(*factor, work.rows[i][column], work.budget);
        if (!product) return std::nullopt;
        auto cleared = canon_rat_form_difference(work.rows[j][column], *product, work.budget);
        if (!cleared) return std::nullopt;
        work.rows[j][column] = *cleared;
      }
    }
  }
  sweep.work = std::move(work);
  return sweep;
}

/**
 * @details Fatora uma matriz paramétrica por Doolittle sem permutação.
 * @return LUFactors sob condições, ou nullopt fora do domínio, teto (ordem <= 3) ou pivô zero.
 * @note Troca exigiria ordem por módulo, indecidível.
 */
std::optional<LUFactors> parametric_lu_factor(const Matrix& matrix) {
  const long long n = matrix.rows();
  if (n > kMat03MaxDim) return std::nullopt;   // teto declarado no espirito MAT-03 (custo vs flash)
  ParametricRref work;
  work.budget.set_limit(kSld05Limit);
  work.rows.resize(static_cast<std::size_t>(n));
  for (long long row = 0; row < n; ++row)
    for (long long column = 0; column < n; ++column) {
      const auto cell = mat04_cell(value_of(matrix.at(row + 1, column + 1)), work);
      if (!cell) return std::nullopt;
      work.rows[static_cast<std::size_t>(row)].push_back(*cell);
    }
  const auto swept = mat04_doolittle_sweep(std::move(work), n);
  if (!swept) return std::nullopt;
  return mat04_publish_lu(matrix, swept->work, swept->conditions_material, swept->multipliers, n);
}

/**
 * @details Resolve um sistema quadrado paramétrico por Cramer ou veredito degenerado.
 * @return LinearSolution, ou nullopt se retangular ou sem prova.
 * @note Determinante identicamente zero vai ao veredito degenerado.
 */
std::optional<LinearSolution> parametric_linear_system(const Matrix& matrix, const Vector& rhs) {
  if (matrix.rows() != matrix.cols()) return std::nullopt;   // retangular: fronteira pendente de arbitragem
  auto canon = mat03_canonicalize(matrix);
  // MAT-04: entradas COMPOSTAS (2a, a+b...) fora do literal estreito caem no caminho pleno —
  // a RREF aumentada permissiva decide posto/consistência/família sem precisar do det de Cramer.
  if (!canon) return mat04_degenerate_verdict(matrix, rhs);
  canon->budget.set_limit(kSld05Limit);   // Cramer + prova precisam de headroom alem da inversao pura
  const auto sides = sld05_sides(rhs, *canon);
  if (!sides) return mat04_degenerate_verdict(matrix, rhs);
  const auto determinant = mat03_det(canon->cells, canon->budget);
  if (!determinant) return std::nullopt;
  // MAT-04: det == 0 deixa de ser ausencia — posto/consistencia/familia geral saem PROVADOS pela
  // RREF no corpo (linha 0 = nonzero prova inconsistencia; pivôs faltantes gavam bases do nucleo).
  if (canon_is_zero(*determinant)) return mat04_degenerate_verdict(matrix, rhs);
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

ZeroKind default_zero_test(const Expression& value) {
  // Só literal decide. Símbolo exige prova, e prova vive em equivalent() — que hoje é igualdade
  // estrutural, logo devolve Unknown em vez de afirmar nonzero.
  const auto rational = detail::try_rational_entry(value);
  if (!rational) return ZeroKind::Unknown;
  return rational->is_zero() ? ZeroKind::Zero : ZeroKind::NonZero;
}

// S-11: `options` é lido, não aceito-e-ignorado. Os tetos internos de
// CanonBudget (4096/8192/65536) continuam sendo tetos de OPERAÇÃO do
// kernel; o portão abaixo impõe o orçamento PÚBLICO de entrada antes de
// qualquer trabalho: `limits.max_nodes` conta entradas (matriz + rhs)
// e `limits.iterations` conta passos de pivô (<= linhas). Zero desliga o
// teto correspondente (convenção de ResourceLimits: zero = sem teto).
// `zero_test` é consultado nos LITERais racionais — o único domínio onde
// a eliminação racional decide pivôs — e uma resposta que contradiz a
// prova exata de zero/não-zero recusa NotProven em vez de ser silenciosamente
// substituída pela prova exata. Entradas não literais não são decididas
// aqui: o caminho paramétrico prova zero por identidade polinomial e
// publica as condições.
namespace {

LinearSolution refused_linear(FailureKind kind) {
  LinearSolution refused;
  refused.failure = kind;
  return refused;
}

LUFactors refused_lu(FailureKind kind, FactorizationStatus status) {
  LUFactors refused;
  refused.status = status;
  refused.failure = kind;
  return refused;
}

RowReduceResult refused_row_reduce(FailureKind kind) {
  RowReduceResult refused;
  refused.failure = kind;
  return refused;
}

RectangularLinearSolution refused_rectangular(FailureKind kind) {
  RectangularLinearSolution refused;
  refused.failure = kind;
  return refused;
}

InverseResult refused_inverse(FailureKind kind) {
  InverseResult refused;
  refused.failure = kind;
  return refused;
}

DetResult refused_det(FailureKind kind) {
  DetResult refused;
  refused.failure = kind;
  return refused;
}

bool options_exceeds_entry_budget(const Matrix& matrix, const LinalgOptions& options,
                                  std::size_t extra_entries) {
  if (options.limits.max_nodes != 0) {
    const std::size_t entries = static_cast<std::size_t>(matrix.rows()) *
                                static_cast<std::size_t>(matrix.cols()) + extra_entries;
    if (options.limits.exceeds(entries)) return true;
  }
  if (options.limits.iterations > 0 && matrix.rows() > options.limits.iterations) return true;
  return false;
}

bool zero_test_disagrees_on_literals(const Matrix& matrix, const LinalgOptions& options,
                                     const Vector* rhs) {
  if (!options.zero_test) return true;   // teste vazio não decide nada: sem prova
  const auto consult = [&](const Expression& entry) {
    const auto rational = detail::try_rational_entry(entry);
    if (!rational) return false;   // não-literal: sem decisão nesta camada
    const ZeroKind exact = rational->is_zero() ? ZeroKind::Zero : ZeroKind::NonZero;
    return options.zero_test(entry) != exact;
  };
  for (const Vector& line : matrix.rows_data())
    for (const Expression& entry : line)
      if (consult(entry)) return true;
  if (rhs)
    for (const Expression& entry : *rhs)
      if (consult(entry)) return true;
  return false;
}

// Portão S-11 comum: BudgetExhausted (teto) precede NotProven (zero_test).
// Retorna o kind de recusa, ou std::nullopt quando os options aceitam o trabalho.
std::optional<FailureKind> options_refusal(const Matrix& matrix, const LinalgOptions& options,
                                           const Vector* rhs) {
  if (options_exceeds_entry_budget(matrix, options, rhs ? rhs->size() : std::size_t{0}))
    return FailureKind::BudgetExhausted;
  if (zero_test_disagrees_on_literals(matrix, options, rhs)) return FailureKind::NotProven;
  return std::nullopt;
}

}  // namespace

LinearSolution linear_solve(const Matrix& matrix, const Vector& rhs, const LinalgOptions& options) {
// REVIEW(defect)[confirmed]: linear_solve on a 3x2 symbolic matrix with rhs size 2 (== cols, != rows) -> NotProven via parametric path, while the rational version returns InvalidArgument; expected InvalidArgument for rhs length != rows in both cases.
  if (static_cast<long long>(rhs.size()) != matrix.cols())
    return refused_linear(FailureKind::InvalidArgument);
  if (const auto refusal = options_refusal(matrix, options, &rhs)) return refused_linear(*refusal);
  const auto coefficients = detail::try_rational_grid(matrix);
  const auto values = detail::try_rational_vector(rhs);
  if (!coefficients || !values)
    // SLD-05: condicional ou ausência. O fallback paramétrico foi tentado e não
    // provou: NotProven (S-11), nunca o default neutro (None) de LinearSolution{}.
    return parametric_linear_system(matrix, rhs).value_or(refused_linear(FailureKind::NotProven));
  // BUG-12 (LIN-RECT-UB): só o caminho QUADRADO alcança rat_gauss_solve/back_substitute — com
  // m≠n rhs[row] indexaria fora de bounds. Portão no mesmo padrão de require_square de lu_factor;
  // retangular SIMBÓLICO segue a ausência anterior de parametric_linear_system (não-regressão).
  // A.14 (L-LIN-RECT, opção A): a variante ACCEPT vive na face aditiva
  // linear_solve_rectangular (rhs tamanho m, gate de linhas), sem mudar este caminho.
  if (!require_square(matrix)) return refused_linear(FailureKind::InvalidArgument);
  const detail::ExactGauss gauss = detail::rat_gauss_solve(*coefficients, *values);
  TRACE_STEP("linalg/gauss_verdict", to_expression(matrix),
             gauss.consistent ? rational_list(gauss.particular) : Expression(),
             std::string("posto=") + std::to_string(gauss.rank) +
                 (gauss.consistent ? ", consistente (particular publicada)"
                                   : ", INCONSISTENTE (sem solucao)") +
                 ", nucleo=" + std::to_string(gauss.null_space.size()) + " vetores");
  return gauss_solution(gauss);
}

bool RectangularLinearSolution::unique() const {
  // Mesmo critério de LinearSolution::unique: sem cálculo concluído ou sob condição,
  // não há unicidade incondicional a alegar.
  return failure == FailureKind::None && consistency == Consistency::Consistent &&
         null_space.empty() && conditions.is_null();
}

RectangularLinearSolution linear_solve_rectangular(const Matrix& matrix, const Vector& rhs,
                                                   const LinalgOptions& options) {
  // Gate de LINHAS (não de colunas, como no caminho quadrado): rhs[row] só é seguro
  // quando len(rhs) == rows. Matriz vazia também é recusa nomeada, nunca grade vazia.
  if (matrix.rows() <= 0 || matrix.cols() <= 0 ||
      static_cast<long long>(rhs.size()) != matrix.rows())
    return refused_rectangular(FailureKind::InvalidArgument);
  if (const auto refusal = options_refusal(matrix, options, &rhs)) return refused_rectangular(*refusal);
  // A eliminação que testa a consistência já fornece particular e núcleo: rat_gauss_solve
  // monta [A|b] linha a linha (m linhas) e reduz a RREF — nenhum índice por coluna é
  // assumido quadrado. Entradas não racionais caem na RREF paramétrica (MAT-04), que
  // prova A·x_p = b e A·N = 0 antes de publicar.
  LinearSolution solved;
  const auto coefficients = detail::try_rational_grid(matrix);
  const auto values = detail::try_rational_vector(rhs);
  if (coefficients && values) {
    solved = gauss_solution(detail::rat_gauss_solve(*coefficients, *values));
  } else if (const auto symbolic = mat04_degenerate_verdict(matrix, rhs)) {
    solved = *symbolic;
  } else {
    // Veredito paramétrico tentado e sem prova: NotProven (S-11), não NotSupported.
    return refused_rectangular(FailureKind::NotProven);
  }
  RectangularLinearSolution result;
  result.particular = std::move(solved.particular);
  result.null_space = std::move(solved.null_space);
  result.rank = solved.rank;
  result.consistency = solved.consistency;
  result.conditions = std::move(solved.conditions);
  result.failure = solved.failure;
  return result;
}

LeastSquaresResult least_squares(const Matrix& design, const Vector& y,
                                  const LinalgOptions& options) {
  LeastSquaresResult result;
  if (static_cast<long long>(y.size()) != design.rows()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::DesignRowLengthMismatch;
    return result;
  }
  if (design.rows() == 0 || design.cols() == 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::EmptyDesign;
    return result;
  }
  const auto normal_matrix = matmul(design.transpose(), design);
  if (!ok(normal_matrix)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::NormalMatrixFailed;
    return result;
  }
  const auto normal_rhs = matvec(design.transpose(), y);
  if (!ok(normal_rhs)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::NormalRhsFailed;
    return result;
  }
  result.normal = linear_solve(value_of(normal_matrix), value_of(normal_rhs), options);
  if (result.normal.failed()) {
    result.failure = result.normal.failure;
    result.reason = FailureDetail::NormalEquationsFailed;
    return result;
  }
  if (result.normal.consistency == Consistency::Inconsistent) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::NormalEquationsInconsistent;
    return result;
  }
  result.coefficients = result.normal.particular;
  const auto fitted = matvec(design, result.coefficients);
  if (!ok(fitted)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ResidualFailed;
    return result;
  }
  result.residual.reserve(y.size());
  for (std::size_t row = 0; row < y.size(); ++row)
    result.residual.push_back(y[row] - value_of(fitted)[row]);
  result.failure = FailureKind::None;
  return result;
}

bool LinearSolution::unique() const {
  // F8: sem calculo concluido (failure!=None ou consistencia nao provada) nao ha unicidade a
  // alegar — um solution-set default com null_space vazio signfica "nada foi resolvido".
  // SLD-05: solucao PUBLICADA SOB CONDICAO não alega unicidade incondicional — vale apenas no
  // dominio onde conditions se sustentam (mesmo espirito de ConditionallyInvertible em MAT-03).
  return failure == FailureKind::None && consistency == Consistency::Consistent &&
         null_space.empty() && conditions.is_null();
}

RowReduceResult row_reduce(const Matrix& matrix, const LinalgOptions& options) {
  if (const auto refusal = options_refusal(matrix, options, nullptr)) return refused_row_reduce(*refusal);
  RowReduceResult result;
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid)
    // SLD-05: eliminacao sob condicao, senao ausencia. Fallback tentado sem prova: NotProven.
    return parametric_row_reduce(matrix).value_or(refused_row_reduce(FailureKind::NotProven));
  const detail::RrefResult reduced = detail::rat_rref(*grid);
  result.rref = detail::grid_to_matrix(reduced.reduced);
  for (const long long column : reduced.pivots)
    result.pivot_columns.push_back(column + 1);   // 1-based, coerente com Index e Matrix::at
  result.failure = FailureKind::None;
  return result;
}

LUFactors lu_factor(const Matrix& matrix, const LinalgOptions& options) {
  if (!require_square(matrix)) return refused_lu(FailureKind::InvalidArgument, FactorizationStatus::Undecided);
  if (const auto refusal = options_refusal(matrix, options, nullptr)) return refused_lu(*refusal, FactorizationStatus::Undecided);
  LUFactors factors;
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) {
    // MAT-04: Doolittle condicional quando o pivô diagonal é decidível; troca de linhas exigiria
    // ordem por módulo entre símbolos => permanece ausência honesta nesses casos.
    if (const auto symbolic = parametric_lu_factor(matrix)) return *symbolic;
    // Entrada simbólica: pivô indecidível aqui — caminho tentado sem prova (NotProven).
    return refused_lu(FailureKind::NotProven, FactorizationStatus::Undecided);
  }
  const LuWork work = lu_decompose(*grid);
  if (!work.ok) {
    // Coluna inteira zero após pivoteamento: singularidade PROVADA (det = 0), não
    // argumento inválido (S-11). Status tipado + FailureKind tipado.
    return refused_lu(FailureKind::SingularityEncountered, FactorizationStatus::Singular);
  }
  factors.lower = detail::grid_to_matrix(lower_triangle_of(work.factored));
  factors.upper = detail::grid_to_matrix(upper_triangle_of(work.factored));
  for (const long long original : work.permutation)
    factors.permutation.push_back(original + 1);   // 1-based, como Index
  factors.status = FactorizationStatus::Factored;
  factors.failure = FailureKind::None;
  return factors;
}

LinearSolution lu_solve(const LUFactors& factors, const Vector& rhs) {
  // Propaga a recusa tipada apenas de uma fatoração DECIDIDA (status !=
  // Undecided, ex.: Singular). Um LUFactors default (Undecided + failure None,
  // default neutro §33) nunca passou por lu_factor: é fatoração incompleta e
  // cai no NotProven do guarda de `upper` vazia abaixo.
// REVIEW(defect)[confirmed]: lu_solve on lu_factor refusals (status Undecided with failure set, e.g. InvalidArgument/BudgetExhausted) -> propagation is skipped and the refusal is masked as NotProven, or ignored if upper is non-empty; expected the original FailureKind propagated whenever failure != None.
  if (factors.failure != FailureKind::None && factors.status != FactorizationStatus::Undecided)
    return refused_linear(factors.failure);   // propaga a recusa tipada da fatoração (ex.: singular)
  if (factors.upper.empty() ||
      static_cast<long long>(factors.permutation.size()) != factors.upper.rows())
    return refused_linear(FailureKind::NotProven);   // fatoração incompleta: sem prova (S-11)
  const auto values = detail::try_rational_vector(rhs);
  if (!values || static_cast<long long>(values->size()) != factors.upper.rows())
    return refused_linear(FailureKind::InvalidArgument);
  RatVec permuted(values->size());
  for (std::size_t index = 0; index < values->size(); ++index) {
    const long long permuted_index = factors.permutation[index] - 1;   // 1-based -> 0-based
    if (permuted_index < 0 || permuted_index >= static_cast<long long>(values->size()))
      return refused_linear(FailureKind::InvalidArgument);
    permuted[index] = (*values)[static_cast<std::size_t>(permuted_index)];
  }
  const auto lower = detail::try_rational_grid(factors.lower);
  const auto upper = detail::try_rational_grid(factors.upper);
  if (!lower || !upper) return refused_linear(FailureKind::NotProven);   // fatores não racionais: sem prova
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
// REVIEW(defect)[confirmed]: coefficient_arrays({}, {x}) -> extract_linear_system builds from no rows and returns a 0x0 matrix with empty rhs; expected a 0x1 matrix (rows=0, cols=unknowns) with empty rhs.
  return extract_linear_system(equations, keys, budget);
}

InverseResult inverse(const Matrix& matrix, const LinalgOptions& options) {
  if (!require_square(matrix)) return refused_inverse(FailureKind::InvalidArgument);
  if (const auto refusal = options_refusal(matrix, options, nullptr)) return refused_inverse(*refusal);
  const auto grid = detail::try_rational_grid(matrix);
  if (grid) return rational_inverse(*grid);
  // MAT-03 [DEC-05/OPCAO_C fase 2]: entradas Racional|Symbol podem publicar a inversao
  // FORMAL sob a condicao det != 0 (prova A·A^-1 = I ja embutida). Sem prova: ausência.
  // Caminho tentado sem prova: NotProven (S-11), nunca o default neutro (None).
  return parametric_inverse(matrix).value_or(refused_inverse(FailureKind::NotProven));
}

/**
 * @details Calcula o determinante simbólico por cofatores sobre CanonPoly.
 * @return Determinante, ou nullopt se ordem fora de 1..kMat03MaxDim ou entrada não polynomializável.
 * @note Átomos opacos (sin(x)) são sound como variáveis; potências de expoente racional
 * não inteiro (sqrt(x), x^(-1)) entram como átomos opacos via radical_powers_as_atoms.
 */
std::optional<Expression> symbolic_determinant(const Matrix& matrix) {
  const long long n = matrix.rows();
  if (n < 1 || n > kMat03MaxDim) return std::nullopt;
  Mat03Canon canon;
  canon.budget.set_limit(kSld05Limit);
  for (long long row = 0; row < n; ++row) {
    std::vector<CanonPoly> line;
    for (long long column = 0; column < n; ++column) {
      auto cell = canon_polynomial(value_of(matrix.at(row + 1, column + 1)), Assumptions{},
                                   canon.budget, &canon.atoms, true);
      if (!cell) return std::nullopt;
      line.push_back(std::move(*cell));
    }
    canon.cells.push_back(std::move(line));
  }
  const auto determinant = mat03_det(canon.cells, canon.budget);
  if (!determinant) return std::nullopt;
  return canon_render(*determinant, canon.atoms, CanonRenderOrder::DegreeDesc);
}

DetResult determinant(const Matrix& matrix, const LinalgOptions& options) {
  if (!require_square(matrix)) return refused_det(FailureKind::InvalidArgument);
  if (const auto refusal = options_refusal(matrix, options, nullptr)) return refused_det(*refusal);
  DetResult result;
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) {
    // [ROAD-007] fora de Q-aritmética: tenta a rota canonica polynomial (simbolos/atomos opacos).
    const auto symbolic = symbolic_determinant(matrix);
    if (symbolic && !symbolic->is_null()) {
      TRACE_STEP("linalg/det_symbolic", to_expression(matrix), internal::trace_expression(*symbolic),
                 "determinante por cofatores sobre CanonPoly (mat03_det); atomes opacos sao sound");
      result.value = *symbolic;
      result.failure = FailureKind::None;
      return result;
    }
    // Rota canônica tentada sem valor: sem prova (S-11), não "não implementado".
    return refused_det(FailureKind::NotProven);
  }
  const auto value = detail::rat_determinant(*grid);
  if (!value) {
    // Grade não-quadrada (invariante quebrada a montante): Bareiss não provou
    // valor — NotProven, nunca InvalidArgument (S-11). Singular retorna 0 acima.
    return refused_det(FailureKind::NotProven);
  }
  TRACE_STEP("linalg/bareiss_determinant", to_expression(matrix), internal::trace_expression(*value),
             "determinante por Bareiss com escala pelo MMC dos denominadores (sem fracao intermediaria)");
  result.value = canon_rat_expr(*value);
  result.failure = FailureKind::None;
  return result;
}

// --- Subespaços e completos do módulo (rank/permanente/adjudante/nullspace) ---

Result<long long> rank(const Matrix& matrix, const LinalgOptions& options) {
  const RowReduceResult reduced = row_reduce(matrix, options);
  if (reduced.failed())
    return Error{reduced.failure, FailureDetail::RankReducaoNaoDecidivelParaEstaMatriz};
  return static_cast<long long>(reduced.pivot_columns.size());
}

Result<Matrix> minor(const Matrix& matrix, long long row, long long column) {
  if (matrix.empty() || row < 1 || row > matrix.rows() || column < 1 || column > matrix.cols())
    return Error{FailureKind::InvalidArgument, FailureDetail::MinorIndiceForaDoIntervalo1Based};
  std::vector<Vector> kept;
  for (long long r = 1; r <= matrix.rows(); ++r) {
    if (r == row) continue;
    Vector line;
    for (long long c = 1; c <= matrix.cols(); ++c) {
      if (c == column) continue;
// REVIEW(defect)[confirmed]: minor on a matrix storing a null Expression in the kept part -> try_at returns nullopt and dereferencing it segfaults; expected an InvalidArgument/NotSupported refusal instead of undefined behaviour.
      line.push_back(*matrix.try_at(r, c));
    }
    kept.push_back(std::move(line));
  }
  if (kept.empty()) return Matrix{};  // minor de 1×1: matriz vazia (det = 1 por convenção)
  return Matrix::from_rows(kept);
}

Result<Expression> cofactor(const Matrix& matrix, long long row, long long column,
                            const LinalgOptions& options) {
  const auto sub = minor(matrix, row, column);
  if (!ok(sub)) return error_of(sub);
  DetResult det;
  if (std::get<Matrix>(sub).rows() == 0) {
    det.value = number(1);  // det da matriz vazia = 1 por convenção
    det.failure = FailureKind::None;
  } else {
    det = determinant(std::get<Matrix>(sub), options);
  }
  if (det.failed()) return Error{det.failure, FailureDetail::CofactorDeterminanteDoMenorIndisponivel};
  return ((row + column) % 2 == 0) ? det.value : negated(det.value);
}

Result<Matrix> adjugate(const Matrix& matrix, const LinalgOptions& options) {
  if (!require_square(matrix) || matrix.empty())
    return Error{FailureKind::InvalidArgument, FailureDetail::AdjugateMatrizQuadradaNaoVaziaExigida};
  if (matrix.rows() == 1) return Matrix::identity(1);  // adj([[a]]) = [[1]]
  std::vector<Vector> rows;
  for (long long r = 1; r <= matrix.rows(); ++r) {
    Vector line;
    for (long long c = 1; c <= matrix.cols(); ++c) {
      const auto entry = cofactor(matrix, c, r, options);  // transposta: cofator (c, r) na posição (r, c)
      if (!ok(entry)) return error_of(entry);
      line.push_back(std::get<Expression>(entry));
    }
    rows.push_back(std::move(line));
  }
  return Matrix::from_rows(rows);
}

Result<Expression> permanent(const Matrix& matrix) {
  if (!require_square(matrix) || matrix.empty() || matrix.rows() > 12)
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::PermanentMatrizQuadradaNaoVaziaComN12RyserON2N};
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) return Error{FailureKind::NotSupported, FailureDetail::PermanentEntradasNaoRacionais};
  const std::size_t n = static_cast<std::size_t>(matrix.rows());
  // Ryser: per(A) = (-1)^n Σ_{S⊆[n]} (-1)^{|S|} Π_i (Σ_{j∈S} a_{ij})
  Rational total(0);
  const std::size_t subsets = std::size_t{1} << n;
  for (std::size_t mask = 0; mask < subsets; ++mask) {
    Rational product(1);
    for (std::size_t i = 0; i < n; ++i) {
      Rational row_sum(0);
      for (std::size_t j = 0; j < n; ++j)
        if (mask & (std::size_t{1} << j)) row_sum = canon_rat_add(row_sum, (*grid)[i][j]);
      product = canon_rat_mul(product, row_sum);
    }
    const int bits = __builtin_popcount(static_cast<unsigned long>(mask));
    const bool sign = ((n + bits) % 2 == 0);  // (-1)^{n+|S|}
    total = canon_rat_add(total, sign ? product : canon_rat_neg(product));
  }
  return canon_rat_expr(total);
}

Result<std::vector<Vector>> nullspace(const Matrix& matrix) {
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) return Error{FailureKind::NotSupported, FailureDetail::NullspaceEntradasNaoRacionais};
  const detail::RrefResult reduced = detail::rat_rref(*grid);
  const std::size_t cols = static_cast<std::size_t>(matrix.cols());
  std::vector<char> is_pivot(cols, 0);
  for (const long long p : reduced.pivots) is_pivot[static_cast<std::size_t>(p)] = 1;
  std::vector<Vector> basis;
  for (std::size_t free_col = 0; free_col < cols; ++free_col) {
    if (is_pivot[free_col]) continue;
    Vector vec(cols, number(0));
    vec[free_col] = number(1);
    for (std::size_t row = 0; row < reduced.pivots.size(); ++row) {
      const long long pivot_col = reduced.pivots[row];
      vec[static_cast<std::size_t>(pivot_col)] = canon_rat_expr(canon_rat_neg(reduced.reduced[row][free_col]));
    }
    basis.push_back(std::move(vec));
  }
  return basis;
}

Result<std::vector<Vector>> columnspace(const Matrix& matrix) {
  const RowReduceResult reduced = row_reduce(matrix);
  if (reduced.failed())
    return Error{reduced.failure, FailureDetail::ColumnspaceReducaoNaoDecidivelParaEstaMatriz};
  std::vector<Vector> basis;
  for (const long long column : reduced.pivot_columns) {
    Vector vec;
    // REVIEW(defect)[confirmed]: columnspace on a matrix storing a null Expression in a pivot column -> try_at returns nullopt and dereferencing it is undefined behaviour; expected a refusal instead of dereferencing nullopt.
    for (long long r = 1; r <= matrix.rows(); ++r) vec.push_back(*matrix.try_at(r, column));
    basis.push_back(std::move(vec));
  }
  return basis;
}

Result<std::vector<Vector>> rowspace(const Matrix& matrix) {
  const RowReduceResult reduced = row_reduce(matrix);
  if (reduced.failed())
    return Error{reduced.failure, FailureDetail::RowspaceReducaoNaoDecidivelParaEstaMatriz};
  std::vector<Vector> basis;
  for (long long r = 1; r <= static_cast<long long>(reduced.rref.rows()); ++r) {
    const Vector& line = reduced.rref.rows_data()[static_cast<std::size_t>(r - 1)];
    bool all_zero = true;
    for (const Expression& entry : line)
      if (const auto rat = entry.try_rational(); !rat || !rat->is_zero()) { all_zero = false; break; }
    if (!all_zero) basis.push_back(line);
  }
  return basis;
}

}  // namespace symmath
