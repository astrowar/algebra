// ── Definitions for <algebra/horner.hpp> (compiled once, not per TU)──────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/manipulation/horner.hpp>

// The header declares horner_form(UExpr, string_view) and nothing else; the nested-
// multiplication layout below needs the polynomial machinery, so this file names it.
#include <algebra/manipulation/expand.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/simplify/simplify.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <string_view>
#include <vector>

namespace algebra {

auto horner_form(UExpr e, std::string_view var)
    -> UExpr {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (expr_too_deep(e)) return e;
    using CoefficientMap = detail::polynomial::CoefficientMap;
    using Monomial = detail::polynomial::Monomial;

    auto expanded = expand(std::move(e));
    CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(*expanded, m))
        return expanded;
    if (m.empty())
        return expanded;

    const SymbolId v = find_symbol(var);   // nome -> identidade, UMA vez (borda)

    // Find max degree in `var`.
    int max_deg = 0;
    for (const auto& [mon, c] : m) {
        (void)c;
        auto it = mon.find(v);
        if (it != mon.end())
            max_deg = std::max(max_deg, static_cast<int>(it->second));
    }

    // Group by degree in `var`; each group is a polynomial in other vars.
    std::vector<CoefficientMap> by_deg(max_deg + 1);
    for (const auto& [mon, c] : m) {
        Monomial rest;
        int deg = 0;
        for (const auto& [id, d] : mon) {
            if (id == v) deg = static_cast<int>(d);
            else rest.emplace(id, d);
        }
        if (!detail::polynomial::add_term(by_deg[deg], rest, c))
            return expanded;   // coefficient overflow: leave the sum as it is
    }

    // Build nested: start from highest degree.
    UExpr acc;
    for (int d = max_deg; d >= 0; --d) {
        auto coeff = detail::polynomial::from_polynomial(by_deg[d]);
        if (!acc) {
            acc = std::move(coeff);
        } else {
            // The tree is rebuilt from the IDENTITY: decoding happens here, at the
            // edge that produces expressions — not per comparison.
            auto var_node = Expr::variable(name_of(v));
            auto mul = Expr::mul(std::move(acc), std::move(var_node));
            acc = Expr::add(std::move(mul), std::move(coeff));
        }
    }

    return simplify(std::move(acc));
}
}  // namespace algebra
