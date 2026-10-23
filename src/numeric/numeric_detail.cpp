// ── Definitions for <algebra/numeric_detail.hpp> (compiled once, not per TU) ──
#include <algebra/numeric/numeric_detail.hpp>

#include <cstdint>
#include <limits>
#include <optional>

namespace algebra::detail::numeric {

auto gcd_exact(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t> {
    using Lim = std::numeric_limits<std::int64_t>;
    // |INT64_MIN| is not an int64, and `-INT64_MIN` is signed overflow (UB):
    // refuse instead of wrapping the operand the Euclid step would use.
    if (a == Lim::min() || b == Lim::min()) return std::nullopt;
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b) { const std::int64_t t = b; b = a % b; a = t; }
    return a;
}

auto rational_gcd(const Rational& a, const Rational& b) -> Rational {
    const __int128 na = a.numerator();
    const __int128 da = a.denominator();
    const __int128 nb = b.numerator();
    const __int128 db = b.denominator();
    __int128 x = na * db;
    if (x < 0) x = -x;
    __int128 y = nb * da;
    if (y < 0) y = -y;
    while (y) {
        const __int128 t = y;
        y = x % y;
        x = t;
    }
    const __int128 d = da * db;
    if (x > std::numeric_limits<std::int64_t>::max()
        || d > std::numeric_limits<std::int64_t>::max())
        return Rational{1};
    return Rational{static_cast<std::int64_t>(x), static_cast<std::int64_t>(d)};
}

}  // namespace algebra::detail::numeric
