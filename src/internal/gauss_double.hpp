// gauss_double.hpp — ÚNICA eliminação gaussiana com pivoteamento parcial em
// double do projeto. Antes existiam duas cópias idênticas (numeric/ode.cpp,
// BDF; calculus/vector_ops_lagrange_newton.cpp, Newton de Lagrange) —
// unificadas aqui, com piso de pivô parametrizado (ambos usavam 1e-14).
#pragma once

#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace symmath::internal {

/// Resolve J·x = rhs por eliminação gaussiana com pivoteamento parcial, em double.
/// @return Solução finita, ou std::nullopt para pivô singular ou entrada não finita.
inline std::optional<std::vector<double>> solve_dense_system_double(
    std::vector<std::vector<double>> matrix, std::vector<double> rhs,
    double pivot_floor = 1e-14) {
  const std::size_t dimension = rhs.size();
  if (dimension == 0 || matrix.size() != dimension) return std::nullopt;
  for (const std::vector<double>& row : matrix)
    if (row.size() != dimension) return std::nullopt;
  std::vector<double> solution;
  for (std::size_t column = 0; column < dimension; ++column) {
    std::size_t pivot_row = column;
    double best = std::fabs(matrix[column][column]);
    for (std::size_t row = column + 1; row < dimension; ++row)
      if (std::fabs(matrix[row][column]) > best) {
        best = std::fabs(matrix[row][column]);
        pivot_row = row;
      }
    if (!std::isfinite(best) || best <= pivot_floor) return std::nullopt;
    if (pivot_row != column) {
      std::swap(matrix[pivot_row], matrix[column]);
      std::swap(rhs[pivot_row], rhs[column]);
    }
    for (std::size_t row = column + 1; row < dimension; ++row) {
      const double factor = matrix[row][column] / matrix[column][column];
      if (factor == 0.0) continue;
      for (std::size_t entry = column; entry < dimension; ++entry)
        matrix[row][entry] -= factor * matrix[column][entry];
      rhs[row] -= factor * rhs[column];
    }
  }
  solution.assign(dimension, 0.0);
  for (std::size_t index = dimension; index-- > 0;) {
    double accumulator = rhs[index];
    for (std::size_t entry = index + 1; entry < dimension; ++entry)
      accumulator -= matrix[index][entry] * solution[entry];
    solution[index] = accumulator / matrix[index][index];
    if (!std::isfinite(solution[index])) return std::nullopt;
  }
  return solution;
}

}  // namespace symmath::internal
