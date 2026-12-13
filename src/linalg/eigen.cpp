// Autovalores: caminho caracteristico EXATO. O polinomio caracteristico e obtido por
// interpolacao Lagrange sobre avaliacoes det(tI - A) com Bareiss racional (sem segunda verdade:
// tudo em linalg/rat_detail.hpp). Raizes de grau <= 2 saem pelo MESMO machinery do solver
// simbolico (solver/solve_detail.hpp); grau >= 3 e gap honesto, nao fabricado.
#include "symmath/linalg/eigen.hpp"

#include <string>
#include <utility>

#include "internal/poly_canon.hpp"
#include "linalg/rat_detail.hpp"
#include "solver/solve_detail.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

namespace {

using detail::RatGrid;
using detail::RatVec;

EigenResult unsupported() {
  EigenResult result;
  result.failure = FailureKind::NotSupported;   // grau >= 3 / entrada nao racional: ausencia honesta
  return result;
}

// det(t*I - A) para t inteiro: matriz de entrada racional -> Bareiss exato.
Rational charpoly_at(const RatGrid& matrix, long long t) {
  const std::size_t n = matrix.size();
  RatGrid shifted(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = 0; column < n; ++column) {
      Rational entry = canon_rat_neg(matrix[row][column]);
      if (row == column) entry = canon_rat_add(entry, Rational{t});
      shifted[row][column] = entry;
    }
  return detail::rat_determinant(shifted).value_or(Rational{});
}

Expression horner_tree(const std::vector<Rational>& coefficients, const Expression& variable) {
  Expression accumulator = canon_rat_expr(coefficients.back());
  for (long long index = static_cast<long long>(coefficients.size()) - 2; index >= 0; --index)
    accumulator = (accumulator * variable)
                  + canon_rat_expr(coefficients[static_cast<std::size_t>(index)]);
  return accumulator;
}

// Autovetor por construcao: para [[a,b],[c,d]] e raiz lambda do polinomio caracteristico,
// (b, lambda - a) satisfaz Av = lambda v quando b != 0; com b = 0 e c != 0 usa-se (lambda - d, c).
// Fato algebrico direto da forma 2x2 — nada de palpite nem verificacao silenciosa.
Vector eigen_vector_2x2(const RatGrid& matrix, const Expression& eigenvalue) {
  if (!matrix[0][1].is_zero())
    return Vector{canon_rat_expr(matrix[0][1]), eigenvalue - canon_rat_expr(matrix[0][0])};
  return Vector{eigenvalue - canon_rat_expr(matrix[1][1]), canon_rat_expr(matrix[1][0])};
}

bool diagonal_matrix(const RatGrid& matrix) {
  return matrix[0][1].is_zero() && matrix[1][0].is_zero();
}

Eigenpair pair_for(const Expression& eigenvalue, long long multiplicity,
                   std::vector<Vector> basis) {
  Eigenpair pair;
  pair.value = eigenvalue;
  pair.algebraic_multiplicity = multiplicity;
  pair.eigenspace_basis = std::move(basis);
  return pair;
}

// Diagonal pura (b = c = 0): autovetores sao os eixos; repeticao total tem espaco todo.
std::vector<Vector> diagonal_basis(const RatVec& diagonal, const Expression& eigenvalue) {
  const bool matches_first = eigenvalue == canon_rat_expr(diagonal[0]);
  if (!matches_first) return {Vector{number(0), number(1)}};
  if (diagonal[0] != diagonal[1]) return {Vector{number(1), number(0)}};
  return {Vector{number(1), number(0)}, Vector{number(0), number(1)}};
}

std::vector<Eigenpair> two_by_two_pairs(const RatGrid& matrix) {
  const auto roots = solver_detail::quadratic_roots(
      Rational{1}, canon_rat_neg(canon_rat_add(matrix[0][0], matrix[1][1])),
      detail::rat_determinant(matrix).value_or(Rational{}));
  const bool repeated = roots.size() == 1;
  std::vector<Eigenpair> pairs;
  for (const Expression& root : roots) {
    std::vector<Vector> basis = diagonal_matrix(matrix)
        ? diagonal_basis({matrix[0][0], matrix[1][1]}, root)
        : std::vector<Vector>{eigen_vector_2x2(matrix, root)};
    pairs.push_back(pair_for(root, repeated ? 2 : 1, std::move(basis)));
  }
  return pairs;
}

}  // namespace

EigenResult eigensystem(const Matrix& matrix, ClosedFormPolicy) {
  if (matrix.rows() != matrix.cols()) reject("eigensystem: exige matriz quadrada");
  if (matrix.rows() > 2) return unsupported();   // grau >= 3: gap documentado, nada de fabricacao
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) return unsupported();               // so entradas racionais decidem aqui
  EigenResult result;
  if (matrix.rows() == 1) {
    result.pairs.push_back(pair_for(canon_rat_expr((*grid)[0][0]), 1,
                                    std::vector<Vector>{Vector{number(1)}}));
    result.failure = FailureKind::None;
    return result;
  }
  result.pairs = two_by_two_pairs(*grid);
  result.failure = FailureKind::None;
  return result;
}

Expression characteristic_polynomial(const Matrix& matrix, const Expression& variable) {
  if (matrix.rows() != matrix.cols()) reject("characteristic_polynomial: exige matriz quadrada");
  if (variable.is_null() || variable.type() != NodeType::Symbol)
    reject("characteristic_polynomial: a variavel precisa ser um Symbol");
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) return Expression();   // ausencia honesta: Bareiss/Lagrange exigem racionais exatos
  const long long degree = matrix.rows();
  detail::RatVec xs;
  detail::RatVec ys;
  for (long long point = 0; point <= degree; ++point) {
    xs.push_back(Rational{point});
    ys.push_back(charpoly_at(*grid, point));
  }
  return horner_tree(detail::lagrange_coefficients(xs, ys), variable);
}

}  // namespace symmath