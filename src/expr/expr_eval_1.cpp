// ── Definitions for <algebra/expr_eval.hpp> (compiled once, not per TU)───────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <expr.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/numeric/int128.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/expr/expr_eval.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <string_view>

namespace algebra::detail::expr {

auto mul_overflow(std::int64_t x, std::int64_t y)
    -> bool {
    const Int128 p = static_cast<Int128>(x) * y;
    return p > std::numeric_limits<std::int64_t>::max()
        || p < std::numeric_limits<std::int64_t>::min();
}

auto isqrt(std::int64_t x)
    -> std::optional<std::int64_t> {
    // Negative inputs have no integer square root. Refusing here also keeps
    // every caller honest: sqrt(double(negative)) is NaN, and casting NaN to
    // int64 is undefined behavior (UBSan caught it via a negative
    // discriminant reaching the quadratic solver).
    if (x < 0) return std::nullopt;
    std::int64_t r = static_cast<std::int64_t>(std::sqrt(static_cast<double>(x)));
    while (static_cast<Int128>(r) * r < x) ++r;
    while (r > 0 && static_cast<Int128>(r) * r > x) --r;
    if (static_cast<Int128>(r) * r == x) return r;
    return std::nullopt;
}
}  // namespace algebra::detail::expr
