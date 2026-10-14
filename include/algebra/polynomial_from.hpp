#pragma once
// ── Polynomial → Expr conversion ─────────────────────────────────────────────
// Convert a CoefficientMap (polynomial detail) back into an Expr tree.
// Used by expand for integer power expansion, and by collect/factor for
// reconstructing results.
//
//   Empty map            → Number(0)
//   Empty monomial        → Number(coeff)   (constant term)
//   Single monomial c·x^n → Mul(Number(c), Pow(Variable(x), n))
//   Multiple monomials    → left-leaning Add chain
//
// Coefficients are Rational; they print as "3/2" etc. Negative coefficients
// produce a Neg wrapper around the term.

#include <algebra/expr.hpp>
#include <algebra/polynomial_detail.hpp>

#include <algorithm>
#include <memory>
#include <utility>

namespace algebra {
namespace detail {
namespace polynomial {

[[nodiscard]] inline auto from_polynomial(const CoefficientMap& m)
    -> std::unique_ptr<Expr> {
    using E = Expr;
    using NV = NumValue;

    if (m.empty())
        return E::number(NV{std::int64_t{0}});

    // Collect terms as unique_ptr<Expr>.
    std::vector<std::unique_ptr<E>> terms;
    terms.reserve(m.size());

    for (auto& [mon, coeff] : m) {
        // Build the variable-part: x^a * y^b * ...
        std::unique_ptr<E> var_part;
        for (const auto& [name, exp] : mon) {
            auto var = E::variable(name);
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

        std::unique_ptr<E> term;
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

}  // namespace polynomial
}  // namespace detail
}  // namespace algebra
