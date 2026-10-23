// ── Definitions for <algebra/coefficient.hpp> (compiled once, not per TU)─────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/coefficient.hpp>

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
    if (e.too_deep()) return std::nullopt;   // refusal, not a crash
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
auto exponent(const Expr& e, std::string_view var) -> int {
    using E = Expr;
    detail::polynomial::CoefficientMap m;
    if (detail::polynomial::try_to_polynomial(e, m)) {
        int max_e = 0;
        for (const auto& [mon, c] : m) {
            auto it = mon.find(std::string(var));
            if (it != mon.end() && it->second > max_e) {
                max_e = static_cast<int>(it->second);
            }
        }
        return max_e;
    }

    int max_e = 0;
    auto rec = [&](auto&& self, const Expr& n) -> void {
        if (n.op == E::Op::Variable && n.name == var) {
            max_e = std::max(max_e, 1);
        } else if (n.op == E::Op::Pow && n.lhs->op == E::Op::Variable && n.lhs->name == var && n.rhs->op == E::Op::Number) {
            auto p = n.rhs->num.as_int();
            if (p) max_e = std::max(max_e, static_cast<int>(*p));
        }
        if (n.lhs) self(self, *n.lhs);
        if (n.rhs) self(self, *n.rhs);
        for (auto& a : n.args) if (a) self(self, *a);
    };
    rec(rec, e);
    return max_e;
}

}  // namespace algebra
