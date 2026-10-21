// ── Definitions for <algebra/simplify_combine.hpp> (fraction rules) ──────────
// gather_fractions and cancel_division_factors: the fraction rules invoked
// from the simplify driver (src/simplify.cpp). Compiled once, not per TU.
#include <algebra/simplify/simplify_combine.hpp>

#include <algebra/polynomial/polynomial.hpp>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::simplify {

namespace {

// (scalar coefficient, variable -> exponent) when `t` is a Number, Variable,
// Pow(Variable, Number) or a Neg/Mul of those (scalar times monomial);
// false otherwise.
bool extract_monomial(const Expr& t, Rational& coeff,
                      std::map<std::string, std::int64_t>& vars) {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:
            if (t.num.is_real()) return false;  // exact cancel needs an exact scalar
            coeff = t.num.to_rational();
            vars.clear();
            return true;
        case E::Op::Variable:
            coeff = Rational{1};
            vars.clear();
            vars.emplace(t.name, 1);
            return true;
        case E::Op::Pow:
            if (t.lhs->op == E::Op::Variable && t.rhs->op == E::Op::Number) {
                auto e = t.rhs->num.as_int();
                if (e && *e >= 0) {
                    coeff = Rational{1};
                    vars.clear();
                    if (*e > 0) vars.emplace(t.lhs->name, *e);
                    return true;
                }
            }
            return false;
        case E::Op::Neg: {
            std::map<std::string, std::int64_t> inner;
            if (!extract_monomial(*t.lhs, coeff, inner)) return false;
            coeff = -coeff;
            vars = std::move(inner);
            return true;
        }
        case E::Op::Mul: {
            Rational ca{1}, cb{1};
            std::map<std::string, std::int64_t> va, vb;
            if (!extract_monomial(*t.lhs, ca, va) || !extract_monomial(*t.rhs, cb, vb))
                return false;
            coeff = ca * cb;
            for (auto& [name, e] : va) vars[name] += e;
            for (auto& [name, e] : vb) vars[name] += e;
            return true;
        }
        default:
            return false;
    }
}

// GCD of two exact rationals (possibly signed), 128-bit guarded:
// gcd(p1/q1, p2/q2) = gcd(p1*q2, p2*q1) / (q1*q2).
// Returns 1 when the result would leave int64 (the caller then cancels
// nothing rather than guess).
auto gcd_of_two(const Rational& a, const Rational& b) -> Rational {
    const __int128 na = a.numerator();
    const __int128 da = a.denominator();
    const __int128 nb = b.numerator();
    const __int128 db = b.denominator();
    __int128 x = na * db;
    if (x < 0) x = -x;
    __int128 y = nb * da;
    if (y < 0) y = -y;
    while (y) {
        const __int128 t = y;
        y = x % y;
        x = t;
    }
    const __int128 d = da * db;
    if (x > std::numeric_limits<std::int64_t>::max()
        || d > std::numeric_limits<std::int64_t>::max())
        return Rational{1};
    return Rational{static_cast<std::int64_t>(x), static_cast<std::int64_t>(d)};
}

// Rebuild c * v1^e1 * v2^e2 * ... as an Expr tree (empty result -> Number(1)).
auto build_term(const Rational& c, const std::map<std::string, std::int64_t>& vars)
    -> UExpr {
    using E = Expr;
    std::vector<UExpr> parts;
    if (c != Rational{1})
        parts.push_back(E::number(NumValue{c}));
    for (const auto& [name, e] : vars) {
        if (e <= 0) continue;
        if (e == 1)
            parts.push_back(E::variable(name));
        else
            parts.push_back(E::pow(E::variable(name), E::number_int(e)));
    }
    if (parts.empty())
        return E::number(NumValue{Rational{1}});
    UExpr acc = std::move(parts.front());
    for (std::size_t i = 1; i < parts.size(); ++i)
        acc = E::mul(std::move(acc), std::move(parts[i]));
    return acc;
}

}  // namespace

std::optional<UExpr> cancel_division_factors(const Expr& div) {
    using E = Expr;
    // Number/Number is constant-folded before this rule runs; the one
    // survivor (a/0) would do no work anyway.
    if (div.lhs->op == E::Op::Number && div.rhs->op == E::Op::Number)
        return std::nullopt;

    Rational cn{1}, cd{1};
    std::map<std::string, std::int64_t> vn, vd;
    if (!extract_monomial(*div.lhs, cn, vn)
        || !extract_monomial(*div.rhs, cd, vd))
        return std::nullopt;

    // 1) Variable part: subtract each shared variable's minimum exponent
    //    from both sides (2x/(3x) -> 2/3).
    bool vars_changed = false;
    for (auto& [name, en] : vn) {
        auto it = vd.find(name);
        if (it != vd.end() && it->second > 0 && en > 0) {
            const std::int64_t k = std::min(en, it->second);
            en -= k;
            it->second -= k;
            vars_changed = true;
        }
    }
    for (auto it = vn.begin(); it != vn.end();)
        it = (it->second == 0) ? vn.erase(it) : std::next(it);
    for (auto it = vd.begin(); it != vd.end();)
        it = (it->second == 0) ? vd.erase(it) : std::next(it);

    // 2) Scalar part: divide out the common rational gcd (2x/(2y) -> x/y).
    const Rational g = gcd_of_two(cn, cd);
    const bool scalars_changed = (g != Rational{1});
    if (scalars_changed) {
        cn = cn / g;
        cd = cd / g;
    }

    if (!vars_changed && !scalars_changed)
        return std::nullopt;
    return E::div(build_term(cn, vn), build_term(cd, vd));
}

std::optional<UExpr> gather_fractions(const UExpr& node) {
    using E = Expr;
    namespace P = detail::polynomial;
    if (node->op != E::Op::Add)
        return std::nullopt;

    // Gate: every term (after unwrapping one level of Neg) must be a Div
    // with an integral-Number denominator and a scalar-times-monomial
    // numerator. Anything else returns nullopt and the sum stays as is.
    struct Part { Rational coeff; std::map<std::string, std::int64_t> vars; Rational den; };
    std::vector<Part> parts;
    std::vector<Term> terms;
    flatten_add(node->clone(), terms);
    if (terms.size() < 2)
        return std::nullopt;
    for (const auto& t : terms) {
        const E* e = t.expr.get();
        if (e->op == E::Op::Neg && e->lhs->op == E::Op::Div)
            e = e->lhs.get();
        if (e->op != E::Op::Div || e->rhs->op != E::Op::Number)
            return std::nullopt;
        const auto& d = e->rhs->num;
        if (!d.is_int() || d == NumValue{std::int64_t{0}})
            return std::nullopt;
        Rational c{1};
        std::map<std::string, std::int64_t> v;
        if (!extract_monomial(*e->lhs, c, v))
            return std::nullopt;
        parts.push_back({c, std::move(v), d.to_rational()});
    }

    // Common denominator: D = product of the (integral) denominators.
    // n_i/d_i = n_i * (D/d_i) / D — integer arithmetic end to end, so the
    // collected numerator has no coefficient reduction the reconstruction
    // would lose.
    std::int64_t D = 1;
    for (const auto& p : parts) {
        const __int128 prod = __int128{D} * p.den.numerator();
        if (prod > std::numeric_limits<std::int64_t>::max()
            || prod < std::numeric_limits<std::int64_t>::min())
            return std::nullopt;
        D = static_cast<std::int64_t>(prod);
    }

    P::CoefficientMap num;
    for (const auto& p : parts) {
        Rational scale{D};
        scale /= p.den;
        P::Monomial mon;
        for (const auto& [name, e] : p.vars)
            if (e > 0) mon.emplace(name, e);
        if (!P::add_term(num, mon, p.coeff * scale))
            return std::nullopt;
    }
    if (num.empty())
        return E::number(NumValue{std::int64_t{0}});
    auto numE = P::from_polynomial(num);
    if (D == 1)
        return numE;
    return E::div(std::move(numE), E::number(NumValue{std::int64_t{D}}));
}

}  // namespace algebra::detail::simplify
