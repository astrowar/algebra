#pragma once
// ── Factor ─────────────────────────────────────────────────────────────────────
// Attempt to factor a polynomial expression. Tries, in order:
//   1. Difference of squares: x^2 - a^2 → (x-a)(x+a)
//      (includes x^2 - c where c is a perfect square)
//   2. Quadratic: ax^2 + bx + c with perfect-square discriminant
//      → a * (x - r1) * (x - r2)
//   3. Fallback: return unchanged.
//
// For non-polynomial inputs the expression is returned unchanged.

#include <algebra/expr.hpp>
#include <algebra/expr_eval.hpp>
#include <algebra/expand.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/simplify.hpp>

#include <map>
#include <memory>
#include <string>

namespace algebra {

struct FactorResult {
    std::unique_ptr<Expr> factored;
    bool      changed = false;
    std::string method;
};

[[nodiscard]] inline auto factor(std::unique_ptr<Expr> e) -> FactorResult {
    using E = Expr;
    using NV = NumValue;

    // ── Difference of squares ─────────────────────────────────────────────
    // Patterns: Sub(Pow(x,2), Pow(y,2)) or Sub(Pow(x,2), Number(c)) where c
    // is a perfect square, or the symmetric case.
    if (e->op == E::Op::Sub) {
        // Extract the "base" from a squared term: Pow(x, 2) → x, Number(c)
        // where c is a perfect square → isqrt(c).
        auto base_of = [](const E& p) -> std::unique_ptr<E> {
            if (p.op == E::Op::Pow
                && p.rhs && p.rhs->op == E::Op::Number
                && p.rhs->num == NV{std::int64_t{2}})
                return p.lhs->clone();
            if (p.op == E::Op::Number) {
                // Treat a constant as its own square root if perfect square.
                auto v = p.num.as_int();
                if (v && *v >= 0) {
                    auto r = detail::expr::isqrt(*v);
                    if (r) return E::number(NV{*r});
                }
                if (p.num == NV{std::int64_t{1}})
                    return E::number(NV{std::int64_t{1}});
                if (p.num == NV{std::int64_t{0}})
                    return E::number(NV{std::int64_t{0}});
            }
            return nullptr;
        };

        auto bx = base_of(*e->lhs);
        auto by = base_of(*e->rhs);
        if (bx && by) {
            auto diff = E::sub(bx->clone(), by->clone());
            auto sum  = E::add(std::move(by), std::move(bx));
            auto result = E::mul(std::move(diff), std::move(sum));
            return {simplify(std::move(result)), true, "difference_of_squares"};
        }
    }

    // ── Quadratic: ax^2 + bx + c ──────────────────────────────────────────
    auto vars = e->free_variables();
    std::string var;
    for (auto& v : vars)
        if (!is_math_constant(v)) { var = v; break; }
    if (var.empty()) return {std::move(e), false, {}};

    detail::polynomial::CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(*e, m))
        return {std::move(e), false, {}};

    bool univariate = true;
    for (const auto& [mon, c] : m)
        for (const auto& [name, d] : mon)
            if (name != var) { univariate = false; break; }
    if (!univariate) return {std::move(e), false, {}};

    Rational c0{0}, c1{0}, c2{0};
    bool degree_gt_2 = false;
    for (const auto& [mon, coeff] : m) {
        std::int64_t deg = 0;
        for (const auto& [name, d] : mon)
            if (name == var) deg = d;
        if (deg > 2) { degree_gt_2 = true; break; }
        if (deg == 0) c0 = coeff;
        else if (deg == 1) c1 = coeff;
        else if (deg == 2) c2 = coeff;
    }
    if (degree_gt_2 || c2 == Rational{0})
        return {std::move(e), false, {}};

    auto disc = c1 * c1 - Rational{4} * c2 * c0;
    if (disc < Rational{0})
        return {std::move(e), false, {}};

    auto sn = detail::expr::isqrt(disc.numerator());
    auto sd = detail::expr::isqrt(disc.denominator());
    if (!sn || !sd)
        return {std::move(e), false, {}};

    auto sqrt_disc = Rational{*sn, *sd};
    auto r1 = (-c1 + sqrt_disc) / (Rational{2} * c2);
    auto r2 = (-c1 - sqrt_disc) / (Rational{2} * c2);

    auto build_root = [&](Rational r) -> std::unique_ptr<E> {
        auto x = E::variable(var);
        auto rv = E::number(NV{r});
        return E::sub(std::move(x), std::move(rv));
    };
    auto product = E::mul(build_root(r1), build_root(r2));

    if (c2 != Rational{1}) {
        auto coeff = E::number(NV{c2});
        product = E::mul(std::move(coeff), std::move(product));
    }
    return {simplify(std::move(product)), true, "quadratic"};
}

} // namespace algebra
