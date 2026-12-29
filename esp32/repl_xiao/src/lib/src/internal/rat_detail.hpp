// rat_detail.hpp — primitivas EXATAS de algebra linear (unidade interna COMPARTILHADA: INT-ADC,
// promovida de src/linalg para src/internal por ter consumidores em linalg+solver+calculus;
// módulo dedicado 'internal-linear' em tools/modules.manifest).
//
// NAO e API publica. Consome apenas Rational/Integer do core e a aritmética canonica
// (canon_rat_* em internal/poly_canon.hpp) — nenhuma segunda verdade aritmetica vive aqui.
// Quem consome: src/linalg/{solve,eigen,linear_programming}.cpp, lp_detail.*, o solver
// simbolico (src/solver/solve.cpp) e src/calculus/integ_closure.cpp — mesmo núcleo Gauss/Bareiss.
//
// Por que so racionais decidem: zero_test injetado so prova Zero/NonZero sobre literais
// racionais; eliminacao com pivôs desconhecidos exigiria normalizacao generica de Expressoes,
// que ainda nao existe. Entrada nao racional vira ausencia estruturada (nullopt/failure),
// nunca palpite — mesma politica do header publico.
// NOTA SLD-05: esta unidade PERMANECE racional-pura de proposito; a camada parametrica
// (linear_solve/row_reduce sobre Q(atomos livres), via internal/poly_canon) vive em
// src/linalg/solve.cpp e publica cada pivo simbolico como condicao Nonzero(pivô) — nunca palpite.
#pragma once

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "internal/poly_canon.hpp"   // canon_rat_neg (única verdade da negação racional)

#include "symmath/core/expression.hpp"
#include "symmath/core/integer.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/linalg/matrix.hpp"

namespace symmath {
namespace detail {

using RatVec = std::vector<Rational>;
using RatGrid = std::vector<RatVec>;   // linhas; retangular por construcao dos chamadores

/**
 * @details Lê uma expressão como Rational exato, somente quando é um literal Rational.
 * @return Valor racional, ou std::nullopt para qualquer outra forma.
 */
std::optional<Rational> try_rational_entry(const Expression& value);

/**
 * @details Lê o valor racional de uma forma fechada em aritmética racional pura (literais, Add/Mul de literais e potências inteiras).
 * @return Valor exato, ou std::nullopt quando a forma envolve símbolos, constantes ou potências fora do domínio.
 */
std::optional<Rational> literal_rational_of(const Expression& expr);

/**
 * @details Calcula a raiz n-ésima exata de um inteiro não negativo por busca binária.
 * @param degree Grau da raiz (mínimo 2).
 * @param budget Número máximo de iterações da busca.
 * @return Raiz exata, ou std::nullopt ao esgotar o orçamento ou quando a raiz não é exata.
 */
std::optional<Integer> integer_nth_root(const Integer& value, unsigned degree, long long budget);

/**
 * @details Calcula a raiz n-ésima exata de um Rational não negativo, separadamente em numerador e denominador.
 * @param degree Grau da raiz (mínimo 2).
 * @param budget Orçamento da busca binária em cada lado.
 * @return Raiz exata, ou std::nullopt quando algum lado não extrai em Q.
 */
std::optional<Rational> rational_nth_root(const Rational& value, unsigned degree, long long budget);

/**
 * @details Converte um vetor de expressões em vetor de racionais exatos.
 * @return Vetor de racionais, ou std::nullopt quando alguma entrada não é um literal Rational.
 */
std::optional<RatVec> try_rational_vector(const Vector& vector);

/**
 * @details Converte uma matriz em grade de racionais exatos.
 * @return Grade de racionais, ou std::nullopt quando alguma entrada não é um literal Rational.
 */
std::optional<RatGrid> try_rational_grid(const Matrix& matrix);

/**
 * @details Converte uma grade de racionais de volta para uma matriz de expressões.
 * @return Matriz com inteiros como number(Integer) e frações como racional(n, d).
 */
Matrix grid_to_matrix(const RatGrid& grid);
/**
 * @details Converte um vetor de racionais de volta para um vetor de expressões.
 * @return Vetor com inteiros como number(Integer) e frações como racional(n, d).
 */
Vector grid_to_vector(const RatVec& values);

struct RrefResult {
  RatGrid reduced;                    // Echelon REDUZIDA: pivôs unitários, colunas limpas
  std::vector<long long> pivots;      // colunas-pivô, 0-based, em ordem crescente
  long long rank = 0;
};

/**
 * @details Calcula o valor absoluto exato de um racional.
 */
Rational rat_abs(const Rational& value);

/**
 * @details Subtrai dois racionais pela aritmética canônica única.
 */
Rational rat_sub(const Rational& a, const Rational& b);

/**
 * @details Calcula a metade exata de um racional.
 */
Rational rat_half(const Rational& value);

/**
 * @details Reduz uma matriz de racionais à forma escalonada reduzida por Gauss-Jordan, escolhendo pivôs por prova de não-nulo.
 * @return Matriz reduzida, colunas-pivô em ordem crescente e posto.
 */
RrefResult rat_rref(RatGrid matrix);

// Gauss sobre A x = b: consistencia PROVADA, posto, solucao particular e base do nucleo.
struct ExactGauss {
  // Ordem por alinhamento descendente (72 -> 64 B): o bool no topo forçava 7 B de padding.
  long long rank = 0;                 // posto de A
  RatVec particular;                  // vazia quando inconsistente
  std::vector<RatVec> null_space;     // cols - rank vetores (vazia se rank == cols)
  bool consistent = false;            // valido quando rank_decision = true
  bool decided = false;               // falso => obstaculo estrutural (nao ocorre em racionais)
};
/**
 * @details Resolve A x = b exatamente sobre racionais, com consistência provada, posto, solução particular e base do núcleo.
 * @return Desfecho exato do sistema; particular vazio quando inconsistente.
 */
ExactGauss rat_gauss_solve(const RatGrid& a, const RatVec& rhs);

/**
 * @details Calcula o determinante de uma matriz de inteiros pelo algoritmo de Bareiss, sem frações intermediárias.
 * @return Determinante exato (1 para a matriz vazia, 0 para singular).
 */
Integer bareiss_determinant(std::vector<std::vector<Integer>> matrix);

/**
 * @details Calcula o determinante de uma matriz racional por escalamento pelo MMC dos denominadores e Bareiss.
 * @return Determinante exato, ou std::nullopt para matriz não quadrada.
 */
std::optional<Rational> rat_determinant(const RatGrid& matrix);

/**
 * @details Calcula os coeficientes da interpolação de Lagrange exata pelos pontos dados.
 * @return Coeficientes em grau crescente.
 */
std::vector<Rational> lagrange_coefficients(const RatVec& xs, const RatVec& ys);

/**
 * @details Calcula o mínimo múltiplo comum de uma coleção de inteiros.
 * @return MMC dos valores.
 */
Integer integer_lcm(const std::vector<Integer>& values);

}  // namespace detail
}  // namespace symmath
