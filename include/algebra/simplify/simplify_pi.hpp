#pragma once
// ── Simplification — pi-multiple matching + exact tables (Phase 5, internal) ──
// Expresses sub-trees in the linear basis {1, pi} and evaluates
// sin/cos/tan(k·pi) exactly. Part of the split of the former
// simplify_detail.hpp. Linear arithmetic runs in NumValue: exact (Int/
// Rational) while every coefficient is exact, promoting to Real when a
// floating-point literal appears — so halves (pi/2) always survive.
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>

#include <cmath>
#include <cstdint>
#include <functional>
#include <optional>

namespace algebra {
namespace detail {
namespace simplify {

// Express e in the linear basis {1, pi}, i.e. e = a + b·pi, returning b when
// a == 0 (a pure multiple k·pi). nullopt when e involves another variable,
// pi^2, a function, or division by a non-constant.
[[nodiscard]] auto match_pi_multiple(const Expr& e) -> std::optional<NumValue>;

// Exact tables for sin(k·pi), cos(k·pi), tan(k·pi). k may be any (rational)
// multiple; only the values where the function is exactly representable are
// returned (always one of -1, 0, +1).
[[nodiscard]] auto sin_pi_multiple(const NumValue& k) -> std::optional<std::int64_t>;

[[nodiscard]] auto cos_pi_multiple(const NumValue& k) -> std::optional<std::int64_t>;

[[nodiscard]] auto tan_pi_multiple(const NumValue& k) -> std::optional<std::int64_t>;

}  // namespace simplify
}  // namespace detail
} // namespace algebra
