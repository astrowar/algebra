// ── Definitions for <algebra/polynomial_detail.hpp> (compiled once, not per TU)───────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/polynomial/polynomial_detail.hpp>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <string_view>
namespace algebra::detail::polynomial {
auto MonomialLess::operator()(const Monomial& a, const Monomial& b) const
    -> bool {
    // graded: total degree first.
    const std::int64_t deg_a = monomial_degree(a);
    const std::int64_t deg_b = monomial_degree(b);
    if (deg_a != deg_b) return deg_a < deg_b;
    // reverse lexicographic: walk the variables from the least preferred
    // (alphabetically last) upwards; at the first exponent that differs, the
    // monomial with the smaller exponent there is the greater one. Both maps
    // are walked in descending name order, so the larger current name is the
    // next variable in that walk.
    auto ia = a.rbegin();
    auto ib = b.rbegin();
    while (ia != a.rend() && ib != b.rend()) {
        if (ia->first == ib->first) {
            if (ia->second != ib->second) return ia->second > ib->second;
            ++ia;
            ++ib;
        } else if (ia->first > ib->first) {
            if (ia->second != 0) return true;   // a has it, b does not
            ++ia;
        } else {
            if (ib->second != 0) return false;  // b has it, a does not
            ++ib;
        }
    }
    while (ia != a.rend()) {
        if (ia->second != 0) return true;
        ++ia;
    }
    while (ib != b.rend()) {
        if (ib->second != 0) return false;
        ++ib;
    }
    return false;
}
auto degree_of_var(const Monomial& m, std::string_view var) -> std::int64_t {
    for (const auto& [name, exp] : m)
        if (name == var) return exp;
    return 0;
}
auto monomial_degree(const Monomial& m) -> std::int64_t {
    std::int64_t d = 0;
    for (const auto& [name, exp] : m) d += exp;
    return d;
}
auto max_total_degree(const CoefficientMap& m) -> std::int64_t {
    std::int64_t best = 0;
    for (const auto& [mon, c] : m) {
        (void)c;
        const auto d = monomial_degree(mon);
        if (d > best) best = d;
    }
    return best;
}
auto degree_in_var(const CoefficientMap& m, std::string_view var) -> std::int64_t {
    std::int64_t best = 0;
    for (const auto& [mon, c] : m) {
        (void)c;
        const auto d = degree_of_var(mon, var);
        if (d > best) best = d;
    }
    return best;
}
auto fits_mul(std::int64_t a, std::int64_t b) -> bool {
    if (a == 0 || b == 0) return true;
    const std::uint64_t ua = a < 0 ? std::uint64_t(-(a + 1)) + 1u : std::uint64_t(a);
    const std::uint64_t ub = b < 0 ? std::uint64_t(-(b + 1)) + 1u : std::uint64_t(b);
    return ua <= std::uint64_t(std::numeric_limits<std::int64_t>::max()) / ub;
}
auto fits_add(std::int64_t a, std::int64_t b) -> bool {
    if (b > 0 && a > std::numeric_limits<std::int64_t>::max() - b) return false;
    if (b < 0 && a < std::numeric_limits<std::int64_t>::min() - b) return false;
    return true;
}
auto safe_mul(const Rational& a, const Rational& b)
    -> std::optional<Rational> {
    if (!fits_mul(a.numerator(), b.numerator()) ||
        !fits_mul(a.denominator(), b.denominator()))
        return std::nullopt;
    return a * b;
}
auto safe_add(const Rational& a, const Rational& b)
    -> std::optional<Rational> {
    if (!fits_mul(a.numerator(), b.denominator()) ||
        !fits_mul(b.numerator(), a.denominator()) ||
        !fits_mul(a.denominator(), b.denominator()))
        return std::nullopt;
    if (!fits_add(a.numerator() * b.denominator(), b.numerator() * a.denominator()))
        return std::nullopt;
    return a + b;
}
auto safe_sub(const Rational& a, const Rational& b)
    -> std::optional<Rational> {
    return safe_add(a, -b);
}
auto add_term(CoefficientMap& m, const Monomial& mon,
              const Rational& c) -> bool {
    auto it = m.find(mon);
    if (it == m.end()) {
        if (c != Rational{0}) m.emplace(mon, c);
        return true;
    }
    auto s = safe_add(it->second, c);
    if (!s) return false;
    it->second = *s;
    if (it->second == Rational{0}) m.erase(it);
    return true;
}
auto add_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap> {
    CoefficientMap out = a;
    for (const auto& [mon, c] : b)
        if (!add_term(out, mon, c)) return std::nullopt;
    return out;
}
auto sub_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap> {
    // Fast path: a - a = 0; one map comparison instead of the full subtraction.
    if (a.size() == b.size() && a == b) return CoefficientMap{};
    CoefficientMap out = a;
    for (const auto& [mon, c] : b)
        if (!add_term(out, mon, -c)) return std::nullopt;
    return out;
}
auto mul_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap> {
    if (a.empty() || b.empty()) return CoefficientMap{};
    // Fast path: a unit (the constant 1) times anything is that thing.
    if (is_one(a)) return b;
    if (is_one(b)) return a;
    CoefficientMap out;
    for (const auto& [ma, ca] : a)
        for (const auto& [mb, cb] : b) {
            Monomial mon = ma;
            for (const auto& [name, deg] : mb) {
                if (deg > std::numeric_limits<std::int64_t>::max() - mon[name])
                    return std::nullopt;
                mon[name] += deg;
            }
            auto c = safe_mul(ca, cb);
            if (!c) return std::nullopt;
            if (!add_term(out, mon, *c)) return std::nullopt;
        }
    return out;
}
auto pow_map(const CoefficientMap& base, std::int64_t k)
    -> std::optional<CoefficientMap> {
    if (k < 0) return std::nullopt;      // negative multiplicity: not a power of a map
    // Fast paths: 1^k = 1 for any k, and 0^k = 0 for k > 0 -- both skip the
    // k-fold multiplication entirely.
    if (k == 0 || is_one(base)) {
        CoefficientMap out;
        if (!add_term(out, Monomial{}, Rational{1})) return std::nullopt;  // 1
        return out;
    }
    if (base.empty()) return CoefficientMap{};   // 0^k = 0 (k > 0)
    CoefficientMap out;
    if (!add_term(out, Monomial{}, Rational{1})) return std::nullopt;  // 1
    for (std::int64_t i = 0; i < k; ++i) {
        auto next = mul_map(out, base);
        if (!next) return std::nullopt;   // coefficients or exponents out of range
        out = std::move(*next);
    }
    return out;
}
auto safe_pow_int(const Rational& t, std::int64_t i)
    -> std::optional<Rational> {
    Rational acc{1};
    for (std::int64_t k = 0; k < i; ++k) {
        if (!fits_mul(acc.numerator(), t.numerator()) ||
            !fits_mul(acc.denominator(), t.denominator()))
            return std::nullopt;
        acc *= t;
    }
    return acc;
}
auto substitute(const CoefficientMap& m, const std::string& x,
                const Rational& t) -> std::optional<CoefficientMap> {
    CoefficientMap out;
    for (const auto& [mon, c] : m) {
        Monomial rest;
        std::int64_t ex = 0;
        for (const auto& [name, deg] : mon) {
            if (name == x) ex = deg;
            else rest.emplace(name, deg);
        }
        auto p = safe_pow_int(t, ex);
        if (!p) return std::nullopt;
        auto term = safe_mul(c, *p);
        if (!term) return std::nullopt;
        if (!add_term(out, rest, *term)) return std::nullopt;
    }
    return out;
}
}  // namespace algebra::detail::polynomial
