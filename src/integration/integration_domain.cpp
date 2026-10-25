// ── Symbolic integration: domain-preserving reductions (Gate 7) ───────────────
// D-family (085-088):
//   * trig identities with a lost cancellation (085: tan*cos, 086: sin(2g)/(2*sin(g)))
//   * the sign-sensitive branch sqrt(x^2) = |x| (087, 088) -> x*|x|/2
#include <algebra/integration/integration_detail.hpp>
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
            return t.name() == "tan" && c.name() == "cos" && gt && gc
                && algebra::structurally_equal(*gt, *gc);
        };
        if (pair(*f.lhs, *f.rhs) || pair(*f.rhs, *f.lhs)) {
            const E* g = apply_arg(f.lhs->name() == "tan" ? *f.lhs : *f.rhs);
            if (g) {
                return make_outcome(E::neg(apply1("cos", UExpr(g->clone()))),
                                    IntegrationCoverage::ConditionalRegion,
                                    {"cos(" + g->print() + ") != 0"});
            }
        }
    }

    // 086: sin(2g)/(2*sin(g)) = cos(g) -> sin(g) (valid where sin(g) != 0)
    if (f.op == E::Op::Div && f.lhs && f.rhs) {
        auto num2g = [&](const E& n) -> const E* {
            auto a = apply_arg(n);
            if (n.name() == "sin" && a && a->op == E::Op::Mul && a->lhs && a->rhs) {
                if (is_int_number(*a->lhs) == 2 && a->rhs->is_var(var)) return a->rhs.get();
                if (is_int_number(*a->rhs) == 2 && a->lhs->is_var(var)) return a->lhs.get();
            }
            return nullptr;
        };
        auto den2sin = [&](const E& d, const E* g) -> bool {
            if (d.op != E::Op::Mul || !d.lhs || !d.rhs) return false;
            auto s = [](const E& t, const E* gg) {
                return t.name() == "sin" && t.args().size() == 1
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
