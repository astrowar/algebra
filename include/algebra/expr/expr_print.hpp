#pragma once
// ── Expression tree — printing (internal) ─────────────────────────────────────
// The body of Expr::print_into(), split out of expr.hpp so both stay ≤ 200
// lines. Pulled in at the bottom of <algebra/expr.hpp>, by which time Expr
// is complete.
#include <algebra/expr/expr_core.hpp>

#include <sstream>
#include <string>

namespace algebra {
namespace detail {
namespace expr {

// Operator precedence ranks for parenthesization (lower binds looser).
inline constexpr int prec_add = 0;
inline constexpr int prec_mul = 1;
inline constexpr int prec_pow = 2;

// Print with parenthesization relative to parent_prec (see Expr::print).
void print_into_impl(std::ostringstream& os, const Expr& n, int parent_prec, int depth = 0, int max_depth = -1);

}  // namespace expr
}  // namespace detail
} // namespace algebra
