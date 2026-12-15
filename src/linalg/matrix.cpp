// Matriz imutavel — implementacao. Ver include/symmath/linalg/matrix.hpp para as decisoes de design.
#include "symmath/linalg/matrix.hpp"

#include <limits>
#include <stdexcept>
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
Expression accumulate_folded(Expression accumulator, const Expression& term) {
  if (accumulator.is_null()) return term;
  const auto av = exact_rational(accumulator);
  const auto tv = exact_rational(term);
  if (av && tv) return canon_rat_expr(canon_rat_add(*av, *tv));
  return add({accumulator, term});
}

void require_dimensions(long long rows, long long cols, const char* context) {
  if (rows <= 0 || cols <= 0)
    reject(std::string(context) + ": exige dimensoes positivas");
}

// Tag da ponte Matrix↔Expression ([BUG-07]): token reservado pela convenção do módulo — o gate
// de custom_function já recusa colisões com o catálogo nativo ("Matrix" não está nele).
constexpr std::string_view kBridgeTag = "Matrix";

// Coordenadas aqui sao SEMPRE 1-based (mesma convencao do Index); o deslocamento para 0-based
// acontece unica e exclusivamente neste ponto.
Expression entry_or_null(const std::vector<Vector>& data, long long row, long long column) {
  return data[static_cast<std::size_t>(row - 1)][static_cast<std::size_t>(column - 1)];
}

}  // namespace

Matrix Matrix::from_rows(const std::vector<Vector>& rows) {
  Matrix matrix;
  matrix.rows_ = static_cast<long long>(rows.size());
  if (rows.empty()) {
    matrix.cols_ = 0;
    return matrix;
  }
  matrix.cols_ = static_cast<long long>(rows.front().size());
  for (const auto& row : rows) {
    if (static_cast<long long>(row.size()) != matrix.cols_)
      reject("Matrix::from_rows: linhas com comprimentos diferentes nao formam matriz");
  }
  matrix.data_ = rows;
  return matrix;
}

Matrix Matrix::from_function(long long rows, long long cols,
                             const std::function<Expression(long long, long long)>& build) {
  require_dimensions(rows, cols, "Matrix::from_function");
  if (!build) reject("Matrix::from_function: funcao de construcao ausente");
  Matrix matrix;
  matrix.rows_ = rows;
  matrix.cols_ = cols;
  matrix.data_.resize(static_cast<std::size_t>(rows));
  // Ordem fixa linha a linha: o chamador ve exatamente a mesma sequencia em todo build.
  for (long long row = 1; row <= rows; ++row) {
    auto& line = matrix.data_[static_cast<std::size_t>(row - 1)];
    line.reserve(static_cast<std::size_t>(cols));
    for (long long column = 1; column <= cols; ++column)
      line.push_back(build(row, column));
  }
  return matrix;
}

Matrix Matrix::identity(long long size) {
  require_dimensions(size, size, "Matrix::identity");
  return from_function(size, size, [](long long row, long long column) {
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

Expression Matrix::at(long long row, long long column) const {
  if (row < 1 || column < 1 || row > rows_ || column > cols_)
    reject("Matrix::at: coordenada fora do alcance (indice e base 1)");
  return entry_or_null(data_, row, column);
}

std::optional<Expression> Matrix::try_at(long long row, long long column) const {
  if (row < 1 || column < 1 || row > rows_ || column > cols_) return std::nullopt;
  return entry_or_null(data_, row, column);
}

Matrix Matrix::with_entry(long long row, long long column, const Expression& value) const {
  at(row, column);   // valida a coordenada antes de copiar
  Matrix copy = *this;
  copy.data_[static_cast<std::size_t>(row - 1)][static_cast<std::size_t>(column - 1)] = value;
  return copy;
}

Matrix Matrix::block(const Index& rows, const Index& columns) const {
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
    if (row < 1 || row > rows_) reject("Matrix::block: linha fora do alcance");
  for (const auto column : selected_columns)
    if (column < 1 || column > cols_) reject("Matrix::block: coluna fora do alcance");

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
      line.push_back(matrix.at(row, column));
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
  const auto args = value.args();
  if (args.size() != 3 || !is_list(args[2])) return std::nullopt;
  const auto data = args[2].args();
  std::vector<Vector> rows;
  rows.reserve(data.size());
  std::size_t width = 0;
  bool first = true;
  for (const auto& line : data) {
    if (!is_list(line)) return std::nullopt;
    if (first) {
      width = line.args().size();
      first = false;
    } else if (line.args().size() != width) {
      return std::nullopt;
    }
    rows.push_back(line.args());
  }
  const long long declared_rows = static_cast<long long>(data.size());
  const long long declared_cols = first ? 0 : static_cast<long long>(width);
  if (args[0] != number(declared_rows) || args[1] != number(declared_cols))
    return std::nullopt;
  return Matrix::from_rows(rows);
}

// LEIURA LEGADA (List-aninhada sem tag): mantida apenas até o sub-item 1 de BUG-07 landear —
// é exatamente o caminho ambíguo que relê coleções de soluções como matriz; ausência aqui é
// estruturada, nunca trap.
std::optional<Matrix> read_bare_matrix(const Expression& value) {
  if (!is_list(value)) return std::nullopt;
  std::vector<Vector> rows;
  std::size_t width = 0;
  bool first = true;
  for (const auto& line : value.args()) {
    if (!is_list(line)) return std::nullopt;         // List escalar no lugar de linha: nao e matriz
    if (first) {
      width = line.args().size();
      first = false;
    } else if (line.args().size() != width) {
      return std::nullopt;                            // larguras diferentes: ausencias, nao trap
    }
    rows.push_back(line.args());
  }
  if (first) return std::nullopt;
  return Matrix::from_rows(rows);
}

}  // namespace

std::optional<Matrix> try_matrix(const Expression& value) {
  if (auto tagged = read_tagged_matrix(value)) return tagged;
  return read_bare_matrix(value);   // leitura LEGADA de List-aninhada — ver BUG-07 sub-item 1
}

Matrix matmul(const Matrix& left, const Matrix& right) {
  if (left.cols() != right.rows())
    reject("matmul: colunas do lado esquerdo precisam igualar linhas do lado direito");
  return Matrix::from_function(left.rows(), right.cols(), [&](long long row, long long column) {
    Expression accumulator;
    for (long long k = 1; k <= left.cols(); ++k) {
      const Expression term = fold_product(left.at(row, k), right.at(k, column));
      const auto tv = exact_rational(term);
      if (tv && tv->is_zero()) continue;                    // termo nulo não entra na soma
      accumulator = accumulate_folded(accumulator, term);
    }
    return accumulator.is_null() ? number(0) : accumulator;
  });
}

Vector matvec(const Matrix& matrix, const Vector& vector) {
  if (static_cast<long long>(vector.size()) != matrix.cols())
    reject("matvec: tamanho do vetor precisa igualar o numero de colunas");
  Vector result;
  result.reserve(vector.size());
  for (long long row = 1; row <= matrix.rows(); ++row) {
    Expression accumulator;
    for (std::size_t column = 0; column < vector.size(); ++column) {
      const Expression term = matrix.at(row, static_cast<long long>(column + 1)) * vector[column];
      accumulator = accumulator.is_null() ? term : accumulator + term;
    }
    result.push_back(accumulator.is_null() ? number(0) : accumulator);
  }
  return result;
}

Expression dot(const Vector& left, const Vector& right) {
  if (left.size() != right.size())
    reject("dot: vetores de tamanhos diferentes nao tem produto interno definido");
  Expression accumulator;
  for (std::size_t index = 0; index < left.size(); ++index) {
    const Expression term = left[index] * right[index];
    accumulator = accumulator.is_null() ? term : accumulator + term;
  }
  return accumulator.is_null() ? number(0) : accumulator;
}

Expression trace(const Matrix& matrix) {
  if (matrix.rows() != matrix.cols())
    reject("trace: so matrices quadradas tem traco");
  Expression accumulator;
  for (long long index = 1; index <= matrix.rows(); ++index) {
    const Expression term = matrix.at(index, index);
    accumulator = accumulator.is_null() ? term : accumulator + term;
  }
  return accumulator.is_null() ? number(0) : accumulator;
}

Matrix matrix_power(const Matrix& matrix, long long exponent) {
  if (matrix.rows() != matrix.cols()) reject("matrix_power: exige matriz quadrada");
  if (exponent == 0) return Matrix::identity(matrix.rows());
  Matrix base = matrix;
  long long magnitude = exponent;
  if (exponent < 0) {
    if (exponent == std::numeric_limits<long long>::min())
      reject_overflow("matrix_power: -exponent estoura o intervalo de long long");
    const InverseResult inverted = inverse(matrix);
    if (inverted.status != MatrixStatus::Invertible)
      reject("matrix_power: expoente negativo exige matriz invertivel");
    if (exponent == -1) return inverted.value;   // A^-1 direto: forma racional limpa, sem AST
    base = inverted.value;
    magnitude = -exponent;   // A^-n = (A^-1)^n com expoente POSITIVO no laço
  }
  Matrix result = Matrix::identity(matrix.rows());
  for (long long remaining = magnitude; remaining > 0; remaining >>= 1) {
    if (remaining & 1) result = matmul(result, base);
    if (remaining > 1) base = matmul(base, base);
  }
  return result;
}

}  // namespace symmath
