// ── Symbolic integration: polynomial-exponential-trigonometric products ──────
// TBL-103, TBL-104, IX-041..IX-048, ADV-31, ADV-32 via descending coefficients.
#include "integration/integration_detail.hpp"
#include <vector>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {
auto build_poly(const std::vector<Rational>& c, std::string_view var) -> UExpr {
    UExpr res = nullptr;
    for (std::size_t k = 0; k < c.size(); ++k) {
        if (c[k] == Rational{0}) continue;
        UExpr term = (k == 0) ? number_rat(c[k]) :
                     (k == 1) ? ((c[k] == Rational{1}) ? var_node(var) : mul2(number_rat(c[k]), var_node(var))) :
                     ((c[k] == Rational{1}) ? pow2(var_node(var), number_int(static_cast<std::int64_t>(k)))
                                            : mul2(number_rat(c[k]), pow2(var_node(var), number_int(static_cast<std::int64_t>(k)))));
        res = res ? add2(std::move(res), std::move(term)) : std::move(term);
    }
    return res ? std::move(res) : number_zero();
}

auto parse_poly_vec(const E& p, std::string_view var, std::vector<Rational>& out) -> bool {
    auto add_term = [&](const E& t, Rational sign) -> bool {
        if (t.op == E::Op::Number) { out[0] = out[0] + sign * t.num().to_rational(); return true; }
        if (t.is_var(var)) { out[1] = out[1] + sign; return true; }
        if (t.op == E::Op::Pow && t.lhs && t.rhs && t.lhs->is_var(var)) {
            if (auto deg = is_int_number(*t.rhs)) {
                if (*deg >= 0 && *deg <= 6) { out[static_cast<std::size_t>(*deg)] = out[static_cast<std::size_t>(*deg)] + sign; return true; }
            }
        }
        if (t.op == E::Op::Mul && t.lhs && t.rhs) {
            Rational c = 0; int deg = -1;
            if (auto cn = is_rational_number(*t.lhs)) { c = *cn; }
            else if (auto cn2 = is_rational_number(*t.rhs)) { c = *cn2; }
            const E* vpart = (is_rational_number(*t.lhs)) ? t.rhs.get() : t.lhs.get();
            if (vpart->is_var(var)) deg = 1;
            else if (vpart->op == E::Op::Pow && vpart->lhs && vpart->rhs && vpart->lhs->is_var(var)) {
                if (auto pdeg = is_int_number(*vpart->rhs)) deg = static_cast<int>(*pdeg);
            }
            if (deg >= 0 && deg <= 6) { out[static_cast<std::size_t>(deg)] = out[static_cast<std::size_t>(deg)] + sign * c; return true; }
        }
        return false;
    };
    auto flatten = [&](auto& self, const E& node, Rational sign) -> bool {
        if (node.op == E::Op::Add && node.lhs && node.rhs) return self(self, *node.lhs, sign) && self(self, *node.rhs, sign);
        if (node.op == E::Op::Sub && node.lhs && node.rhs) return self(self, *node.lhs, sign) && self(self, *node.rhs, -sign);
        return add_term(node, sign);
    };
    return flatten(flatten, p, Rational{1});
}
} // namespace

auto try_poly_exp_trig(const E& e, std::string_view var) -> TermOutcome {
    if (e.op != E::Op::Mul || !e.lhs || !e.rhs) return TermOutcome{};

    auto is_exp = [&](const E& n) {
        return n.op == E::Op::Apply && name_eq(n.name(), "exp") && n.args().size() == 1;
    };

    // Flatten factors to locate exp(ax) anywhere in product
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
    std::vector<const E*> non_exp;
    for (const auto* f : factors) {
        if (!exp_node && is_exp(*f)) exp_node = f;
        else non_exp.push_back(f);
    }
    if (!exp_node || non_exp.empty()) return TermOutcome{};

    Rational a = 0, b_exp = 0;
    if (!as_affine(*exp_node->args()[0], var, a, b_exp)) return TermOutcome{};

    std::vector<Rational> P(7, Rational{0});
    std::vector<Rational> Q(7, Rational{0});
    Rational b = 0;

    auto is_trig = [](const E& n, const char* fn) {
        return n.op == E::Op::Apply && name_eq(n.name(), fn) && n.args().size() == 1;
    };

    auto match_trig_sub = [&](const E& node, Rational sign) -> bool {
        if (node.op == E::Op::Mul && node.lhs && node.rhs) {
            const E* trig = nullptr; const E* poly = nullptr; bool is_sin = false;
            if (is_trig(*node.rhs, "sin")) { trig = node.rhs.get(); poly = node.lhs.get(); is_sin = true; }
            else if (is_trig(*node.lhs, "sin")) { trig = node.lhs.get(); poly = node.rhs.get(); is_sin = true; }
            else if (is_trig(*node.rhs, "cos")) { trig = node.rhs.get(); poly = node.lhs.get(); is_sin = false; }
            else if (is_trig(*node.lhs, "cos")) { trig = node.lhs.get(); poly = node.rhs.get(); is_sin = false; }

            if (trig && poly) {
                Rational freq = 0, p_trig = 0;
                if (!as_affine(*trig->args()[0], var, freq, p_trig) || p_trig != Rational{0}) return false;
                if (b == Rational{0}) b = freq;
                else if (b != freq && b != -freq) return false;
                Rational flip = (freq < Rational{0} && is_sin) ? Rational{-1} : Rational{1};
                std::vector<Rational> cur(7, Rational{0});
                if (!parse_poly_vec(*poly, var, cur)) return false;
                for (std::size_t i = 0; i < 7; ++i) {
                    if (is_sin) P[i] = P[i] + sign * flip * cur[i];
                    else Q[i] = Q[i] + sign * cur[i];
                }
                return true;
            }
        }
        return false;
    };

    bool matched = false;
    if (non_exp.size() == 1) {
        const E* rest = non_exp[0];
        if (rest->op == E::Op::Add && rest->lhs && rest->rhs) {
            matched = match_trig_sub(*rest->lhs, 1) && match_trig_sub(*rest->rhs, 1);
        } else {
            matched = match_trig_sub(*rest, 1);
        }
    } else {
        // e.g. ADV-31: x^2 * sin(x) with 2 non-exp factors
        const E* trig = nullptr; std::vector<const E*> poly_parts; bool is_sin = false;
        for (const auto* f : non_exp) {
            if (!trig && is_trig(*f, "sin")) { trig = f; is_sin = true; }
            else if (!trig && is_trig(*f, "cos")) { trig = f; is_sin = false; }
            else poly_parts.push_back(f);
        }
        if (trig && !poly_parts.empty()) {
            Rational freq = 0, p_trig = 0;
            if (as_affine(*trig->args()[0], var, freq, p_trig) && p_trig == Rational{0}) {
                b = freq;
                Rational flip = (freq < Rational{0} && is_sin) ? Rational{-1} : Rational{1};
                if (poly_parts.size() == 1) {
                    std::vector<Rational> cur(7, Rational{0});
                    if (parse_poly_vec(*poly_parts[0], var, cur)) {
                        for (std::size_t i = 0; i < 7; ++i) {
                            if (is_sin) P[i] = flip * cur[i];
                            else Q[i] = cur[i];
                        }
                        matched = true;
                    }
                } else {
                    int deg = 0; Rational coeff = 1;
                    for (const auto* p : poly_parts) {
                        if (p->is_var(var)) deg += 1;
                        else if (p->op == E::Op::Pow && p->lhs && p->rhs && p->lhs->is_var(var)) {
                            if (auto d = is_int_number(*p->rhs)) deg += static_cast<int>(*d);
                        } else if (p->op == E::Op::Number) coeff = coeff * p->num().to_rational();
                    }
                    if (deg <= 6) {
                        if (is_sin) P[static_cast<std::size_t>(deg)] = coeff * flip;
                        else Q[static_cast<std::size_t>(deg)] = coeff;
                        matched = true;
                    }
                }
            }
        }
    }

    if (!matched || (a == Rational{0} && b == Rational{0})) return TermOutcome{};
    if (b < Rational{0}) b = -b;

    int deg = 0;
    for (int i = 6; i >= 0; --i) { if (P[i] != Rational{0} || Q[i] != Rational{0}) { deg = i; break; } }

    Rational D = a * a + b * b;
    std::vector<Rational> u(deg + 2, Rational{0}), v(deg + 2, Rational{0});

    for (int k = deg; k >= 0; --k) {
        Rational r = P[k] - Rational{k + 1} * u[k + 1];
        Rational s = Q[k] - Rational{k + 1} * v[k + 1];
        u[k] = (a * r + b * s) / D;
        v[k] = (-b * r + a * s) / D;
    }

    u.resize(deg + 1);
    v.resize(deg + 1);

    auto U_poly = build_poly(u, var);
    auto V_poly = build_poly(v, var);
    auto bx = mul2(number_rat(b), var_node(var));
    auto bx_c = UExpr(bx->clone());
    auto sin_term = mul2(std::move(U_poly), apply1("sin", std::move(bx_c)));
    auto cos_term = mul2(std::move(V_poly), apply1("cos", std::move(bx)));
    auto trig_sum = add2(std::move(sin_term), std::move(cos_term));
    return make_outcome(mul2(UExpr(exp_node->clone()), std::move(trig_sum)));
}

} // namespace algebra::detail::integration
