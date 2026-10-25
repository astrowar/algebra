// ── Symbolic integration: parameterized affine families (Gate 6, Part 1) ─────
// INT-071 to INT-075, INT-080: 1/(ax+b), exp(ax+b), sin(ax+b), (ax+b)^n, 1/(ax+b)^2
#include <algebra/integration/integration_detail.hpp>
#include <algebra/simplify/simplify.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

auto as_sym_affine(const E& g, std::string_view var, UExpr& a, UExpr& b) -> bool {
    auto xfree = [&](const E& e) { return !has_free_var(e, var); };
    if (g.is_var(var)) { a = number_int(1); b = number_zero(); return true; }
    if (g.op == E::Op::Mul && g.lhs && g.rhs) {
        if (g.rhs->is_var(var) && xfree(*g.lhs)) {
            a = UExpr(g.lhs->clone()); b = number_zero(); return true;
        }
        if (g.lhs->is_var(var) && xfree(*g.rhs)) {
            a = UExpr(g.rhs->clone()); b = number_zero(); return true;
        }
    }
    if (g.op == E::Op::Add && g.lhs && g.rhs) {
        auto try_side = [&](const E& xt, const E& ct) -> bool {
            if (!xfree(ct)) return false;
            UExpr slope;
            if (xt.is_var(var)) slope = number_int(1);
            else if (xt.op == E::Op::Mul && xt.lhs && xt.rhs) {
                if (xt.rhs->is_var(var) && xfree(*xt.lhs))
                    slope = UExpr(xt.lhs->clone());
                else if (xt.lhs->is_var(var) && xfree(*xt.rhs))
                    slope = UExpr(xt.rhs->clone());
                else return false;
            } else return false;
            a = std::move(slope); b = UExpr(ct.clone());
            return true;
        };
        if (try_side(*g.lhs, *g.rhs) || try_side(*g.rhs, *g.lhs))
            return true;
    }
    return false;
}

auto try_param_affine(const E& f, std::string_view var) -> TermOutcome {
    UExpr a, b;

    // 1. INT-071 / INT-080: 1/(a*x+b) -> log|a*x+b|/a
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs) {
        if (as_sym_affine(*f.rhs, var, a, b)) {
            auto prim = div2(apply1("log", apply1("abs", UExpr(f.rhs->clone()))), std::move(a));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                {"a != 0", "a*x+b != 0"});
        }
    }

    // 2. INT-072: exp(a*x+b) -> exp(a*x+b)/a
    if (f.op == E::Op::Apply && f.name() == "exp" && f.args().size() == 1) {
        if (as_sym_affine(*f.args()[0], var, a, b)) {
            auto prim = div2(apply1("exp", UExpr(f.args()[0]->clone())), std::move(a));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion, {"a != 0"});
        }
    }

    // 3. INT-073: sin(a*x+b) -> -cos(a*x+b)/a
    if (f.op == E::Op::Apply && f.name() == "sin" && f.args().size() == 1) {
        if (as_sym_affine(*f.args()[0], var, a, b)) {
            auto prim = div2(E::neg(apply1("cos", UExpr(f.args()[0]->clone()))), std::move(a));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion, {"a != 0"});
        }
    }

    // 4. INT-074: (a*x+b)^n -> (a*x+b)^(n+1)/(a*(n+1))  (n != -1)
    if (f.op == E::Op::Pow && f.lhs && f.rhs && !has_free_var(*f.rhs, var)) {
        if (as_sym_affine(*f.lhs, var, a, b)) {
            if (is_int_number(*f.rhs) != -1) {
                auto np1 = add2(UExpr(f.rhs->clone()), number_int(1));
                auto top = pow2(UExpr(f.lhs->clone()), UExpr(np1->clone()));
                auto den = mul2(std::move(a), std::move(np1));
                return make_outcome(div2(std::move(top), std::move(den)),
                                    IntegrationCoverage::ConditionalRegion,
                                    {"a != 0", "n != -1"});
            }
        }
    }

    // 5. INT-075: 1/(a*x+b)^2 -> -1/(a*(a*x+b))
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs
        && f.rhs->op == E::Op::Pow && f.rhs->lhs && f.rhs->rhs
        && is_int_number(*f.rhs->rhs) == 2) {
        if (as_sym_affine(*f.rhs->lhs, var, a, b)) {
            auto den = mul2(std::move(a), UExpr(f.rhs->lhs->clone()));
            auto prim = div2(number_int(-1), std::move(den));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                {"a != 0", "a*x+b != 0"});
        }
    }

    return TermOutcome{};
}

} // namespace algebra::detail::integration
