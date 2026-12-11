// ── Symbolic integration: special and quotient radical shapes ────────────────
// TBL-024: sqrt(x/(2-x)), TBL-025: sqrt(x/(x+2)), TBL-028: sqrt(x^3*(2*x+1))
// IX-031: sqrt((ax+b)^2) = |ax+b|, IX-032: 1/sqrt((ax+b)^2)
#include "integration/integration_detail.hpp"
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

auto try_radical_special(const E& f, std::string_view var) -> TermOutcome {
    // 1. Perfect squares: sqrt((ax+b)^2) (IX-031) and 1/sqrt((ax+b)^2) (IX-032)
    auto match_sq_affine = [&](const E& node, Rational& a_out, Rational& b_out) -> bool {
        if (node.op == E::Op::Apply && name_eq(node.name(), "sqrt") && node.args().size() == 1) {
            const auto& in = *node.args()[0];
            if (in.op == E::Op::Pow && in.lhs && in.rhs && is_int_number(*in.rhs) == 2)
                return as_affine(*in.lhs, var, a_out, b_out);
        }
        return false;
    };
    Rational asq = 0, bsq = 0;
    if (match_sq_affine(f, asq, bsq) && asq != Rational{0}) {
        auto lin = add2(mul2(number_rat(asq), var_node(var)), number_rat(bsq));
        auto ab = apply1("abs", UExpr(lin->clone()));
        auto prim = div2(mul2(std::move(lin), std::move(ab)), number_rat(Rational{2} * asq));
        return make_outcome(std::move(prim));
    }
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs && match_sq_affine(*f.rhs, asq, bsq) && asq != Rational{0}) {
        auto lin = add2(mul2(number_rat(-asq), var_node(var)), number_rat(-bsq));
        auto prim = div2(E::neg(apply1("log", std::move(lin))), number_rat(asq));
        return make_outcome(std::move(prim), IntegrationCoverage::ConditionalRegion,
                            {std::string(var) + " < " + number_rat(-bsq / asq)->print()});
    }

    // 2. TBL-028: sqrt(x^3*(ax+b))
    if (f.op == E::Op::Apply && name_eq(f.name(), "sqrt") && f.args().size() == 1) {
        const auto& in = *f.args()[0];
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
                    auto rad28 = apply1("sqrt", mul2(var_node(var), add2(mul2(number_int(2), var_node(var)), number_int(1))));
                    auto term1 = div2(mul2(std::move(p28), std::move(rad28)), number_int(96));
                    auto u28 = apply1("sqrt", add2(mul2(number_int(2), var_node(var)), number_int(1)));
                    auto term2 = div2(mul2(apply1("sqrt", number_int(2)), apply1("acosh", std::move(u28))), number_int(64));
                    return make_outcome(add2(std::move(term1), std::move(term2)),
                                        IntegrationCoverage::ConditionalRegion, {std::string(var) + " > 0"});
                }
            }
        }

        // 3. Quotient Radicals: sqrt(x/(2-x)) (TBL-024) and sqrt(x/(x+2)) (TBL-025)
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
