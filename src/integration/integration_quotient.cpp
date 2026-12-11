#include "integration/integration_detail.hpp"
#include <algebra/matching/matching.hpp>

#include <algebra/derivative/derivative.hpp>
namespace algebra {
namespace detail {
namespace integration {

using E = Expr;
auto try_half_power(const E& pw) -> std::optional<UExpr> {
    if (pw.op != E::Op::Pow || !pw.lhs || !pw.rhs) return std::nullopt;
    auto n = is_int_number(*pw.rhs);
    if (!n || *n % 2 != 0 || *n < 2) return std::nullopt;
    return E::pow(UExpr(pw.lhs->clone()), number_int(*n / 2));
}
auto collect_inner_candidates(const E& e, std::string_view var,
                              std::vector<const E*>& out) -> void {
    std::function<void(const E&)> rec = [&](const E& n) {
        if (has_free_var(n, var) && n.op != E::Op::Variable
            && n.op != E::Op::Number)
            out.push_back(&n);
        if (n.lhs) rec(*n.lhs);
        if (n.rhs) rec(*n.rhs);
        for (const auto& a : n.args()) rec(*a);
    };
    rec(e);
}
auto try_quotient_sub(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    if (e.op != E::Op::Div || !e.lhs || !e.rhs) return o;
    const E& A = *e.lhs;
    const E& B = *e.rhs;
    auto try_candidate = [&](const E& g) -> std::optional<TermOutcome> {
        auto dg = algebra::derivative(UExpr(g.clone()), var);
        if (!dg) return std::nullopt;   // unknown kernel: skip (IN-46)
        auto c = exact_proportional(A, *dg, PolyLimits::defaults());
        if (!c || *c == Rational{0}) return std::nullopt;
        auto mk = [&](UExpr&& core) -> TermOutcome {
            TermOutcome r;
            r.primitive = (*c == Rational{1}) ? std::move(core)
                : mul2(number_rat(*c), std::move(core));
            r.completion = C::Complete; r.fired = true;
            return r;
        };
        auto gc = UExpr(g.clone());
        if (algebra::structurally_equal(B, g)) {
            auto r = mk(apply1("log", apply1("abs", std::move(gc))));
            r.coverage = IntegrationCoverage::ConditionalRegion;
            r.conditions = {g.print() + " != 0"};
            return r;
        }
        if (B.op == E::Op::Add && B.lhs && B.rhs) {
            auto is_one = [](const E& s) { return s.is_one(); };
            auto is_g_sq = [&](const E& s) -> bool {
                if (s.op == E::Op::Pow && s.lhs && s.rhs
                    && is_int_number(*s.rhs) == 2)
                    return algebra::structurally_equal(*s.lhs, g);
                auto hp = try_half_power(s);
                return hp.has_value() && algebra::structurally_equal(**hp, g);
            };
            if ((is_one(*B.lhs) && is_g_sq(*B.rhs))
                || (is_one(*B.rhs) && is_g_sq(*B.lhs))) {
                auto r = mk(apply1("atan", std::move(gc)));
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
        }
        if (B.op == E::Op::Pow && B.lhs && algebra::structurally_equal(*B.lhs, g)) {
            if (auto n = is_int_number(*B.rhs)) {
                if (*n > 1) {
                    auto gp = pow2(UExpr(g.clone()), number_int(*n - 1));
                    auto cf = number_rat(-*c / Rational{*n - 1});
                    TermOutcome r;
                    r.primitive = E::div(std::move(cf), std::move(gp));
                    r.completion = C::Complete; r.fired = true;
                    r.coverage = IntegrationCoverage::ConditionalRegion;
                    r.conditions = {g.print() + " != 0"};
                    return r;
                }
            }
        }
        if (B.op == E::Op::Apply && name_eq(B.name(), "sqrt") && B.args().size() == 1
            && algebra::structurally_equal(*B.args()[0], g)) {
            auto r = mk(apply1("sqrt", std::move(gc)));
            r.primitive = mul2(number_rat(Rational{2}), std::move(r.primitive));
            r.coverage = IntegrationCoverage::OriginalDomainCovered;
            return r;
        }
        // sqrt(base^n): the denominator is base^(n/2), so the integrand is
        // A * base^(-n/2) with A = c*base'. This is the power rule with
        // p = -n/2 (the branch above is p = -1/2, i.e. n = 1):
        //   primitive = c * base^(1-n/2) / (1-n/2)      (n != 2).
        // n = 2 would divide by zero here and is the log|base| case handled
        // by the B == g branch. Domain: base > 0 (odd n needs base^n >= 0;
        // the result keeps base under a radical / in a denominator).
        if (B.op == E::Op::Apply && name_eq(B.name(), "sqrt") && B.args().size() == 1) {
            auto& arg = *B.args()[0];
            if (arg.op == E::Op::Pow && arg.lhs
                && algebra::structurally_equal(*arg.lhs, g)) {
                if (auto n = is_int_number(*arg.rhs)) {
                    if (*n >= 1 && *n != 2) {
                        Rational p1 = Rational{2 - *n, 2};   // 1 - n/2
                        auto gp = pow2(UExpr(g.clone()), number_rat(p1));
                        auto r = mk(div2(std::move(gp), number_rat(p1)));
                        r.coverage = IntegrationCoverage::ConditionalRegion;
                        r.conditions = {g.print() + " > 0"};
                        return r;
                    }
                }
            }
        }
        if (B.op == E::Op::Apply && name_eq(B.name(), "sqrt") && B.args().size() == 1) {
            auto& arg = *B.args()[0];
            if (arg.op == E::Op::Add && arg.lhs && arg.rhs) {
                auto is_one = [](const E& s) { return s.is_one(); };
                auto is_g_sq = [&](const E& s) -> bool {
                    if (s.op == E::Op::Pow && s.lhs && s.rhs
                        && is_int_number(*s.rhs) == 2)
                        return algebra::structurally_equal(*s.lhs, g);
                    auto hp = try_half_power(s);
                    return hp.has_value() && algebra::structurally_equal(**hp, g);
                };
                if ((is_one(*arg.lhs) && is_g_sq(*arg.rhs))
                    || (is_one(*arg.rhs) && is_g_sq(*arg.lhs))) {
                    auto sq = pow2(UExpr(g.clone()), number_int(2));
                    auto sq1 = E::add(E::number_int(1), std::move(sq));
                    auto s2 = apply1("sqrt", std::move(sq1));
                    auto inner = E::add(UExpr(g.clone()), std::move(s2));
                    auto r = mk(apply1("log", std::move(inner)));
                    r.coverage = IntegrationCoverage::OriginalDomainCovered;
                    return r;
                }
            }
        }
        if (B.op == E::Op::Apply && name_eq(B.name(), "sqrt") && B.args().size() == 1) {
            auto& arg = *B.args()[0];
            if (arg.op == E::Op::Sub && arg.lhs && arg.rhs) {
                auto is_one = [](const E& s) { return s.is_one(); };
                auto is_g_sq = [&](const E& s) -> bool {
                    if (s.op == E::Op::Pow && s.lhs && s.rhs
                        && is_int_number(*s.rhs) == 2)
                        return algebra::structurally_equal(*s.lhs, g);
                    auto hp = try_half_power(s);
                    return hp.has_value() && algebra::structurally_equal(**hp, g);
                };
                if (is_one(*arg.lhs) && is_g_sq(*arg.rhs)) {
                    auto r = mk(apply1("asin", std::move(gc)));
                    r.coverage = IntegrationCoverage::ConditionalRegion;
                    r.conditions = {"-1 < " + g.print() + " < 1"};
                    return r;
                }
            }
        }
        if (B.op == E::Op::Add && B.lhs && B.rhs) {
            auto is_num = [](const E& s) {
                return is_rational_number(s).has_value();
            };
            if ((is_num(*B.lhs) && algebra::structurally_equal(*B.rhs, g))
                || (is_num(*B.rhs) && algebra::structurally_equal(*B.lhs, g))) {
                auto r = mk(apply1("log", apply1("abs", UExpr(B.clone()))));
                r.coverage = IntegrationCoverage::ConditionalRegion;
                r.conditions = {B.print() + " != 0"};
                return r;
            }
        }
        return std::nullopt;
    };
    auto try_direct = [&](const E& g) {
        if (o.fired) return;
        if (auto r = try_candidate(g)) { o = std::move(*r); }
    };
    if (has_free_var(B, var) && B.op != E::Op::Variable
        && B.op != E::Op::Number)
        try_direct(B);
    if (!o.fired && B.op == E::Op::Pow && B.lhs
        && has_free_var(*B.lhs, var))
        try_direct(*B.lhs);
    if (!o.fired && B.op == E::Op::Add && B.lhs && B.rhs) {
        auto is_one = [](const E& s) { return s.is_one(); };
        auto try_sq = [&](const E& sq) {
            if (sq.op == E::Op::Pow && sq.lhs && sq.rhs) {
                if (is_int_number(*sq.rhs) == 2)
                    try_direct(*sq.lhs);
                else if (auto hp = try_half_power(sq))
                    try_direct(**hp);
            }
        };
        if (!o.fired && is_one(*B.lhs)) try_sq(*B.rhs);
        if (!o.fired && is_one(*B.rhs)) try_sq(*B.lhs);
        auto is_num = [](const E& s) {
            return is_rational_number(s).has_value();
        };
        if (!o.fired && is_num(*B.lhs) && has_free_var(*B.rhs, var))
            try_direct(*B.rhs);
        if (!o.fired && is_num(*B.rhs) && has_free_var(*B.lhs, var))
            try_direct(*B.lhs);
    }
    if (!o.fired && B.op == E::Op::Apply && name_eq(B.name(), "sqrt")
        && B.args().size() == 1) {
        auto& arg = *B.args()[0];
        try_direct(arg);
        // sqrt(base^n): the useful inner function is the BASE, not base^n
        // (d/dx base^n carries an extra (base^n)' factor that breaks the
        // proportionality). Offer the base as a candidate too.
        if (!o.fired && arg.op == E::Op::Pow && arg.lhs
            && has_free_var(*arg.lhs, var))
            try_direct(*arg.lhs);
        if (!o.fired && arg.op == E::Op::Add && arg.lhs && arg.rhs) {
            auto is_one = [](const E& s) { return s.is_one(); };
            auto try_sq2 = [&](const E& sq) {
                if (sq.op == E::Op::Pow && sq.lhs && sq.rhs) {
                    if (is_int_number(*sq.rhs) == 2)
                        try_direct(*sq.lhs);
                    else if (auto hp = try_half_power(sq))
                        try_direct(**hp);
                }
            };
            if (is_one(*arg.lhs)) try_sq2(*arg.rhs);
            else if (is_one(*arg.rhs)) try_sq2(*arg.lhs);
        }
    }
    if (!o.fired && B.op == E::Op::Mul && B.lhs && B.rhs) {
        if (has_free_var(*B.lhs, var)) try_direct(*B.lhs);
        if (!o.fired && has_free_var(*B.rhs, var)) try_direct(*B.rhs);
    }
    return o;
}
} // namespace integration
} // namespace detail
} // namespace algebra
