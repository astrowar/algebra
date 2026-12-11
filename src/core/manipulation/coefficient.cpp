// ── Definitions for <algebra/coefficient.hpp> (compiled once, not per TU)─────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/coefficient.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include "core/polynomial/polynomial_detail.hpp"
#include "core/expr/expr_shape.hpp"

#include <limits>
#include <optional>
#include <string_view>
#include <vector>

namespace algebra {
namespace {

// A degree the public int-returning readers can hand back. An exponent that does
// not fit an `int` is reported as -1 ("no usable degree") instead of narrowed —
// the same sentinel detail::collect::degree_in uses (ISSUES.md R24).
auto degree_for_index(std::int64_t d) -> int {
    if (d > static_cast<std::int64_t>(std::numeric_limits<int>::max())) return -1;
    return static_cast<int>(d);
}

}  // namespace

auto is_polynomial(const Expr& e) -> bool {
    detail::polynomial::CoefficientMap m;
    return detail::polynomial::try_to_polynomial(e, m);
}

auto coefficient(const Expr& e, std::string_view var,
                 int n) -> std::optional<NumValue> {
    if (expr_too_deep(e)) return std::nullopt;   // refusal, not a crash
    detail::polynomial::CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(e, m))
        return std::nullopt;
    // Borda: o nome vira IDENTIDADE uma vez; o resto compara ids (P4). Um nome nunca
    // internado nao casa com nada -- recusa honesta, nunca uma entrada fantasma.
    const SymbolId v = find_symbol(var);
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
    const SymbolId v = find_symbol(var);
    for (const auto& [mon, c] : m) {
        (void)c;
        // If the monomial involves other variables, it's not univariate.
        for (const auto& [id, d] : mon)
            if (id != v)
                return {};
    }
    // The list is indexed by degree, so this is where an int64 degree has to
    // stop being an index. Under the ceiling try_to_polynomial applies here
    // (kDefaultMaxPolyDegree) the guard cannot trigger; it is here so raising
    // that ceiling elsewhere cannot turn a huge exponent into a huge allocation.
    const auto max_deg = detail::polynomial::degree_in_var(m, v);
    if (max_deg > kDefaultMaxPolyDegree) return {};

    std::vector<NumValue> result(static_cast<std::size_t>(max_deg) + 1,
                                 NumValue{std::int64_t{0}});
    for (const auto& [mon, c] : m)
        result[static_cast<std::size_t>(detail::polynomial::degree_of_var(mon, v))]
            = NumValue{c};
    return result;
}
auto exponent(const Expr& e, std::string_view var) -> int {
    using E = Expr;
    const SymbolId v = find_symbol(var);   // resolve UMA vez na borda
    detail::polynomial::CoefficientMap m;
    if (detail::polynomial::try_to_polynomial(e, m))
        return degree_for_index(detail::polynomial::degree_in_var(m, v));

    std::int64_t max_e = 0;
    auto rec = [&](auto&& self, const Expr& n) -> void {
        if (n.op == E::Op::Variable && name_eq(n.name(), var)) {
            if (max_e < 1) max_e = 1;
        } else if (auto p = detail::expr::as_var_power(n, var)) {
            if (*p > max_e) max_e = *p;
        }
        if (n.lhs) self(self, *n.lhs);
        if (n.rhs) self(self, *n.rhs);
        for (auto& a : n.args()) if (a) self(self, *a);
    };
    rec(rec, e);
    return degree_for_index(max_e);
}

}  // namespace algebra
