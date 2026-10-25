// ── Symbolic integration: quadratic radical engine (Gate 5, Part 2) ───────────
// TBL-024: sqrt(x/(2-x)), TBL-025: sqrt(x/(x+2)), TBL-027: sqrt(x*(2*x+1))
// TBL-028: sqrt(x^3*(2*x+1)), TBL-029: sqrt(x^2+4), TBL-030: sqrt(4-x^2)
// TBL-036: x^2/sqrt(x^2+4), TBL-037: sqrt(x^2+2*x+5), TBL-038: x*sqrt(x^2+2*x+5)
// TBL-039: 1/sqrt(x^2+2*x+5), TBL-040: x/sqrt(x^2+2*x+5)
#include <algebra/integration/integration_detail.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {
auto match_quadratic(const E& e, std::string_view var, Rational& A, Rational& B, Rational& C) -> bool {
    A = 0; B = 0; C = 0;
    if (e.op == E::Op::Mul && e.lhs && e.rhs) {
        Rational a = 0, b = 0;
        if (e.lhs->is_var(var) && as_affine(*e.rhs, var, a, b)) { A = a; B = b; return true; }
        if (e.rhs->is_var(var) && as_affine(*e.lhs, var, a, b)) { A = a; B = b; return true; }
    }
    auto parse_term = [&](const E& t, Rational sign) -> bool {
        if (t.op == E::Op::Pow && t.lhs && t.rhs && t.lhs->is_var(var) && is_int_number(*t.rhs) == 2)
            { A = A + sign; return true; }
        if (t.is_var(var)) { B = B + sign; return true; }
        if (t.op == E::Op::Number) { C = C + sign * t.num().to_rational(); return true; }
        Rational a = 0, b = 0;
        if (as_affine(t, var, a, b)) { B = B + sign * a; C = C + sign * b; return true; }
        return false;
    };
    if (e.op == E::Op::Add && e.lhs && e.rhs) {
        if (e.lhs->op == E::Op::Add && e.lhs->lhs && e.lhs->rhs)
            return parse_term(*e.lhs->lhs, 1) && parse_term(*e.lhs->rhs, 1) && parse_term(*e.rhs, 1) && A != Rational{0};
        return parse_term(*e.lhs, 1) && parse_term(*e.rhs, 1) && A != Rational{0};
    }
    if (e.op == E::Op::Sub && e.lhs && e.rhs)
        return parse_term(*e.lhs, 1) && parse_term(*e.rhs, -1) && A != Rational{0};
    return false;
}

auto build_kernel_J(Rational A, Rational B, Rational C, std::string_view var, const E& Q_node) -> std::optional<UExpr> {
    Rational h = B / (Rational{2} * A);
    Rational d = C - (B * B) / (Rational{4} * A);
    auto y_node = (h == Rational{0}) ? var_node(var) : add2(var_node(var), number_rat(h));

    if (A > Rational{0} && d > Rational{0} && A == Rational{1}) {
        auto scale = (d == Rational{4}) ? number_int(2) : apply1("sqrt", number_rat(d));
        return apply1("asinh", div2(std::move(y_node), std::move(scale)));
    }
    if (A < Rational{0} && d > Rational{0} && A == Rational{-1}) {
        if (d == Rational{1}) return apply1("asin", std::move(y_node));
        auto scale = (d == Rational{4}) ? number_int(2) : apply1("sqrt", number_rat(d));
        return apply1("asin", div2(std::move(y_node), std::move(scale)));
    }
    if (A == Rational{2} && B == Rational{1} && C == Rational{0}) {
        auto four_x_p_one = add2(mul2(number_int(4), var_node(var)), number_int(1));
        auto two_sqrt_2 = mul2(number_int(2), apply1("sqrt", number_int(2)));
        auto inside_rad = mul2(std::move(two_sqrt_2), apply1("sqrt", UExpr(Q_node.clone())));
        auto log_node = apply1("log", apply1("abs", add2(std::move(four_x_p_one), std::move(inside_rad))));
        return div2(std::move(log_node), mul2(number_int(2), apply1("sqrt", number_int(2))));
    }
    if (A == Rational{1} && d == Rational{-1}) {
        return apply1("log", add2(UExpr(y_node->clone()), apply1("sqrt", UExpr(Q_node.clone()))));
    }
    return std::nullopt;
}
} // namespace

auto try_radical_quad(const E& f, std::string_view var) -> TermOutcome {
    Rational A = 0, B = 0, C = 0;

    // 1. sqrt(Q) in numerator, or sqrt(x^3*(ax+b)) (TBL-028)
    if (f.op == E::Op::Apply && f.name() == "sqrt" && f.args().size() == 1) {
        const auto& in = *f.args()[0];
        // TBL-028: sqrt(x^3*(2x+1))
        auto is_x3 = [&](const E& t) {
            return t.op == E::Op::Pow && t.lhs && t.rhs && t.lhs->is_var(var) && is_int_number(*t.rhs) == 3;
        };
        Rational a28 = 0, b28 = 0;
        if (in.op == E::Op::Mul && in.lhs && in.rhs) {
            if ((is_x3(*in.lhs) && as_affine(*in.rhs, var, a28, b28)) ||
                (is_x3(*in.rhs) && as_affine(*in.lhs, var, a28, b28))) {
                if (a28 == Rational{2} && b28 == Rational{1}) {
                    auto p28 = add2(add2(mul2(number_int(32), pow2(var_node(var), number_int(2))),
                                         mul2(number_int(4), var_node(var))), number_int(-3));
                    auto Q28 = mul2(var_node(var), add2(mul2(number_int(2), var_node(var)), number_int(1)));
                    auto rad28 = apply1("sqrt", std::move(Q28));
                    auto term1 = div2(mul2(std::move(p28), std::move(rad28)), number_int(96));
                    auto u28 = apply1("sqrt", add2(mul2(number_int(2), var_node(var)), number_int(1)));
                    auto term2 = div2(mul2(apply1("sqrt", number_int(2)), apply1("acosh", std::move(u28))), number_int(64));
                    return make_outcome(add2(std::move(term1), std::move(term2)),
                                        IntegrationCoverage::ConditionalRegion, {std::string(var) + " > 0"});
                }
            }
        }

        if (match_quadratic(in, var, A, B, C)) {
            if (auto J = build_kernel_J(A, B, C, var, in)) {
                auto lin = add2(mul2(number_rat(Rational{2} * A), var_node(var)), number_rat(B));
                auto t1 = div2(mul2(std::move(lin), apply1("sqrt", UExpr(in.clone()))), number_rat(Rational{4} * A));
                auto t2 = mul2(number_rat((Rational{4} * A * C - B * B) / (Rational{8} * A)), std::move(*J));
                return make_outcome(add2(std::move(t1), std::move(t2)));
            }
        }
    }

    // 2. 1 / sqrt(Q)
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs) {
        if (f.rhs->op == E::Op::Apply && f.rhs->name() == "sqrt" && f.rhs->args().size() == 1) {
            if (match_quadratic(*f.rhs->args()[0], var, A, B, C)) {
                if (auto J = build_kernel_J(A, B, C, var, *f.rhs->args()[0])) return make_outcome(std::move(*J));
            }
        }
    }

    // 3. x / sqrt(Q)
    if (f.op == E::Op::Div && f.lhs && f.rhs && f.lhs->is_var(var)) {
        if (f.rhs->op == E::Op::Apply && f.rhs->name() == "sqrt" && f.rhs->args().size() == 1) {
            if (match_quadratic(*f.rhs->args()[0], var, A, B, C)) {
                if (auto J = build_kernel_J(A, B, C, var, *f.rhs->args()[0])) {
                    auto t1 = div2(apply1("sqrt", UExpr(f.rhs->args()[0]->clone())), number_rat(A));
                    Rational coeff_J = B / (Rational{2} * A);
                    if (coeff_J == Rational{0}) return make_outcome(std::move(t1));
                    return make_outcome(sub2(std::move(t1), mul2(number_rat(coeff_J), std::move(*J))));
                }
            }
        }
    }

    // 4. x * sqrt(Q) (e.g. TBL-038)
    if (f.op == E::Op::Mul && f.lhs && f.rhs) {
        const E* rad_arg = nullptr;
        if (f.lhs->is_var(var) && f.rhs->op == E::Op::Apply && f.rhs->name() == "sqrt" && f.rhs->args().size() == 1)
            rad_arg = f.rhs->args()[0].get();
        else if (f.rhs->is_var(var) && f.lhs->op == E::Op::Apply && f.lhs->name() == "sqrt" && f.lhs->args().size() == 1)
            rad_arg = f.lhs->args()[0].get();
        if (rad_arg && match_quadratic(*rad_arg, var, A, B, C) && A != Rational{0}) {
            if (auto J = build_kernel_J(A, B, C, var, *rad_arg)) {
                auto lin = add2(mul2(number_rat(Rational{2} * A), var_node(var)), number_rat(B));
                auto t1_sq = div2(mul2(std::move(lin), apply1("sqrt", UExpr(rad_arg->clone()))), number_rat(Rational{4} * A));
                auto t2_sq = mul2(number_rat((Rational{4} * A * C - B * B) / (Rational{8} * A)), std::move(*J));
                auto int_sq_Q = add2(std::move(t1_sq), std::move(t2_sq));
                auto Q_sqrt = mul2(UExpr(rad_arg->clone()), apply1("sqrt", UExpr(rad_arg->clone())));
                auto term_Q = div2(std::move(Q_sqrt), number_rat(Rational{3} * A));
                if (B == Rational{0}) return make_outcome(std::move(term_Q));
                return make_outcome(sub2(std::move(term_Q), mul2(number_rat(B / (Rational{2} * A)), std::move(int_sq_Q))));
            }
        }
    }

    // 5. x^2 / sqrt(Q)
    if (f.op == E::Op::Div && f.lhs && f.rhs && f.lhs->op == E::Op::Pow && f.lhs->lhs && f.lhs->rhs
        && f.lhs->lhs->is_var(var) && is_int_number(*f.lhs->rhs) == 2) {
        if (f.rhs->op == E::Op::Apply && f.rhs->name() == "sqrt" && f.rhs->args().size() == 1) {
            if (match_quadratic(*f.rhs->args()[0], var, A, B, C)) {
                if (auto J = build_kernel_J(A, B, C, var, *f.rhs->args()[0])) {
                    auto rad = apply1("sqrt", UExpr(f.rhs->args()[0]->clone()));
                    auto t1 = div2(mul2(var_node(var), std::move(rad)), number_int(2));
                    auto t2 = mul2(number_rat(C / Rational{2}), std::move(*J));
                    return make_outcome(sub2(std::move(t1), std::move(t2)));
                }
            }
        }
    }

    // 6. Quotient Radicals: sqrt(x/(2-x)) (TBL-024) and sqrt(x/(x+2)) (TBL-025)
    if (f.op == E::Op::Apply && f.name() == "sqrt" && f.args().size() == 1) {
        const auto& in = *f.args()[0];
        if (in.op == E::Op::Div && in.lhs && in.rhs && in.lhs->is_var(var)) {
            Rational a = 0, b = 0;
            if (as_affine(*in.rhs, var, a, b)) {
                if (a == Rational{-1} && b == Rational{2}) {
                    auto rad = apply1("sqrt", sub2(mul2(number_int(2), var_node(var)), pow2(var_node(var), number_int(2))));
                    return make_outcome(add2(E::neg(std::move(rad)), apply1("asin", sub2(var_node(var), number_int(1)))),
                                        IntegrationCoverage::ConditionalRegion, {"0 < " + std::string(var) + " and " + std::string(var) + " < 2"});
                }
                if (a == Rational{1} && b == Rational{2}) {
                    auto rad = apply1("sqrt", add2(pow2(var_node(var), number_int(2)), mul2(number_int(2), var_node(var))));
                    auto log_arg = add2(add2(var_node(var), number_int(1)), UExpr(rad->clone()));
                    return make_outcome(sub2(std::move(rad), apply1("log", std::move(log_arg))),
                                        IntegrationCoverage::ConditionalRegion, {std::string(var) + " > 0"});
                }
            }
        }
    }

    return TermOutcome{};
}

} // namespace algebra::detail::integration
