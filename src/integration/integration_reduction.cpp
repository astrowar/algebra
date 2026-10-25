// ── Symbolic integration: recurrence / reduction formulas ─────────────────────
// Classical reduction formulas for:
//   1. Powers of tan (T_n)
//   2. Powers of sec / csc (E_n, K_n)
//   3. Quotients sin(kx)/cos(kx)^n and cos(kx)/sin(kx)^n
//   4. Products sin(kx)^m * cos(kx)^n (J_{m,n})
//   5. Powers of log (L_n)
#include <algebra/integration/integration_detail.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {

auto match_trig_fn(const E& t, const char* fn, std::string_view var, int& k) -> bool {
    if (t.op != E::Op::Apply || t.name() != fn || t.args().size() != 1) return false;
    auto& a = *t.args()[0];
    if (a.is_var(var)) { k = 1; return true; }
    if (a.op == E::Op::Mul && a.lhs && a.rhs) {
        if (a.rhs->is_var(var)) { if (auto kn = is_int_number(*a.lhs)) { k = *kn; return k > 0; } }
        if (a.lhs->is_var(var)) { if (auto kn = is_int_number(*a.rhs)) { k = *kn; return k > 0; } }
    }
    return false;
}

// T_n = tan^(n-1)(u)/(n-1) - T_{n-2}
auto integrate_tan_power(int n, const E& arg) -> UExpr {
    if (n <= 0) return UExpr(arg.clone());
    if (n == 1) return E::neg(apply1("log", apply1("abs", apply1("cos", UExpr(arg.clone())))));
    auto tu = apply1("tan", UExpr(arg.clone()));
    auto tpow = (n - 1 == 1) ? std::move(tu) : pow2(std::move(tu), number_int(n - 1));
    auto term1 = div2(std::move(tpow), number_int(n - 1));
    auto rec = integrate_tan_power(n - 2, arg);
    return sub2(std::move(term1), std::move(rec));
}

// E_n = sin(u) / ((n-1)*cos^(n-1)(u)) + (n-2)/(n-1) * E_{n-2}
auto integrate_sec_power(int n, const E& arg) -> UExpr {
    if (n <= 0) return UExpr(arg.clone());
    if (n == 1) {
        auto frac = div2(add2(number_int(1), apply1("sin", UExpr(arg.clone()))),
                         apply1("cos", UExpr(arg.clone())));
        return apply1("log", apply1("abs", std::move(frac)));
    }
    if (n == 2) return apply1("tan", UExpr(arg.clone()));
    auto su = apply1("sin", UExpr(arg.clone()));
    auto cu = apply1("cos", UExpr(arg.clone()));
    auto cpow = (n - 1 == 1) ? std::move(cu) : pow2(std::move(cu), number_int(n - 1));
    auto term1 = div2(std::move(su), mul2(number_int(n - 1), std::move(cpow)));
    auto rec = integrate_sec_power(n - 2, arg);
    auto coef = number_rat(Rational{n - 2, n - 1});
    auto term2 = mul2(std::move(coef), std::move(rec));
    return add2(std::move(term1), std::move(term2));
}

// K_n = -cos(u) / ((n-1)*sin^(n-1)(u)) + (n-2)/(n-1) * K_{n-2}
auto integrate_csc_power(int n, const E& arg) -> UExpr {
    if (n <= 0) return UExpr(arg.clone());
    if (n == 1) {
        auto frac = div2(sub2(number_int(1), apply1("cos", UExpr(arg.clone()))),
                         apply1("sin", UExpr(arg.clone())));
        return apply1("log", apply1("abs", std::move(frac)));
    }
    if (n == 2) return div2(apply1("cos", UExpr(arg.clone())), E::neg(apply1("sin", UExpr(arg.clone()))));
    auto cu = apply1("cos", UExpr(arg.clone()));
    auto su = apply1("sin", UExpr(arg.clone()));
    auto spow = (n - 1 == 1) ? std::move(su) : pow2(std::move(su), number_int(n - 1));
    auto term1 = div2(E::neg(std::move(cu)), mul2(number_int(n - 1), std::move(spow)));
    auto rec = integrate_csc_power(n - 2, arg);
    auto coef = number_rat(Rational{n - 2, n - 1});
    auto term2 = mul2(std::move(coef), std::move(rec));
    return add2(std::move(term1), std::move(term2));
}

// L_n = x * log(x)^n - n * L_{n-1}
auto integrate_log_power(int n, const E& x_node) -> UExpr {
    if (n <= 0) return UExpr(x_node.clone());
    if (n == 1) {
        auto lx = apply1("log", UExpr(x_node.clone()));
        return sub2(mul2(UExpr(x_node.clone()), std::move(lx)), UExpr(x_node.clone()));
    }
    auto lx = apply1("log", UExpr(x_node.clone()));
    auto lpow = pow2(std::move(lx), number_int(n));
    auto term1 = mul2(UExpr(x_node.clone()), std::move(lpow));
    auto rec = integrate_log_power(n - 1, x_node);
    auto term2 = mul2(number_int(n), std::move(rec));
    return sub2(std::move(term1), std::move(term2));
}

} // namespace

auto try_reduction(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    int k = 0;

    // 1. tan(kx)^n for n >= 3
    if (e.op == E::Op::Pow && e.lhs && e.rhs && match_trig_fn(*e.lhs, "tan", var, k)) {
        if (auto p = is_int_number(*e.rhs)) {
            if (*p >= 3 && *p <= 10) {
                auto arg = mul2(var_node(var), number_int(k));
                auto prim = integrate_tan_power(static_cast<int>(*p), *arg);
                o.primitive = (k == 1) ? std::move(prim) : div2(std::move(prim), number_int(k));
                o.completion = C::Complete; o.fired = true;
                o.coverage = IntegrationCoverage::ConditionalRegion;
                o.conditions = {"cos(" + std::string(var) + ") != 0"};
                return o;
            }
        }
    }

    // 2. 1/cos(kx)^n (sec^n) and 1/sin(kx)^n (csc^n) for n >= 3
    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one() && e.rhs) {
        if (e.rhs->op == E::Op::Pow && e.rhs->lhs && e.rhs->rhs) {
            if (auto p = is_int_number(*e.rhs->rhs)) {
                if (*p >= 3 && *p <= 10) {
                    int n = static_cast<int>(*p);
                    if (match_trig_fn(*e.rhs->lhs, "cos", var, k)) {
                        auto arg = mul2(var_node(var), number_int(k));
                        auto prim = integrate_sec_power(n, *arg);
                        o.primitive = (k == 1) ? std::move(prim) : div2(std::move(prim), number_int(k));
                        o.completion = C::Complete; o.fired = true;
                        o.coverage = IntegrationCoverage::ConditionalRegion;
                        o.conditions = {"cos(" + std::string(var) + ") != 0"};
                        return o;
                    }
                    if (match_trig_fn(*e.rhs->lhs, "sin", var, k)) {
                        auto arg = mul2(var_node(var), number_int(k));
                        auto prim = integrate_csc_power(n, *arg);
                        o.primitive = (k == 1) ? std::move(prim) : div2(std::move(prim), number_int(k));
                        o.completion = C::Complete; o.fired = true;
                        o.coverage = IntegrationCoverage::ConditionalRegion;
                        o.conditions = {"sin(" + std::string(var) + ") != 0"};
                        return o;
                    }
                }
            }
        }
    }

    // 3. sin(kx)/cos(kx)^n and cos(kx)/sin(kx)^n for n >= 2
    if (e.op == E::Op::Div && e.lhs && e.rhs && e.rhs->op == E::Op::Pow && e.rhs->lhs && e.rhs->rhs) {
        if (auto p = is_int_number(*e.rhs->rhs)) {
            if (*p >= 2 && *p <= 10) {
                int n = static_cast<int>(*p);
                int k1 = 0, k2 = 0;
                if (match_trig_fn(*e.lhs, "sin", var, k1) && match_trig_fn(*e.rhs->lhs, "cos", var, k2) && k1 == k2) {
                    auto cu = apply1("cos", mul2(var_node(var), number_int(k1)));
                    auto cpow = (n - 1 == 1) ? std::move(cu) : pow2(std::move(cu), number_int(n - 1));
                    o.primitive = div2(number_int(1), mul2(number_int(k1 * (n - 1)), std::move(cpow)));
                    o.completion = C::Complete; o.fired = true;
                    o.coverage = IntegrationCoverage::ConditionalRegion;
                    o.conditions = {"cos(" + std::string(var) + ") != 0"};
                    return o;
                }
                if (match_trig_fn(*e.lhs, "cos", var, k1) && match_trig_fn(*e.rhs->lhs, "sin", var, k2) && k1 == k2) {
                    auto su = apply1("sin", mul2(var_node(var), number_int(k1)));
                    auto spow = (n - 1 == 1) ? std::move(su) : pow2(std::move(su), number_int(n - 1));
                    o.primitive = div2(number_int(-1), mul2(number_int(k1 * (n - 1)), std::move(spow)));
                    o.completion = C::Complete; o.fired = true;
                    o.coverage = IntegrationCoverage::ConditionalRegion;
                    o.conditions = {"sin(" + std::string(var) + ") != 0"};
                    return o;
                }
            }
        }
    }

    // 4. log(x)^n for n >= 3
    if (e.op == E::Op::Pow && e.lhs && e.rhs && e.lhs->op == E::Op::Apply && e.lhs->name() == "log"
        && e.lhs->args().size() == 1 && e.lhs->args()[0]->is_var(var)) {
        if (auto p = is_int_number(*e.rhs)) {
            if (*p >= 3 && *p <= 10) {
                o.primitive = integrate_log_power(static_cast<int>(*p), *e.lhs->args()[0]);
                o.completion = C::Complete; o.fired = true;
                o.coverage = IntegrationCoverage::ConditionalRegion;
                o.conditions = {std::string(var) + " > 0"};
                return o;
            }
        }
    }

    return o;
}

} // namespace algebra::detail::integration
