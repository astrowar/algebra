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
#include "symmath/core/expression.hpp"
#include "symmath/core/error.hpp"        // Result<T> (dimensao/coordenada invalida = erro previsível)
#include "symmath/core/failure.hpp"   // FailureKind — canal de recusa nomeada [BUG-07]
#include "symmath/core/index.hpp"

namespace symmath {

// Uma linha e uma sequencia ordenada de expressoes; coluna nao existe como tipo separado porque
// confundi-las eh justamente a ambiguidade que este modulo evita.
using Vector = std::vector<Expression>;

class Matrix {
 public:
  SYMMATH_API Matrix() = default;

  // Linhas precisam ter o mesmo comprimento: matriz irregular nao e matriz, é erro de chamada.
  SYMMATH_API static Result<Matrix> from_rows(const std::vector<Vector>& rows);

  // Construtor por funcao pura: chamada linha a linha, esquerda a direita, sem estado escondido.
  SYMMATH_API static Result<Matrix> from_function(long long rows, long long cols,
                                          const std::function<Expression(long long, long long)>& build);

  SYMMATH_API static Result<Matrix> identity(long long size);
  SYMMATH_API static Matrix diagonal(const Vector& entries);

  SYMMATH_API long long rows() const { return rows_; }
  SYMMATH_API long long cols() const { return cols_; }
  SYMMATH_API bool empty() const { return rows_ == 0 || cols_ == 0; }

  // Indice 1-based. Fora do alcance é entrada invalida (Error{InvalidArgument}), nao
  // Expression() nulo: ausencia estruturada e coisa de RETORNO de extracao.
  SYMMATH_API Result<Expression> at(long long row, long long column) const;

  // Variante defensiva: devolve std::nullopt em vez de reportar erro. Use quando a
  // coordenada vem de fora. Ausência é optional — Expression() nulo não existe.
  SYMMATH_API std::optional<Expression> try_at(long long row, long long column) const;

  SYMMATH_API Result<Matrix> with_entry(long long row, long long column, const Expression& value) const;
  SYMMATH_API Result<Matrix> block(const Index& rows, const Index& columns) const;
  SYMMATH_API Matrix transpose() const;

  SYMMATH_API const std::vector<Vector>& rows_data() const { return data_; }

 private:
  std::vector<Vector> data_;
  long long rows_ = 0;
  long long cols_ = 0;
};

// Ponte para a AST ([BUG-07]): matriz vira nó AUTODESCRITIVO Matrix(r, c, dados) — o nó Fn
// existente com identificador "Matrix" carrega as dimensões, então a forma 0×0 legítima
// (ex. block(span(2,1), all())) sobrevive à travessia SEM colapsar em ausência (ausência ≠
// neutro mágico). A tag é o que impede uma List-aninhada de OUTRO módulo (coleções de
// soluções de solver) de ser relida como matriz por forma estrutural.
SYMMATH_API Expression to_expression(const Matrix& matrix);

// Reconstrói a forma autodescritiva acima; nullo quando a árvore não for esse nó com payload
// válido (ausência estruturada, nunca trap — dados de fora passam pelas variantes try_*).
//
// [BUG-07] A leitura LEGADA de List-aninhada sem tag foi ELIMINADA: uma coleção de soluções
// de solver (`{{1},{−1}}`) tem a MESMA forma estrutural de uma matriz 2×1 e não há como
// distingui-las por estrutura — ler calado escolheria uma interpretação sob hipótese NÃO
// declarada. Quem precisa do motivo da recusa usa try_matrix_report.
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
  const char* reason = nullptr;
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

SYMMATH_API MatrixReadReport try_matrix_report(const Expression& value);

SYMMATH_API Result<Matrix> matmul(const Matrix& left, const Matrix& right);
SYMMATH_API Result<Vector> matvec(const Matrix& matrix, const Vector& vector);
SYMMATH_API Result<Expression> dot(const Vector& left, const Vector& right);
SYMMATH_API Result<Expression> trace(const Matrix& matrix);

// Quadratura por exponenciacao binaria. Expoente negativo usa inverse() EXATO: matriz nao
// invertivel (provada ou nao decidida) continua entrada invalida, nunca resultado plausivel.
// n < 0 e entrada invalida em vez de resultado plausivel.
SYMMATH_API Result<Matrix> matrix_power(const Matrix& matrix, long long exponent);

// ---------------------------------------------------------------------------
// [DEC-48 censo #1] Aritmetica aditiva/escalar publica + COMUTADOR [A,B]=AB-BA.
// Bloco ADITIVO: nada acima muda; valores legados permanecem bit-a-bit.
//
// CONTRATO DE SEMANTICA (vinculante para este bloco — risco nomeado da decisao e a
// ambiguidade indexacional virar wrong-value silencioso; politica adotada e explicitada):
//   * POLITICA D-INDEX: este bloco NAO introduce nenhuma coordenada posicional nova — todas
//     as operacoes sao de matriz inteira (sem indice cru na assinatura). Leituras elementares
//     internas usam at(), que PERMANECE base 1 (mesma convencao de Index/core/index.hpp e do
//     resto do modulo). Nenhuma porta nova aceita numero de linha/coluna, logo a classe de
//     erro "indice 0-based publicado como 1-based" nao tem porta aqui.
//   * DIMENSOES: matrix_add/matrix_sub exigem rows E cols identicas; divergencia (inclusive
//     formas transpose, ex. 2x3 + 3x2) e entrada invalida → reject() com motivo nomeado —
//     jamais broadcast/padding silencioso. Forma 0x0 com 0x0 e definida (devolve 0x0);
//     forma vazia contra nao-vazia e divergencia (reject).
//   * FOLD (mesma politica do matmul/ROAD-002): entradas do tipo Rational iguais a zero
//     desaparecem definicionalmente; racionais puros combinam EXATOS via canon_rat_* (unica
//     verdade aritmetica da biblioteca). Entradas simbolicas permanecem NOS de composicao
//     (add/mul) SEM canonicalizacao — nota MAT-NOTA (docs/TODO.md): estes resultados sao
//     composicao estrutural, nao prova de igualdade; equivalencia exige expand+equivalent a jusante.
//   * matrix_scale: o escalar pode ser qualquer Expression (incluindo simbolo livre). Escalar
//     racional 0 anula TODA a matriz para number(0); racional 1 preserva as entradas
//     estruturalmente. Zero NAO-racional nao e detectavel (ausencia de conhecimento de dominio —
//     ausencia honesta, nunca palpite).
//   * commutator(A,B) = A·B − B·A: exige OS DOIS lados QUADRADOS e de mesma ordem (divergencia
//     → reject). Composto sobre maquina de matmul (semantica publica ja pinada, com fold
//     trivial); o resultado NAO e simplificado nem expandido.
SYMMATH_API Result<Matrix> matrix_add(const Matrix& left, const Matrix& right);
SYMMATH_API Result<Matrix> matrix_sub(const Matrix& left, const Matrix& right);
SYMMATH_API Result<Matrix> matrix_scale(const Expression& scalar, const Matrix& matrix);
SYMMATH_API Result<Matrix> matrix_negate(const Matrix& matrix);
SYMMATH_API Result<Matrix> commutator(const Matrix& left, const Matrix& right);

}  // namespace symmath

// [ROM-PAS-8] ROM-02 discipline extended to the two nested row containers of this face. One explicit
// instantiation definition lives in src/linalg/matrix.cpp; every translation unit that includes this
// header stops emitting its own copy of those member bodies. A header-only consumer must supply them
// itself, exactly as it already must for vector<Expression>.
extern template class std::vector<symmath::Vector>;
extern template class std::vector<std::vector<symmath::Rational>>;

