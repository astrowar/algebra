// ── Definitions for <algebra/numeric_detail.hpp> (compiled once, not per TU) ──
#include <algebra/numeric/int128.hpp>
#include <algebra/numeric/numeric_detail.hpp>

#include <cstdint>
#include <limits>
#include <optional>

namespace algebra::detail::numeric {

auto rational_gcd(const Rational& a, const Rational& b) -> Rational {
    const Int128 na = a.numerator();
    const Int128 da = a.denominator();
    const Int128 nb = b.numerator();
    const Int128 db = b.denominator();
    Int128 x = na * db;
    if (x < 0) x = -x;
    Int128 y = nb * da;
    if (y < 0) y = -y;
    while (y) {
        const Int128 t = y;
        y = x % y;
        x = t;
    }
    const Int128 d = da * db;
    if (x > std::numeric_limits<std::int64_t>::max()
        || d > std::numeric_limits<std::int64_t>::max())
        return Rational{1};
    return Rational{static_cast<std::int64_t>(x), static_cast<std::int64_t>(d)};
}

}  // namespace algebra::detail::numeric
