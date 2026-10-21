#pragma once
// ── Polynomial coefficient extraction ─────────────────────────────────────────
// Public wrappers over the internal try_to_polynomial machinery:
//   is_polynomial(e)         → bool
//   coefficient(e, var, n)  → optional<NumValue>
//   coefficient_list(e, var) → vector<NumValue> [a_0, ..., a_n]

#include <algebra/manipulation/expand.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/polynomial/polynomial.hpp>

#include <optional>
#include <string_view>
#include <vector>

namespace algebra {

// True when `e` is a polynomial (no function calls, no division by variables,
// no negative/fractional exponents, no Real coefficients).
[[nodiscard]] auto is_polynomial(const Expr& e) -> bool;

// Extract the coefficient of var^n in the polynomial `e`.
// Returns nullopt if e is not a polynomial or the degree is absent.
[[nodiscard]] auto coefficient(const Expr& e, std::string_view var,
                               int n) -> std::optional<NumValue>;

// All coefficients [a_0, a_1, ..., a_n] in ascending degree of `var`.
// Returns empty vector if e is not a univariate polynomial in var.
[[nodiscard]] auto coefficient_list(const Expr& e, std::string_view var)
    -> std::vector<NumValue>;

// Extract the highest exponent of `var` in the expression `e`.
// Evaluates polynomial structure first, falling back to an AST traversal.
[[nodiscard]] auto exponent(const Expr& e, std::string_view var) -> int;

}  // namespace algebra
