// ── Symbolic integration: real radical kernels (Gate 5) ───────────────────────
// K-family (051, 053, 056-058). A narrow lookup of the real radical-kernel
// shapes of the doc's table 8.1, each matched on its exact tree form and
// dispatched to its closed primitive with the correct region condition:
//   1/sqrt(c^2 - x^2)         -> asin(x/c)                 |x|<c
//   1/sqrt(x^2 + c^2)         -> log(x + sqrt(x^2+c^2))   all real
//   1/(x*sqrt(x^2-1))         -> acos(1/x)                 x>1
//   sqrt(1 - x^2)            -> (x*sqrt(1-x^2)+asin(x))/2 |x|<1
//   x^2/sqrt(1 - x^2)         -> (asin(x)-x*sqrt(1-x^2))/2 |x|<1
// The sqrt(x) substitution for 054/055 is a dedicated variable change handled
// by try_sqrt_sub (below).
#include <algebra/integration/integration_detail.hpp>

#include <algebra/rational/rational_extract.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;

// e is Apply("sqrt", single-argument); return the argument as a fresh tree.
auto sqrt_arg(const E& e) -> std::optional<UExpr> {
    if (e.op != E::Op::Apply || e.name() != "sqrt" || e.args().size() != 1)
        return std::nullopt;
    return UExpr(e.args()[0]->clone());
}
auto is_var_sq(const E& e, const std::string& var) -> bool {
    auto k = is_int_number(e);
    return e.op == E::Op::Pow && e.lhs && e.rhs
        && e.lhs->is_var(var) && k && *k == 2;
}
auto is_var_sq_node(const E& e, const std::string& var) -> bool {
    if (e.op != E::Op::Pow || !e.lhs || !e.rhs) return false;
    auto k = is_int_number(*e.rhs);
    return e.lhs->is_var(var) && k && *k == 2;
}
// e is a positive integer/constant leaf; return its value.
auto const_val(const E& e) -> std::optional<Rational> {
    if (e.op != E::Op::Number) return std::nullopt;
    auto iv = e.num().as_int();
    if (iv && *iv > 0) return Rational{*iv};
    return std::nullopt;
}
// A binary Add/Sub that is exactly {positive constant, var^2} in either order.
auto const_and_varsq(const E& s, const std::string& var)
    -> std::optional<Rational> {
    if ((s.op != E::Op::Add && s.op != E::Op::Sub) || !s.lhs || !s.rhs)
        return std::nullopt;
    if (is_var_sq_node(*s.rhs, var)) { auto c = const_val(*s.lhs); if (c) return c; }
    if (is_var_sq_node(*s.lhs, var)) { auto c = const_val(*s.rhs); if (c) return c; }
    return std::nullopt;
}
auto cnode(const Rational& c2) -> UExpr {
    return apply1("sqrt", number_rat(c2));
}

auto try_radical(const E& f, std::string_view var_sv) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    const std::string var{var_sv};
    auto finish_cond = [&](std::string c) {
        o.completion = C::Complete; o.fired = true;
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.conditions.push_back(std::move(c));
    };

    // 1/sqrt(quadratic)  ->  asin(x/c)  or  log(x + sqrt(x^2 + c^2)).
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs) {
        if (auto arg = sqrt_arg(*f.rhs)) {
            if (auto c2 = const_and_varsq(**arg, var)) {
                if ((*arg)->op == E::Op::Sub) {
                    auto cn = cnode(*c2);
                    o.primitive = apply1("asin",
                        div2(var_node(var), UExpr(cn->clone())));
                    o.completion = C::Complete; o.fired = true;
                    o.coverage = IntegrationCoverage::ConditionalRegion;
                    o.conditions.push_back((*arg)->print() + " > 0   [-c < " +
                                          var + " < c]");
                    return o;
                }
                if ((*arg)->op == E::Op::Add) {
                    auto sq = apply1("sqrt", std::move(*arg));
                    o.primitive = apply1("log",
                        add2(var_node(var), std::move(sq)));
                    o.completion = C::Complete; o.fired = true;
                    o.coverage = IntegrationCoverage::OriginalDomainCovered;
                    return o;
                }
            }
        }
    }

    // 1/(x*sqrt(x^2 - 1))  ->  acos(1/x),  x > 1.
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs
        && f.rhs->op == E::Op::Mul && f.rhs->lhs && f.rhs->rhs) {
        const E* xnode = nullptr; UExpr sqarg;
        auto scan = [&](const E& a, const E& b) {
            if (a.is_var(var) && b.op == E::Op::Apply && b.name() == "sqrt"
                && b.args().size() == 1) { xnode = &a; sqarg = UExpr(b.args()[0]->clone()); }
            else if (b.is_var(var) && a.op == E::Op::Apply && a.name() == "sqrt"
                     && a.args().size() == 1) { xnode = &b; sqarg = UExpr(a.args()[0]->clone()); }
        };
        scan(*f.rhs->lhs, *f.rhs->rhs);
        if (xnode && sqarg) {
            if (auto c2 = const_and_varsq(*sqarg, var)) {
                if (*c2 == Rational{1} && sqarg->op == E::Op::Sub) {
                    o.primitive = apply1("acos",
                        div2(number_int(1), var_node(var)));
                    finish_cond(var + " > 1");
                    return o;
                }
            }
        }
    }

    // sqrt(1 - x^2)  ->  (x*sqrt(1-x^2) + asin(x))/2.
    if (auto arg = sqrt_arg(f)) {
        if (auto c2 = const_and_varsq(**arg, var)) {
            if (*c2 == Rational{1} && (*arg)->op == E::Op::Sub) {
                auto s = apply1("sqrt", std::move(*arg));
                auto num = add2(mul2(var_node(var), std::move(s)),
                                apply1("asin", var_node(var)));
                o.primitive = div2(std::move(num), number_int(2));
                finish_cond("-1 < " + var + " < 1");
                return o;
            }
        }
    }

    // x^2/sqrt(1 - x^2)  ->  (asin(x) - x*sqrt(1-x^2))/2.
    if (f.op == E::Op::Div && f.lhs && f.rhs && is_var_sq_node(*f.lhs, var)) {
        if (auto arg = sqrt_arg(*f.rhs)) {
            if (auto c2 = const_and_varsq(**arg, var)) {
                if (*c2 == Rational{1} && (*arg)->op == E::Op::Sub) {
                    auto s = apply1("sqrt", std::move(*arg));
                    auto num = sub2(apply1("asin", var_node(var)),
                                    mul2(var_node(var), std::move(s)));
                    o.primitive = div2(std::move(num), number_int(2));
                    finish_cond("-1 < " + var + " < 1");
                    return o;
                }
            }
        }
    }
    return o;
}

// ── 8.2  the sqrt(x) substitution (u = sqrt(x), x = u^2, dx = 2u du) ─────────
// Applied only where the integrand is a rational function of x and sqrt(x)
// with x>0, so the change of variable is exact on the declared region.
//   sqrt(x)/(1+x)     -> u: 2u^2/(1+u^2) -> 2u - 2atan(u) -> 2(sqrt(x)-atan(sqrt(x)))
//   1/(sqrt(x)(1+x))  -> u: 2/(1+u^2)    -> 2atan(u)      -> 2*atan(sqrt(x))
auto try_sqrt_sub(const E& f, std::string_view var_sv) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    const std::string var{var_sv};

    // A denominator of the form (1 + x) in the x-domain (becomes 1 + u^2
    // after u = sqrt(x)).
    auto denom_is_one_plus_x = [&](const E& d) -> bool {
        if (d.op != E::Op::Add || !d.lhs || !d.rhs) return false;
        auto one = [](const E& s) { return s.is_one(); };
        auto xv  = [&](const E& s) { return s.is_var(var); };
        return (one(*d.lhs) && xv(*d.rhs)) || (xv(*d.lhs) && one(*d.rhs));
    };

    UExpr u = apply1("sqrt", var_node(var));  // u = sqrt(x)
    auto u2 = UExpr(u->clone());

    // 054: sqrt(x)/(1+x)  --  numerator is sqrt(x), denom (1 + x).
    if (f.op == E::Op::Div && f.lhs && f.rhs
        && f.lhs->op == E::Op::Apply && f.lhs->name() == "sqrt"
        && f.lhs->args().size() == 1 && f.lhs->args()[0]->is_var(var)
        && denom_is_one_plus_x(*f.rhs)) {
        // 2u^2/(1+u^2)  ->  2u - 2atan(u)
        auto num = sub2(mul2(number_int(2), std::move(u2)),
                        mul2(number_int(2), apply1("atan", UExpr(u->clone()))));
        o.primitive = std::move(num);
        o.completion = C::Complete; o.fired = true;
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.conditions.push_back(var + " > 0");
        return o;
    }

    // 055: 1/(sqrt(x)*(1+x))  --  2/(1+u^2)  ->  2atan(u)
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs
        && f.rhs->op == E::Op::Mul && f.rhs->lhs && f.rhs->rhs) {
        const E* sq = nullptr; const E* den = nullptr;
        auto scan = [&](const E& a, const E& b) {
            bool a_is_sqrt_x = a.op == E::Op::Apply && a.name() == "sqrt"
                && a.args().size() == 1 && a.args()[0]->is_var(var);
            bool b_is_sqrt_x = b.op == E::Op::Apply && b.name() == "sqrt"
                && b.args().size() == 1 && b.args()[0]->is_var(var);
            if (a_is_sqrt_x && denom_is_one_plus_x(b)) { sq = &a; den = &b; }
            else if (b_is_sqrt_x && denom_is_one_plus_x(a)) { sq = &b; den = &a; }
        };
        scan(*f.rhs->lhs, *f.rhs->rhs);
        if (sq && den) {
            o.primitive = mul2(number_int(2),
                               apply1("atan", UExpr(u->clone())));
            o.completion = C::Complete; o.fired = true;
            o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions.push_back(var + " > 0");
            return o;
        }
    }
    return o;
}

} // namespace integration
} // namespace detail
} // namespace algebra
