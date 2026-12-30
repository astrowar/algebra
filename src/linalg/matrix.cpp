// Matriz imutavel — implementacao. Ver include/symmath/linalg/matrix.hpp para as decisoes de design.
#include "internal/ast_args.hpp"
#include "symmath/linalg/matrix.hpp"

#include <limits>
#include <string>

#include "symmath/core/trap.hpp"
#include "symmath/linalg/solve.hpp"

#include "internal/poly_canon.hpp"   // [ROAD-002] aritmética Rational compartilhada (canon_rat_*)

namespace symmath {

namespace {

/**
 * @details Lê um racional exato de um literal Rational.
 * @return Racional, ou nullopt se não é literal Rational.
 */
std::optional<Rational> exact_rational(const Expression& expr) {
  if (!expr.is_null() && expr.type() == identity_of(NumericNodeType::Rational)) return expr.rational_value();
  return std::nullopt;
}

/**
 * @details Multiplica dois fatores com fold trivial (zero anula, um desaparece, racionais combinam).
 * @return Produto dobrado ou nó mul.
 */
Expression fold_product(const Expression& left_factor, const Expression& right_factor) {
  const auto lv = exact_rational(left_factor);
  const auto rv = exact_rational(right_factor);
  if ((lv && lv->is_zero()) || (rv && rv->is_zero())) return number(0);
  if (!lv && !rv) return make_mul({left_factor, right_factor});
  Rational coeff(1);
  if (lv) coeff = *lv;
  if (rv) coeff = canon_rat_mul(coeff, *rv);
  const bool folded_unit = coeff.is_one();
  if (!lv) return folded_unit ? left_factor : make_mul({left_factor, canon_rat_expr(coeff)});
  if (!rv) return folded_unit ? right_factor : make_mul({canon_rat_expr(coeff), right_factor});
  return canon_rat_expr(coeff);
}

/**
 * @details Acumula uma soma com fold (racionais somam exatos).
 * @return Acumulado.
 */
Expression accumulate_folded(const std::optional<Expression>& accumulator,
                             const Expression& term) {   // [CONSTREF] só lê o acumulado
  if (!accumulator) return term;   // sem termos ainda: ausência é optional, não Expression() nula
  const auto av = exact_rational(*accumulator);
  const auto tv = exact_rational(term);
  if (av && tv) return canon_rat_expr(canon_rat_add(*av, *tv));
  return add({*accumulator, term});
}

/**
 * @details Indica se ambas as dimensões são positivas.
 * @return true se rows > 0 e cols > 0.
 */
bool require_dimensions(long long rows, long long cols) { return rows > 0 && cols > 0; }

/**
 * @details Lê uma entrada por coordenadas 1-based, SEM verificação de limites:
 * todos os chamadores pré-validam a forma (at/try_at conferem o alcance antes;
 * laços de construção/matriz iteram dentro de rows_×cols_). O nome antigo,
 * `entry_or_null`, mentia — esta função nunca devolve nula por fora de alcance;
 * só devolve Expression() se uma entrada nula já tiver sido guardada em data.
 * @param row Linha, base 1.
 * @param column Coluna, base 1.
 * @return Entrada na posição (row, column).
 */
Expression entry_at_unchecked(const std::vector<Vector>& data, long long row, long long column) {
  return data[static_cast<std::size_t>(row - 1)][static_cast<std::size_t>(column - 1)];
}

}  // namespace

Result<Matrix> Matrix::from_rows(const std::vector<Vector>& rows) {
  Matrix matrix;
  matrix.rows_ = static_cast<long long>(rows.size());
  if (rows.empty()) {
    matrix.cols_ = 0;
    return matrix;
  }
  matrix.cols_ = static_cast<long long>(rows.front().size());
  for (const auto& row : rows) {
    if (static_cast<long long>(row.size()) != matrix.cols_)
      return Error{FailureKind::InvalidArgument,
                   FailureDetail::MatrixFromRowsLinhasComComprimentosDiferentesNaoFormamMatriz};
  }
  matrix.data_ = rows;
  return matrix;
}

namespace {
/**
 * @details Monta uma matriz sem validação avaliando build linha a linha.
 * @return Matriz.
 * @note Chamadores pré-validam dimensões e functor.
 */
Matrix build_function(long long rows, long long cols,
                      const std::function<Expression(long long, long long)>& build) {
  std::vector<Vector> data;
  data.reserve(static_cast<std::size_t>(rows));
  // Ordem fixa linha a linha: o chamador ve exatamente a mesma sequencia em todo build.
  for (long long row = 1; row <= rows; ++row) {
    Vector line;
    line.reserve(static_cast<std::size_t>(cols));
    for (long long column = 1; column <= cols; ++column)
      line.push_back(build(row, column));
    data.push_back(std::move(line));
  }
  return value_of(Matrix::from_rows(data));
}
}  // namespace

Result<Matrix> Matrix::from_function(long long rows, long long cols,
                                     const std::function<Expression(long long, long long)>& build) {
  if (!require_dimensions(rows, cols) || !build)
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::MatrixFromFunctionDimensoesPositivasEFuncaoDeConstrucaoExigidas};
  return build_function(rows, cols, build);
}

Result<Matrix> Matrix::identity(long long size) {
  if (!require_dimensions(size, size))
    return Error{FailureKind::InvalidArgument, FailureDetail::MatrixIdentityTamanhoPositivoExigido};
  return build_function(size, size, [](long long row, long long column) {
    return row == column ? number(1) : number(0);
  });
}

Matrix Matrix::diagonal(const Vector& entries) {
  Matrix matrix;
  matrix.rows_ = static_cast<long long>(entries.size());
  matrix.cols_ = matrix.rows_;
  for (long long index = 0; index < matrix.rows_; ++index) {
    matrix.data_.push_back(Vector(matrix.cols_, number(0)));
    matrix.data_[static_cast<std::size_t>(index)][static_cast<std::size_t>(index)] =
        entries[static_cast<std::size_t>(index)];
  }
  return matrix;
}

Result<Expression> Matrix::at(long long row, long long column) const {
  if (row < 1 || column < 1 || row > rows_ || column > cols_)
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::MatrixAtCoordenadaForaDoAlcanceIndiceEBase1};
  return entry_at_unchecked(data_, row, column);
}

std::optional<Expression> Matrix::try_at(long long row, long long column) const {
  if (row < 1 || column < 1 || row > rows_ || column > cols_) return std::nullopt;
  const Expression entry = entry_at_unchecked(data_, row, column);
  // O alcance já foi conferido acima: nullopt aqui só significa entrada nula
  // já guardada em data_ — não confunda com fora de alcance.
  return entry.is_null() ? std::nullopt : std::optional<Expression>{entry};
}

Result<Matrix> Matrix::with_entry(long long row, long long column,
                                  const Expression& value) const {
  if (row < 1 || column < 1 || row > rows_ || column > cols_)
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::MatrixWithEntryCoordenadaForaDoAlcanceIndiceEBase1};
  Matrix copy = *this;
  copy.data_[static_cast<std::size_t>(row - 1)][static_cast<std::size_t>(column - 1)] = value;
  return copy;
}

Result<Matrix> Matrix::block(const Index& rows, const Index& columns) const {
  // Reusa Index: Position/FromEnd viram uma linha ou coluna unica, Span um intervalo inclusivo.
  auto resolve = [this](const Index& index, long long extent) {
    switch (index.kind) {
      case IndexKind::Position:
        return std::vector<long long>{index.start};
      case IndexKind::FromEnd:
        return std::vector<long long>{extent - index.start + 1};
      case IndexKind::Span: {
        std::vector<long long> selection;
        for (long long position = index.start; position <= index.stop; ++position)
          selection.push_back(position);
        return selection;
      }
      case IndexKind::All:
        break;
    }
    std::vector<long long> selection;
    for (long long position = 1; position <= extent; ++position) selection.push_back(position);
    return selection;
  };

  const auto selected_rows = resolve(rows, rows_);
  const auto selected_columns = resolve(columns, cols_);
  for (const auto row : selected_rows)
    if (row < 1 || row > rows_)
      return Error{FailureKind::InvalidArgument, FailureDetail::MatrixBlockLinhaForaDoAlcance};
  for (const auto column : selected_columns)
    if (column < 1 || column > cols_)
      return Error{FailureKind::InvalidArgument, FailureDetail::MatrixBlockColunaForaDoAlcance};

  std::vector<Vector> block_data;
  for (const auto row : selected_rows) {
    Vector line;
    for (const auto column : selected_columns)
      line.push_back(entry_at_unchecked(data_, row, column));
    block_data.push_back(std::move(line));
  }
// REVIEW(defect)[confirmed]: block(span(2,1), all()) on a 2x3 matrix -> from_rows of no rows returns 0x0, losing the selected column count; expected 0x3 (as the all()/span(2,1) case returns 2x0).
  return from_rows(block_data);
}

Matrix Matrix::transpose() const {
  Matrix matrix;
  matrix.rows_ = cols_;
  matrix.cols_ = rows_;
  matrix.data_.resize(static_cast<std::size_t>(cols_));
  for (long long row = 1; row <= rows_; ++row)
    for (long long column = 1; column <= cols_; ++column)
      matrix.data_[static_cast<std::size_t>(column - 1)].push_back(entry_at_unchecked(data_, row, column));
  return matrix;
}

// REVIEW(contract)[confirmed]: header promises a Matrix node with dimensions declared, but to_expression builds only nested Lists via matrix_node with no dimension payload; expected dimensions in the node or the header corrected.
Expression to_expression(const Matrix& matrix) {
  // Nó LinearAlgebra::Matrix (docs/nodes.md): cada linha é um List de entradas;
  // as dimensões derivam das linhas, sem tag Fn custom. A forma 0×0 é preservada
  // (nó com zero operandos), e List-aninhada de outro módulo nunca é confundida
  // com matriz por forma estrutural.
  std::vector<std::vector<Expression>> rows;
  rows.reserve(static_cast<std::size_t>(matrix.rows()));
  for (long long row = 1; row <= matrix.rows(); ++row) {
    std::vector<Expression> line;
    line.reserve(static_cast<std::size_t>(matrix.cols()));
    for (long long column = 1; column <= matrix.cols(); ++column)
      line.push_back(value_of(matrix.at(row, column)));
    rows.push_back(std::move(line));
  }
  return matrix_node(rows);
}

namespace {

/**
 * @details Indica se um valor é um nó de ponte Matrix da AST.
 * @return true se é custom_function com nome Matrix.
 */
/**
 * @details Lê um nó LinearAlgebra::Matrix verificando que cada operando é um List.
 * @return Matriz, ou nullopt se não for Matrix ou alguma linha não for List.
 */
std::optional<Matrix> read_matrix_node(const Expression& value) {
  if (!is_matrix_node(value)) return std::nullopt;
  std::vector<Vector> rows;
  rows.reserve(ast_arg_count(value));
  std::size_t width = 0;
  bool first = true;
  for (std::size_t line_index = 0; line_index < ast_arg_count(value); ++line_index) {
    const Expression line = ast_arg_at(value, line_index);
    if (!is_list(line)) return std::nullopt;
    if (first) {
      width = ast_arg_count(line);
      first = false;
    } else if (ast_arg_count(line) != width) {
      return std::nullopt;
    }
    Vector row;
    row.reserve(ast_arg_count(line));
    for (std::size_t j = 0; j < ast_arg_count(line); ++j) row.push_back(ast_arg_at(line, j));
    rows.push_back(std::move(row));
  }
  const auto matrix = Matrix::from_rows(rows);
  return ok(matrix) ? std::optional<Matrix>{value_of(matrix)} : std::nullopt;
}

}  // namespace

MatrixReadReport try_matrix_report(const Expression& value) {
  MatrixReadReport report;
  if (auto matrix = read_matrix_node(value)) {
    report.matrix = std::move(matrix);
    return report;
  }
  report.failure = FailureKind::InvalidArgument;
  if (is_matrix_node(value)) report.reason = FailureDetail::MatrixTagPayloadMalformed;
  else if (is_list(value)) report.reason = FailureDetail::ListWithoutMatrixOriginTag;
  else report.reason = FailureDetail::ExpressionNotAList;
  return report;
}

std::optional<Matrix> try_matrix(const Expression& value) {
  return try_matrix_report(value).matrix;
}

Result<Matrix> matmul(const Matrix& left, const Matrix& right) {
  if (left.cols() != right.rows())
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::MatmulColunasDoLadoEsquerdoPrecisamIgualarLinhasDoLadoDireito};
  return build_function(left.rows(), right.cols(), [&](long long row, long long column) {
    std::optional<Expression> accumulator;   // vazio = nenhum termo somado ainda (não Expression() nula)
    for (long long k = 1; k <= left.cols(); ++k) {
      const Expression term = fold_product(entry_at_unchecked(left.rows_data(), row, k),
                                           entry_at_unchecked(right.rows_data(), k, column));
      const auto tv = exact_rational(term);
      if (tv && tv->is_zero()) continue;                    // termo nulo não entra na soma
      accumulator = accumulate_folded(accumulator, term);
    }
    return accumulator.value_or(number(0));   // soma vazia (toda coluna zero) é zero exato
  });
}

Result<Vector> matvec(const Matrix& matrix, const Vector& vector) {
  if (static_cast<long long>(vector.size()) != matrix.cols())
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::MatvecTamanhoDoVetorPrecisaIgualarONumeroDeColunas};
  Vector result;
  result.reserve(vector.size());
  for (long long row = 1; row <= matrix.rows(); ++row) {
    std::optional<Expression> accumulator;   // vazio = nenhum termo somado ainda (não Expression() nula)
    for (std::size_t column = 0; column < vector.size(); ++column) {
      const Expression term =
          entry_at_unchecked(matrix.rows_data(), row, static_cast<long long>(column + 1)) * vector[column];
      accumulator = accumulator ? *accumulator + term : term;
    }
    result.push_back(accumulator.value_or(number(0)));
  }
  return result;
}

Result<Expression> dot(const Vector& left, const Vector& right) {
  if (left.size() != right.size())
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::DotVetoresDeTamanhosDiferentesNaoTemProdutoInternoDefinido};
  std::optional<Expression> accumulator;   // vazio = nenhum termo somado ainda (não Expression() nula)
  for (std::size_t index = 0; index < left.size(); ++index) {
    const Expression term = left[index] * right[index];
    accumulator = accumulator ? *accumulator + term : term;
  }
  return accumulator.value_or(number(0));   // produto interno de vetores vazios é zero exato
}

Result<Expression> trace(const Matrix& matrix) {
  if (matrix.rows() != matrix.cols())
    return Error{FailureKind::InvalidArgument, FailureDetail::TraceSoMatricesQuadradasTemTraco};
  std::optional<Expression> accumulator;   // vazio = nenhum termo somado ainda (não Expression() nula)
  for (long long index = 1; index <= matrix.rows(); ++index) {
    const Expression term = entry_at_unchecked(matrix.rows_data(), index, index);
    accumulator = accumulator ? *accumulator + term : term;
  }
  return accumulator.value_or(number(0));   // traço de matriz 0×0 é zero exato
}

Result<Matrix> matrix_power(const Matrix& matrix, long long exponent) {
  if (matrix.rows() != matrix.cols())
    return Error{FailureKind::InvalidArgument, FailureDetail::MatrixPowerExigeMatrizQuadrada};
// REVIEW(defect)[confirmed]: matrix_power(0x0, 0) or any exponent -> Matrix::identity(0) returns Error, then value_of traps/aborts; expected an InvalidArgument Error or a defined 0x0 result.
  if (exponent == 0) return value_of(Matrix::identity(matrix.rows()));
  Matrix base = matrix;
  long long magnitude = exponent;
  if (exponent < 0) {
    if (exponent == std::numeric_limits<long long>::min())
      return Error{FailureKind::InvalidArgument,
                   FailureDetail::MatrixPowerExponentEstouraOIntervaloDeLongLong};
    const InverseResult inverted = inverse(matrix);
    if (inverted.status != MatrixStatus::Invertible)
      return Error{FailureKind::InvalidArgument,
                   FailureDetail::MatrixPowerExpoenteNegativoExigeMatrizInvertivel};
    if (exponent == -1) return inverted.value;   // A^-1 direto: forma racional limpa, sem AST
    base = inverted.value;
    magnitude = -exponent;   // A^-n = (A^-1)^n com expoente POSITIVO no laço
  }
  Matrix result = value_of(Matrix::identity(matrix.rows()));
  for (long long remaining = magnitude; remaining > 0; remaining >>= 1) {
    if (remaining & 1) {
      const auto stepped = matmul(result, base);
      if (!ok(stepped)) return error_of(stepped);
      result = value_of(stepped);
    }
    if (remaining > 1) {
      const auto squared = matmul(base, base);
      if (!ok(squared)) return error_of(squared);
      base = value_of(squared);
    }
  }
  return result;
}

namespace {

/**
 * @details Indica se duas matrizes têm a mesma forma (rows e cols).
 * @return true se rows e cols são idênticos.
 */
bool require_same_shape(const Matrix& left, const Matrix& right) {
  return left.rows() == right.rows() && left.cols() == right.cols();
}

/**
 * @details Soma dois termos com fold (zero some, racionais combinam).
 * @return Soma.
 */
Expression fold_sum(const Expression& left_term, const Expression& right_term) {
  const auto lv = exact_rational(left_term);
  const auto rv = exact_rational(right_term);
  if (lv && lv->is_zero()) return right_term;
  if (rv && rv->is_zero()) return left_term;
  return accumulate_folded(std::optional<Expression>{left_term}, right_term);
}

/**
 * @details Negra uma entrada (racional exato ou −entry).
 * @return Entrada negada.
 */
Expression negate_entry(const Expression& entry) {
  const auto value = exact_rational(entry);
  if (value) return canon_rat_expr(canon_rat_neg(*value));
  return -entry;
}

/**
 * @details Aplica combine elemento a elemento em formas iguais já validadas.
 * @return Matriz combinada, ou vazia se a forma é vazia.
 */
Matrix map_pair(const Matrix& left, const Matrix& right,
                const std::function<Expression(Expression, Expression)>& combine) {
// REVIEW(defect)[confirmed]: matrix_add of two 2x0 matrices -> map_pair returns Matrix{} (0x0); expected the preserved 2x0 shape.
  if (left.empty() || right.empty()) return Matrix{};
  return build_function(left.rows(), left.cols(), [&](long long row, long long column) {
    return combine(entry_at_unchecked(left.rows_data(), row, column),
                   entry_at_unchecked(right.rows_data(), row, column));
  });
}

}  // namespace

Result<Matrix> matrix_add(const Matrix& left, const Matrix& right) {
  if (!require_same_shape(left, right))
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::MatrixAddExigeDimensoesIdenticasNaoHaBroadcastImplicito};
  return map_pair(left, right, [](const Expression& a, const Expression& b) { return fold_sum(a, b); });
}

Result<Matrix> matrix_sub(const Matrix& left, const Matrix& right) {
  if (!require_same_shape(left, right))
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::MatrixSubExigeDimensoesIdenticasNaoHaBroadcastImplicito};
  return map_pair(left, right, [](const Expression& a, const Expression& b) {
    return fold_sum(a, negate_entry(b));
  });
}

Result<Matrix> matrix_scale(const Expression& scalar, const Matrix& matrix) {
  if (scalar.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::MatrixScaleEscalarAusenteNaoMultiplicaMatriz};
// REVIEW(defect)[confirmed]: matrix_scale(scalar, 2x0 matrix) -> returns Matrix{} (0x0); expected the preserved 2x0 shape.
  if (matrix.empty()) return Matrix{};
  return build_function(matrix.rows(), matrix.cols(), [&](long long row, long long column) {
    return fold_product(scalar, entry_at_unchecked(matrix.rows_data(), row, column));
  });
}

Result<Matrix> matrix_negate(const Matrix& matrix) {
  if (matrix.empty()) return Matrix{};
  return build_function(matrix.rows(), matrix.cols(),
                        [&](long long row, long long column) {
                          return negate_entry(entry_at_unchecked(matrix.rows_data(), row, column));
                        });
}

Result<Matrix> commutator(const Matrix& left, const Matrix& right) {
  if (left.rows() != left.cols() || right.rows() != right.cols() ||
      left.rows() != right.rows())
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::CommutatorExigeOsDoisLadosQuadradosDeMesmaOrdem};
  const auto lr = matmul(left, right);
  if (!ok(lr)) return error_of(lr);
  const auto rl = matmul(right, left);
  if (!ok(rl)) return error_of(rl);
  const auto diff = matrix_sub(value_of(lr), value_of(rl));
  if (!ok(diff)) return error_of(diff);
  return value_of(diff);   // AB-BA, nunca BA-AB
}

}  // namespace symmath

template class std::vector<symmath::Vector>;
template class std::vector<std::vector<symmath::Rational>>;


