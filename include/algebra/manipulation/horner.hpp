#pragma once
// ── Horner form: nested multiplication layout ──────────────────────────────────
// horner_form(x^3 + 2x^2 + 3x + 4, "x") → ((x + 2) * x + 3) * x + 4
//
// For a univariate polynomial [a_0, a_1, ..., a_n] in var, builds:
//   a_n, then (a_n * var + a_{n-1}), then (... * var + a_{n-2}), ...
// Multivariate: the coefficients are sub-polynomials in other variables
// (reconstructed via from_polynomial on the grouped sub-maps).

#include <algebra/manipulation/expand.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/simplify/simplify.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <string_view>
#include <vector>

namespace algebra {

[[nodiscard]] auto horner_form(UExpr e, std::string_view var)
    -> UExpr;

}  // namespace algebra
