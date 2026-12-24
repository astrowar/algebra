// Sistemas lineares: solução particular + base do núcleo, com o teste de zero INJETÁVEL.
//
// O ponto difícil é decidir se uma entrada simbólica é zero: escolher pivô é indecidível em geral, então
// ZeroKind tem terceiro valor e o resultado carrega CONDIÇÕES (pivô != 0), no mesmo espírito de
// cancel_with_domain. Não há aqui StopReason: sem motor de regras não existe "parou por falta de regras"
// (mesmo critério documentado em engine/rules.hpp).
#pragma once

#include <functional>
#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/engine/limits.hpp"
#include "symmath/linalg/matrix.hpp"

namespace symmath {

enum class ZeroKind { Zero, NonZero, Unknown };

SYMMATH_API const char* zero_kind_name(ZeroKind kind);

// Padrão do projeto: literais decidem; símbolo recorre a equivalent() e devolve Unknown quando não prova.
SYMMATH_API ZeroKind default_zero_test(const Expression& value);

SYMMATH_API using ZeroTest = std::function<ZeroKind(const Expression&)>;

struct LinalgOptions {
  ZeroTest zero_test = default_zero_test;
  ResourceLimits limits;
};

// Dois eixos independentes, em vez da tabela mista da Wolfram (sub/sobredeterminado X consistente/
// inconsistente X não singular).
enum class Consistency { Consistent, Inconsistent, Unknown };

SYMMATH_API const char* consistency_name(Consistency consistency);

struct LinearSolution {
  Vector particular;                  // vazio se Inconsistent
  std::vector<Vector> null_space;     // base do núcleo: cols - rank vetores
  long long rank = 0;
  Consistency consistency = Consistency::Unknown;
  Expression conditions;              // sob quais fatos sobre parâmetros isto vale
  FailureKind failure = FailureKind::NotSupported;

  // Unicidade só é alegada COM cálculo: failure==None && consistency==Consistent e núcleo
  // vazio (F8). Um LinearSolution default (NotSupported/Unknown) jamais afirma solução única.
  SYMMATH_API bool unique() const;
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

struct LUFactors {
  Matrix lower;
  Matrix upper;
  std::vector<long long> permutation;   // 1-based, como Index
  Expression conditions;
  FailureKind failure = FailureKind::NotSupported;
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

struct RowReduceResult {
  Matrix rref;
  std::vector<long long> pivot_columns;
  Expression conditions;
  FailureKind failure = FailureKind::NotSupported;
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

struct LinearSystem {
  Matrix a;
  Vector b;
  FailureKind failure = FailureKind::NotSupported;
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

SYMMATH_API LinearSolution linear_solve(const Matrix& matrix, const Vector& rhs,
                                        const LinalgOptions& options = {});

// Fatorar uma vez e resolver vários lados direitos: o valor é o que viaja, não objeto opaco.
SYMMATH_API LUFactors lu_factor(const Matrix& matrix, const LinalgOptions& options = {});
SYMMATH_API LinearSolution lu_solve(const LUFactors& factors, const Vector& rhs);

SYMMATH_API RowReduceResult row_reduce(const Matrix& matrix, const LinalgOptions& options = {});

// Ponte com o solver simbólico: equações lineares viram arrays. Não-linearidade é motivo estruturado.
SYMMATH_API LinearSystem coefficient_arrays(const std::vector<Expression>& equations,
                                            const std::vector<Expression>& unknowns);

enum class MatrixStatus { Invertible, ConditionallyInvertible, Singular, Unknown };

SYMMATH_API const char* matrix_status_name(MatrixStatus status);

struct InverseResult {
  Matrix value;
  Expression conditions;
  MatrixStatus status = MatrixStatus::Unknown;
  FailureKind failure = FailureKind::NotSupported;
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

// Matriz singular EXATA é PROVA, não palpite: status Singular com motivo, nunca "devolve a entrada".
SYMMATH_API InverseResult inverse(const Matrix& matrix, const LinalgOptions& options = {});

struct DetResult {
  Expression value;
  FailureKind failure = FailureKind::NotSupported;
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

// Bareiss para entradas inteiras/racionais: sem frações intermediárias, portanto exato.
// [ROAD-007] Fora de Q-aritmética: quando TODAS as entradas são polynomializáveis (símbolos,
// racionais, somas/produtos polinomiais; funções como sin(x) entram átomos OPAcos — sound porque
// o det é identidade polinomial nas entradas), o caminho canônico publica o determinante por
// cofatores sobre CanonPoly até dim 3 (teto declarado do MAT-03). Fora desse domínio mantém-se a
// ausência honesta NotSupported — nunca palpite.
SYMMATH_API DetResult determinant(const Matrix& matrix, const LinalgOptions& options = {});

// Rank (posto) da matriz: número de colunas-pivô da forma reduzida (row_reduce).
// Recusa nomeada quando a redução não é decidível (entrada simbólica sem condição).
SYMMATH_API Result<long long> rank(const Matrix& matrix, const LinalgOptions& options = {});

// Submatriz excluindo a linha i e a coluna j (índices 1-based). Índice fora do
// intervalo é erro previsível (InvalidArgument), nunca corte silencioso.
SYMMATH_API Result<Matrix> minor(const Matrix& matrix, long long row, long long column);

// Cofator C_{ij} = (-1)^(i+j) · det(minor(i,j)) (índices 1-based).
SYMMATH_API Result<Expression> cofactor(const Matrix& matrix, long long row, long long column);

// Adjunta (matriz dos cofatores transposta): A · adj(A) = det(A)·I. Matriz
// quadrada apenas; 1×1 devolve [[1]] (convenção de SymPy/Wolfram).
SYMMATH_API Result<Matrix> adjugate(const Matrix& matrix, const LinalgOptions& options = {});

// Permanente (soma sobre permutações sem sinais) por inclusão-exclusão de Ryser:
// O(n·2^n) em racionais exatos, teto n <= 12. Só entradas racionais decidíveis;
// fora disso, ausência nomeada (NotSupported).
SYMMATH_API Result<Expression> permanent(const Matrix& matrix);

// Núcleo (nullspace): base do espaço de soluções de A·x = 0, via RREF racional
// (variáveis livres parametrizam a base). Entrada simbólica: ausência nomeada.
SYMMATH_API Result<std::vector<Vector>> nullspace(const Matrix& matrix);

// Espaço-coluna: colunas-pivô da matriz original (as mesmas de row_reduce).
SYMMATH_API Result<std::vector<Vector>> columnspace(const Matrix& matrix);

// Espaço-linha: linhas não-nulas da forma reduzida (RREF) da matriz.
SYMMATH_API Result<std::vector<Vector>> rowspace(const Matrix& matrix);

}  // namespace symmath
