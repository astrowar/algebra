#pragma once
// ── Factor terms: extract the greatest common monomial factor ─────────────────
// factor_terms(6*x^2 + 9*x, "x") → 3 * x * (2*x + 3)
//
// Unlike factor() (which attempts algebraic factoring), factor_terms only
// extracts the GCD of all monomial coefficients and the minimum variable
// power shared by every term.

#include <algebra/manipulation/expand.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/simplify/simplify.hpp>

#include <algorithm>
#include <memory>
#include <string_view>

namespace algebra {

[[nodiscard]] auto factor_terms(UExpr e, std::string_view var)
    -> UExpr;

}  // namespace algebra
