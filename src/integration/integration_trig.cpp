// ── Symbolic integration: trig power reduction + product-to-sum ───────────────
#include <algebra/integration/integration_detail.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {
auto match_trig(const E& t, const char* fn, std::string_view var, int& k) -> bool {
    if (t.op != E::Op::Apply || t.name() != fn || t.args().size() != 1) return false;
    auto& a = *t.args()[0];
    if (a.is_var(var)) { k = 1; return true; }
    if (a.op == E::Op::Mul && a.lhs && a.rhs) {
        if (a.rhs->is_var(var)) { if (auto kn = is_int_number(*a.lhs)) { k = *kn; return k > 0; } }
        if (a.lhs->is_var(var)) { if (auto kn = is_int_number(*a.rhs)) { k = *kn; return k > 0; } }
    }
    return false;
}
} // namespace

auto try_trig(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    int k = 0;

    // 1. tan(kx)
    if (match_trig(e, "tan", var, k)) {
        auto arg = mul2(var_node(var), number_int(k));
        o.primitive = div2(E::neg(apply1("log", apply1("abs", apply1("cos", std::move(arg))))), number_int(k));
        o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::ConditionalRegion;
        o.conditions = {"cos(" + std::string(var) + ") != 0"};
        return o;
    }

    // 2. Trig powers: sin(kx)^n, cos(kx)^n, tan(kx)^2
    if (e.op == E::Op::Pow && e.lhs && e.rhs) {
        auto p = is_int_number(*e.rhs);
        if (p && match_trig(*e.lhs, "sin", var, k)) {
            auto kx = mul2(var_node(var), number_int(k));
            if (*p == 2) {
                auto x2 = mul2(var_node(var), number_int(2 * k));
                o.primitive = sub2(div2(var_node(var), number_int(2)), div2(apply1("sin", std::move(x2)), number_int(4 * k)));
                o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::OriginalDomainCovered;
                return o;
            }
            if (*p == 3) {
                auto cx = apply1("cos", UExpr(kx->clone()));
                auto cx3 = pow2(UExpr(cx->clone()), number_int(3));
                o.primitive = div2(add2(E::neg(std::move(cx)), div2(std::move(cx3), number_int(3))), number_int(k));
                o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::OriginalDomainCovered;
                return o;
            }
            if (*p == 4 && k == 1) {
                auto s2 = div2(apply1("sin", mul2(var_node(var), number_int(2))), number_int(4));
                auto s4 = div2(apply1("sin", mul2(var_node(var), number_int(4))), number_int(32));
                o.primitive = add2(sub2(div2(mul2(number_int(3), var_node(var)), number_int(8)), std::move(s2)), std::move(s4));
                o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::OriginalDomainCovered;
                return o;
            }
        }
        if (p && match_trig(*e.lhs, "cos", var, k)) {
            auto kx = mul2(var_node(var), number_int(k));
            if (*p == 2) {
                auto x2 = mul2(var_node(var), number_int(2 * k));
                o.primitive = add2(div2(var_node(var), number_int(2)), div2(apply1("sin", std::move(x2)), number_int(4 * k)));
                o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::OriginalDomainCovered;
                return o;
            }
            if (*p == 3) {
                auto sx = apply1("sin", UExpr(kx->clone()));
                auto sx3 = pow2(UExpr(sx->clone()), number_int(3));
                o.primitive = div2(sub2(std::move(sx), div2(std::move(sx3), number_int(3))), number_int(k));
                o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::OriginalDomainCovered;
                return o;
            }
            if (*p == 4 && k == 1) {
                auto s2 = div2(apply1("sin", mul2(var_node(var), number_int(2))), number_int(4));
                auto s4 = div2(apply1("sin", mul2(var_node(var), number_int(4))), number_int(32));
                o.primitive = add2(add2(div2(mul2(number_int(3), var_node(var)), number_int(8)), std::move(s2)), std::move(s4));
                o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::OriginalDomainCovered;
                return o;
            }
        }
        if (p && *p == 2 && match_trig(*e.lhs, "tan", var, k)) {
            auto kx = mul2(var_node(var), number_int(k));
            o.primitive = sub2(div2(apply1("tan", std::move(kx)), number_int(k)), var_node(var));
            o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions = {"cos(" + std::string(var) + ") != 0"};
            return o;
        }
    }

    // 3. Quotients: 1/cos(kx)^2, 1/cos(x), 1/sin(kx)^2, 1/sin(x), 1/(cos*sin)
    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one() && e.rhs) {
        if (e.rhs->op == E::Op::Pow && e.rhs->lhs && e.rhs->rhs && is_int_number(*e.rhs->rhs) == 2) {
            if (match_trig(*e.rhs->lhs, "cos", var, k)) {
                o.primitive = div2(apply1("tan", mul2(var_node(var), number_int(k))), number_int(k));
                o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::ConditionalRegion;
                o.conditions = {"cos(" + std::string(var) + ") != 0"};
                return o;
            }
            if (match_trig(*e.rhs->lhs, "sin", var, k)) {
                auto kx1 = mul2(var_node(var), number_int(k));
                auto kx2 = mul2(var_node(var), number_int(k));
                auto cos_node = apply1("cos", std::move(kx1));
                auto neg_sin = E::neg(apply1("sin", std::move(kx2)));
                o.primitive = div2(div2(std::move(cos_node), std::move(neg_sin)), number_int(k));
                o.completion = C::Complete; o.fired = true;
                o.coverage = IntegrationCoverage::ConditionalRegion;
                o.conditions = {"sin(" + std::string(var) + ") != 0"};
                return o;
            }
        }
        if (match_trig(*e.rhs, "cos", var, k) && k == 1) {
            auto frac = div2(add2(number_int(1), apply1("sin", var_node(var))), apply1("cos", var_node(var)));
            o.primitive = apply1("log", apply1("abs", std::move(frac)));
            o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions = {"cos(" + std::string(var) + ") != 0"};
            return o;
        }
        if (match_trig(*e.rhs, "sin", var, k) && k == 1) {
            auto frac = div2(sub2(number_int(1), apply1("cos", var_node(var))), apply1("sin", var_node(var)));
            o.primitive = apply1("log", apply1("abs", std::move(frac)));
            o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions = {"sin(" + std::string(var) + ") != 0"};
            return o;
        }
        if (e.rhs->op == E::Op::Mul && e.rhs->lhs && e.rhs->rhs) {
            int k1 = 0, k2 = 0;
            if (match_trig(*e.rhs->lhs, "cos", var, k1) && match_trig(*e.rhs->rhs, "sin", var, k2) && k1 == 1 && k2 == 1) {
                o.primitive = apply1("log", apply1("abs", apply1("tan", var_node(var))));
                o.completion = C::Complete; o.fired = true; o.coverage = IntegrationCoverage::ConditionalRegion;
                o.conditions = {"sin(" + std::string(var) + ") != 0", "cos(" + std::string(var) + ") != 0"};
                return o;
            }
        }
    }

    // 4. Products: sin(k1*x)*cos(k2*x), cos(k1*x)*cos(k2*x), sin(k1*x)*sin(k2*x)
    if (e.op == E::Op::Mul && e.lhs && e.rhs) {
        auto try_prod = [&](const E& f1, const E& f2) -> std::optional<TermOutcome> {
            int k1 = 0, k2 = 0;
            if (match_trig(f1, "sin", var, k1) && match_trig(f2, "cos", var, k2)) {
                TermOutcome r; r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                if (k1 == k2) {
                    auto x2 = mul2(var_node(var), number_int(2 * k1));
                    r.primitive = div2(apply1("cos", std::move(x2)), number_int(-4 * k1));
                } else {
                    int lo = k1 - k2, hi = k1 + k2;
                    auto cl = apply1("cos", mul2(var_node(var), number_int(lo)));
                    auto ch = apply1("cos", mul2(var_node(var), number_int(hi)));
                    r.primitive = sub2(div2(std::move(cl), number_int(-2 * lo)), div2(std::move(ch), number_int(2 * hi)));
                }
                return r;
            }
            if (match_trig(f1, "cos", var, k1) && match_trig(f2, "cos", var, k2) && k1 != k2) {
                TermOutcome r; r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                int lo = k1 - k2, hi = k1 + k2;
                auto sl = apply1("sin", mul2(var_node(var), number_int(lo)));
                auto sh = apply1("sin", mul2(var_node(var), number_int(hi)));
                r.primitive = add2(div2(std::move(sl), number_int(2 * lo)), div2(std::move(sh), number_int(2 * hi)));
                return r;
            }
            if (match_trig(f1, "sin", var, k1) && match_trig(f2, "sin", var, k2) && k1 != k2) {
                TermOutcome r; r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                int lo = k1 - k2, hi = k1 + k2;
                auto sl = apply1("sin", mul2(var_node(var), number_int(lo)));
                auto sh = apply1("sin", mul2(var_node(var), number_int(hi)));
                r.primitive = sub2(div2(std::move(sl), number_int(2 * lo)), div2(std::move(sh), number_int(2 * hi)));
                return r;
            }
            return std::nullopt;
        };
        if (auto r = try_prod(*e.lhs, *e.rhs)) return std::move(*r);
        if (auto r = try_prod(*e.rhs, *e.lhs)) return std::move(*r);
    }
    return o;
}

} // namespace algebra::detail::integration
