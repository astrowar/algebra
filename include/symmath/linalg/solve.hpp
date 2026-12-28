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

/**
 * @details Devolve o nome textual de um tipo de zero.
 * @return Literal ASCII do tipo, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* zero_kind_name(ZeroKind kind);

/**
 * @details Classifica uma expressão quanto a ser zero.
 * @return Zero para literal racional zero, NonZero para literal racional não zero e Unknown caso contrário.
 * @note Símbolo não provado não é afirmado não zero.
 */
SYMMATH_API ZeroKind default_zero_test(const Expression& value);

SYMMATH_API using ZeroTest = std::function<ZeroKind(const Expression&)>;

struct LinalgOptions {
  ZeroTest zero_test = default_zero_test;
  ResourceLimits limits;
};

// Dois eixos independentes, em vez da tabela mista da Wolfram (sub/sobredeterminado X consistente/
// inconsistente X não singular).
enum class Consistency { Consistent, Inconsistent, Unknown };

/**
 * @details Devolve o nome textual de uma consistência.
 * @return Literal ASCII da consistência, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* consistency_name(Consistency consistency);

struct LinearSolution {
  Vector particular;                  // vazio se Inconsistent
  std::vector<Vector> null_space;     // base do núcleo: cols - rank vetores
  long long rank = 0;
  Consistency consistency = Consistency::Unknown;
  Expression conditions;              // sob quais fatos sobre parâmetros isto vale
  // E-05 (§33): default neutro "ainda não decidido"; recusas tipadas
  // (BudgetExhausted/NotProven/SingularityEncountered/InvalidArgument) sao setadas
  // explicitamente em src/linalg/solve.cpp (refused_*), nunca herdadas do default.
  FailureKind failure = FailureKind::None;

  /**
   * @details Indica se a solução é única incondicionalmente.
   * @return true somente com failure None, consistência, núcleo vazio e sem condições.
   * @note Resultado publicado sob condição não alega unicidade.
   */
  SYMMATH_API bool unique() const;
  /**
   * @details Indica se a solução carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

// Status da fatoração LU (S-11): fato provado, distinto da FailureKind.
// Append-only: novos valores só no fim. Singular é prova (coluna inteira
// zero após pivoteamento), não argumento inválido.
enum class FactorizationStatus { Factored, Singular, Undecided };

/**
 * @details Devolve o nome textual de um status de fatoração LU.
 * @return Literal ASCII do status, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* factorization_status_name(FactorizationStatus status);

struct LUFactors {
  Matrix lower;
  Matrix upper;
  std::vector<long long> permutation;   // 1-based, como Index
  Expression conditions;
  FactorizationStatus status = FactorizationStatus::Undecided;  // S-11: status tipado (additive)
  FailureKind failure = FailureKind::None;  // E-05 (§33): default neutro; recusa tipada setada em lu_factor
  /**
   * @details Indica se a fatoração carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

struct RowReduceResult {
  Matrix rref;
  std::vector<long long> pivot_columns;
  Expression conditions;
  FailureKind failure = FailureKind::None;  // E-05 (§33): default neutro; recusa tipada setada em row_reduce
  /**
   * @details Indica se o resultado de redução carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

struct LinearSystem {
  Matrix a;
  Vector b;
  FailureKind failure = FailureKind::None;  // E-05 (§33): default neutro; recusa tipada setada em coefficient_arrays
  /**
   * @details Indica se o sistema carregado carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Resolve o sistema linear Ax = b.
 * @param options ZeroTest injetável e limites de recurso.
 * @return Solução particular, base do núcleo, posto e consistência, ou failure nomeada.
 * @note Racionais usam eliminação de Gauss exata; simbólicos usam caminho paramétrico sob condições.
 */
SYMMATH_API LinearSolution linear_solve(const Matrix& matrix, const Vector& rhs,
                                        const LinalgOptions& options = {});

// Face retangular (A.14 / L-LIN-RECT, opção A): aditiva sobre `linear_solve`, que
// permanece inalterado (quadrado). Aceita qualquer m×n não vazio com rhs de tamanho
// m (linhas, não colunas) e devolve, pela mesma eliminação que prova a consistência,
// a solução particular e uma base do núcleo.
struct RectangularLinearSolution {
  Vector particular;                  // vazio se Inconsistent
  std::vector<Vector> null_space;     // base do núcleo: cols - rank vetores (se Consistent)
  long long rank = 0;
  Consistency consistency = Consistency::Unknown;
  Expression conditions;              // sob quais fatos sobre parâmetros isto vale
  FailureKind failure = FailureKind::None;  // E-05 (§33): default neutro; recusa tipada setada em linear_solve_rectangular
  /**
   * @details Indica se a solução é única incondicionalmente.
   * @return true somente com failure None, consistência, núcleo vazio e sem condições.
   */
  SYMMATH_API bool unique() const;
  /**
   * @details Indica se a solução carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Resolve o sistema linear retangular Ax = b (m×n, rhs de tamanho m).
 * @param options ZeroTest injetável e limites de recurso.
 * @return Solução particular, base do núcleo, posto e consistência, ou failure nomeada.
 * @note Racionais usam a eliminação de Gauss exata sobre [A|b] (RREF); entradas
 * polynomializáveis usam a RREF paramétrica sobre funções racionais. Recusa
 * InvalidArgument se rhs.size() != rows ou a matriz for vazia.
 */
SYMMATH_API RectangularLinearSolution linear_solve_rectangular(const Matrix& matrix,
                                                                const Vector& rhs,
                                                                const LinalgOptions& options = {});

struct LeastSquaresResult {
  Vector coefficients;            // uma solução particular (equações normais resolvidas)
  LinearSolution normal;          // AᵀA x = Aᵀy COMPLETO: rank/null_space/conditions
  Vector residual;                // y − A·coefficients (certificado ⟂ col-space via dot)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  /**
   * @details Indica se o resultado de mínimos quadrados carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Resolve mínimos quadrados exatos por equações normais AᵀA x = Aᵀy.
 * @param design Matriz de desenho (linhas = observações, colunas = base).
 * @param y Vetor de respostas.
 * @param options ZeroTest injetável e limites de recurso (passados a linear_solve).
 * @return Coeficientes particulares + sistema normal completo + residual, ou failure nomeada.
 * @note Costura pura sobre transpose/matmul/matvec/linear_solve — zero taxonomia nova.
 * Recusa nomeada `design_row_length_mismatch` quando linhas(design) != len(y);
 * `empty_design` quando design é 0×n ou n×0.
 */
SYMMATH_API LeastSquaresResult least_squares(const Matrix& design, const Vector& y,
                                              const LinalgOptions& options = {});

/**
 * @details Fatora uma matriz quadrada em fatores L e U com permutação.
 * @return Fatores, ou failure quando não quadrada, singular ou pivô simbólico indecidível.
 * @note Fatorar uma vez permite resolver vários lados direitos. Singularidade provada
 * (S-11) reporta `status == FactorizationStatus::Singular` com
 * `failure == FailureKind::SingularityEncountered` — nunca InvalidArgument; pivô
 * simbólico sem prova reporta NotProven; tetos de `options.limits` estourados
 * reportam BudgetExhausted. `options.zero_test` é consultado nos literais
 * racionais e recusa NotProven se contradizer a prova exata de zero/não-zero.
 */
SYMMATH_API LUFactors lu_factor(const Matrix& matrix, const LinalgOptions& options = {});
/**
 * @details Resolve Ax = b a partir de fatores LU pré-computados.
 * @return Solução única, ou recusa tipada propagada se a fatoração falhou.
 * @note Aplicável à fatoração racional bem-sucedida. Uma fatoração recusada
 * propaga a FailureKind original (ex.: SingularityEncountered); fatores
 * não racionais reportam NotProven — nunca o default neutro (None).
 */
SYMMATH_API LinearSolution lu_solve(const LUFactors& factors, const Vector& rhs);

/**
 * @details Reduz a matriz à forma escalonada reduzida (RREF).
 * @return Forma reduzida, colunas-pivô 1-based e condições, ou failure nomeada.
 */
SYMMATH_API RowReduceResult row_reduce(const Matrix& matrix, const LinalgOptions& options = {});

/**
 * @details Converte equações lineares em matriz de coeficientes e lado direito.
 * @param equations Equações lineares.
 * @param unknowns Símbolos distintos das incógnitas.
 * @return LinearSystem, ou failure quando equações não lineares ou incógnitas inválidas ou duplicadas.
 */
SYMMATH_API LinearSystem coefficient_arrays(const std::vector<Expression>& equations,
                                            const std::vector<Expression>& unknowns);

enum class MatrixStatus { Invertible, ConditionallyInvertible, Singular, Unknown };

/**
 * @details Devolve o nome textual de um status de matriz.
 * @return Literal ASCII do status, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* matrix_status_name(MatrixStatus status);

struct InverseResult {
  Matrix value;
  Expression conditions;
  MatrixStatus status = MatrixStatus::Unknown;
  FailureKind failure = FailureKind::None;  // E-05 (§33): default neutro; recusa tipada setada em inverse
  /**
   * @details Indica se o resultado de inversa carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Calcula a inversa de uma matriz quadrada.
 * @return Inversa com status (Invertible/ConditionallyInvertible/Singular/Unknown), condições e failure nomeada.
 * @note Singular exata é prova, não palpite; simbólico até ordem 3 sob condição det ≠ 0.
 */
SYMMATH_API InverseResult inverse(const Matrix& matrix, const LinalgOptions& options = {});

struct DetResult {
  Expression value;
  FailureKind failure = FailureKind::None;  // E-05 (§33): default neutro; recusa tipada setada em determinant
  /**
   * @details Indica se o resultado de determinante carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Calcula o determinante de uma matriz quadrada.
 * @return Determinante exato, ou failure nomeada.
 * @note Racionais usam Bareiss exato; simbólico/polynomializável até ordem 3 por cofatores;
 * fora do domínio/prova reporta NotProven (S-11), teto de `options.limits`
 * estourado reporta BudgetExhausted. Determinante singular é prova:
 * `failure == None` com valor 0, nunca recusa.
 */
SYMMATH_API DetResult determinant(const Matrix& matrix, const LinalgOptions& options = {});

/**
 * @details Calcula o posto (número de colunas-pivô) de uma matriz.
 * @return Posto, ou erro quando a redução não é decidível.
 */
SYMMATH_API Result<long long> rank(const Matrix& matrix, const LinalgOptions& options = {});

/**
 * @details Remove uma linha e uma coluna, formando a submatriz menor.
 * @param row Linha, base 1.
 * @param column Coluna, base 1.
 * @return Submatriz, ou erro fora do intervalo.
 * @note Minor de 1×1 é a matriz vazia.
 */
SYMMATH_API Result<Matrix> minor(const Matrix& matrix, long long row, long long column);

/**
 * @details Calcula o cofator (-1)^(i+j) det(minor) de uma entrada.
 * @param row Linha, base 1.
 * @param column Coluna, base 1.
 * @return Cofator, ou erro se o menor ou o determinante são indisponíveis.
 */
SYMMATH_API Result<Expression> cofactor(const Matrix& matrix, long long row, long long column,
                                        const LinalgOptions& options = {});

/**
 * @details Calcula a adjunta (matriz dos cofatores transposta).
 * @return Adjunta, ou erro se a matriz não é quadrada ou é vazia.
 * @note 1×1 devolve [[1]].
 */
SYMMATH_API Result<Matrix> adjugate(const Matrix& matrix, const LinalgOptions& options = {});

/**
 * @details Calcula o permanente (soma sobre permutações sem sinais).
 * @return Permanente, ou erro se não quadrada/vazia/n > 12, ou NotSupported se entradas não racionais.
 * @note Ryser O(n·2^n), teto n <= 12, só racionais.
 */
SYMMATH_API Result<Expression> permanent(const Matrix& matrix);

/**
 * @details Calcula uma base do núcleo {x : Ax = 0}.
 * @return Base, ou NotSupported se entradas não racionais.
 * @note Via RREF racional.
 */
SYMMATH_API Result<std::vector<Vector>> nullspace(const Matrix& matrix);

/**
 * @details Calcula uma base do espaço-coluna.
 * @return Colunas-pivô da matriz original, ou erro se a redução não é decidível.
 */
SYMMATH_API Result<std::vector<Vector>> columnspace(const Matrix& matrix);

/**
 * @details Calcula uma base do espaço-linha.
 * @return Linhas não nulas da RREF, ou erro se a redução não é decidível.
 */
SYMMATH_API Result<std::vector<Vector>> rowspace(const Matrix& matrix);

}  // namespace symmath
