// Matriz como VALOR IMUTAVEL — base da algebra linear exata do projeto.
//
// O que a pagina de Linear Algebra da Wolfram ensina aqui e principalmente o que EVITAR: matriz la
// eh lista de listas, entao "{a,b} + p" depende do valor de p no momento da operacao (broadcast
// implicito), Dot decide linha/coluna "pelo que der", Inverse assume det != 0 em silencio e
// Eigenvectors preenche com vetores nulos quando falta autovetor. Cada um desses e exatamente o
// silencio que a politica de falhas deste projeto proibe.
//
// Decisoes daqui:
//   * retangularidade e verificada NA CONSTRUCAO: uma Matrix sempre tem rows x cols bem definidos;
//   * indice 1-based, coerente com Index de core/index.hpp (nada de ambiguidade de sinal);
//   * dimensao incompatibil em matmul/matvec/outer é entrada invalida → reject(), nunca resultado
//     silencioso; quem recebe dados de fora usa as variantes try_* antes de construir;
//   * imutabilidade: with_entry/block/transpose devolvem valores novos (C1, puramente funcional);
//   * construtor por funcao PURA e chamado linha a linha, em ordem deterministica — sem avaliacao
//     por elemento com efeito colateral como faz Table.
#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/error.hpp"        // Result<T> (dimensao/coordenada invalida = erro previsível)
#include "symmath/core/frontier_report.hpp"   // FailureKind — canal de recusa nomeada [BUG-07]
#include "symmath/core/index.hpp"

namespace symmath {

// Uma linha e uma sequencia ordenada de expressoes; coluna nao existe como tipo separado porque
// confundi-las eh justamente a ambiguidade que este modulo evita.
using Vector = std::vector<Expression>;

class Matrix {
 public:
  /**
   * @details Cria a matriz vazia 0×0.
   */
  SYMMATH_API Matrix() = default;

  /**
   * @details Constrói uma matriz a partir de linhas.
   * @param rows Linhas com mesmo comprimento.
   * @return Matriz, ou erro InvalidArgument se os comprimentos das linhas diferem.
   * @note Uma lista vazia de linhas resulta em matriz 0×0.
   */
  SYMMATH_API static Result<Matrix> from_rows(const std::vector<Vector>& rows);

  /**
   * @details Constrói uma matriz avaliando uma função pura por coordenada.
   * @param rows Número de linhas.
   * @param cols Número de colunas.
   * @param build Função 1-based que gera a entrada (linha, coluna).
   * @return Matriz, ou erro se as dimensões não são positivas ou a função está ausente.
   * @note A avaliação é linha a linha, da esquerda para a direita.
   */
  SYMMATH_API static Result<Matrix> from_function(long long rows, long long cols,
                                          const std::function<Expression(long long, long long)>& build);

  /**
   * @details Cria a matriz identidade de ordem size.
   * @param size Ordem da identidade.
   * @return Identidade, ou erro se size não é positivo.
   */
  SYMMATH_API static Result<Matrix> identity(long long size);
  /**
   * @details Cria a matriz diagonal quadrada a partir das entradas.
   * @param entries Entradas da diagonal.
   * @return Matriz quadrada de mesmo tamanho que entries.
   */
  SYMMATH_API static Matrix diagonal(const Vector& entries);

  /**
   * @details Devolve o número de linhas da matriz.
   * @return Número de linhas.
   */
  SYMMATH_API long long rows() const { return rows_; }
  /**
   * @details Devolve o número de colunas da matriz.
   * @return Número de colunas.
   */
  SYMMATH_API long long cols() const { return cols_; }
  /**
   * @details Indica se a matriz é vazia (zero linhas ou colunas).
   * @return true quando rows_ ou cols_ é zero.
   */
  SYMMATH_API bool empty() const { return rows_ == 0 || cols_ == 0; }

  /**
   * @details Lê a entrada na coordenada 1-based.
   * @param row Linha, base 1.
   * @param column Coluna, base 1.
   * @return Entrada, ou erro InvalidArgument fora do alcance.
   */
  SYMMATH_API Result<Expression> at(long long row, long long column) const;

  /**
   * @details Lê a entrada na coordenada 1-based sem reportar erro.
   * @param row Linha, base 1.
   * @param column Coluna, base 1.
   * @return Entrada, ou nullopt fora do alcance ou entrada nula.
   */
  SYMMATH_API std::optional<Expression> try_at(long long row, long long column) const;

  /**
   * @details Devolve uma cópia da matriz com uma entrada substituída.
   * @param row Linha, base 1.
   * @param column Coluna, base 1.
   * @param value Nova entrada.
   * @return Nova matriz, ou erro fora do alcance.
   * @note A matriz original não é alterada.
   */
  SYMMATH_API Result<Matrix> with_entry(long long row, long long column, const Expression& value) const;
  /**
   * @details Extrai a submatriz selecionada por índices de linha e coluna.
   * @param rows Seleção de linhas (Position/FromEnd/Span/All).
   * @param columns Seleção de colunas (Position/FromEnd/Span/All).
   * @return Submatriz, ou erro se a seleção está fora do alcance.
   */
  SYMMATH_API Result<Matrix> block(const Index& rows, const Index& columns) const;
  /**
   * @details Devolve a matriz transposta.
   */
  SYMMATH_API Matrix transpose() const;

  /**
   * @details Devolve as linhas armazenadas da matriz.
   * @return Linhas armazenadas, em ordem.
   */
  SYMMATH_API const std::vector<Vector>& rows_data() const { return data_; }

 private:
  std::vector<Vector> data_;
  long long rows_ = 0;
  long long cols_ = 0;
};

/**
 * @details Converte a matriz em nó autodescritivo Matrix(r, c, dados) da AST.
 * @return Nó Fn com dimensões declaradas.
 * @note A forma 0×0 é preservada; a tag impede confusão com List de outro módulo.
 */
SYMMATH_API Expression to_expression(const Matrix& matrix);

/**
 * @details Reconstrói uma matriz a partir de um nó autodescritivo Matrix(...).
 * @return Matriz, ou nullopt se a árvore não for esse nó com payload válido.
 * @note List aninhada sem tag não é aceita.
 */
SYMMATH_API std::optional<Matrix> try_matrix(const Expression& value);

// Canal ADJUNTO de recusa ESTRUTURADA com motivo NOMEADO (precedente DES12-F/FrontierReport):
// em vez de ausência anônima, cada recusa nomeia a classe com literal ASCII —
//   list_without_matrix_origin_tag : List sem tag — ambígua entre solução/matriz;
//   expression_not_a_list          : nem List (escalar/símbolo/aplicação comum);
//   matrix_tag_payload_malformed   : nó Matrix(...) com payload inválido (aridade/dimensões/dados).
// Em sucesso (failure == None, reason == nullptr) `matrix` contém o valor lido.
struct MatrixReadReport {
  std::optional<Matrix> matrix;
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
  /**
   * @details Indica se o relatório de leitura carrega uma falha.
   * @return true quando failure é uma falha (is_failure).
   */
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

/**
 * @details Lê uma matriz de uma expressão reportando recusa nomeada.
 * @return Relatório com a matriz em sucesso, ou failure/reason nomeado.
 * @note Reasons: list_without_matrix_origin_tag, expression_not_a_list, matrix_tag_payload_malformed.
 */
SYMMATH_API MatrixReadReport try_matrix_report(const Expression& value);

/**
 * @details Calcula o produto de matrizes.
 * @return Produto, ou erro se as colunas de left diferem das linhas de right.
 * @note Racionais combinam exatos; símbolos permanecem como composição.
 */
SYMMATH_API Result<Matrix> matmul(const Matrix& left, const Matrix& right);
/**
 * @details Multiplica uma matriz por um vetor.
 * @return Produto, ou erro se o tamanho do vetor difere do número de colunas.
 */
SYMMATH_API Result<Vector> matvec(const Matrix& matrix, const Vector& vector);
/**
 * @details Calcula o produto interno de dois vetores.
 * @return Soma dos produtos coordenados, ou erro se os tamanhos diferem.
 */
SYMMATH_API Result<Expression> dot(const Vector& left, const Vector& right);
/**
 * @details Calcula o traço (soma da diagonal) de uma matriz quadrada.
 * @return Traço, ou erro se a matriz não é quadrada.
 */
SYMMATH_API Result<Expression> trace(const Matrix& matrix);

/**
 * @details Eleva uma matriz quadrada a uma potência inteira.
 * @param exponent Expoente; negativo usa a inversa exata.
 * @return Potência, ou erro se não quadrada, expoente mínimo de long long, ou inversa indisponível para expoente negativo.
 * @note Expoente 0 devolve a identidade.
 */
SYMMATH_API Result<Matrix> matrix_power(const Matrix& matrix, long long exponent);

/**
 * @details Soma duas matrizes elemento a elemento.
 * @return Soma, ou erro se as dimensões diferem.
 * @note Sem broadcast/padding; racionais combinam exatos e símbolos permanecem nós de composição; 0×0 + 0×0 é definido.
 */
SYMMATH_API Result<Matrix> matrix_add(const Matrix& left, const Matrix& right);
/**
 * @details Subtrai duas matrizes elemento a elemento.
 * @return Diferença, ou erro se as dimensões diferem.
 * @note Sem broadcast/padding; racionais combinam exatos e símbolos permanecem nós de composição.
 */
SYMMATH_API Result<Matrix> matrix_sub(const Matrix& left, const Matrix& right);
/**
 * @details Multiplica cada entrada da matriz por um escalar.
 * @param scalar Escalar, podendo ser símbolo livre.
 * @return Matriz escalada, ou erro se o escalar é nulo.
 * @note Escalar racional 0 anula a matriz para número 0; racional 1 preserva as entradas.
 */
SYMMATH_API Result<Matrix> matrix_scale(const Expression& scalar, const Matrix& matrix);
/**
 * @details Negra cada entrada da matriz.
 * @return Matriz negada.
 */
SYMMATH_API Result<Matrix> matrix_negate(const Matrix& matrix);
/**
 * @details Calcula o comutador [A,B] = AB − BA.
 * @return Comutador, ou erro se os lados não são quadrados de mesma ordem.
 * @note O resultado não é simplificado nem expandido.
 */
SYMMATH_API Result<Matrix> commutator(const Matrix& left, const Matrix& right);

}  // namespace symmath

// [ROM-PAS-8] ROM-02 discipline extended to the two nested row containers of this face. One explicit
// instantiation definition lives in src/linalg/matrix.cpp; every translation unit that includes this
// header stops emitting its own copy of those member bodies. A header-only consumer must supply them
// itself, exactly as it already must for vector<Expression>.
extern template class std::vector<symmath::Vector>;
extern template class std::vector<std::vector<symmath::Rational>>;

