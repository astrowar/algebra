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

// Literal Rational -> Rational exato; qualquer outra forma é ausencia (sem palpite).
std::optional<Rational> try_rational_entry(const Expression& value);

// Racional literal de uma forma FECHADA em aritmética racional pura (Rational, Add/Mul de
// literais, Pow de inteiro por inteiro): lê a forma do parser sem tocar símbolos/constantes.
// Dono único (R1/SC-41): antes duplicado byte-idêntico em arith_fold.cpp e equivalence.cpp.
std::optional<Rational> literal_rational_of(const Expression& expr);

// Raiz n-ésima EXATA de inteiro não-negativo por busca binária monotona (k^n é crescente
// em k>=1), limitada por `budget` (nullopt ao esgotar: ausência honesta, não truncamento).
// Dono único (R2/SC-40): antes duplicado sem budget em linalg/vector_geometry.cpp.
std::optional<Integer> integer_nth_root(const Integer& value, unsigned degree, long long budget);

// Raiz n-ésima exata de Rational >= 0 (par num/den exato); nullopt quando qualquer lado não
// extrai em Q. Dono único (R2/SC-40): antes duplicado em solver/algebraic.cpp.
std::optional<Rational> rational_nth_root(const Rational& value, unsigned degree, long long budget);

std::optional<RatVec> try_rational_vector(const Vector& vector);

// Matriz inteira como racionais exatos; nullopt se qualquer entrada nao for literal racional.
std::optional<RatGrid> try_rational_grid(const Matrix& matrix);

// Grade de volta para a forma expressional (canon_rat_expr: inteiro vira number(Integer)).
Matrix grid_to_matrix(const RatGrid& grid);
Vector grid_to_vector(const RatVec& values);

struct RrefResult {
  RatGrid reduced;                    // Echelon REDUZIDA: pivôs unitários, colunas limpas
  std::vector<long long> pivots;      // colunas-pivô, 0-based, em ordem crescente
  long long rank = 0;
};

// Valor absoluto exato de um racional. Antes vivia como cópia idêntica em
// linalg/solve.cpp e numeric/{ode,roots}.cpp.
Rational rat_abs(const Rational& value);

// Subtração racional canônica única (unifica rsub replicado em solve/lp_detail/linear_programming).
Rational rat_sub(const Rational& a, const Rational& b);

// Metade EXATA de um racional (dono único do 'halved' replicado em 5 TUs numeric/solver).
Rational rat_half(const Rational& value);

// Eliminacao completa (Gauss-Jordan) sobre racionais: pivô é escolhido por prova de nonzero.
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
ExactGauss rat_gauss_solve(const RatGrid& a, const RatVec& rhs);

// Bareiss sobre inteiros arbitrarios: sem fracoes intermediarias, sem overflow int64.
Integer bareiss_determinant(std::vector<std::vector<Integer>> matrix);

// Determinante de matriz racional: escala pelo MMC dos denominadores + Bareiss + divisao por d^n.
std::optional<Rational> rat_determinant(const RatGrid& matrix);

// Interpolacao Lagrange exata pelos pontos (xs, ys); coeficientes em grau CRESCENTE.
std::vector<Rational> lagrange_coefficients(const RatVec& xs, const RatVec& ys);

// MMC de uma colecao de inteiros (base da escala de Bareiss para racionais).
Integer integer_lcm(const std::vector<Integer>& values);

}  // namespace detail
}  // namespace symmath