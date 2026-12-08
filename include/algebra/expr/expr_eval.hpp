#pragma once
// ── Expression tree — evaluation (internal) ───────────────────────────────────
// The body of Expr::evaluate(), split out of expr.hpp. Evaluates a mixed-kind
// tree to a single promoted NumValue (Int < Rational < Real).
#include <algebra/expr/expr_core.hpp>
#include <algebra/numeric/numeric.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#include <string>
#include <string_view>

namespace algebra {
namespace detail {
namespace expr {

// int64 multiply with overflow detection (GCC/Clang __int128).
[[nodiscard]] auto mul_overflow(std::int64_t x, std::int64_t y)
    -> bool;

// Exact non-negative integer square root (checked) or nullopt.
[[nodiscard]] auto isqrt(std::int64_t x)
    -> std::optional<std::int64_t>;

// `numeric_mode` is the N() contract (see <algebra/numeric/numeric.hpp>):
// the closest representation, never an error where a value exists —
// irrational sqrt and transcendentals of exact arguments promote to Real
// instead of refusing. Default false keeps evaluate()'s exact-only contract.
[[nodiscard]] auto evaluate_impl(const Expr& n, std::string* err = nullptr,
                                 bool numeric_mode = false) -> NumValue;

}  // namespace expr
}  // namespace detail
} // namespace algebra
