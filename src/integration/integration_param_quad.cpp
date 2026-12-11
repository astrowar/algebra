// ── Symbolic integration: parameterized quadratic / parts (Gate 6, Part 2) ───
// INT-076: 1/(x^2+a^2), INT-077: 1/(a^2-x^2), INT-078: x*log(ax+b), INT-079: exp(ax)*sin(bx)
#include "integration/integration_detail.hpp"
#include <algebra/simplify/simplify.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

// Forward declare from integration_param_affine.cpp
auto as_sym_affine(const E& g, std::string_view var, UExpr& a, UExpr& b) -> bool;

namespace {
auto const_and_varsq_sym(const E& s, std::string_view var) -> std::optional<UExpr> {
    if ((s.op != E::Op::Add && s.op != E::Op::Sub) || !s.lhs || !s.rhs)
        return std::nullopt;
    auto isv2 = [&](const E& e) {
        return e.op == E::Op::Pow && e.lhs && e.rhs
            && e.lhs->is_var(var) && is_int_number(*e.rhs) == 2;
    };
    if (isv2(*s.rhs) && !has_free_var(*s.lhs, var))
        return UExpr(s.lhs->clone());
    if (isv2(*s.lhs) && !has_free_var(*s.rhs, var))
        return UExpr(s.rhs->clone());
    return std::nullopt;
}

auto radical_base(UExpr c) -> UExpr {
    if (c->op == E::Op::Pow && c->lhs && c->rhs && is_int_number(*c->rhs) == 2)
        return UExpr(c->lhs->clone());
    return apply1("sqrt", std::move(c));
}
} // namespace

auto try_param_quad(const E& f, std::string_view var) -> TermOutcome {
    // 1. INT-076: 1/(x^2 + a^2) -> atan(x/a)/a
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs && f.rhs->op == E::Op::Add) {
        if (auto c = const_and_varsq_sym(*f.rhs, var)) {
            auto s = radical_base(std::move(*c));
            auto arg = div2(var_node(var), UExpr(s->clone()));
            auto prim = div2(apply1("atan", std::move(arg)), std::move(s));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion, {"a != 0"});
        }
    }

    // 2. INT-077: 1/(a^2 - x^2) -> log|(a+x)/(a-x)|/(2a)
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs && f.rhs->op == E::Op::Sub) {
        if (auto c = const_and_varsq_sym(*f.rhs, var)) {
            auto s = radical_base(std::move(*c));
            auto num = div2(add2(UExpr(s->clone()), var_node(var)),
                            sub2(UExpr(s->clone()), var_node(var)));
            auto lg = apply1("log", apply1("abs", std::move(num)));
            auto den = mul2(number_int(2), std::move(s));
            return make_outcome(div2(std::move(lg), std::move(den)),
                                IntegrationCoverage::ConditionalRegion,
                                {"a != 0", "x != -a", "x != a"});
        }
    }

    // 3. INT-078: x*log(a*x+b) -> (x^2 - b^2/a^2)*log(a*x+b)/2 - x^2/4 + b*x/(2a)
    if (f.op == E::Op::Mul && f.lhs && f.rhs
        && ((f.lhs->is_var(var) && f.rhs->op == E::Op::Apply && name_eq(f.rhs->name(), "log"))
            || (f.rhs->is_var(var) && f.lhs->op == E::Op::Apply && name_eq(f.lhs->name(), "log")))) {
        const E* lognode = (f.lhs->is_var(var)) ? &*f.rhs : &*f.lhs;
        UExpr a, b;
        if (lognode->args().size() == 1 && as_sym_affine(*lognode->args()[0], var, a, b)) {
            auto axb = lognode->args()[0]->clone();
            auto logaxb = apply1("log", std::move(axb));
            auto over = div2(mul2(UExpr(b->clone()), UExpr(b->clone())),
                             mul2(UExpr(a->clone()), UExpr(a->clone())));
            auto x2 = pow2(var_node(var), number_int(2));
            auto paren = sub2(UExpr(x2->clone()), std::move(over));
            auto term1 = div2(mul2(std::move(paren), std::move(logaxb)), number_int(2));
            auto term2 = div2(UExpr(x2->clone()), number_int(4));
            auto term3 = div2(mul2(UExpr(b->clone()), var_node(var)),
                              mul2(number_int(2), UExpr(a->clone())));
            auto core = add2(sub2(std::move(term1), std::move(term2)), std::move(term3));
            auto prim = algebra::simplify(std::move(core));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                {"a != 0", "a*x+b > 0"});
        }
    }

    // 4. INT-079: exp(a*x)*sin(b*x) -> exp(a*x)*(a*sin(b*x) - b*cos(b*x))/(a^2+b^2)
    if (f.op == E::Op::Mul && f.lhs && f.rhs) {
        const E* exparg = nullptr; const E* sinarg = nullptr;
        auto get_apply_arg = [](const E& e, const char* name) -> const E* {
            if (e.op == E::Op::Apply && name_eq(e.name(), name) && e.args().size() == 1)
                return e.args()[0].get();
            return nullptr;
        };
        if (auto ea = get_apply_arg(*f.lhs, "exp")) {
            if (auto sa = get_apply_arg(*f.rhs, "sin")) { exparg = ea; sinarg = sa; }
        } else if (auto ea2 = get_apply_arg(*f.rhs, "exp")) {
            if (auto sa2 = get_apply_arg(*f.lhs, "sin")) { exparg = ea2; sinarg = sa2; }
        }
        if (exparg && sinarg && has_free_var(*sinarg, var)) {
            UExpr a, exp_b;
            if (as_sym_affine(*exparg, var, a, exp_b)) {
                UExpr bnode = UExpr(sinarg->clone());
                UExpr bs;
                if (sinarg->is_var(var)) bs = number_int(1);
                else if (sinarg->op == E::Op::Mul && sinarg->lhs && sinarg->rhs) {
                    if (sinarg->rhs->is_var(var)) bs = UExpr(sinarg->lhs->clone());
                    else if (sinarg->lhs->is_var(var)) bs = UExpr(sinarg->rhs->clone());
                    else bs = UExpr(sinarg->clone());
                } else bs = UExpr(sinarg->clone());

                auto s = apply1("sin", bnode->clone());
                auto c = apply1("cos", bnode->clone());
                auto num = sub2(mul2(UExpr(a->clone()), std::move(s)),
                                mul2(UExpr(bs->clone()), std::move(c)));
                auto den = add2(pow2(a->clone(), number_int(2)),
                                pow2(bs->clone(), number_int(2)));
                auto ex = apply1("exp", UExpr(exparg->clone()));
                auto prim = div2(mul2(std::move(ex), std::move(num)), std::move(den));
                return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                    {"a^2 + b^2 > 0"});
            }
        }
    }

    return TermOutcome{};
}

} // namespace algebra::detail::integration
