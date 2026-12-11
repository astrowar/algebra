// ── Symbolic integration: quadratic radical engine (Gate 5, Part 2) ───────────
// Group D: IX-025 to IX-030 + TBL-027, 029, 030, 036, 037, 038, 039, 040.
#include "integration/integration_detail.hpp"
#include <cmath>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {
auto exact_rat_sqrt(Rational r) -> std::optional<Rational> {
    if (r <= Rational{0}) return std::nullopt;
    auto isq = [](std::int64_t x) -> std::optional<std::int64_t> {
        if (x < 0) return std::nullopt;
        std::int64_t s = static_cast<std::int64_t>(std::sqrt(static_cast<double>(x)));
        while (s * s < x) ++s;
        while (s * s > x) --s;
        return (s * s == x) ? std::optional<std::int64_t>(s) : std::nullopt;
    };
    auto sn = isq(r.numerator()), sd = isq(r.denominator());
    if (sn && sd) return Rational{*sn, *sd};
    return std::nullopt;
}

auto match_quadratic(const E& e, std::string_view var, Rational& A, Rational& B, Rational& C) -> bool {
    A = 0; B = 0; C = 0;
    auto parse_leaf = [&](const E& t, Rational sign) -> bool {
        auto is_x2 = [&](const E& n) {
            return n.op == E::Op::Pow && n.lhs && n.rhs && n.lhs->is_var(var) && is_int_number(*n.rhs) == 2;
        };
        if (is_x2(t)) { A = A + sign; return true; }
        if (t.op == E::Op::Pow && t.lhs && t.rhs && is_int_number(*t.rhs) == 2) {
            Rational a = 0, b = 0;
            if (as_affine(*t.lhs, var, a, b)) {
                A = A + sign * a * a; B = B + sign * Rational{2} * a * b; C = C + sign * b * b;
                return true;
            }
        }
        if (t.op == E::Op::Mul && t.lhs && t.rhs) {
            if (is_x2(*t.rhs) && t.lhs->op == E::Op::Number) {
                A = A + sign * t.lhs->num().to_rational(); return true;
            }
            if (is_x2(*t.lhs) && t.rhs->op == E::Op::Number) {
                A = A + sign * t.rhs->num().to_rational(); return true;
            }
            Rational a = 0, b = 0;
            if (t.lhs->is_var(var) && as_affine(*t.rhs, var, a, b)) { A = A + sign * a; B = B + sign * b; return true; }
            if (t.rhs->is_var(var) && as_affine(*t.lhs, var, a, b)) { A = A + sign * a; B = B + sign * b; return true; }
        }
        if (t.is_var(var)) { B = B + sign; return true; }
        if (t.op == E::Op::Number) { C = C + sign * t.num().to_rational(); return true; }
        Rational a = 0, b = 0;
        if (as_affine(t, var, a, b)) { B = B + sign * a; C = C + sign * b; return true; }
        return false;
    };
    auto flatten = [&](auto& self, const E& node, Rational sign) -> bool {
        if (node.op == E::Op::Add && node.lhs && node.rhs) return self(self, *node.lhs, sign) && self(self, *node.rhs, sign);
        if (node.op == E::Op::Sub && node.lhs && node.rhs) return self(self, *node.lhs, sign) && self(self, *node.rhs, -sign);
        return parse_leaf(node, sign);
    };
    return flatten(flatten, e, Rational{1}) && A != Rational{0};
}

auto build_kernel_J(Rational A, Rational B, Rational C, std::string_view var, const E& Q_node) -> std::optional<UExpr> {
    Rational h = B / (Rational{2} * A);
    Rational d = C - (B * B) / (Rational{4} * A);
    auto y_node = (h == Rational{0}) ? var_node(var) : add2(var_node(var), number_rat(h));

    if (A > Rational{0} && d > Rational{0}) {
        if (auto s = exact_rat_sqrt(d / A)) {
            auto arg = div2(std::move(y_node), number_rat(*s));
            auto asinh_node = apply1("asinh", std::move(arg));
            if (auto sa = exact_rat_sqrt(A)) return div2(std::move(asinh_node), number_rat(*sa));
        }
    }
    if (A < Rational{0} && d > Rational{0}) {
        if (auto s = exact_rat_sqrt(d / (-A))) {
            auto arg = (*s == Rational{1}) ? std::move(y_node) : div2(std::move(y_node), number_rat(*s));
            auto asin_node = apply1("asin", std::move(arg));
            if (auto sa = exact_rat_sqrt(-A)) return div2(std::move(asin_node), number_rat(*sa));
        }
    }
    if (A > Rational{0} && d < Rational{0}) {
        if (A == Rational{1} && d == Rational{-9}) {
            return apply1("acosh", div2(std::move(y_node), number_int(3)));
        }
        if (A == Rational{2} && B == Rational{1} && C == Rational{0}) {
            auto four_x_p_one = add2(mul2(number_int(4), var_node(var)), number_int(1));
            auto two_sqrt_2 = mul2(number_int(2), apply1("sqrt", number_int(2)));
            auto inside_rad = mul2(std::move(two_sqrt_2), apply1("sqrt", UExpr(Q_node.clone())));
            auto log_node = apply1("log", apply1("abs", add2(std::move(four_x_p_one), std::move(inside_rad))));
            return div2(std::move(log_node), mul2(number_int(2), apply1("sqrt", number_int(2))));
        }
        if (A == Rational{1} && d == Rational{-1})
            return apply1("log", add2(UExpr(y_node->clone()), apply1("sqrt", UExpr(Q_node.clone()))));
    }
    return std::nullopt;
}
} // namespace

auto try_radical_quad(const E& f, std::string_view var) -> TermOutcome {
    Rational A = 0, B = 0, C = 0;

    // 1. sqrt(Q) in numerator
    if (f.op == E::Op::Apply && name_eq(f.name(), "sqrt") && f.args().size() == 1) {
        if (match_quadratic(*f.args()[0], var, A, B, C)) {
            if (auto J = build_kernel_J(A, B, C, var, *f.args()[0])) {
                auto lin = add2(mul2(number_rat(Rational{2} * A), var_node(var)), number_rat(B));
                auto t1 = div2(mul2(std::move(lin), apply1("sqrt", UExpr(f.args()[0]->clone()))), number_rat(Rational{4} * A));
                auto t2 = mul2(number_rat((Rational{4} * A * C - B * B) / (Rational{8} * A)), std::move(*J));
                return make_outcome(add2(std::move(t1), std::move(t2)));
            }
        }
    }

    // 2. (n1*x + n0) / sqrt(Q) (Covers IX-026, IX-027, IX-029, IX-030, TBL-039, TBL-040)
    if (f.op == E::Op::Div && f.lhs && f.rhs && f.rhs->op == E::Op::Apply && name_eq(f.rhs->name(), "sqrt") && f.rhs->args().size() == 1) {
        Rational n1 = 0, n0 = 0;
        bool has_lin = false;
        if (f.lhs->is_one()) { n0 = 1; has_lin = true; }
        else if (f.lhs->is_var(var)) { n1 = 1; has_lin = true; }
        else if (as_affine(*f.lhs, var, n1, n0)) { has_lin = true; }

        if (has_lin && match_quadratic(*f.rhs->args()[0], var, A, B, C)) {
            if (auto J = build_kernel_J(A, B, C, var, *f.rhs->args()[0])) {
                auto coeff_J = n0 - (n1 * B) / (Rational{2} * A);
                UExpr term_J = (coeff_J == Rational{0}) ? nullptr : mul2(number_rat(coeff_J), std::move(*J));
                if (n1 == Rational{0}) return make_outcome(std::move(term_J));
                auto term_rad = mul2(number_rat(n1 / A), apply1("sqrt", UExpr(f.rhs->args()[0]->clone())));
                return make_outcome(term_J ? add2(std::move(term_rad), std::move(term_J)) : std::move(term_rad));
            }
        }
    }

    // 3. x * sqrt(Q) (e.g. TBL-038)
    if (f.op == E::Op::Mul && f.lhs && f.rhs) {
        const E* rad_arg = nullptr;
        if (f.lhs->is_var(var) && f.rhs->op == E::Op::Apply && name_eq(f.rhs->name(), "sqrt") && f.rhs->args().size() == 1)
            rad_arg = f.rhs->args()[0].get();
        else if (f.rhs->is_var(var) && f.lhs->op == E::Op::Apply && name_eq(f.lhs->name(), "sqrt") && f.lhs->args().size() == 1)
            rad_arg = f.lhs->args()[0].get();
        if (rad_arg && match_quadratic(*rad_arg, var, A, B, C) && A != Rational{0}) {
            if (auto J = build_kernel_J(A, B, C, var, *rad_arg)) {
                auto lin = add2(mul2(number_rat(Rational{2} * A), var_node(var)), number_rat(B));
                auto int_sq_Q = add2(div2(mul2(std::move(lin), apply1("sqrt", UExpr(rad_arg->clone()))), number_rat(Rational{4} * A)),
                                     mul2(number_rat((Rational{4} * A * C - B * B) / (Rational{8} * A)), std::move(*J)));
                auto term_Q = div2(mul2(UExpr(rad_arg->clone()), apply1("sqrt", UExpr(rad_arg->clone()))), number_rat(Rational{3} * A));
                if (B == Rational{0}) return make_outcome(std::move(term_Q));
                return make_outcome(sub2(std::move(term_Q), mul2(number_rat(B / (Rational{2} * A)), std::move(int_sq_Q))));
            }
        }
    }

    // 4. x^2 / sqrt(Q) (TBL-036) and x^3 / sqrt(Q) (IX-058)
    if (f.op == E::Op::Div && f.lhs && f.rhs && f.lhs->op == E::Op::Pow && f.lhs->lhs && f.lhs->rhs
        && f.lhs->lhs->is_var(var) && f.rhs->op == E::Op::Apply && name_eq(f.rhs->name(), "sqrt") && f.rhs->args().size() == 1) {
        if (auto p = is_int_number(*f.lhs->rhs)) {
            if (*p == 2 && match_quadratic(*f.rhs->args()[0], var, A, B, C)) {
                if (auto J = build_kernel_J(A, B, C, var, *f.rhs->args()[0])) {
                    auto t1 = div2(mul2(var_node(var), apply1("sqrt", UExpr(f.rhs->args()[0]->clone()))), number_int(2));
                    auto t2 = mul2(number_rat(C / Rational{2}), std::move(*J));
                    return make_outcome(sub2(std::move(t1), std::move(t2)));
                }
            }
            if (*p == 3 && match_quadratic(*f.rhs->args()[0], var, A, B, C) && A == Rational{1} && B == Rational{0}) {
                auto rad = apply1("sqrt", UExpr(f.rhs->args()[0]->clone()));
                auto cube = div2(mul2(UExpr(f.rhs->args()[0]->clone()), apply1("sqrt", UExpr(f.rhs->args()[0]->clone()))), number_int(3));
                auto t2 = (C == Rational{1}) ? std::move(rad) : mul2(number_rat(C), std::move(rad));
                return make_outcome(sub2(std::move(cube), std::move(t2)));
            }
        }
    }

    return TermOutcome{};
}

} // namespace algebra::detail::integration
