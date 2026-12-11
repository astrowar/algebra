// ── Symbolic integration: parameterized affine families (Gate 6, Part 1) ─────
// INT-071..INT-075, INT-080, IX-001..IX-008.
#include "integration/integration_detail.hpp"
#include <algebra/simplify/simplify.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

auto as_sym_affine(const E& g, std::string_view var, UExpr& a, UExpr& b) -> bool {
    auto xfree = [&](const E& e) { return !has_free_var(e, var); };
    if (xfree(g)) { a = number_zero(); b = UExpr(g.clone()); return true; }
    if (g.is_var(var)) { a = number_int(1); b = number_zero(); return true; }

    // Mul: a * x or a * (x + b)
    if (g.op == E::Op::Mul && g.lhs && g.rhs) {
        auto try_mul = [&](const E& coef, const E& lin) -> bool {
            if (!xfree(coef)) return false;
            UExpr a_sub, b_sub;
            if (as_sym_affine(lin, var, a_sub, b_sub)) {
                if (a_sub->is_one()) a = UExpr(coef.clone());
                else a = mul2(UExpr(coef.clone()), std::move(a_sub));

                if (b_sub->is_zero()) b = number_zero();
                else b = mul2(UExpr(coef.clone()), std::move(b_sub));
                return true;
            }
            return false;
        };
        if (try_mul(*g.lhs, *g.rhs) || try_mul(*g.rhs, *g.lhs)) return true;
    }

    // Add: a*x + b or a*(x+b) + c
    if (g.op == E::Op::Add && g.lhs && g.rhs) {
        auto try_side = [&](const E& xt, const E& ct) -> bool {
            if (!xfree(ct)) return false;
            UExpr a_sub, b_sub;
            if (as_sym_affine(xt, var, a_sub, b_sub)) {
                a = std::move(a_sub);
                if (b_sub->is_zero()) b = UExpr(ct.clone());
                else b = add2(std::move(b_sub), UExpr(ct.clone()));
                return true;
            }
            return false;
        };
        if (try_side(*g.lhs, *g.rhs) || try_side(*g.rhs, *g.lhs)) return true;
    }

    // Sub: a*x - b
    if (g.op == E::Op::Sub && g.lhs && g.rhs) {
        if (xfree(*g.rhs)) {
            UExpr a_sub, b_sub;
            if (as_sym_affine(*g.lhs, var, a_sub, b_sub)) {
                a = std::move(a_sub);
                b = sub2(std::move(b_sub), UExpr(g.rhs->clone()));
                return true;
            }
        }
    }
    return false;
}

auto try_param_affine(const E& f, std::string_view var) -> TermOutcome {
    UExpr a, b;

    auto check_zero_slope = [](const Expr& sl) -> bool {
        auto s = algebra::simplify(UExpr(sl.clone()));
        return s->is_zero();
    };

    // 1. 1/(a*x+b) -> log|a*x+b|/a
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs) {
        if (as_sym_affine(*f.rhs, var, a, b)) {
            if (check_zero_slope(*a)) {
                auto prim = div2(var_node(var), std::move(b));
                return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion, {"b != 0"});
            }
            auto prim = div2(apply1("log", apply1("abs", UExpr(f.rhs->clone()))), std::move(a));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                {"slope != 0", f.rhs->print() + " != 0"});
        }
    }

    // 2. exp(a*x+b) -> exp(a*x+b)/a or x*exp(b) if slope=0
    if (f.op == E::Op::Apply && name_eq(f.name(), "exp") && f.args().size() == 1) {
        if (as_sym_affine(*f.args()[0], var, a, b)) {
            if (check_zero_slope(*a)) {
                auto prim = mul2(var_node(var), apply1("exp", std::move(b)));
                return make_outcome(std::move(prim));
            }
            auto prim = div2(apply1("exp", UExpr(f.args()[0]->clone())), std::move(a));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion, {"slope != 0"});
        }
    }

    // 3. sin(a*x+b) -> -cos(a*x+b)/a or x*sin(b) if slope=0
    if (f.op == E::Op::Apply && name_eq(f.name(), "sin") && f.args().size() == 1) {
        if (as_sym_affine(*f.args()[0], var, a, b)) {
            if (check_zero_slope(*a)) {
                auto prim = mul2(var_node(var), apply1("sin", std::move(b)));
                return make_outcome(std::move(prim));
            }
            auto prim = div2(E::neg(apply1("cos", UExpr(f.args()[0]->clone()))), std::move(a));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion, {"slope != 0"});
        }
    }

    // 4. cos(a*x+b) -> sin(a*x+b)/a or x*cos(b) if slope=0 (IX-003, IX-007)
    if (f.op == E::Op::Apply && name_eq(f.name(), "cos") && f.args().size() == 1) {
        if (as_sym_affine(*f.args()[0], var, a, b)) {
            if (check_zero_slope(*a)) {
                auto prim = mul2(var_node(var), apply1("cos", std::move(b)));
                return make_outcome(std::move(prim));
            }
            auto prim = div2(apply1("sin", UExpr(f.args()[0]->clone())), std::move(a));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion, {"slope != 0"});
        }
    }

    // 5. (a*x+b)^n -> (a*x+b)^(n+1)/(a*(n+1))  (n != -1)
    if (f.op == E::Op::Pow && f.lhs && f.rhs && !has_free_var(*f.rhs, var)) {
        if (as_sym_affine(*f.lhs, var, a, b)) {
            if (is_int_number(*f.rhs) != -1) {
                auto np1 = add2(UExpr(f.rhs->clone()), number_int(1));
                auto top = pow2(UExpr(f.lhs->clone()), UExpr(np1->clone()));
                auto den = mul2(std::move(a), std::move(np1));
                return make_outcome(div2(std::move(top), std::move(den)),
                                    IntegrationCoverage::ConditionalRegion,
                                    {"slope != 0", "n != -1"});
            }
        }
    }

    // 6. 1/(a*x+b)^2 -> -1/(a*(a*x+b))
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs
        && f.rhs->op == E::Op::Pow && f.rhs->lhs && f.rhs->rhs
        && is_int_number(*f.rhs->rhs) == 2) {
        if (as_sym_affine(*f.rhs->lhs, var, a, b)) {
            auto den = mul2(std::move(a), UExpr(f.rhs->lhs->clone()));
            auto prim = div2(number_int(-1), std::move(den));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                {"slope != 0", f.rhs->lhs->print() + " != 0"});
        }
    }

    return TermOutcome{};
}

} // namespace algebra::detail::integration
