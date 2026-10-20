// ── Definitions for <algebra/coefficient.hpp> (compiled once, not per TU)─────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/coefficient.hpp>

#include <optional>
#include <string_view>
#include <vector>

namespace algebra {

auto is_polynomial(const Expr& e) -> bool {
    detail::polynomial::CoefficientMap m;
    return detail::polynomial::try_to_polynomial(e, m);
}

auto coefficient(const Expr& e, std::string_view var,
                 int n) -> std::optional<NumValue> {
    detail::polynomial::CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(e, m))
        return std::nullopt;
    const std::string v{var};
    detail::polynomial::Monomial target{{v, static_cast<std::int64_t>(n)}};
    auto it = m.find(target);
    if (it == m.end()) return std::nullopt;
    return NumValue{it->second};
}

auto coefficient_list(const Expr& e, std::string_view var)
    -> std::vector<NumValue> {
    detail::polynomial::CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(e, m))
        return {};
    const std::string v{var};
    // Find max degree in `var`.
    int max_deg = 0;
    for (const auto& [mon, c] : m) {
        (void)c;
        auto it = mon.find(v);
        if (it != mon.end())
            max_deg = std::max(max_deg, static_cast<int>(it->second));
        // If the monomial involves other variables, it's not univariate.
        for (const auto& [name, d] : mon)
            if (name != v)
                return {};
    }
    std::vector<NumValue> result(max_deg + 1, NumValue{std::int64_t{0}});
    for (const auto& [mon, c] : m) {
        auto it = mon.find(v);
        int deg = (it != mon.end()) ? static_cast<int>(it->second) : 0;
        result[deg] = NumValue{c};
    }
    return result;
}
}  // namespace algebra
