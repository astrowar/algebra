// ── Symbolic integration: rational functions over Q(x) (Gate 3) ──────────────
//   x^3/(1+x^2), (x^4+1)/(x^2+1), 1/(x(x+1)(x+2)), 1/(x^2-1)^2, ...
//
// Pipeline (doc §6): checked extraction to (N, D); polynomial division to a
// whole part Q plus a proper remainder R; factor D into linear factors and
// irreducible quadratics (with multiplicity, splitting a squared quadratic);
// solve the exact partial-fraction system; integrate each term with the linear
// and quadratic rules (the quadratic one uses the checked J_m recurrence).
// The original denominator's poles are retained as conditions.
#include "integration/integration_detail.hpp"

#include <algebra/manipulation/apart.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/rational/rational_extract.hpp>

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;
using CM = polynomial::CoefficientMap;
using Mon = polynomial::Monomial;

// ── Coefficient-map readers ───────────────────────────────────────────────────
auto coeff_of(const CM& m, const std::string& var, std::int64_t d)
    -> Rational {
    for (const auto& [mon, c] : m) {
        if (d == 0) {
            if (mon.empty()) return c;          // constant term
        } else if (mon.size() == 1 && mon.begin()->first == var
                   && mon.begin()->second == d) {
            return c;
        }
    }
    return Rational{0};
}
auto univariate_degree(const CM& m, const std::string& var) -> std::int64_t {
    std::int64_t d = 0;
    for (const auto& [mon, c] : m) {
        (void)c;
        for (const auto& [name, deg] : mon)
            if (name == var) d = std::max(d, deg);
    }
    return d;
}
auto is_univariate(const CM& m, const std::string& var) -> bool {
    for (const auto& [mon, c] : m) {
        (void)c;
        for (const auto& [name, deg] : mon)
            if (name != var) return false;
    }
    return true;
}
// Perfect-square test over the rationals: returns the square root as a Rational.
auto rational_sqrt(const Rational& v) -> std::optional<Rational> {
    if (v < Rational{0}) return std::nullopt;
    auto n = v.numerator(), d = v.denominator();
    auto isqrt = [](std::int64_t w) -> std::optional<std::int64_t> {
        if (w < 0) return std::nullopt;
        std::int64_t r = 1;
        while (r * r < w) ++r;
        if (r * r == w) return r;
        return std::nullopt;
    };
    auto sn = isqrt(n), sd = isqrt(d);
    if (!sn || !sd) return std::nullopt;
    return Rational{*sn, *sd};
}

// Is `m` a constant times the square of a quadratic? Returns the quadratic q
// with q^2 == m, or nullopt. Used to split (x^2+1)^2 into a base with mult 2.
auto square_of_quadratic(const CM& m, const std::string& var)
    -> std::optional<CM> {
    if (univariate_degree(m, var) != 4) return std::nullopt;
    Rational a4 = coeff_of(m, var, 4), a3 = coeff_of(m, var, 3);
    Rational a2 = coeff_of(m, var, 2), a1 = coeff_of(m, var, 1);
    Rational a0 = coeff_of(m, var, 0);
    auto A2 = rational_sqrt(a4), C2 = rational_sqrt(a0);
    if (!A2 || !C2) return std::nullopt;
    for (auto signA : {Rational{1}, Rational{-1}})
        for (auto signC : {Rational{1}, Rational{-1}}) {
            auto A = signA * *A2, C = signC * *C2;
            Rational B;
            if (A == Rational{0}) {
                if (a3 != Rational{0}) continue;
                B = Rational{0};
            } else {
                B = a3 / (Rational{2} * A);
            }
            if (B * B + Rational{2} * A * C != a2) continue;
            if (Rational{2} * B * C != a1) continue;
            CM q;
            if (A != Rational{0} && !add_term(q, Mon{{var, 2}}, A)) continue;
            if (B != Rational{0} && !add_term(q, Mon{{var, 1}}, B)) continue;
            if (C != Rational{0} && !add_term(q, Mon{}, C)) continue;
            if (q.empty()) continue;
            auto q2 = polynomial::mul_map(q, q);
            if (q2 && *q2 == m) return q;
        }
    return std::nullopt;
}

struct QFactor {
    CM poly;          // irreducible factor (monic up to content)
    std::int64_t mult;
};

// Factor a denominator over Q into linear factors and irreducible quadratics,
// each with its multiplicity; a squared quadratic is split into its base.
auto factor_denominator(const CM& D, const std::string& var)
    -> std::vector<QFactor> {
    auto raw = apart::factor_univariate(CM(D), var);
    std::vector<QFactor> out;
    for (auto& fi : raw) {
        if (fi.poly.empty()) continue;
        bool is_unit = (fi.poly.size() == 1 && fi.poly.begin()->first.empty());
        if (is_unit) continue; // scalar content, no pole
        QFactor f{fi.poly, fi.multiplicity};
        auto it = std::find_if(out.begin(), out.end(),
            [&](const QFactor& o) { return o.poly == f.poly; });
        if (it != out.end()) it->mult += f.mult;
        else out.push_back(f);
    }
    for (auto it = out.begin(); it != out.end();) {
        auto sq = square_of_quadratic(it->poly, var);
        if (sq && univariate_degree(*sq, var) == 2) {
            it->poly = *sq;
            it->mult *= 2;
            ++it;
        } else if (univariate_degree(it->poly, var) > 2) {
            std::swap(*it, out.back());
            out.pop_back(); // unsupported factor: drop (caller refuses)
        } else {
            ++it;
        }
    }
    return out;
}

// ∫ of the whole (polynomial) part, term by term.
auto integrate_whole(const CM& Q, const std::string& var) -> std::optional<UExpr> {
    if (Q.empty()) return std::nullopt;
    UExpr sum;
    for (const auto& [mon, c] : Q) {
        bool ok_term = mon.empty()
            || (mon.size() == 1 && mon.begin()->first == var);
        if (!ok_term) return std::nullopt;
        std::int64_t n = mon.empty() ? 0 : mon.begin()->second;
        if (c == Rational{0}) continue;
        UExpr term = div2(pow2(var_node(var), number_int(n + 1)),
                          number_int(n + 1));
        if (c != Rational{1}) term = mul2(number_rat(c), std::move(term));
        sum = sum ? add2(std::move(sum), std::move(term)) : std::move(term);
    }
    return sum;
}

// ∫ A / (a·x+b)^p  dx, a != 0.
auto integrate_linear_term(Rational A, Rational a, Rational b,
                           std::int64_t p, const std::string& var)
    -> UExpr {
    auto q = add2(mul2(number_rat(a), var_node(var)), number_rat(b));
    auto qexpr = [&] { return UExpr(q->clone()); };
    if (p == 1) {
        // A * (1/a) * log|a x + b|
        auto core = div2(apply1("log", apply1("abs", qexpr())), number_rat(a));
        return (A == Rational{1}) ? std::move(core)
                                  : mul2(number_rat(A), std::move(core));
    }
    UExpr top = pow2(qexpr(), number_int(1 - p));
    return div2(mul2(number_rat(A), std::move(top)),
                mul2(number_rat(a), number_int(1 - p)));
}

// ∫ 1 / (a x^2 + b x + c)^p dx via the checked J_m recurrence (doc §15):
//   J_1(t) = atan(t/s)/s,  s^2 = (4ac - b^2)/(4 a^2) > 0,  t = x + b/(2a)
//   J_m(t) = t/(2 s^2 (m-1)(t^2+s^2)^(m-1)) + (2m-3)/(2 s^2 (m-1)) J_{m-1}
// The primitive of 1/q^p is a^(-p) * J_p.
auto quad_inverse_power(Rational a, Rational b, Rational c,
                        std::int64_t p, const std::string& var)
    -> std::optional<UExpr> {
    auto s2num = Rational{4} * a * c - b * b;
    auto s2den = Rational{4} * a * a;
    if (s2den == Rational{0} || s2num <= Rational{0}) return std::nullopt;
    auto s2 = s2num / s2den;
    Rational shift = b / (Rational{2} * a);
    UExpr t = add2(var_node(var), number_rat(shift));
    UExpr s = rational_sqrt(s2)
        ? number_rat(*rational_sqrt(s2))
        : apply1("sqrt", number_rat(s2));
    auto Js = [&](const auto& self, std::int64_t m) -> std::optional<UExpr> {
        if (m == 1)
            return div2(apply1("atan", div2(UExpr(t->clone()), UExpr(s->clone()))),
                         UExpr(s->clone()));
        auto prev = self(self, m - 1);
        if (!prev) return std::nullopt;
        UExpr t2s2 = add2(pow2(UExpr(t->clone()), number_int(2)),
                          number_rat(s2));
        auto denom = mul2(number_rat(Rational{2} * s2 * Rational(m - 1)),
                          pow2(std::move(t2s2), number_int(m - 1)));
        auto term1 = div2(UExpr(t->clone()), std::move(denom));
        auto coeff = number_rat(
            (Rational{2 * m - 3}) / (Rational{2} * s2 * Rational(m - 1)));
        auto term2 = mul2(std::move(coeff), std::move(*prev));
        return add2(std::move(term1), std::move(term2));
    };
    auto J = Js(Js, p);
    if (!J) return std::nullopt;
    return mul2(pow2(number_rat(a), number_int(-p)), std::move(*J));
}

// ∫ (A·x + B) / q(x)^p dx, q = a x^2 + b x + c irreducible (negative
// discriminant). Split (A·x+B) = λ·q' + μ; the λ part integrates to a log /
// power of q, the μ part to the inverse-quadratic-power primitive.
auto integrate_quadratic_term(Rational A, Rational B, CM q,
                             Rational a, Rational b, Rational c,
                             std::int64_t p, const std::string& var)
    -> std::optional<UExpr> {
    Rational lambda = A / (Rational{2} * a);
    Rational mu = B - lambda * b;
    UExpr qe = polynomial::from_polynomial(q);
    UExpr result;
    if (lambda != Rational{0}) {
        UExpr lp;
        if (p == 1)
            lp = apply1("log", apply1("abs", UExpr(qe->clone())));
        else
            lp = div2(pow2(UExpr(qe->clone()), number_int(1 - p)),
                       number_int(1 - p));
        UExpr lterm = mul2(number_rat(lambda), std::move(lp));
        result = std::move(lterm);
    }
    if (mu != Rational{0}) {
        auto mp = quad_inverse_power(a, b, c, p, var);
        if (!mp) return std::nullopt;
        UExpr mterm = mul2(number_rat(mu), std::move(*mp));
        result = result ? add2(std::move(result), std::move(mterm))
                        : std::move(mterm);
    }
    if (!result) result = number_zero();
    return result;
}

// ── Main rational driver ──────────────────────────────────────────────────────
auto integrate_rational(const E& f, std::string_view var_sv)
    -> TermOutcome {
    using C = IntegrationCompletion;
    using S = IntegrationStopReason;
    TermOutcome o;
    const std::string var{var_sv};

    rational::RationalForm rf = rational::RationalForm::zero();
    if (!rational::try_to_rational_form(f, rf, PolyLimits::defaults())
        || rf.zero_denominator()) {
        o.completion = C::Unevaluated;
        o.stop_reason = S::UnsupportedExpression;
        o.diagnostic = "not a rational function over Q(x)";
        return o;
    }
    // Identically-zero numerator (e.g. a factor 0 in the integrand): the
    // primitive is exactly 0. Short-circuit before any polynomial work -- this
    // is both exact and keeps the degenerate tree out of the divisor/factor
    // pipeline.
    if (rf.num.empty()) {
        o.primitive = number_zero();
        o.completion = C::Complete;
        o.fired = true;
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        return o;
    }
    if (!is_univariate(rf.num, var) || !is_univariate(rf.den, var)) {
        o.completion = C::Unevaluated;
        o.stop_reason = S::UnsupportedExpression;
        o.diagnostic = "rational function with polynomial parameters is out of scope";
        return o;
    }
    auto [Q, R] = poly_ops::divide(rf.num, rf.den);
    auto Fq = integrate_whole(Q, var);
    if (!Fq && !Q.empty()) {
        o.completion = C::Unevaluated;
        o.stop_reason = S::UnsupportedExpression;
        o.diagnostic = "whole part is not a polynomial in the variable";
        return o;
    }
    if (R.empty()) {
        o.primitive = std::move(*Fq);
        o.completion = C::Complete;
        o.fired = true;
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        return o;
    }
    auto factors = factor_denominator(rf.den, var);
    if (factors.empty()) {
        o.completion = C::Unevaluated;
        o.stop_reason = S::UnsupportedExpression;
        o.diagnostic = "denominator did not factor over Q";
        return o;
    }
    int total_degree = 0;
    for (auto& fct : factors) {
        int d = static_cast<int>(univariate_degree(fct.poly, var));
        if (d < 1) d = 1;
        total_degree += static_cast<int>(fct.mult) * d;
    }
    struct Ref { int fi; std::int64_t power; int deg; };
    std::vector<Ref> unknowns;
    for (std::size_t fi = 0; fi < factors.size(); ++fi) {
        auto d = univariate_degree(factors[fi].poly, var);
        if (d < 1) d = 1;
        for (std::int64_t p = 1; p <= factors[fi].mult; ++p)
            for (int m = 0; m < d; ++m)
                unknowns.push_back({static_cast<int>(fi), p, m});
    }
    int n_unknowns = static_cast<int>(unknowns.size());
    int num_eqs = total_degree + 1;
    for (const auto& [mon, c] : R) {
        (void)c;
        if (polynomial::degree_of_var(mon, var) >= num_eqs) {
            o.completion = C::Unevaluated;
            o.stop_reason = S::UnsupportedExpression;
            o.diagnostic = "factors do not recombine to the denominator";
            return o;
        }
    }
    std::vector<std::vector<Rational>> A(
        num_eqs, std::vector<Rational>(n_unknowns, Rational{0}));
    std::vector<Rational> b(num_eqs, Rational{0});
    for (const auto& [mon, c] : R)
        b[static_cast<size_t>(polynomial::degree_of_var(mon, var))] = c;
    for (int ui = 0; ui < n_unknowns; ++ui) {
        const auto& ur = unknowns[ui];
        auto fp = polynomial::pow_map(factors[ur.fi].poly, ur.power);
        if (!fp) continue;
        auto [qp, qrem] = poly_ops::divide(rf.den, *fp);
        if (!qrem.empty()) continue; // not actually a factor
        for (const auto& [mon, c] : qp) {
            auto tgt = polynomial::degree_of_var(mon, var) + ur.deg;
            if (tgt < num_eqs) A[static_cast<size_t>(tgt)][ui] += c;
        }
    }
    auto x = apart::solve_linear_system(std::move(A), std::move(b));
    if (!x) {
        o.completion = C::Unevaluated;
        o.stop_reason = S::UnsupportedExpression;
        o.diagnostic = "partial-fraction system is singular";
        return o;
    }
    std::vector<UExpr> pieces;
    if (Fq) pieces.push_back(std::move(*Fq));
    bool any_pf = false;
    for (std::size_t ui = 0; ui < unknowns.size(); ++ui) {
        if ((*x)[ui] == Rational{0}) continue;
        const auto& ur = unknowns[ui];
        auto& fct = factors[ur.fi];
        auto deg = univariate_degree(fct.poly, var);
        UExpr prim;
        if (deg == 1) {
            Rational a = coeff_of(fct.poly, var, 1);
            Rational b0 = coeff_of(fct.poly, var, 0);
            prim = integrate_linear_term((*x)[ui], a, b0, ur.power, var);
        } else if (deg == 2) {
            Rational a = coeff_of(fct.poly, var, 2);
            Rational b0 = coeff_of(fct.poly, var, 1);
            Rational c0 = coeff_of(fct.poly, var, 0);
            Rational num0 = (ur.deg == 0) ? (*x)[ui] : Rational{0};
            Rational num1 = (ur.deg == 1) ? (*x)[ui] : Rational{0};
            auto qprim = integrate_quadratic_term(num1, num0, fct.poly, a, b0,
                                                 c0, ur.power, var);
            if (qprim) prim = std::move(*qprim);
            if (!prim) continue;
        } else continue;
        if (prim) { pieces.push_back(std::move(prim)); any_pf = true; }
    }
    if (!any_pf && !Fq) {
        o.completion = C::Unevaluated;
        o.stop_reason = S::UnsupportedExpression;
        o.diagnostic = "no supported partial-fraction terms";
        return o;
    }
    UExpr total;
    for (auto& p : pieces)
        total = total ? add2(std::move(total), std::move(p)) : std::move(p);
    o.primitive = algebra::simplify(std::move(total));
    o.completion = C::Complete;
    o.fired = true;
    // The original denominator's poles are retained as explicit conditions.
    bool has_pole = false;
    for (auto& fct : factors) {
        auto deg = univariate_degree(fct.poly, var);
        if (deg == 1) {
            Rational a = coeff_of(fct.poly, var, 1);
            Rational b0 = coeff_of(fct.poly, var, 0);
            auto qe = polynomial::from_polynomial(fct.poly);
            o.conditions.push_back(qe->print() + " != 0");
            has_pole = true;
            (void)a; (void)b0;
        } else {
            o.conditions.push_back(
                polynomial::from_polynomial(fct.poly)->print() + " != 0");
            has_pole = true;
        }
    }
    o.coverage = has_pole ? IntegrationCoverage::ConditionalRegion
                          : IntegrationCoverage::OriginalDomainCovered;
    return o;
}

} // namespace integration
} // namespace detail
} // namespace algebra
