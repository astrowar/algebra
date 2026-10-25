// ── Symbolic integration: polynomial-exponential-trigonometric products ──────
// TBL-103: x*exp(x)*sin(x)
// TBL-104: x*exp(x)*cos(x)
// General: x^d * exp(a*x) * sin(b*x), x^d * exp(a*x) * cos(b*x) via descending coefficients.
#include <algebra/integration/integration_detail.hpp>
#include <vector>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {
// Builds polynomial sum c_k * x^k
auto build_poly(const std::vector<Rational>& c, std::string_view var) -> UExpr {
    UExpr res = nullptr;
    for (std::size_t k = 0; k < c.size(); ++k) {
        if (c[k] == Rational{0}) continue;
        UExpr term;
        if (k == 0) {
            term = number_rat(c[k]);
        } else if (k == 1) {
            term = (c[k] == Rational{1}) ? var_node(var) : mul2(number_rat(c[k]), var_node(var));
        } else {
            auto xk = pow2(var_node(var), number_int(static_cast<std::int64_t>(k)));
            term = (c[k] == Rational{1}) ? std::move(xk) : mul2(number_rat(c[k]), std::move(xk));
        }
        res = res ? add2(std::move(res), std::move(term)) : std::move(term);
    }
    return res ? std::move(res) : number_zero();
}
} // namespace

auto try_poly_exp_trig(const E& e, std::string_view var) -> TermOutcome {
    if (e.op != E::Op::Mul || !e.lhs || !e.rhs) return TermOutcome{};

    // Flatten binary Mul factors
    std::vector<const E*> factors;
    auto collect_factors = [&](auto& self, const E& node) -> void {
        if (node.op == E::Op::Mul && node.lhs && node.rhs) {
            self(self, *node.lhs);
            self(self, *node.rhs);
        } else {
            factors.push_back(&node);
        }
    };
    collect_factors(collect_factors, e);

    const E* exp_node = nullptr;
    const E* trig_node = nullptr;
    int deg = 0;
    Rational coeff = 1;

    for (const auto* f : factors) {
        int dummy = 0;
        if (!exp_node && match_scaled_fn(*f, "exp", var, dummy)) {
            exp_node = f;
        } else if (!trig_node && (match_scaled_fn(*f, "sin", var, dummy) || match_scaled_fn(*f, "cos", var, dummy))) {
            trig_node = f;
        } else if (f->is_var(var)) {
            deg += 1;
        } else if (f->op == E::Op::Pow && f->lhs && f->rhs && f->lhs->is_var(var)) {
            if (auto p = is_int_number(*f->rhs)) {
                if (*p >= 1 && *p <= 6) deg += static_cast<int>(*p);
                else return TermOutcome{};
            } else return TermOutcome{};
        } else if (f->op == E::Op::Number) {
            coeff = coeff * f->num().to_rational();
        } else {
            return TermOutcome{};
        }
    }

    if (!exp_node || !trig_node || deg < 1 || deg > 6) return TermOutcome{};

    int a = 0, b = 0;
    match_scaled_fn(*exp_node, "exp", var, a);
    bool is_sin = match_scaled_fn(*trig_node, "sin", var, b);
    if (!is_sin) match_scaled_fn(*trig_node, "cos", var, b);

    if (a <= 0 || b <= 0) return TermOutcome{};

    // P(x) is sin coeff, Q(x) is cos coeff
    // P and Q have size deg + 1
    std::vector<Rational> P(deg + 1, Rational{0});
    std::vector<Rational> Q(deg + 1, Rational{0});
    if (is_sin) P[deg] = coeff;
    else Q[deg] = coeff;

    Rational D = Rational{a * a + b * b};
    std::vector<Rational> u(deg + 2, Rational{0});
    std::vector<Rational> v(deg + 2, Rational{0});

    // Descending coefficient algorithm:
    // U' + a*U - b*V = P
    // V' + b*U + a*V = Q
    for (int k = deg; k >= 0; --k) {
        Rational r = P[k] - Rational{k + 1} * u[k + 1];
        Rational s = Q[k] - Rational{k + 1} * v[k + 1];
        u[k] = (Rational{a} * r + Rational{b} * s) / D;
        v[k] = (Rational{-b} * r + Rational{a} * s) / D;
    }

    u.pop_back();
    v.pop_back();

    auto U_poly = build_poly(u, var);
    auto V_poly = build_poly(v, var);

    auto bx = mul2(var_node(var), number_int(b));
    auto sin_term = mul2(std::move(U_poly), apply1("sin", UExpr(bx->clone())));
    auto cos_term = mul2(std::move(V_poly), apply1("cos", std::move(bx)));
    auto trig_sum = add2(std::move(sin_term), std::move(cos_term));

    auto ax = mul2(var_node(var), number_int(a));
    auto exp_term = apply1("exp", std::move(ax));

    auto prim = mul2(std::move(exp_term), std::move(trig_sum));
    return make_outcome(std::move(prim));
}

} // namespace algebra::detail::integration
