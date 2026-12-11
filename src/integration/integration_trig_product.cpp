// ── Symbolic integration: distinct-frequency trigonometric products ───────────
// TBL-067, TBL-069, TBL-071, TBL-072 + IX-033..IX-040.
#include "integration/integration_detail.hpp"
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

// Forward declare from integration_param_affine.cpp
auto as_sym_affine(const E& g, std::string_view var, UExpr& a, UExpr& b) -> bool;

namespace {
auto int_cos(int w, std::string_view var) -> UExpr {
    if (w == 0) return var_node(var);
    if (w < 0) return int_cos(-w, var);
    return div2(apply1("sin", mul2(var_node(var), number_int(w))), number_int(w));
}

auto int_sin(int w, std::string_view var) -> UExpr {
    if (w == 0) return number_zero();
    if (w < 0) return div2(apply1("cos", mul2(var_node(var), number_int(-w))), number_int(-w));
    return div2(E::neg(apply1("cos", mul2(var_node(var), number_int(w)))), number_int(w));
}

auto int_affine_cos(Rational k, Rational p, std::string_view var) -> UExpr {
    if (k == Rational{0}) {
        auto c = (p == Rational{0}) ? number_int(1) : apply1("cos", number_rat(p));
        return mul2(var_node(var), std::move(c));
    }
    auto arg = (p == Rational{0}) ? mul2(number_rat(k), var_node(var))
                                  : add2(mul2(number_rat(k), var_node(var)), number_rat(p));
    return div2(apply1("sin", std::move(arg)), number_rat(k));
}

auto int_affine_sin(Rational k, Rational p, std::string_view var) -> UExpr {
    if (k == Rational{0}) {
        if (p == Rational{0}) return number_zero();
        return mul2(var_node(var), apply1("sin", number_rat(p)));
    }
    auto arg = (p == Rational{0}) ? mul2(number_rat(k), var_node(var))
                                  : add2(mul2(number_rat(k), var_node(var)), number_rat(p));
    return div2(E::neg(apply1("cos", std::move(arg))), number_rat(k));
}
} // namespace

auto try_trig_product(const E& e, std::string_view var) -> TermOutcome {
    if (e.op != E::Op::Mul || !e.lhs || !e.rhs) return TermOutcome{};

    int a = 0, b = 0;
    auto is_sin_sq = [&](const E& n, int& k) -> bool {
        return n.op == E::Op::Pow && n.lhs && n.rhs && is_int_number(*n.rhs) == 2
            && match_scaled_fn(*n.lhs, "sin", var, k);
    };
    auto is_cos_sq = [&](const E& n, int& k) -> bool {
        return n.op == E::Op::Pow && n.lhs && n.rhs && is_int_number(*n.rhs) == 2
            && match_scaled_fn(*n.lhs, "cos", var, k);
    };

    // 1. sin(ax)^2 * cos(bx)^2 (TBL-071, TBL-072)
    if ((is_sin_sq(*e.lhs, a) && is_cos_sq(*e.rhs, b)) || (is_sin_sq(*e.rhs, a) && is_cos_sq(*e.lhs, b))) {
        if (a == b) {
            auto t1 = div2(var_node(var), number_int(8));
            auto t2 = div2(apply1("sin", mul2(var_node(var), number_int(4 * a))), number_int(32 * a));
            return make_outcome(sub2(std::move(t1), std::move(t2)));
        } else {
            auto res = sub2(div2(var_node(var), number_int(4)), div2(int_cos(2 * a, var), number_int(4)));
            res = add2(std::move(res), div2(int_cos(2 * b, var), number_int(4)));
            res = sub2(std::move(res), div2(int_cos(2 * (a + b), var), number_int(8)));
            res = sub2(std::move(res), div2(int_cos(2 * (a - b), var), number_int(8)));
            return make_outcome(std::move(res));
        }
    }

    // 2. sin(ax)^2 * cos(bx) (TBL-067, IX-033)
    auto try_s2_c = [&](const E& s2, const E& c) -> std::optional<TermOutcome> {
        if (is_sin_sq(s2, a) && match_scaled_fn(c, "cos", var, b)) {
            auto t1 = div2(int_cos(b, var), number_int(2));
            auto t2 = div2(int_cos(2 * a + b, var), number_int(4));
            auto t3 = div2(int_cos(2 * a - b, var), number_int(4));
            return make_outcome(sub2(sub2(std::move(t1), std::move(t2)), std::move(t3)));
        }
        return std::nullopt;
    };
    if (auto r = try_s2_c(*e.lhs, *e.rhs)) return std::move(*r);
    if (auto r = try_s2_c(*e.rhs, *e.lhs)) return std::move(*r);

    // 3. cos(ax)^2 * sin(bx) (TBL-069)
    auto try_c2_s = [&](const E& c2, const E& s) -> std::optional<TermOutcome> {
        if (is_cos_sq(c2, a) && match_scaled_fn(s, "sin", var, b)) {
            auto t1 = div2(int_sin(b, var), number_int(2));
            auto t2 = div2(int_sin(2 * a + b, var), number_int(4));
            auto t3 = div2(int_sin(2 * a - b, var), number_int(4));
            return make_outcome(sub2(add2(std::move(t1), std::move(t2)), std::move(t3)));
        }
        return std::nullopt;
    };
    if (auto r = try_c2_s(*e.lhs, *e.rhs)) return std::move(*r);
    if (auto r = try_c2_s(*e.rhs, *e.lhs)) return std::move(*r);

    // 4. cos(ax)^2 * cos(bx) (IX-034)
    auto try_c2_c = [&](const E& c2, const E& c) -> std::optional<TermOutcome> {
        if (is_cos_sq(c2, a) && match_scaled_fn(c, "cos", var, b)) {
            auto t1 = div2(int_cos(b, var), number_int(2));
            auto t2 = div2(int_cos(2 * a + b, var), number_int(4));
            auto t3 = div2(int_cos(2 * a - b, var), number_int(4));
            return make_outcome(add2(add2(std::move(t1), std::move(t2)), std::move(t3)));
        }
        return std::nullopt;
    };
    if (auto r = try_c2_c(*e.lhs, *e.rhs)) return std::move(*r);
    if (auto r = try_c2_c(*e.rhs, *e.lhs)) return std::move(*r);

    // 5. Affine Product-to-Sum: sin/cos with numeric or symbolic arguments (IX-035..IX-040)
    auto match_trig_arg = [&](const E& node, const char* name, Rational& k_out, Rational& p_out) -> bool {
        if (node.op == E::Op::Apply && name_eq(node.name(), name) && node.args().size() == 1)
            return as_affine(*node.args()[0], var, k_out, p_out);
        return false;
    };

    Rational a1 = 0, p1 = 0, a2 = 0, p2 = 0;
    // cos(u) * cos(v) (IX-036)
    if (match_trig_arg(*e.lhs, "cos", a1, p1) && match_trig_arg(*e.rhs, "cos", a2, p2)) {
        auto t_plus = int_affine_cos(a1 + a2, p1 + p2, var);
        auto t_minus = int_affine_cos(a1 - a2, p1 - p2, var);
        return make_outcome(div2(add2(std::move(t_plus), std::move(t_minus)), number_int(2)));
    }
    // sin(u) * sin(v) (IX-035)
    if (match_trig_arg(*e.lhs, "sin", a1, p1) && match_trig_arg(*e.rhs, "sin", a2, p2)) {
        auto t_minus = int_affine_cos(a1 - a2, p1 - p2, var);
        auto t_plus = int_affine_cos(a1 + a2, p1 + p2, var);
        return make_outcome(div2(sub2(std::move(t_minus), std::move(t_plus)), number_int(2)));
    }
    // sin(u) * cos(v) (IX-037)
    auto try_sin_cos = [&](const E& s, const E& c) -> std::optional<TermOutcome> {
        if (match_trig_arg(s, "sin", a1, p1) && match_trig_arg(c, "cos", a2, p2)) {
            auto t_plus = int_affine_sin(a1 + a2, p1 + p2, var);
            auto t_minus = int_affine_sin(a1 - a2, p1 - p2, var);
            return make_outcome(div2(add2(std::move(t_plus), std::move(t_minus)), number_int(2)));
        }
        return std::nullopt;
    };
    if (auto r = try_sin_cos(*e.lhs, *e.rhs)) return std::move(*r);
    if (auto r = try_sin_cos(*e.rhs, *e.lhs)) return std::move(*r);

    // 6. Symbolic argument product: sin(ax+b)*cos(-ax+b) (IX-040) and sin(ax)*cos(ax) (IX-039)
    auto match_sym_trig = [&](const E& node, const char* name, UExpr& k_out, UExpr& p_out) -> bool {
        if (node.op == E::Op::Apply && name_eq(node.name(), name) && node.args().size() == 1)
            return as_sym_affine(*node.args()[0], var, k_out, p_out);
        return false;
    };
    auto try_sym_sin_cos = [&](const E& s, const E& c) -> std::optional<TermOutcome> {
        UExpr sa1, sp1, sa2, sp2;
        if (match_sym_trig(s, "sin", sa1, sp1) && match_sym_trig(c, "cos", sa2, sp2)) {
            // IX-039: sin(ax)*cos(ax) -> -cos(2ax)/(4a)
            if (algebra::structurally_equal(*sa1, *sa2) && sp1->is_zero() && sp2->is_zero()) {
                auto two_a = mul2(number_int(2), UExpr(sa1->clone()));
                auto arg = mul2(std::move(two_a), var_node(var));
                auto num = E::neg(apply1("cos", std::move(arg)));
                auto den = mul2(number_int(4), std::move(sa1));
                return make_outcome(div2(std::move(num), std::move(den)), IntegrationCoverage::ConditionalRegion, {"a != 0"});
            }
            // IX-040: sin(ax+b)*cos(-ax+b) -> -cos(2ax)/(4a) + x*sin(2b)/2
            auto sum_k = algebra::simplify(add2(UExpr(sa1->clone()), UExpr(sa2->clone())));
            if (sum_k->is_zero() && algebra::structurally_equal(*sp1, *sp2)) {
                auto two_a = mul2(number_int(2), UExpr(sa1->clone()));
                auto arg = mul2(std::move(two_a), var_node(var));
                auto t1 = div2(E::neg(apply1("cos", std::move(arg))), mul2(number_int(4), std::move(sa1)));
                auto two_b = mul2(number_int(2), std::move(sp1));
                auto t2 = div2(mul2(var_node(var), apply1("sin", std::move(two_b))), number_int(2));
                return make_outcome(add2(std::move(t1), std::move(t2)), IntegrationCoverage::ConditionalRegion, {"a != 0"});
            }
        }
        return std::nullopt;
    };
    if (auto r = try_sym_sin_cos(*e.lhs, *e.rhs)) return std::move(*r);
    if (auto r = try_sym_sin_cos(*e.rhs, *e.lhs)) return std::move(*r);

    return TermOutcome{};
}

} // namespace algebra::detail::integration
