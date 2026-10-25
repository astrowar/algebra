// ── Symbolic integration: hyperbolic functions (sinh, cosh, tanh) ─────────────
// Covers affine rules, powers, hyperbolic products, exponential-hyperbolic
// and mixed trigonometric-hyperbolic families (Table of Integrals Eq. 105–116).
#include <algebra/integration/integration_detail.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {
auto match_fn(const E& t, std::string_view fn, std::string_view var, Rational& a, Rational& b) -> bool {
    if (t.op != E::Op::Apply || t.name() != fn || t.args().size() != 1) return false;
    return as_affine(*t.args()[0], var, a, b);
}

auto match_fn_k(const E& t, std::string_view fn, std::string_view var, int& k) -> bool {
    Rational a = 0, b = 0;
    if (!match_fn(t, fn, var, a, b)) return false;
    if (b != Rational{0} || a.denominator() != 1 || a.numerator() <= 0) return false;
    k = static_cast<int>(a.numerator());
    return true;
}

auto make_done(UExpr prim) -> TermOutcome {
    TermOutcome r;
    r.primitive = std::move(prim);
    r.completion = IntegrationCompletion::Complete;
    r.fired = true;
    r.coverage = IntegrationCoverage::OriginalDomainCovered;
    return r;
}
} // namespace

auto try_hyperbolic(const E& e, std::string_view var) -> TermOutcome {
    Rational a = 0, b = 0;

    // 1. Single affine terms: sinh(ax+b), cosh(ax+b), tanh(ax+b)
    if (match_fn(e, "sinh", var, a, b) && a != Rational{0})
        return make_done(div2(apply1("cosh", UExpr(e.args()[0]->clone())), number_rat(a)));
    if (match_fn(e, "cosh", var, a, b) && a != Rational{0})
        return make_done(div2(apply1("sinh", UExpr(e.args()[0]->clone())), number_rat(a)));
    if (match_fn(e, "tanh", var, a, b) && a != Rational{0})
        return make_done(div2(apply1("log", apply1("cosh", UExpr(e.args()[0]->clone()))), number_rat(a)));

    // 2. Powers: sinh(ax)^2, cosh(ax)^2, tanh(ax)^2, 1/cosh(ax)^2
    if (e.op == E::Op::Pow && e.lhs && e.rhs) {
        auto p = is_int_number(*e.rhs);
        if (p && *p == 2) {
            if (match_fn(*e.lhs, "sinh", var, a, b) && a != Rational{0} && b == Rational{0}) {
                auto arg2 = mul2(var_node(var), number_rat(a * Rational{2}));
                return make_done(sub2(div2(apply1("sinh", std::move(arg2)), number_rat(a * Rational{4})),
                                      div2(var_node(var), number_int(2))));
            }
            if (match_fn(*e.lhs, "cosh", var, a, b) && a != Rational{0} && b == Rational{0}) {
                auto arg2 = mul2(var_node(var), number_rat(a * Rational{2}));
                return make_done(add2(div2(apply1("sinh", std::move(arg2)), number_rat(a * Rational{4})),
                                      div2(var_node(var), number_int(2))));
            }
            if (match_fn(*e.lhs, "tanh", var, a, b) && a != Rational{0} && b == Rational{0})
                return make_done(sub2(var_node(var), div2(apply1("tanh", UExpr(e.lhs->args()[0]->clone())), number_rat(a))));
        }
    }
    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one() && e.rhs && e.rhs->op == E::Op::Pow
        && e.rhs->lhs && e.rhs->rhs && is_int_number(*e.rhs->rhs) == 2) {
        if (match_fn(*e.rhs->lhs, "cosh", var, a, b) && a != Rational{0})
            return make_done(div2(apply1("tanh", UExpr(e.rhs->lhs->args()[0]->clone())), number_rat(a)));
    }

    // 3. Products
    if (e.op == E::Op::Mul && e.lhs && e.rhs) {
        auto try_pair = [&](const E& f1, const E& f2) -> std::optional<TermOutcome> {
            int k1 = 0, k2 = 0;
            // sinh(k1*x) * cosh(k2*x)
            if (match_fn_k(f1, "sinh", var, k1) && match_fn_k(f2, "cosh", var, k2)) {
                if (k1 == k2) {
                    auto x2 = mul2(var_node(var), number_int(2 * k1));
                    return make_done(div2(apply1("cosh", std::move(x2)), number_int(4 * k1)));
                }
                int p = k1 + k2, m = k1 - k2;
                auto sp = div2(apply1("cosh", mul2(var_node(var), number_int(p))), number_int(2 * p));
                auto sm = div2(apply1("cosh", mul2(var_node(var), number_int(m))), number_int(2 * m));
                return make_done(add2(std::move(sp), std::move(sm)));
            }
            // sinh(k1*x) * sinh(k2*x)
            if (match_fn_k(f1, "sinh", var, k1) && match_fn_k(f2, "sinh", var, k2) && k1 != k2) {
                int p = k1 + k2, m = k1 - k2;
                auto sp = div2(apply1("sinh", mul2(var_node(var), number_int(p))), number_int(2 * p));
                auto sm = div2(apply1("sinh", mul2(var_node(var), number_int(m))), number_int(2 * m));
                return make_done(sub2(std::move(sp), std::move(sm)));
            }
            // cosh(k1*x) * cosh(k2*x)
            if (match_fn_k(f1, "cosh", var, k1) && match_fn_k(f2, "cosh", var, k2) && k1 != k2) {
                int p = k1 + k2, m = k1 - k2;
                auto sp = div2(apply1("sinh", mul2(var_node(var), number_int(p))), number_int(2 * p));
                auto sm = div2(apply1("sinh", mul2(var_node(var), number_int(m))), number_int(2 * m));
                return make_done(add2(std::move(sp), std::move(sm)));
            }
            // exp(k1*x) * cosh(k2*x)
            if (match_fn_k(f1, "exp", var, k1) && match_fn_k(f2, "cosh", var, k2)) {
                if (k1 == k2) {
                    auto e2 = div2(apply1("exp", mul2(var_node(var), number_int(2 * k1))), number_int(4 * k1));
                    return make_done(add2(std::move(e2), div2(var_node(var), number_int(2))));
                }
                int d = k1 * k1 - k2 * k2;
                auto exp_term = apply1("exp", mul2(var_node(var), number_int(k1)));
                auto num = sub2(mul2(number_int(k1), apply1("cosh", mul2(var_node(var), number_int(k2)))),
                                mul2(number_int(k2), apply1("sinh", mul2(var_node(var), number_int(k2)))));
                return make_done(div2(mul2(std::move(exp_term), std::move(num)), number_int(d)));
            }
            // exp(k1*x) * sinh(k2*x)
            if (match_fn_k(f1, "exp", var, k1) && match_fn_k(f2, "sinh", var, k2)) {
                if (k1 == k2) {
                    auto e2 = div2(apply1("exp", mul2(var_node(var), number_int(2 * k1))), number_int(4 * k1));
                    return make_done(sub2(std::move(e2), div2(var_node(var), number_int(2))));
                }
                int d = k1 * k1 - k2 * k2;
                auto exp_term = apply1("exp", mul2(var_node(var), number_int(k1)));
                auto num = add2(mul2(number_int(-k2), apply1("cosh", mul2(var_node(var), number_int(k2)))),
                                mul2(number_int(k1), apply1("sinh", mul2(var_node(var), number_int(k2)))));
                return make_done(div2(mul2(std::move(exp_term), std::move(num)), number_int(d)));
            }
            // cos(k1*x) * cosh(k2*x)
            if (match_fn_k(f1, "cos", var, k1) && match_fn_k(f2, "cosh", var, k2)) {
                int d = k1 * k1 + k2 * k2;
                auto t1 = mul2(number_int(k1), mul2(apply1("sin", mul2(var_node(var), number_int(k1))),
                                                    apply1("cosh", mul2(var_node(var), number_int(k2)))));
                auto t2 = mul2(number_int(k2), mul2(apply1("cos", mul2(var_node(var), number_int(k1))),
                                                    apply1("sinh", mul2(var_node(var), number_int(k2)))));
                return make_done(div2(add2(std::move(t1), std::move(t2)), number_int(d)));
            }
            // cos(k1*x) * sinh(k2*x)
            if (match_fn_k(f1, "cos", var, k1) && match_fn_k(f2, "sinh", var, k2)) {
                int d = k1 * k1 + k2 * k2;
                auto t1 = mul2(number_int(k2), mul2(apply1("cos", mul2(var_node(var), number_int(k1))),
                                                    apply1("cosh", mul2(var_node(var), number_int(k2)))));
                auto t2 = mul2(number_int(k1), mul2(apply1("sin", mul2(var_node(var), number_int(k1))),
                                                    apply1("sinh", mul2(var_node(var), number_int(k2)))));
                return make_done(div2(add2(std::move(t1), std::move(t2)), number_int(d)));
            }
            // sin(k1*x) * cosh(k2*x)
            if (match_fn_k(f1, "sin", var, k1) && match_fn_k(f2, "cosh", var, k2)) {
                int d = k1 * k1 + k2 * k2;
                auto t1 = mul2(number_int(-k1), mul2(apply1("cos", mul2(var_node(var), number_int(k1))),
                                                     apply1("cosh", mul2(var_node(var), number_int(k2)))));
                auto t2 = mul2(number_int(k2), mul2(apply1("sin", mul2(var_node(var), number_int(k1))),
                                                    apply1("sinh", mul2(var_node(var), number_int(k2)))));
                return make_done(div2(add2(std::move(t1), std::move(t2)), number_int(d)));
            }
            // sin(k1*x) * sinh(k2*x)
            if (match_fn_k(f1, "sin", var, k1) && match_fn_k(f2, "sinh", var, k2)) {
                int d = k1 * k1 + k2 * k2;
                auto t1 = mul2(number_int(k2), mul2(apply1("sin", mul2(var_node(var), number_int(k1))),
                                                    apply1("cosh", mul2(var_node(var), number_int(k2)))));
                auto t2 = mul2(number_int(-k1), mul2(apply1("cos", mul2(var_node(var), number_int(k1))),
                                                     apply1("sinh", mul2(var_node(var), number_int(k2)))));
                return make_done(div2(add2(std::move(t1), std::move(t2)), number_int(d)));
            }
            return std::nullopt;
        };

        if (auto r = try_pair(*e.lhs, *e.rhs)) return std::move(*r);
        if (auto r = try_pair(*e.rhs, *e.lhs)) return std::move(*r);
    }

    return TermOutcome{};
}

} // namespace algebra::detail::integration
