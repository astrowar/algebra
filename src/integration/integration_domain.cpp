// ── Symbolic integration: domain-preserving reductions (Gate 7) ───────────────
// D-family (085-088) + IX-016, IX-050..IX-054.
#include "integration/integration_detail.hpp"
#include <algebra/matching/matching.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {
auto apply_arg(const E& a) -> const E* {
    if (a.op == E::Op::Apply && a.args().size() == 1) return a.args()[0].get();
    return nullptr;
}
} // namespace

auto try_domain(const E& f, std::string_view var) -> TermOutcome {
    // 085: tan(g)*cos(g) = sin(g) -> -cos(g) (valid where cos(g) != 0)
    if (f.op == E::Op::Mul && f.lhs && f.rhs) {
        auto pair = [&](const E& t, const E& c) -> bool {
            auto gt = apply_arg(t); auto gc = apply_arg(c);
            return name_eq(t.name(), "tan") && name_eq(c.name(), "cos") && gt && gc
                && algebra::structurally_equal(*gt, *gc);
        };
        if (pair(*f.lhs, *f.rhs) || pair(*f.rhs, *f.lhs)) {
            const E* g = name_eq(apply_arg(f.lhs->name(), "tan") ? *f.lhs : *f.rhs);
            if (g) {
                return make_outcome(E::neg(apply1("cos", UExpr(g->clone()))),
                                    IntegrationCoverage::ConditionalRegion,
                                    {"cos(" + g->print() + ") != 0"});
            }
        }
    }

    // IX-051: tan(x)^2 * cos(x)^2 = sin(x)^2 with cos(x) != 0
    if (f.op == E::Op::Mul && f.lhs && f.rhs) {
        auto match_tan2_cos2 = [&](const E& t2, const E& c2) -> bool {
            auto is_fn_sq = [&](const E& n, const char* fn) {
                return n.op == E::Op::Pow && n.lhs && n.rhs && is_int_number(*n.rhs) == 2
                    && n.lhs->op == E::Op::Apply && name_eq(n.lhs->name(), fn) && n.lhs->args().size() == 1
                    && n.lhs->args()[0]->is_var(var);
            };
            return is_fn_sq(t2, "tan") && is_fn_sq(c2, "cos");
        };
        if (match_tan2_cos2(*f.lhs, *f.rhs) || match_tan2_cos2(*f.rhs, *f.lhs)) {
            auto prim = sub2(div2(var_node(var), number_int(2)),
                             div2(apply1("sin", mul2(number_int(2), var_node(var))), number_int(4)));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                {"cos(" + std::string(var) + ") != 0"});
        }
    }

    // 086: sin(2g)/(2*sin(g)) = cos(g) -> sin(g) (valid where sin(g) != 0)
    if (f.op == E::Op::Div && f.lhs && f.rhs) {
        auto num2g = [&](const E& n) -> const E* {
            auto a = apply_arg(n);
            if (name_eq(n.name(), "sin") && a && a->op == E::Op::Mul && a->lhs && a->rhs) {
                if (is_int_number(*a->lhs) == 2 && a->rhs->is_var(var)) return a->rhs.get();
                if (is_int_number(*a->rhs) == 2 && a->lhs->is_var(var)) return a->lhs.get();
            }
            return nullptr;
        };
        auto den2sin = [&](const E& d, const E* g) -> bool {
            if (d.op != E::Op::Mul || !d.lhs || !d.rhs) return false;
            auto s = [](const E& t, const E* gg) {
                return name_eq(t.name(), "sin") && t.args().size() == 1
                    && gg && algebra::structurally_equal(*t.args()[0], *gg);
            };
            return (is_int_number(*d.lhs) == 2 && s(*d.rhs, g))
                || (is_int_number(*d.rhs) == 2 && s(*d.lhs, g));
        };
        const E* gv = num2g(*f.lhs);
        if (gv && den2sin(*f.rhs, gv)) {
            return make_outcome(apply1("sin", UExpr(gv->clone())),
                                IntegrationCoverage::ConditionalRegion,
                                {"sin(" + gv->print() + ") != 0"});
        }
    }

    // IX-052: (1 - cos(2*x))/(2*sin(x)) = sin(x) with sin(x) != 0
    if (f.op == E::Op::Div && f.lhs && f.rhs && f.lhs->op == E::Op::Sub && f.lhs->lhs && f.lhs->rhs
        && f.lhs->lhs->is_one()) {
        int k1 = 0, k2 = 0;
        if (match_scaled_fn(*f.lhs->rhs, "cos", var, k1) && k1 == 2) {
            if (f.rhs->op == E::Op::Mul && f.rhs->lhs && f.rhs->rhs && is_int_number(*f.rhs->lhs) == 2
                && match_scaled_fn(*f.rhs->rhs, "sin", var, k2) && k2 == 1) {
                return make_outcome(E::neg(apply1("cos", var_node(var))),
                                    IntegrationCoverage::ConditionalRegion,
                                    {"sin(" + std::string(var) + ") != 0"});
            }
        }
    }

    // IX-050: (sin(x)^2 + cos(x)^2)/sin(x) -> log|tan(x/2)| with sin(x) != 0
    int k_sin = 0;
    if (f.op == E::Op::Div && f.lhs && f.rhs && match_scaled_fn(*f.rhs, "sin", var, k_sin) && k_sin == 1) {
        auto is_pyth = [](const E& n, std::string_view v) {
            if (n.op == E::Op::Add && n.lhs && n.rhs) {
                auto is_sq = [&](const E& t, const char* fn) {
                    return t.op == E::Op::Pow && t.lhs && t.rhs && is_int_number(*t.rhs) == 2
                        && t.lhs->op == E::Op::Apply && name_eq(t.lhs->name(), fn) && t.lhs->args().size() == 1
                        && t.lhs->args()[0]->is_var(v);
                };
                return (is_sq(*n.lhs, "sin") && is_sq(*n.rhs, "cos")) ||
                       (is_sq(*n.lhs, "cos") && is_sq(*n.rhs, "sin"));
            }
            return false;
        };
        if (is_pyth(*f.lhs, var)) {
            auto frac = div2(sub2(number_int(1), apply1("cos", var_node(var))), apply1("sin", var_node(var)));
            return make_outcome(apply1("log", apply1("abs", std::move(frac))),
                                IntegrationCoverage::ConditionalRegion, {"sin(" + std::string(var) + ") != 0"});
        }
    }

    // IX-053 / IX-054: sqrt((x-a)^2)/(x-a) = sign(x-a) -> abs(x-a)
    if (f.op == E::Op::Div && f.lhs && f.rhs) {
        Rational a1 = 0, b1 = 0, a2 = 0, b2 = 0;
        if (f.lhs->op == E::Op::Apply && name_eq(f.lhs->name(), "sqrt") && f.lhs->args().size() == 1) {
            const auto& in = *f.lhs->args()[0];
            if (in.op == E::Op::Pow && in.lhs && in.rhs && is_int_number(*in.rhs) == 2) {
                if (as_affine(*in.lhs, var, a1, b1) && as_affine(*f.rhs, var, a2, b2)) {
                    if (a1 == a2 && b1 == b2 && a1 == Rational{1}) {
                        auto lin = add2(var_node(var), number_rat(b1));
                        return make_outcome(apply1("abs", std::move(lin)),
                                            IntegrationCoverage::ConditionalRegion,
                                            {f.rhs->print() + " != 0"});
                    }
                }
            }
        }
    }

    // IX-016: (x-a)*log((x-a)^2) -> (x-a)^2 * (log((x-a)^2) - 1) / 2
    if (f.op == E::Op::Mul && f.lhs && f.rhs) {
        auto try_lin_log_sq = [&](const E& lin, const E& lg) -> std::optional<TermOutcome> {
            Rational a = 0, b = 0;
            if (as_affine(lin, var, a, b) && a == Rational{1} && lg.op == E::Op::Apply && name_eq(lg.name(), "log") && lg.args().size() == 1) {
                const auto& in = *lg.args()[0];
                Rational a2 = 0, b2 = 0;
                if (in.op == E::Op::Pow && in.lhs && in.rhs && is_int_number(*in.rhs) == 2 && as_affine(*in.lhs, var, a2, b2)) {
                    if (a == a2 && b == b2) {
                        auto xa = add2(var_node(var), number_rat(b));
                        auto xa2 = pow2(std::move(xa), number_int(2));
                        auto log_part = sub2(UExpr(lg.clone()), number_int(1));
                        auto num = mul2(std::move(xa2), std::move(log_part));
                        return make_outcome(div2(std::move(num), number_int(2)),
                                            IntegrationCoverage::ConditionalRegion,
                                            {in.lhs->print() + " != 0"});
                    }
                }
            }
            return std::nullopt;
        };
        if (auto r = try_lin_log_sq(*f.lhs, *f.rhs)) return std::move(*r);
        if (auto r = try_lin_log_sq(*f.rhs, *f.lhs)) return std::move(*r);
    }

    // 087/088: sqrt(x^2) = |x|. Global candidate x*|x|/2 differentiates to |x| off x=0
    if (auto in = sqrt_arg(f)) {
        if ((*in)->op == E::Op::Pow && (*in)->lhs && (*in)->rhs
            && (*in)->lhs->is_var(var) && is_int_number(*(*in)->rhs) == 2) {
            auto x = var_node(var);
            auto xc = UExpr(x->clone());
            auto ab = apply1("abs", std::move(x));
            auto body = mul2(std::move(xc), std::move(ab));
            return make_outcome(div2(std::move(body), number_int(2)),
                                IntegrationCoverage::ConditionalRegion,
                                {"sqrt(x^2) = |x|"});
        }
    }

    return TermOutcome{};
}

} // namespace algebra::detail::integration
