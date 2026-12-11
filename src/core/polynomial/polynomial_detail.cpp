// ── Definitions for <algebra/polynomial_detail.hpp> (compiled once, not per TU)───────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/polynomial/polynomial_detail.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <vector>
namespace algebra::detail::polynomial {
// Variable PRIORITY: grevlex is defined over an ordering of the variables, and the
// ordering this library has always used is ALPHABETICAL over names (see the note in
// polynomial_types.hpp). The monomials themselves are keyed by SymbolId, so the order is
// recovered by decoding each key — inside THIS function only. That is the one legitimate
// place text survives in the polynomial layer: a priority is a convention about NAMES, not
// about identity. Exit path when it stops being needed: the registry hands out a rank per
// id (alphabetical at intern time), and this comparator compares integers.
namespace {

// The variable list of a comparison, ordered by name ASCENDING. This runs on EVERY
// coefficient-map insert/lookup, so it avoids the heap where it can: real polynomials
// have very few variables (an inline buffer holds them), and only an exotic input falls
// back to allocation. Insertion sort beats std::sort at these sizes anyway.
constexpr std::size_t kInlineVars = 8;

class VarOrder {
public:
    [[nodiscard]] auto size() const noexcept -> std::size_t { return n_; }
    [[nodiscard]] auto operator[](std::size_t i) const noexcept -> SymbolId {
        return using_heap_ ? heap_[i] : inline_[i];
    }

    // Add `id`, keeping the list sorted by priority and free of duplicates.
    void add(SymbolId id) {
        std::size_t pos = n_;                        // append position
        for (std::size_t i = 0; i < n_; ++i) {
            if ((*this)[i] == id) return;            // already listed
            if (var_less(id, (*this)[i])) { pos = i; break; }
        }
        grow_to(n_ + 1);                             // capacity BEFORE moving anything
        for (std::size_t i = n_; i-- > pos;) at(i + 1) = at(i);
        at(pos) = id;
        ++n_;
    }

private:
    [[nodiscard]] auto at(std::size_t i) noexcept -> SymbolId& {
        return using_heap_ ? heap_[i] : inline_[i];
    }

    // Materialise the heap copy the FIRST time the inline buffer fills up; after that
    // every growth stays in the vector (no repeated copy).
    void grow_to(std::size_t need) {
        if (!using_heap_) {
            if (need <= kInlineVars) return;           // still inside the inline buffer
            heap_.assign(inline_, inline_ + kInlineVars);
            heap_.resize(need);
            using_heap_ = true;
        } else if (heap_.size() < need) {
            heap_.resize(need * 2);
        }
    }

    SymbolId inline_[kInlineVars];
    std::vector<SymbolId> heap_;
    std::size_t n_ = 0;
    bool using_heap_ = false;
};

auto ordered_vars(const Monomial& a, const Monomial& b) -> VarOrder {
    VarOrder order;
    for (const auto& [id, exp] : a) {
        (void)exp;
        order.add(id);
    }
    for (const auto& [id, exp] : b) {
        (void)exp;
        order.add(id);
    }
    return order;
}

[[nodiscard]] auto exponent_of(const Monomial& m, SymbolId v) -> std::int64_t {
    auto it = m.find(v);
    return it == m.end() ? 0 : it->second;
}

}  // namespace

auto var_less(SymbolId a, SymbolId b) -> bool { return name_of(a) < name_of(b); }

auto main_variable(const CoefficientMap& m) -> SymbolId {
    SymbolId best = kNoSymbol;
    for (const auto& [mon, c] : m) {
        (void)c;
        for (const auto& [id, deg] : mon) {
            (void)deg;
            if (best == kNoSymbol || var_less(best, id)) best = id;
        }
    }
    return best;
}

auto MonomialLess::operator()(const Monomial& a, const Monomial& b) const
    -> bool {
    // graded: total degree first.
    const std::int64_t deg_a = monomial_degree(a);
    const std::int64_t deg_b = monomial_degree(b);
    if (deg_a != deg_b) return deg_a < deg_b;

    // Lexicographic over the variables taken from the MOST preferred downwards — the very
    // walk the old code performed by iterating two name-keyed maps in reverse. At the first
    // exponent that differs, the monomial with the LARGER exponent there is the greater.
    // Walking an explicit list (instead of the map's own key order) is what keeps the order
    // correct once keys are identities: iteration order follows ids, priority follows names.
    const VarOrder vars = ordered_vars(a, b);
    for (std::size_t i = vars.size(); i-- > 0;) {
        const std::int64_t ea = exponent_of(a, vars[i]);
        const std::int64_t eb = exponent_of(b, vars[i]);
        if (ea != eb) return ea > eb;
    }
    return false;
}

auto degree_of_var(const Monomial& m, SymbolId var) -> std::int64_t {
    if (var == kNoSymbol) return 0;   // unresolved name: nothing matches, honestly
    auto it = m.find(var);
    return it == m.end() ? 0 : it->second;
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
auto degree_in_var(const CoefficientMap& m, SymbolId var) -> std::int64_t {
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
auto substitute(const CoefficientMap& m, SymbolId x,
                const Rational& t) -> std::optional<CoefficientMap> {
    CoefficientMap out;
    for (const auto& [mon, c] : m) {
        Monomial rest;
        std::int64_t ex = 0;
        for (const auto& [id, deg] : mon) {
            if (id == x && x != kNoSymbol) ex = deg;
            else rest.emplace(id, deg);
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
