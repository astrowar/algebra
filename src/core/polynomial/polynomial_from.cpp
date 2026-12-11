// ── Definitions for <algebra/polynomial_from.hpp> (compiled once, not per TU)─────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <polynomial.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>

#include <algorithm>
#include <memory>
#include <utility>

namespace algebra::detail::polynomial {

auto from_polynomial(const CoefficientMap& m)
    -> UExpr {
    using E = Expr;
    using NV = NumValue;

    if (m.empty())
        return E::number(NV{std::int64_t{0}});

    // Collect terms as UExpr.
    std::vector<UExpr> terms;
    terms.reserve(m.size());

    // Highest monomial first: the map is ordered grevlex, so walking it
    // backwards presents x^3 + 3x^2y + 3xy^2 + y^3 rather than starting from
    // the constant/y-power end. This is the same direction `combine_add_terms`
    // sorts additive terms in, so a polynomial looks the same whether it came
    // out of expand(), together() or simplify().
    for (auto it = m.rbegin(); it != m.rend(); ++it) {
        const auto& mon = it->first;
        const auto& coeff = it->second;
        // Build the variable-part: x^a * y^b * ...
        UExpr var_part;
        for (const auto& [id, exp] : mon) {
            // Rebuilding the tree from an identity DECODES through the registry: this is
            // the presentation edge (map → Expr), the one place text legitimately returns.
            auto var = E::variable(name_of(id));
            auto term = (exp == 1)
                ? std::move(var)
                : E::pow(std::move(var), E::number(NV{exp}));
            var_part = var_part
                ? E::mul(std::move(var_part), std::move(term))
                : std::move(term);
        }

        // Attach the coefficient.
        auto abs_coeff = (coeff < Rational{0}) ? -coeff : coeff;
        bool negative = (coeff < Rational{0});

        UExpr term;
        if (var_part) {
            // Multiply coefficient into the variable product.
            if (abs_coeff == Rational{1})
                term = std::move(var_part);
            else
                term = E::mul(E::number(NV{abs_coeff}), std::move(var_part));
        } else {
            // Constant term (empty monomial).
            term = E::number(NV{abs_coeff});
        }

        if (negative)
            term = E::neg(std::move(term));

        terms.push_back(std::move(term));
    }

    if (terms.size() == 1)
        return std::move(terms.front());

    // Left-leaning Add chain.
    auto result = std::move(terms.front());
    for (std::size_t i = 1; i < terms.size(); ++i)
        result = E::add(std::move(result), std::move(terms[i]));
    return result;
}
}  // namespace algebra::detail::polynomial
