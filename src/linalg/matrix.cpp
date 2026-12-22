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

// [ROAD-002/SYM-005] Fold TRIVIAL das entradas do produto matricial: identidade e zero caem
// como identidades definicionais (A·I=A, coluna nula ⇒ 0) e racionais puros combinam EXATOS
// via canon_rat_* (única verdade aritmética da biblioteca). Nada além disso: normalização de
// polinômios continua sendo papel exclusivo do poly_canon/expand — este fold NÃO redistribui
// produtos nem reescreve formas (x·x⁻¹ permanece como está: ausência honesta de domínio).
std::optional<Rational> exact_rational(const Expression& expr) {
  if (!expr.is_null() && expr.type() == NodeType::Rational) return expr.rational_value();
  return std::nullopt;
}

// Produto binário: lado zero anula, lado um desaparece, dois racionais combinam.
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

// Soma com fold: termos zero são descartados pelo chamador; racionais acumulam EXATOS.
Expression accumulate_folded(const Expression& accumulator, const Expression& term) {   // [CONSTREF] só lê o acumulado
  if (accumulator.is_null()) return term;
  const auto av = exact_rational(accumulator);
  const auto tv = exact_rational(term);
  if (av && tv) return canon_rat_expr(canon_rat_add(*av, *tv));
  return add({accumulator, term});
}

bool require_dimensions(long long rows, long long cols) { return rows > 0 && cols > 0; }

// Tag da ponte Matrix↔Expression ([BUG-07]): token reservado pela convenção do módulo — o gate
// de custom_function já recusa colisões com o catálogo nativo ("Matrix" não está nele).
constexpr std::string_view kBridgeTag = "Matrix";

// Coordenadas aqui sao SEMPRE 1-based (mesma convencao do Index); o deslocamento para 0-based
// acontece unica e exclusivamente neste ponto.
Expression entry_or_null(const std::vector<Vector>& data, long long row, long long column) {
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
                   "Matrix::from_rows: linhas com comprimentos diferentes nao formam matriz"};
  }
  matrix.data_ = rows;
  return matrix;
}

namespace {
// Construtor interno sem validacao: chamadores pre-validam dimensoes e functor.
// Monta as linhas como vector<Vector> e delega a from_rows (uniforme por construcao).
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
                 "Matrix::from_function: dimensoes positivas e funcao de construcao exigidas"};
  return build_function(rows, cols, build);
}

Result<Matrix> Matrix::identity(long long size) {
  if (!require_dimensions(size, size))
    return Error{FailureKind::InvalidArgument, "Matrix::identity: tamanho positivo exigido"};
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
                 "Matrix::at: coordenada fora do alcance (indice e base 1)"};
  return entry_or_null(data_, row, column);
}

std::optional<Expression> Matrix::try_at(long long row, long long column) const {
  if (row < 1 || column < 1 || row > rows_ || column > cols_) return std::nullopt;
  const Expression entry = entry_or_null(data_, row, column);
  return entry.is_null() ? std::nullopt : std::optional<Expression>{entry};
}

Result<Matrix> Matrix::with_entry(long long row, long long column,
                                  const Expression& value) const {
  if (row < 1 || column < 1 || row > rows_ || column > cols_)
    return Error{FailureKind::InvalidArgument,
                 "Matrix::with_entry: coordenada fora do alcance (indice e base 1)"};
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
      return Error{FailureKind::InvalidArgument, "Matrix::block: linha fora do alcance"};
  for (const auto column : selected_columns)
    if (column < 1 || column > cols_)
      return Error{FailureKind::InvalidArgument, "Matrix::block: coluna fora do alcance"};

  std::vector<Vector> block_data;
  for (const auto row : selected_rows) {
    Vector line;
    for (const auto column : selected_columns)
      line.push_back(entry_or_null(data_, row, column));
    block_data.push_back(std::move(line));
  }
  return from_rows(block_data);
}

Matrix Matrix::transpose() const {
  Matrix matrix;
  matrix.rows_ = cols_;
  matrix.cols_ = rows_;
  matrix.data_.resize(static_cast<std::size_t>(cols_));
  for (long long row = 1; row <= rows_; ++row)
    for (long long column = 1; column <= cols_; ++column)
      matrix.data_[static_cast<std::size_t>(column - 1)].push_back(entry_or_null(data_, row, column));
  return matrix;
}

Expression to_expression(const Matrix& matrix) {
  // [BUG-07] Nó AUTODESCRITIVO Matrix(r,c,dados): a tag de origem vive no próprio nó Fn
  // existente (custom_function — nenhuma mudança de representação, DES-01 intocado). Com as
  // dimensões viajando explícitas, uma matriz 0×0 legítima (ex. block(span(2,1), all()))
  // sobrevive à travessia SEM colapsar em ausência, e uma List-aninhada de outro módulo
  // nunca é confundida com matriz por forma estrutural.
  std::vector<Expression> data;
  data.reserve(static_cast<std::size_t>(matrix.rows()));
  for (long long row = 1; row <= matrix.rows(); ++row) {
    std::vector<Expression> line;
    for (long long column = 1; column <= matrix.cols(); ++column)
      line.push_back(value_of(matrix.at(row, column)));
    data.push_back(list(line));
  }
  return custom_function(Identifier(kBridgeTag),
                         {number(matrix.rows()), number(matrix.cols()), list(data)});
}

namespace {

bool is_bridge_node(const Expression& value) {
  return is_custom_function(value) && custom_function_name(value).text() == kBridgeTag;
}

// Leitura da forma autodescritiva: contagens declaradas DEVEM ser structuralmente iguais a
// number(rows)·number(cols) derivadas dos dados (sem segunda verdade aritmética — a mesma fábrica
// number() valida escrita e leitura). Invariante de from_rows: zero linhas ⇒ zero colunas,
// portanto payload vazio só representa a forma 0×0.
std::optional<Matrix> read_tagged_matrix(const Expression& value) {
  if (!is_bridge_node(value)) return std::nullopt;
  if (ast_arg_count(value) != 3 || !is_list(ast_arg_at(value, 2))) return std::nullopt;
  const Expression data = ast_arg_at(value, 2);
  std::vector<Vector> rows;
  rows.reserve(ast_arg_count(data));
  std::size_t width = 0;
  bool first = true;
  for (std::size_t line_index = 0; line_index < ast_arg_count(data); ++line_index) {
    const Expression line = ast_arg_at(data, line_index);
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
  const long long declared_rows = static_cast<long long>(ast_arg_count(data));
  const long long declared_cols = first ? 0 : static_cast<long long>(width);
  if (ast_arg_at(value, 0) != number(declared_rows) || ast_arg_at(value, 1) != number(declared_cols))
    return std::nullopt;
  const auto matrix = Matrix::from_rows(rows);
  return ok(matrix) ? std::optional<Matrix>{value_of(matrix)} : std::nullopt;
}

}  // namespace

// LEIURA LEGADA de List-aninhada sem tag ELIMINADA ([BUG-07] sub-item 1): a forma nua é
// estruturalmente idêntica à de uma coleção de soluções de solver — reler calado publicaria
// resultado sob hipótese não declarada. A única forma legível é o nó autodescritivo acima;
// demais entradas viram ausência em try_matrix e recusa NOMEADA em try_matrix_report.

MatrixReadReport try_matrix_report(const Expression& value) {
  MatrixReadReport report;
  if (auto matrix = read_tagged_matrix(value)) {
    report.matrix = std::move(matrix);
    return report;
  }
  report.failure = FailureKind::InvalidArgument;
  if (is_bridge_node(value)) report.reason = "matrix_tag_payload_malformed";
  else if (is_list(value)) report.reason = "list_without_matrix_origin_tag";
  else report.reason = "expression_not_a_list";
  return report;
}

std::optional<Matrix> try_matrix(const Expression& value) {
  return try_matrix_report(value).matrix;
}

Result<Matrix> matmul(const Matrix& left, const Matrix& right) {
  if (left.cols() != right.rows())
    return Error{FailureKind::InvalidArgument,
                 "matmul: colunas do lado esquerdo precisam igualar linhas do lado direito"};
  return build_function(left.rows(), right.cols(), [&](long long row, long long column) {
    Expression accumulator;
    for (long long k = 1; k <= left.cols(); ++k) {
      const Expression term = fold_product(entry_or_null(left.rows_data(), row, k),
                                           entry_or_null(right.rows_data(), k, column));
      const auto tv = exact_rational(term);
      if (tv && tv->is_zero()) continue;                    // termo nulo não entra na soma
      accumulator = accumulate_folded(accumulator, term);
    }
    return accumulator.is_null() ? number(0) : accumulator;
  });
}

Result<Vector> matvec(const Matrix& matrix, const Vector& vector) {
  if (static_cast<long long>(vector.size()) != matrix.cols())
    return Error{FailureKind::InvalidArgument,
                 "matvec: tamanho do vetor precisa igualar o numero de colunas"};
  Vector result;
  result.reserve(vector.size());
  for (long long row = 1; row <= matrix.rows(); ++row) {
    Expression accumulator;
    for (std::size_t column = 0; column < vector.size(); ++column) {
      const Expression term =
          entry_or_null(matrix.rows_data(), row, static_cast<long long>(column + 1)) * vector[column];
      accumulator = accumulator.is_null() ? term : accumulator + term;
    }
    result.push_back(accumulator.is_null() ? number(0) : accumulator);
  }
  return result;
}

Result<Expression> dot(const Vector& left, const Vector& right) {
  if (left.size() != right.size())
    return Error{FailureKind::InvalidArgument,
                 "dot: vetores de tamanhos diferentes nao tem produto interno definido"};
  Expression accumulator;
  for (std::size_t index = 0; index < left.size(); ++index) {
    const Expression term = left[index] * right[index];
    accumulator = accumulator.is_null() ? term : accumulator + term;
  }
  return accumulator.is_null() ? number(0) : accumulator;
}

Result<Expression> trace(const Matrix& matrix) {
  if (matrix.rows() != matrix.cols())
    return Error{FailureKind::InvalidArgument, "trace: so matrices quadradas tem traco"};
  Expression accumulator;
  for (long long index = 1; index <= matrix.rows(); ++index) {
    const Expression term = entry_or_null(matrix.rows_data(), index, index);
    accumulator = accumulator.is_null() ? term : accumulator + term;
  }
  return accumulator.is_null() ? number(0) : accumulator;
}

Result<Matrix> matrix_power(const Matrix& matrix, long long exponent) {
  if (matrix.rows() != matrix.cols())
    return Error{FailureKind::InvalidArgument, "matrix_power: exige matriz quadrada"};
  if (exponent == 0) return value_of(Matrix::identity(matrix.rows()));
  Matrix base = matrix;
  long long magnitude = exponent;
  if (exponent < 0) {
    if (exponent == std::numeric_limits<long long>::min())
      return Error{FailureKind::InvalidArgument,
                   "matrix_power: -exponent estoura o intervalo de long long"};
    const InverseResult inverted = inverse(matrix);
    if (inverted.status != MatrixStatus::Invertible)
      return Error{FailureKind::InvalidArgument,
                   "matrix_power: expoente negativo exige matriz invertivel"};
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

// [DEC-48] Aritmetica aditiva/escalar publica. Politicas de dimensao/fold e a politica D-index
// estao declaradas no comentario-contrato do header (include/symmath/linalg/matrix.hpp).
bool require_same_shape(const Matrix& left, const Matrix& right) {
  return left.rows() == right.rows() && left.cols() == right.cols();
}

// Soma elementar com o MESMO fold definicional do matmul: zero some, racionais combinam EXATOS,
// simbolicos viram no de composicao sem canonicalizacao (MAT-NOTA vale aqui tambem).
Expression fold_sum(const Expression& left_term, const Expression& right_term) {
  const auto lv = exact_rational(left_term);
  const auto rv = exact_rational(right_term);
  if (lv && lv->is_zero()) return right_term;
  if (rv && rv->is_zero()) return left_term;
  return accumulate_folded(left_term, right_term);
}

// Inversao aditiva de UMA entrada: racionais negam EXATOS; simbolicos usam o operator- canonico.
Expression negate_entry(const Expression& entry) {
  const auto value = exact_rational(entry);
  if (value) return canon_rat_expr(canon_rat_neg(*value));
  return -entry;
}

// Binarya elementar sobre formas JA validadas iguais; forma vazia curta-circita para forma vazia.
Matrix map_pair(const Matrix& left, const Matrix& right,
                const std::function<Expression(Expression, Expression)>& combine) {
  if (left.empty() || right.empty()) return Matrix{};
  return build_function(left.rows(), left.cols(), [&](long long row, long long column) {
    return combine(entry_or_null(left.rows_data(), row, column),
                   entry_or_null(right.rows_data(), row, column));
  });
}

}  // namespace

Result<Matrix> matrix_add(const Matrix& left, const Matrix& right) {
  if (!require_same_shape(left, right))
    return Error{FailureKind::InvalidArgument,
                 "matrix_add: exige dimensoes identicas (nao ha broadcast implicito)"};
  return map_pair(left, right, [](const Expression& a, const Expression& b) { return fold_sum(a, b); });
}

Result<Matrix> matrix_sub(const Matrix& left, const Matrix& right) {
  if (!require_same_shape(left, right))
    return Error{FailureKind::InvalidArgument,
                 "matrix_sub: exige dimensoes identicas (nao ha broadcast implicito)"};
  return map_pair(left, right, [](const Expression& a, const Expression& b) {
    return fold_sum(a, negate_entry(b));
  });
}

Result<Matrix> matrix_scale(const Expression& scalar, const Matrix& matrix) {
  if (scalar.is_null())
    return Error{FailureKind::InvalidArgument, "matrix_scale: escalar ausente nao multiplica matriz"};
  if (matrix.empty()) return Matrix{};
  return build_function(matrix.rows(), matrix.cols(), [&](long long row, long long column) {
    return fold_product(scalar, entry_or_null(matrix.rows_data(), row, column));
  });
}

Result<Matrix> matrix_negate(const Matrix& matrix) {
  if (matrix.empty()) return Matrix{};
  return build_function(matrix.rows(), matrix.cols(),
                        [&](long long row, long long column) {
                          return negate_entry(entry_or_null(matrix.rows_data(), row, column));
                        });
}

Result<Matrix> commutator(const Matrix& left, const Matrix& right) {
  if (left.rows() != left.cols() || right.rows() != right.cols() ||
      left.rows() != right.rows())
    return Error{FailureKind::InvalidArgument,
                 "commutator: exige os dois lados quadrados de mesma ordem"};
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

