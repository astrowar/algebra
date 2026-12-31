// dense_coeffs_detail.hpp — folha de dependência: DensePoly + univariate_coeffs
// (único consumo de solve_detail.hpp por integrate.cpp/integrate_pv.cpp).
// Evita failure.hpp, sqrt_detail.hpp e o resto de solve_detail.hpp nesses TUs.
// A definição continua em solve_detail.cpp, em symmath::solver_detail.
#pragma once

#include <cstddef>
#include <limits>
#include <optional>

#include "internal/dense_rat_poly.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {
namespace solver_detail {

using DensePoly = densepoly::Dense;

// Coeficientes densos de um polinômio univariado em grau crescente, ou nullopt
// quando há outro átomo ou forma não polynomializável.
std::optional<DensePoly> univariate_coeffs(const Expression& expr, const Expression& var,
                                           const Assumptions& assumptions,
                                           std::size_t max_degree =
                                               std::numeric_limits<std::size_t>::max());

}  // namespace solver_detail
}  // namespace symmath
