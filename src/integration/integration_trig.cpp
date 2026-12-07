// ── Symbolic integration: trig power reduction + product-to-sum ───────────────
#include <algebra/integration/integration_detail.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra::detail::integration {

using E = Expr;

namespace {
auto integrate_cos_power(int n, const E& arg) -> UExpr {
    if (n <= 0) return UExpr(arg.clone());
    if (n == 1) return apply1("sin", UExpr(arg.clone()));
    auto sx = apply1("sin", UExpr(arg.clone()));
    auto cx = apply1("cos", UExpr(arg.clone()));
    auto cpow = (n - 1 == 1) ? std::move(cx) : pow2(std::move(cx), number_int(n - 1));
    auto term1 = div2(mul2(std::move(sx), std::move(cpow)), number_int(n));
    auto rec = integrate_cos_power(n - 2, arg);
    auto term2 = mul2(number_rat(Rational{n - 1, n}), std::move(rec));
    return add2(std::move(term1), std::move(term2));
}

auto integrate_sin_power(int n, const E& arg) -> UExpr {
    if (n <= 0) return UExpr(arg.clone());
    if (n == 1) return E::neg(apply1("cos", UExpr(arg.clone())));
    auto cx = E::neg(apply1("cos", UExpr(arg.clone())));
    auto sx = apply1("sin", UExpr(arg.clone()));
    auto spow = (n - 1 == 1) ? std::move(sx) : pow2(std::move(sx), number_int(n - 1));
    auto term1 = div2(mul2(std::move(cx), std::move(spow)), number_int(n));
    auto rec = integrate_sin_power(n - 2, arg);
    auto term2 = mul2(number_rat(Rational{n - 1, n}), std::move(rec));
    return add2(std::move(term1), std::move(term2));
}
} // namespace

auto try_trig(const E& e, std::string_view var) -> TermOutcome {
    int k = 0;

    // 1. tan(kx)
    if (match_scaled_fn(e, "tan", var, k)) {
        auto arg = mul2(var_node(var), number_int(k));
        auto p = div2(E::neg(apply1("log", apply1("abs", apply1("cos", std::move(arg))))), number_int(k));
        return make_outcome(std::move(p), IntegrationCoverage::ConditionalRegion,
                            {"cos(" + std::string(var) + ") != 0"});
    }

    // 2. Trig powers via recurrence: cos(kx)^n, sin(kx)^n, tan(kx)^2
    if (e.op == E::Op::Pow && e.lhs && e.rhs) {
        auto p = is_int_number(*e.rhs);
        if (p && *p >= 2 && *p <= 20) {
            int n = static_cast<int>(*p);
            if (match_scaled_fn(*e.lhs, "cos", var, k)) {
                auto arg = mul2(var_node(var), number_int(k));
                auto prim = integrate_cos_power(n, *arg);
                return make_outcome((k == 1) ? std::move(prim) : div2(std::move(prim), number_int(k)));
            }
            if (match_scaled_fn(*e.lhs, "sin", var, k)) {
                auto arg = mul2(var_node(var), number_int(k));
                auto prim = integrate_sin_power(n, *arg);
                return make_outcome((k == 1) ? std::move(prim) : div2(std::move(prim), number_int(k)));
            }
        }
        if (p && *p == 2 && match_scaled_fn(*e.lhs, "tan", var, k)) {
            auto kx = mul2(var_node(var), number_int(k));
            auto prim = sub2(div2(apply1("tan", std::move(kx)), number_int(k)), var_node(var));
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                {"cos(" + std::string(var) + ") != 0"});
        }
        // Stage 9: sec^2(kx) -> tan(kx)/k ; csc^2(kx) -> -cot(kx)/k
        if (p && *p == 2) {
            if (match_scaled_fn(*e.lhs, "sec", var, k)) {
                auto prim = div2(apply1("tan", mul2(var_node(var), number_int(k))),
                                 number_int(k));
                return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                    {"cos(" + std::string(var) + ") != 0"});
            }
            if (match_scaled_fn(*e.lhs, "csc", var, k)) {
                auto prim = E::neg(div2(apply1("cot", mul2(var_node(var), number_int(k))),
                                        number_int(k)));
                return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                    {"sin(" + std::string(var) + ") != 0"});
            }
        }
    }

    // 3. Quotients: 1/cos(kx)^2, 1/cos(x), 1/sin(kx)^2, 1/sin(x), 1/(cos*sin)
    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one() && e.rhs) {
        if (e.rhs->op == E::Op::Pow && e.rhs->lhs && e.rhs->rhs && is_int_number(*e.rhs->rhs) == 2) {
            if (match_scaled_fn(*e.rhs->lhs, "cos", var, k)) {
                auto prim = div2(apply1("tan", mul2(var_node(var), number_int(k))), number_int(k));
                return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                    {"cos(" + std::string(var) + ") != 0"});
            }
            if (match_scaled_fn(*e.rhs->lhs, "sin", var, k)) {
                auto kx1 = mul2(var_node(var), number_int(k));
                auto kx2 = mul2(var_node(var), number_int(k));
                auto cos_node = apply1("cos", std::move(kx1));
                auto neg_sin = E::neg(apply1("sin", std::move(kx2)));
                auto prim = div2(div2(std::move(cos_node), std::move(neg_sin)), number_int(k));
                return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                    {"sin(" + std::string(var) + ") != 0"});
            }
        }
        if (match_scaled_fn(*e.rhs, "cos", var, k) && k == 1) {
            auto frac = div2(add2(number_int(1), apply1("sin", var_node(var))), apply1("cos", var_node(var)));
            return make_outcome(apply1("log", apply1("abs", std::move(frac))),
                                IntegrationCoverage::ConditionalRegion, {"cos(" + std::string(var) + ") != 0"});
        }
        if (match_scaled_fn(*e.rhs, "sin", var, k) && k == 1) {
            auto frac = div2(sub2(number_int(1), apply1("cos", var_node(var))), apply1("sin", var_node(var)));
            return make_outcome(apply1("log", apply1("abs", std::move(frac))),
                                IntegrationCoverage::ConditionalRegion, {"sin(" + std::string(var) + ") != 0"});
        }
        if (e.rhs->op == E::Op::Mul && e.rhs->lhs && e.rhs->rhs) {
            int k1 = 0, k2 = 0;
            if (match_scaled_fn(*e.rhs->lhs, "cos", var, k1) && match_scaled_fn(*e.rhs->rhs, "sin", var, k2) && k1 == 1 && k2 == 1) {
                return make_outcome(apply1("log", apply1("abs", apply1("tan", var_node(var)))),
                                    IntegrationCoverage::ConditionalRegion,
                                    {"sin(" + std::string(var) + ") != 0", "cos(" + std::string(var) + ") != 0"});
            }
        }
    }

    // 4. Products: sin(k1*x)*cos(k2*x), cos(k1*x)*cos(k2*x), sin(k1*x)*sin(k2*x)
    if (e.op == E::Op::Mul && e.lhs && e.rhs) {
        auto try_prod = [&](const E& f1, const E& f2) -> std::optional<TermOutcome> {
            int k1 = 0, k2 = 0;
            if (match_scaled_fn(f1, "sin", var, k1) && match_scaled_fn(f2, "cos", var, k2)) {
                if (k1 == k2) {
                    auto x2 = mul2(var_node(var), number_int(2 * k1));
                    return make_outcome(div2(apply1("cos", std::move(x2)), number_int(-4 * k1)));
                }
                int lo = k1 - k2, hi = k1 + k2;
                auto cl = apply1("cos", mul2(var_node(var), number_int(lo)));
                auto ch = apply1("cos", mul2(var_node(var), number_int(hi)));
                return make_outcome(sub2(div2(std::move(cl), number_int(-2 * lo)),
                                         div2(std::move(ch), number_int(2 * hi))));
            }
            if (match_scaled_fn(f1, "cos", var, k1) && match_scaled_fn(f2, "cos", var, k2) && k1 != k2) {
                int lo = k1 - k2, hi = k1 + k2;
                auto sl = apply1("sin", mul2(var_node(var), number_int(lo)));
                auto sh = apply1("sin", mul2(var_node(var), number_int(hi)));
                return make_outcome(add2(div2(std::move(sl), number_int(2 * lo)),
                                         div2(std::move(sh), number_int(2 * hi))));
            }
            if (match_scaled_fn(f1, "sin", var, k1) && match_scaled_fn(f2, "sin", var, k2) && k1 != k2) {
                int lo = k1 - k2, hi = k1 + k2;
                auto sl = apply1("sin", mul2(var_node(var), number_int(lo)));
                auto sh = apply1("sin", mul2(var_node(var), number_int(hi)));
                return make_outcome(sub2(div2(std::move(sl), number_int(-2 * lo)),
                                         div2(std::move(sh), number_int(2 * hi))));
            }
            return std::nullopt;
        };
        if (auto r = try_prod(*e.lhs, *e.rhs)) return std::move(*r);
        if (auto r = try_prod(*e.rhs, *e.lhs)) return std::move(*r);

        // Stage 9: sec(kx)*tan(kx) -> sec(kx)/k ; csc(kx)*cot(kx) -> -csc(kx)/k
        auto try_csc_pair = [&](const E& f1, const E& f2) -> std::optional<TermOutcome> {
            int k1 = 0, k2 = 0;
            if (match_scaled_fn(f1, "sec", var, k1)
                && match_scaled_fn(f2, "tan", var, k2) && k1 == k2) {
                return make_outcome(
                    div2(apply1("sec", mul2(var_node(var), number_int(k1))),
                         number_int(k1)),
                    IntegrationCoverage::ConditionalRegion,
                    {"cos(" + std::string(var) + ") != 0"});
            }
            if (match_scaled_fn(f1, "csc", var, k1)
                && match_scaled_fn(f2, "cot", var, k2) && k1 == k2) {
                return make_outcome(
                    E::neg(div2(apply1("csc", mul2(var_node(var), number_int(k1))),
                                number_int(k1))),
                    IntegrationCoverage::ConditionalRegion,
                    {"sin(" + std::string(var) + ") != 0"});
            }
            return std::nullopt;
        };
        if (auto r = try_csc_pair(*e.lhs, *e.rhs)) return std::move(*r);
        if (auto r = try_csc_pair(*e.rhs, *e.lhs)) return std::move(*r);
    }

    // 5. Stage 9: inverse-trig primitives (integration by parts, closed form):
    //    ∫asin(kx) dx = x*asin(kx) + sqrt(1-k^2 x^2)/k
    //    ∫acos(kx) dx = x*acos(kx) - sqrt(1-k^2 x^2)/k
    if (e.op == E::Op::Apply && e.args().size() == 1) {
        int kk = 0;
        if (match_scaled_fn(e, "asin", var, kk) || match_scaled_fn(e, "acos", var, kk)) {
            bool is_asin = e.name() == "asin";
            auto kx = mul2(var_node(var), number_int(kk));
            std::vector<UExpr> arg;
            arg.push_back(UExpr(kx->clone()));
            auto first = mul2(var_node(var), E::apply(e.name(), std::move(arg)));
            auto inner = sub2(number_int(1),
                              pow2(UExpr(kx->clone()), number_int(2)));
            std::vector<UExpr> root_arg;
            root_arg.push_back(std::move(inner));
            auto root = E::apply("sqrt", std::move(root_arg));
            auto second = div2(std::move(root), number_int(kk));
            auto prim = is_asin ? add2(std::move(first), std::move(second))
                                : sub2(std::move(first), std::move(second));
            std::string cond = "-1 < " + kx->print() + " < 1";
            return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                                {std::move(cond)});
        }
    }
    return TermOutcome{};
}

} // namespace algebra::detail::integration
