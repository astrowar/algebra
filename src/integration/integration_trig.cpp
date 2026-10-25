// ── Symbolic integration: trig power reduction + product-to-sum ───────────────
// Part of the integration_*.cpp split (see integration_detail.hpp).
#include <algebra/integration/integration_detail.hpp>

#include <string>
#include <string_view>
#include <utility>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;

auto try_trig(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;

    auto trig_pow = [&](const char* fn, int n)
        -> std::optional<TermOutcome> {
        if (e.op != E::Op::Pow || !e.lhs || !e.rhs) return std::nullopt;
        if (is_int_number(*e.rhs) != n) return std::nullopt;
        auto& base = *e.lhs;
        if (base.op != E::Op::Apply || base.name() != fn
            || base.args().size() != 1) return std::nullopt;
        auto& arg = *base.args()[0];
        if (!arg.is_var(var)) return std::nullopt;

        TermOutcome r;
        r.completion = C::Complete; r.fired = true;
        r.coverage = IntegrationCoverage::OriginalDomainCovered;
        auto x2 = E::mul(var_node(var), number_int(2));

        if (std::string(fn) == "sin") {
            if (n == 2) {
                r.primitive = sub2(div2(var_node(var), number_int(2)),
                    div2(apply1("sin", std::move(x2)), number_int(4)));
            } else if (n == 3) {
                auto cx = apply1("cos", var_node(var));
                auto cx3 = pow2(UExpr(cx->clone()), number_int(3));
                r.primitive = add2(E::neg(std::move(cx)),
                    div2(std::move(cx3), number_int(3)));
            } else return std::nullopt;
        } else if (std::string(fn) == "cos") {
            if (n == 2) {
                r.primitive = add2(div2(var_node(var), number_int(2)),
                    div2(apply1("sin", std::move(x2)), number_int(4)));
            } else if (n == 3) {
                auto sx = apply1("sin", var_node(var));
                auto sx3 = pow2(UExpr(sx->clone()), number_int(3));
                r.primitive = sub2(std::move(sx),
                    div2(std::move(sx3), number_int(3)));
            } else return std::nullopt;
        } else return std::nullopt;
        return r;
    };

    if (auto r = trig_pow("sin", 2)) { o = std::move(*r); return o; }
    if (auto r = trig_pow("cos", 2)) { o = std::move(*r); return o; }
    if (auto r = trig_pow("sin", 3)) { o = std::move(*r); return o; }
    if (auto r = trig_pow("cos", 3)) { o = std::move(*r); return o; }

    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one()
        && e.rhs->op == E::Op::Pow && e.rhs->lhs && e.rhs->rhs) {
        auto& cb = *e.rhs->lhs;
        auto cn = is_int_number(*e.rhs->rhs);
        if (cn && *cn == 2 && cb.op == E::Op::Apply && cb.name() == "cos"
            && cb.args().size() == 1 && cb.args()[0]->is_var(var)) {
            o.primitive = apply1("tan", var_node(var));
            o.completion = C::Complete; o.fired = true;
            o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions = {"cos(" + std::string(var) + ") != 0"};
            return o;
        }
    }

    if (e.op == E::Op::Apply && e.name() == "tan" && e.args().size() == 1
        && e.args()[0]->is_var(var)) {
        o.primitive = E::neg(apply1("log",
            apply1("abs", apply1("cos", var_node(var)))));
        o.completion = C::Complete; o.fired = true;
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.conditions = {"cos(" + std::string(var) + ") != 0"};
        return o;
    }

    if (e.op == E::Op::Mul && e.lhs && e.rhs) {
        auto is_trig_kv = [&](const E& t, const char* fn, int k) -> bool {
            if (t.op != E::Op::Apply || t.name() != fn
                || t.args().size() != 1) return false;
            auto& a = *t.args()[0];
            if (a.is_var(var)) return k == 1;
            if (a.op == E::Op::Mul && a.lhs && a.rhs) {
                if (a.rhs->is_var(var)) {
                    auto kn = is_int_number(*a.lhs);
                    return kn && *kn == k;
                }
                if (a.lhs->is_var(var)) {
                    auto kn = is_int_number(*a.rhs);
                    return kn && *kn == k;
                }
            }
            return false;
        };
        auto try_prod = [&](const E& f1, const E& f2)
            -> std::optional<TermOutcome> {
            for (int k : {1, 2, 3}) {
                auto lo = 1 - k, hi = 1 + k;
                // sin(x)*cos(kx) = [sin((1+k)x) - sin((1-k)x)]/2
                // integral = cos((1-k)x)/(2(1-k)) - cos((1+k)x)/(2(1+k))
                if (is_trig_kv(f1, "sin", 1)
                    && is_trig_kv(f2, "cos", k)) {
                    TermOutcome r;
                    r.completion = C::Complete; r.fired = true;
                    r.coverage =
                        IntegrationCoverage::OriginalDomainCovered;
                    auto cl = apply1("cos",
                        E::mul(var_node(var), number_int(lo)));
                    auto ch = apply1("cos",
                        E::mul(var_node(var), number_int(hi)));
                    r.primitive = sub2(
                        div2(std::move(cl), number_int(2 * lo)),
                        div2(std::move(ch), number_int(2 * hi)));
                    return r;
                }
                // cos(x)*cos(kx) = [cos((1-k)x) + cos((1+k)x)]/2
                // integral = sin((1-k)x)/(2(1-k)) + sin((1+k)x)/(2(1+k))
                if (is_trig_kv(f1, "cos", 1)
                    && is_trig_kv(f2, "cos", k)) {
                    TermOutcome r;
                    r.completion = C::Complete; r.fired = true;
                    r.coverage =
                        IntegrationCoverage::OriginalDomainCovered;
                    auto sl = apply1("sin",
                        E::mul(var_node(var), number_int(lo)));
                    auto sh = apply1("sin",
                        E::mul(var_node(var), number_int(hi)));
                    r.primitive = add2(
                        div2(std::move(sl), number_int(2 * lo)),
                        div2(std::move(sh), number_int(2 * hi)));
                    return r;
                }
                // sin(x)*sin(kx) = [cos((1-k)x) - cos((1+k)x)]/2
                // integral = sin((1-k)x)/(2(1-k)) - sin((1+k)x)/(2(1+k))
                if (is_trig_kv(f1, "sin", 1)
                    && is_trig_kv(f2, "sin", k)) {
                    TermOutcome r;
                    r.completion = C::Complete; r.fired = true;
                    r.coverage =
                        IntegrationCoverage::OriginalDomainCovered;
                    auto sl = apply1("sin",
                        E::mul(var_node(var), number_int(lo)));
                    auto sh = apply1("sin",
                        E::mul(var_node(var), number_int(hi)));
                    r.primitive = sub2(
                        div2(std::move(sl), number_int(2 * lo)),
                        div2(std::move(sh), number_int(2 * hi)));
                    return r;
                }
            }
            return std::nullopt;
        };
        if (auto r = try_prod(*e.lhs, *e.rhs))
            { o = std::move(*r); return o; }
        if (auto r = try_prod(*e.rhs, *e.lhs))
            { o = std::move(*r); return o; }
    }
    return o;
}

} // namespace integration
} // namespace detail
} // namespace algebra
